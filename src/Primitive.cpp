#include "render/Primitive.hpp"
#include <cmath>
#include <stdexcept>

namespace render::primitive {
namespace {
void quad(Geometry& g, Vec3 a, Vec3 b, Vec3 c, Vec3 d, Vec3 normal) {
    auto base = static_cast<std::uint16_t>(g.vertices.size());
    g.vertices.insert(
        g.vertices.end(),
        {{a, normal, {0, 0}}, {b, normal, {1, 0}}, {c, normal, {1, 1}}, {d, normal, {0, 1}}});
    for (int i : {0, 1, 2, 0, 2, 3}) {
        g.indices.push_back(static_cast<std::uint16_t>(base + i));
    }
}
} // namespace

Geometry plane() {
    Geometry g;
    constexpr float r = 0.5f;
    quad(g, {-r, 0, r}, {r, 0, r}, {r, 0, -r}, {-r, 0, -r}, {0, 1, 0});
    return g;
}

Geometry box() {
    Geometry g;
    constexpr float r = 0.5f;
    quad(g, {-r, -r, r}, {r, -r, r}, {r, r, r}, {-r, r, r}, {0, 0, 1});
    quad(g, {r, -r, -r}, {-r, -r, -r}, {-r, r, -r}, {r, r, -r}, {0, 0, -1});
    quad(g, {r, -r, r}, {r, -r, -r}, {r, r, -r}, {r, r, r}, {1, 0, 0});
    quad(g, {-r, -r, -r}, {-r, -r, r}, {-r, r, r}, {-r, r, -r}, {-1, 0, 0});
    quad(g, {-r, r, r}, {r, r, r}, {r, r, -r}, {-r, r, -r}, {0, 1, 0});
    quad(g, {-r, -r, -r}, {r, -r, -r}, {r, -r, r}, {-r, -r, r}, {0, -1, 0});
    return g;
}

Geometry cylinder(unsigned sides) {
    // Each segment contributes eight vertices in addition to the two cap centers.
    if (sides < 3 || sides > 8191) {
        throw std::invalid_argument("cylinder needs 3..8191 sides");
    }
    Geometry g;
    g.vertices.reserve(2 + 8 * sides);
    g.indices.reserve(12 * sides);
    constexpr float tau = 6.28318530718f;
    g.vertices.insert(g.vertices.end(), {{{0, 0.5f, 0}, {0, 1, 0}, {0.5f, 0.5f}},
                                         {{0, -0.5f, 0}, {0, -1, 0}, {0.5f, 0.5f}}});
    for (unsigned i = 0; i < sides; ++i) {
        float u = float(i) / sides, nextU = float(i + 1) / sides;
        float a = tau * u, b = tau * nextU;
        float x = 0.5f * std::cos(a), z = 0.5f * std::sin(a);
        float nx = 0.5f * std::cos(b), nz = 0.5f * std::sin(b);
        auto base = static_cast<std::uint16_t>(g.vertices.size());
        Vec3 n{std::cos((a + b) / 2), 0, std::sin((a + b) / 2)};
        g.vertices.insert(g.vertices.end(),
                          {{{x, -0.5f, z}, n, {u, 0}},
                           {{x, 0.5f, z}, n, {u, 1}},
                           {{nx, 0.5f, nz}, n, {nextU, 1}},
                           {{nx, -0.5f, nz}, n, {nextU, 0}},
                           {{x, 0.5f, z}, {0, 1, 0}, {x + 0.5f, z + 0.5f}},
                           {{nx, 0.5f, nz}, {0, 1, 0}, {nx + 0.5f, nz + 0.5f}},
                           {{x, -0.5f, z}, {0, -1, 0}, {x + 0.5f, z + 0.5f}},
                           {{nx, -0.5f, nz}, {0, -1, 0}, {nx + 0.5f, nz + 0.5f}}});
        for (int j : {0, 1, 2, 0, 2, 3}) {
            g.indices.push_back(base + j);
        }
        // The two cap fans use opposite winding.
        g.indices.push_back(0);
        g.indices.push_back(base + 5);
        g.indices.push_back(base + 4);
        g.indices.push_back(1);
        g.indices.push_back(base + 6);
        g.indices.push_back(base + 7);
    }
    return g;
}
} // namespace render::primitive
