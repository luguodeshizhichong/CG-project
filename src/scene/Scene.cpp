#include "scene/Scene.hpp"
#include <fstream>
#include <iomanip>
#include <sstream>
namespace scene {
AABB Object::worldBounds() const { return model->bounds().transformed(transform.matrix()); }
Object *Scene::find(unsigned id) {
    auto it = objects.find(id);
    return it == objects.end() ? nullptr : &it->second;
}
unsigned Scene::add(Object obj) {
    obj.transform.matrix();
    auto key = base / obj.asset;
    auto &model = cache[key];
    if (!model) {
        Model m;
        if (obj.asset == "box")
            m.parts.emplace_back().geometry = render::primitive::box();
        else if (obj.asset == "cylinder")
            m.parts.emplace_back().geometry = render::primitive::cylinder();
        else if (obj.asset == "plane")
            m.parts.emplace_back().geometry = render::primitive::plane();
        else
            m = Model::load(key);
        model = std::make_shared<Model>(std::move(m));
    }
    obj.model = model;
    obj.localBounds = model->bounds();
    objects.emplace(next, std::move(obj));
    return next++;
}
AABB Scene::bounds() const {
    if (objects.empty())
        return {{-1, -1, -1}, {1, 1, 1}};
    auto b = worldBounds(objects.begin()->first);
    for (auto &[id, o] : objects) {
        auto a = worldBounds(id);
        b.include(a.min);
        b.include(a.max);
    }
    return b;
}
void Scene::draw(render::Renderer &renderer, unsigned selected, const Mat4 *vp) {
    drawn = 0;
    for (auto &[id, o] : objects) {
        if (!o.visible || !o.enabled)
            continue;
        auto matrix = worldMatrix(id);
        if (vp && !intersects(*vp, o.localBounds.transformed(matrix)))
            continue;
        ++drawn;
        for (auto &p : o.model->parts) {
            if (!p.mesh)
                p.mesh = std::make_shared<render::Mesh>(p.geometry);
            auto mat = p.surface;
            for (int i = 0; i < 3; i++)
                mat.diffuse[i] *= o.tint[i];
            if (id == selected)
                mat.diffuse = {1, .42f, .15f};
            renderer.draw(*p.mesh, matrix, mat);
        }
    }
}
void Scene::load(const Path &path) {
    Scene fresh;
    fresh.source = std::filesystem::absolute(path);
    std::map<unsigned, unsigned> links;
    fresh.base = std::filesystem::absolute(path).parent_path();
    std::ifstream f(path);
    if (!f)
        throw std::runtime_error("cannot read " + path.string());
    std::string line;
    int row = 0;
    while (std::getline(f, line)) {
        ++row;
        std::istringstream in(line);
        in >> std::ws;
        if (in.eof() || in.peek() == '#')
            continue;
        Object o;
        unsigned id = 0;
        in >> id >> o.type >> std::quoted(o.asset);
        for (auto v : {&o.transform.position, &o.transform.rotation, &o.transform.scale, &o.tint})
            for (auto &x : *v)
                in >> x;
        if (!(in >> o.visible >> o.enabled))
            throw std::runtime_error("missing flags at line " + std::to_string(row));
        in >> std::ws;
        if (!in.eof() && !(in >> links[id]))
            throw std::runtime_error("invalid parent");
        std::string extra;
        if (!id || id >= 0x7fffffff || fresh.find(id) || (in >> extra))
            throw std::runtime_error(path.string() + ":" + std::to_string(row) + " invalid object");
        auto nextId = fresh.next;
        fresh.next = id;
        fresh.add(o);
        fresh.next = std::max(nextId, fresh.next);
    }
    if (f.bad())
        throw std::runtime_error("read failed");
    for (auto [id, p] : links)
        fresh.setParent(id, p);
    *this = std::move(fresh);
}
void Scene::save(const Path &path) const {
    auto tmp = path;
    tmp += ".tmp";
    std::ofstream f;
    f.exceptions(std::ios::badbit | std::ios::failbit);
    f.open(tmp);
    f << std::setprecision(9);
    for (auto &[id, o] : objects) {
        Path asset = o.asset;
        if (asset.extension() == ".obj" || asset.extension() == ".OBJ")
            asset = std::filesystem::absolute(base / asset)
                        .lexically_normal()
                        .lexically_relative(
                            std::filesystem::absolute(path).parent_path().lexically_normal());
        f << id << ' ' << o.type << ' ' << std::quoted(asset.generic_string());
        for (auto v : {o.transform.position, o.transform.rotation, o.transform.scale, o.tint})
            for (float x : v)
                f << ' ' << x;
        f << ' ' << o.visible << ' ' << o.enabled << ' ' << parent(id) << '\n';
    }
    f.close();
    std::filesystem::rename(tmp, path);
}
} // namespace scene
