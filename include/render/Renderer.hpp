#pragma once
#include "Display.hpp"
#include "Material.hpp"
#include "Mesh.hpp"
#include "Shader.hpp"

namespace render {
struct Light {
    Vec3 towardLight{0.4f, 1.f, 0.6f}; // World-space vector toward the source.
    Vec3 color{1, 1, 1};
    float ambient = 0.22f;
};

class Renderer {
public:
    explicit Renderer(const Display& display);
    void beginFrame(const Mat4& viewProjection, const Light& light = {},
                    Vec3 background = {0.06f, 0.09f, 0.14f});
    void draw(const Mesh& mesh, const Mat4& model, const Material& material);

private:
    const Display& display_;
    Shader shader_;
    Texture white_;
    // Cached uniform locations, resolved once when the program is linked.
    int viewProjection_, model_, normal_, diffuse_;
    int sun_, lightColor_, ambient_;
};
} // namespace render
