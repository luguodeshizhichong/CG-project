#pragma once
#include <array>
#include <cstdint>
#include <vector>

namespace render {
using Vec3 = std::array<float, 3>;
using Mat4 = std::array<float, 16>; // Column-major, OpenGL clip space.
inline constexpr Mat4 identity{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};

struct Vertex {
    Vec3 position;
    Vec3 normal;
    std::array<float, 2> uv;
};
struct Geometry {
    std::vector<Vertex> vertices;
    std::vector<std::uint16_t> indices;
};

namespace primitive {
Geometry plane(); // Unit square in XZ, normal +Y.
Geometry box();   // Unit cube centered on the origin.
Geometry cylinder(unsigned sides = 16); // Radius 0.5, height 1 along Y.
}
}
