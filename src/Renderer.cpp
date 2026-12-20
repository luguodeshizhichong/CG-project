#include "render/Renderer.hpp"
#include "gl.hpp"
#include "Lambert.hpp"
#include <cmath>
#include <stdexcept>

namespace render {
namespace {
constexpr std::uint8_t whitePixel[]{255, 255, 255, 255};

Vec3 cross(Vec3 a, Vec3 b) {
    return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
}

// Inverse transpose of the model's linear part, stored by column.
std::array<float, 9> normalMatrix(const Mat4& m) {
    const Vec3 x{m[0], m[1], m[2]};
    const Vec3 y{m[4], m[5], m[6]};
    const Vec3 z{m[8], m[9], m[10]};
    const Vec3 a = cross(y, z);
    const Vec3 b = cross(z, x);
    const Vec3 c = cross(x, y);
    float det = x[0] * a[0] + x[1] * a[1] + x[2] * a[2];
    if (!std::isfinite(det) || det == 0) {
        throw std::invalid_argument("singular model matrix");
    }
    return {
        a[0] / det, a[1] / det, a[2] / det,
        b[0] / det, b[1] / det, b[2] / det,
        c[0] / det, c[1] / det, c[2] / det,
    };
}
} // namespace

Renderer::Renderer(const Display& display)
    : display_(display), shader_(std::string(lambert::vertexHeader) + lambert::vertexBody,
                                 std::string(lambert::fragmentHeader) + lambert::fragmentBody),
      white_(1, 1, whitePixel), viewProjection_(shader_.uniform("uVP")),
      model_(shader_.uniform("uModel")), normal_(shader_.uniform("uNormal")),
      diffuse_(shader_.uniform("uDiffuse")), sun_(shader_.uniform("uSun")),
      lightColor_(shader_.uniform("uLightColor")), ambient_(shader_.uniform("uAmbient")) {
    shader_.use();
    glUniform1i(shader_.uniform("uTexture"), 0);
}

void Renderer::beginFrame(const Mat4& viewProjection, const Light& light, Vec3 background) {
    const auto& direction = light.towardLight;
    const float length = std::hypot(direction[0], direction[1], direction[2]);
    if (!std::isfinite(length) || length == 0) {
        throw std::invalid_argument("invalid light direction");
    }

    int width, height;
    SDL_GL_GetDrawableSize(display_.window(), &width, &height);
    glViewport(0, 0, width, height);

    // Restore opaque-pass state after a UI or custom shader pass.
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glDepthMask(GL_TRUE);
    glClearColor(background[0], background[1], background[2], 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    shader_.use();
    glUniformMatrix4fv(viewProjection_, 1, GL_FALSE, viewProjection.data());
    glUniform3f(sun_, direction[0] / length, direction[1] / length, direction[2] / length);
    glUniform3fv(lightColor_, 1, light.color.data());
    glUniform1f(ambient_, light.ambient);
}

void Renderer::draw(const Mesh& mesh, const Mat4& model, const Material& material) {
    auto normals = normalMatrix(model);
    glUniformMatrix4fv(model_, 1, GL_FALSE, model.data());
    glUniformMatrix3fv(normal_, 1, GL_FALSE, normals.data());
    glUniform3fv(diffuse_, 1, material.diffuse.data());
    (material.texture ? *material.texture : white_).bind();
    mesh.draw();
}
} // namespace render
