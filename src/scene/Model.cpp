#include "scene/Scene.hpp"
#include <algorithm>
#include <charconv>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <numeric>
#include <sstream>
namespace scene {
namespace {
int index(std::string_view s, int count) {
    int i = 0;
    auto r = std::from_chars(s.data(), s.data() + s.size(), i);
    if (r.ec != std::errc{} || r.ptr != s.data() + s.size() || !i || i > count || i < -count)
        throw std::runtime_error("invalid OBJ index");
    return i < 0 ? count + i : i - 1;
}
using Key = std::array<int, 3>;
Key corner(std::string_view s, int p, int t, int n) {
    auto slash = s.find('/');
    Key k{index(s.substr(0, slash), p), -1, -1};
    if (slash == s.npos)
        return k;
    s.remove_prefix(slash + 1);
    slash = s.find('/');
    if (slash != 0)
        k[1] = index(s.substr(0, slash), t);
    if (slash != s.npos)
        k[2] = index(s.substr(slash + 1), n);
    return k;
}
// Project onto the dominant plane of the area normal. Preserve OBJ winding
// and each corner's independent UV / normal indices when clipping ears.
using Triangle = std::array<Key, 3>;
std::vector<Triangle> triangulate(std::vector<Key> &f, const std::vector<Vec3> &v, Vec3 &normal) {
    if (f.size() > 3 && f.front() == f.back())
        f.pop_back();
    auto p = [&](size_t i) { return v[f[i][0]]; };
    Vec3 area{};
    for (size_t i = 2; i < f.size(); ++i) {
        auto n = cross(p(i - 1) - p(0), p(i) - p(0));
        for (int j = 0; j < 3; j++)
            area[j] += n[j];
    }
    normal = unit(area);
    int k = 0;
    for (int i = 1; i < 3; i++)
        if (std::abs(area[i]) > std::abs(area[k]))
            k = i;
    int x = (k + 1) % 3, y = (k + 2) % 3;
    auto turn = [&](size_t a, size_t b, size_t c) {
        auto u = p(b) - p(a), w = p(c) - p(a);
        return (double(u[x]) * w[y] - double(u[y]) * w[x]) * (area[k] > 0 ? 1 : -1);
    };
    std::vector<Triangle> out;
    bool convex = true;
    for (size_t i = 0; i < f.size(); i++)
        if (turn(i, (i + 1) % f.size(), (i + 2) % f.size()) <= 0)
            convex = false;
    if (convex) {
        for (size_t i = 2; i < f.size(); i++)
            out.push_back({f[0], f[i - 1], f[i]});
        return out;
    }
    std::vector<size_t> ring(f.size());
    std::iota(ring.begin(), ring.end(), 0);
    while (ring.size() > 2) {
        size_t count = ring.size();
        for (size_t i = 0; i < count; i++) {
            auto a = ring[(i + count - 1) % count], b = ring[i], c = ring[(i + 1) % count];
            if (turn(a, b, c) <= 0)
                continue;
            bool blocked = false;
            for (auto j : ring)
                if (j != a && j != b && j != c && turn(a, b, j) >= 0 && turn(b, c, j) >= 0 &&
                    turn(c, a, j) >= 0) {
                    blocked = true;
                    break;
                }
            if (blocked)
                continue;
            out.push_back({f[a], f[b], f[c]});
            ring.erase(ring.begin() + i);
            break;
        }
        if (ring.size() == count)
            throw std::runtime_error("cannot triangulate degenerate or crossing face");
    }
    return out;
}
} // namespace
Model Model::load(const Path &path) {
    std::ifstream file(path);
    if (!file)
        throw std::runtime_error("cannot open " + path.string());
    Model out;
    std::vector<Vec3> positions, normals;
    std::vector<std::array<float, 2>> uv;
    std::map<Key, unsigned> ids;
    std::string line, mat;
    int row = 0;
    try {
        while (std::getline(file, line)) {
            ++row;
            line.erase(line.find_last_not_of(" \t\r") + 1);
            if (row == 1 && line.compare(0, 3, "\xef\xbb\xbf") == 0)
                line.erase(0, 3);
            while (!line.empty() && line.back() == '\\') {
                line.pop_back();
                std::string next;
                if (!std::getline(file, next))
                    throw std::runtime_error("unfinished continuation");
                next.erase(next.find_last_not_of(" \t\r") + 1);
                line += " " + next;
                ++row;
            }
            std::istringstream in(line.substr(0, line.find('#')));
            std::string op;
            if (!(in >> op))
                continue;
            if (op == "v" || op == "vn") {
                Vec3 v;
                if (!(in >> v[0] >> v[1] >> v[2]))
                    throw std::runtime_error("expected vector");
                if (op == "v")
                    positions.push_back(v);
                else
                    normals.push_back(unit(v));
            } else if (op == "vt") {
                float u, v;
                if (!(in >> u >> v))
                    throw std::runtime_error("expected UV");
                uv.push_back({u, v});
            } else if (op == "mtllib") {
                std::string name;
                std::getline(in >> std::ws, name);
                name.erase(name.find_last_not_of(" \t\r") + 1);
                std::replace(name.begin(), name.end(), '\\', '/');
                auto append = [&](const std::string &lib) {
                    out.libraries.push_back(
                        std::filesystem::absolute(path.parent_path() / lib).lexically_normal());
                };
                if (name.empty())
                    throw std::runtime_error("empty mtllib");
                if (std::filesystem::is_regular_file(path.parent_path() / name))
                    append(name);
                else {
                    std::istringstream names(name);
                    std::string lib;
                    while (names >> std::quoted(lib))
                        append(lib);
                    if (!names.eof())
                        throw std::runtime_error("invalid material path");
                }
            } else if (op == "usemtl") {
                if (!(in >> mat))
                    throw std::runtime_error("missing material");
                if (mat == "off")
                    mat.clear();
            } else if (op == "f") {
                std::vector<Key> face;
                std::string token;
                while (in >> token)
                    face.push_back(corner(token, positions.size(), uv.size(), normals.size()));
                if (face.size() < 3)
                    throw std::runtime_error("short face");
                Vec3 normal{};
                for (auto triangle : triangulate(face, positions, normal)) {
                    if (out.parts.empty() || out.parts.back().material != mat ||
                        out.parts.back().geometry.vertices.size() > 65533) {
                        ids.clear();
                        out.parts.emplace_back().material = mat;
                    }
                    auto &g = out.parts.back().geometry;
                    for (Key k : triangle) {
                        if (k[2] < 0)
                            k[2] = -row;
                        auto [it, fresh] = ids.emplace(k, g.vertices.size());
                        if (fresh)
                            g.vertices.push_back({positions[k[0]],
                                                  k[2] < 0 ? normal : normals[k[2]],
                                                  k[1] < 0 ? std::array<float, 2>{} : uv[k[1]]});
                        g.indices.push_back(it->second);
                    }
                }
            }
        }
        if (out.parts.empty())
            throw std::runtime_error("no faces");
        std::map<std::string, Path> sources;
        for (const auto &lib : out.libraries) {
            std::ifstream mtl(lib);
            if (!mtl)
                throw std::runtime_error("missing material library " + lib.string());
            std::string entry;
            while (std::getline(mtl, entry)) {
                std::istringstream fields(entry);
                std::string key, name;
                if (fields >> key >> name && key == "newmtl")
                    sources[name] = lib;
            }
        }
        std::map<std::string, render::Material> materials;
        for (auto &p : out.parts)
            if (!p.material.empty()) {
                if (!sources.count(p.material))
                    throw std::runtime_error("missing material " + p.material);
                auto [it, fresh] = materials.try_emplace(p.material);
                if (fresh)
                    it->second =
                        render::Material::load(sources.at(p.material).generic_string(), p.material);
                p.surface = it->second;
            }
    } catch (const std::exception &e) {
        throw std::runtime_error(path.string() + ":" + std::to_string(row) + " " + e.what());
    }
    return out;
}
AABB Model::bounds() const {
    auto v = parts.at(0).geometry.vertices.at(0).position;
    AABB b{v, v};
    for (auto &p : parts)
        for (auto &vertex : p.geometry.vertices)
            b.include(vertex.position);
    return b;
}
void Model::exportObj(const Path &path) const {
    std::ofstream file;
    file.exceptions(std::ios::badbit | std::ios::failbit);
    file.open(path);
    file << std::setprecision(9);
    for (const auto &library : libraries)
        file << "mtllib "
             << library.lexically_relative(std::filesystem::absolute(path).parent_path())
                    .generic_string()
             << '\n';
    size_t offset = 1;
    for (auto &p : parts) {
        for (auto &v : p.geometry.vertices) {
            file << "v " << v.position[0] << ' ' << v.position[1] << ' ' << v.position[2] << '\n';
            file << "vt " << v.uv[0] << ' ' << v.uv[1] << '\n';
            file << "vn " << v.normal[0] << ' ' << v.normal[1] << ' ' << v.normal[2] << '\n';
        }
        file << "usemtl " << (p.material.empty() ? "off" : p.material) << '\n';
        size_t j = 0;
        for (auto i : p.geometry.indices) {
            auto n = i + offset;
            if (j % 3 == 0)
                file << "f";
            file << ' ' << n << '/' << n << '/' << n;
            if (++j % 3 == 0)
                file << '\n';
        }
        offset += p.geometry.vertices.size();
    }
    file.close();
}
} // namespace scene
