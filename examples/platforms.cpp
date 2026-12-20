#include "render/Renderer.hpp"
#include <SDL.h>
#include <algorithm>
#include <cmath>
#include <chrono>
#include <iostream>
#include <string_view>
#include <stdexcept>

namespace {
using namespace render;

// Orthographic view for this example. The scene module supplies its own VP.
Mat4 platformView(float aspect) {
    const float scaleX = std::min(0.36f, 0.46f / aspect);
    const float scaleY = scaleX * aspect;
    // Each line is one column. The camera looks toward the origin from +X,+Y,+Z.
    return {
         0.866f * scaleX, -0.250f * scaleY, -0.433f * 0.1f, 0,
         0,                0.866f * scaleY, -0.500f * 0.1f, 0,
        -0.500f * scaleX, -0.433f * scaleY, -0.750f * 0.1f, 0,
         0,               -0.10f,            0,             1,
    };
}

Mat4 place(Vec3 center, Vec3 size, float angle = 0) {
    const float c = std::cos(angle);
    const float s = std::sin(angle);
    return {
        c * size[0], 0,        -s * size[0], 0,
        0,           size[1],   0,           0,
        s * size[2], 0,         c * size[2], 0,
        center[0],   center[1], center[2],   1,
    };
}

bool quitRequested() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT ||
            (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE)) {
            return true;
        }
    }
    return false;
}

struct PlatformScene {
    Mesh platform{primitive::box()};
    Mesh floor{primitive::plane()};
    Mesh token{primitive::cylinder()};
    Material stone{{0.21f, 0.53f, 0.64f}, {}};
    Material ground{{0.18f, 0.24f, 0.30f}, {}};
    Material gold{{1.f, 0.66f, 0.18f}, {}};

    void draw(Renderer& renderer, float time) const {
        renderer.draw(floor, place({0, -0.75f, 0}, {6, 1, 4}), ground);
        for (int i = 0; i < 3; ++i) {
            const float x = (i - 1) * 1.7f;
            const float height = 0.36f + 0.40f * i;
            const Mat4 model = place({x, -0.75f + height / 2, 0}, {1.35f, height, 1.5f});
            renderer.draw(platform, model, stone);
        }
        const float y = 0.92f + 0.10f * std::sin(time * 2);
        renderer.draw(token, place({1.7f, y, 0}, {0.65f, 0.3f, 0.65f}, time), gold);
    }
};
} // namespace

int main(int argc, char** argv) {
    try {
        bool fullscreen = false;
        bool benchmark = false;
        for (int i = 1; i < argc; ++i) {
            const std::string_view arg(argv[i]);
            if (arg == "--fullscreen") {
                fullscreen = true;
            } else if (arg == "--benchmark") {
                benchmark = true;
            } else {
                throw std::invalid_argument("usage: render_demo [--fullscreen] [--benchmark]");
            }
        }
        Display display("Platform renderer", 800, 600, fullscreen);
        Renderer renderer(display);
        const PlatformScene scene;
        using Clock = std::chrono::steady_clock;
        const auto start = Clock::now();
        unsigned frames = 0;
        for (;;) {
            const double elapsed = std::chrono::duration<double>(Clock::now() - start).count();
            if (benchmark && elapsed >= 10.0) {
                if (!frames) {
                    throw std::runtime_error("no drawable frames");
                }
                std::cout << frames << " frames in " << elapsed << " seconds, " << frames / elapsed
                          << " FPS\n";
                return 0;
            }
            if (quitRequested()) {
                return benchmark ? 2 : 0;
            }
            int width, height;
            SDL_GL_GetDrawableSize(display.window(), &width, &height);
            if (width < 1 || height < 1) {
                SDL_Delay(16);
                continue;
            }
            renderer.beginFrame(platformView(float(width) / height));
            scene.draw(renderer, static_cast<float>(elapsed));
            display.present();
            ++frames;
        }
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
