#include "render/Renderer.hpp"
#include <SDL.h>
#include "gl.hpp"
#include <string_view>
#include <array>
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace {
using namespace render;
using Pixel = std::array<std::uint8_t, 4>;

void expectCenter(const Display& display, Pixel expected) {
    int w, h;
    SDL_GL_GetDrawableSize(display.window(), &w, &h);
    if (w <= 0 || h <= 0) {
        throw std::runtime_error("empty drawable");
    }
    Pixel actual{};
    glReadPixels(w / 2, h / 2, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, actual.data());
    const GLenum error = glGetError();
    if (error != GL_NO_ERROR) {
        throw std::runtime_error("OpenGL error " + std::to_string(error));
    }
    for (int i = 0; i < 3; ++i) {
        if (std::abs(int(actual[i]) - int(expected[i])) > 4) {
            throw std::runtime_error("pixel channel " + std::to_string(i) + ": expected " +
                                     std::to_string(expected[i]) + ", got " +
                                     std::to_string(actual[i]));
        }
    }
    display.present();
    SDL_PumpEvents();
}

void printDriverInfo(const Display& display) {
    int width, height;
    SDL_GL_GetDrawableSize(display.window(), &width, &height);
    int depth = 0;
    SDL_GL_GetAttribute(SDL_GL_DEPTH_SIZE, &depth);
    std::cout << "SDL " << SDL_GetCurrentVideoDriver() << ", " << width << "x" << height
              << ", depth=" << depth << ", swap interval=" << SDL_GL_GetSwapInterval() << "\nGPU "
              << glGetString(GL_RENDERER) << "\nGL " << glGetString(GL_VERSION) << std::endl;
}

void checkDepthAndMaterial(const Display& display, Renderer& renderer) {
    Mesh cube(primitive::box());
    Light light{{0, 0, -1}, {1, 1, 1}, 0}; // Identity projection sees the -Z face.
    Material red{{1, 0, 0}, {}};
    Mat4 farModel = identity;
    farModel[14] = 0.4f;
    Pixel green{0, 255, 0, 255}, blue{0, 0, 255, 255};
    auto texture = std::make_shared<Texture>(1, 1, green.data());
    Material mapped{{1, 1, 1}, texture};

    renderer.beginFrame(identity, light);
    renderer.draw(cube, identity, mapped);
    renderer.draw(cube, farModel, red);
    expectCenter(display, green); // A later, farther draw must stay hidden.

    // A preceding HUD pass can leave a small clip rect and disable writes.
    glEnable(GL_SCISSOR_TEST);
    glScissor(0, 0, 1, 1);
    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
    glDepthFunc(GL_NEVER);
    texture->update(0, 0, 1, 1, blue.data());
    renderer.beginFrame(identity, light);
    renderer.draw(cube, identity, mapped);
    expectCenter(display, blue);

    light.towardLight = {0, 0, 1};
    light.ambient = 0.25f;
    renderer.beginFrame(identity, light);
    renderer.draw(cube, identity, red);
    expectCenter(display, {64, 0, 0, 255});
}

void checkNormalMatrix(const Display& display, Renderer& renderer) {
    Light light{{0, 0, 1}, {1, 1, 1}, 0};
    Material red{{1, 0, 0}, {}};
    // A nonuniform scale must transform normals by inverse transpose.
    Geometry face = primitive::plane();
    for (auto& vertex : face.vertices) {
        vertex.position[1] = -vertex.position[2];
        vertex.normal = {0, 1, 1};
    }
    Mesh ramp(face);
    Mat4 model = identity;
    model[5] = 2;
    renderer.beginFrame(identity, light);
    renderer.draw(ramp, model, red);
    expectCenter(display, {228, 0, 0, 255}); // 255 / sqrt(1 + 0.5²)
}
} // namespace

int main(int argc, char** argv) {
    try {
        const bool fullscreen = argc == 2 && std::string_view(argv[1]) == "--fullscreen";
        Display display("Render check", 96, 96, fullscreen);
        printDriverInfo(display);
        Renderer renderer(display);
        checkDepthAndMaterial(display, renderer);
        checkNormalMatrix(display, renderer);
        std::cout << "PASS depth, texture update, state reset, light, normal matrix" << std::endl;
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
