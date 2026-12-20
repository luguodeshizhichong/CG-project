#pragma once
#include "Geometry.hpp"
#include "Texture.hpp"

namespace render {
struct Material {
    Vec3 diffuse{1, 1, 1};
    std::shared_ptr<Texture> texture;
    // A named material from a Wavefront MTL file (Kd and BMP map_Kd).
    static Material load(const std::string& path, const std::string& name);
};
} // namespace render
