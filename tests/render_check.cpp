#include "render/Renderer.hpp"
#include <SDL.h>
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
    using ReadPixels = void (*)(int, int, int, int, unsigned, unsigned, void*);
    auto read = reinterpret_cast<ReadPixels>(SDL_GL_GetProcAddress("glReadPixels"));
    if (!read) throw std::runtime_error("glReadPixels unavailable");
    Pixel actual{};
    constexpr unsigned rgba = 0x1908, unsignedByte = 0x1401;
    read(w/2, h/2, 1, 1, rgba, unsignedByte, actual.data());
    for (int i = 0; i < 3; ++i) {
        if (std::abs(int(actual[i]) - int(expected[i])) > 4)
            throw std::runtime_error("pixel channel " + std::to_string(i) + ": expected " +
                                     std::to_string(expected[i]) + ", got " + std::to_string(actual[i]));
    }
}
}
int main() {
    try {
        Display display("Render check", 96, 96);
        Renderer renderer(display);
        Mesh cube(primitive::box());
        Light light{{0,0,-1}, {1,1,1}, 0}; // Identity projection sees the -Z face.
        Material red{{1,0,0}, {}};
        Mat4 farModel = identity;
        farModel[14] = 0.4f;
        Pixel green{0,255,0,255}, blue{0,0,255,255};
        auto texture = std::make_shared<Texture>(1,1,green.data());
        Material mapped{{1,1,1}, texture};

        renderer.beginFrame(identity, light);
        renderer.draw(cube, identity, mapped);
        renderer.draw(cube, farModel, red);
        expectCenter(display, green); // A later, farther draw must stay hidden.

        texture->update(0,0,1,1,blue.data());
        renderer.beginFrame(identity, light);
        renderer.draw(cube, identity, mapped);
        expectCenter(display, blue);

        light.towardLight = {0,0,1};
        light.ambient = 0.25f;
        renderer.beginFrame(identity, light);
        renderer.draw(cube, identity, red);
        expectCenter(display, {64,0,0,255});
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
