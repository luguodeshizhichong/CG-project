#include "render/Renderer.hpp"
#include <SDL.h>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <string_view>

namespace {
using namespace render;

// Orthographic view for this example. The scene module supplies its own VP.
Mat4 platformView(float aspect) {
    float h = std::min(0.36f, 0.46f / aspect);
    float w = h * aspect;
    // Camera on the +X,+Y,+Z side looking toward the origin.
    return {0.866f*h, -0.250f*w, -0.433f*0.1f, 0,
            0,         0.866f*w, -0.500f*0.1f, 0,
           -0.500f*h, -0.433f*w, -0.750f*0.1f, 0,
            0,        -0.10f,     0,           1};
}
Mat4 place(Vec3 center, Vec3 size, float angle = 0) {
    float c = std::cos(angle), s = std::sin(angle);
    return {c*size[0],0,-s*size[0],0, 0,size[1],0,0, s*size[2],0,c*size[2],0,
            center[0],center[1],center[2],1};
}
}
int main(int argc, char** argv) {
    try {
        bool fullscreen = argc > 1 && std::string_view(argv[1]) == "--fullscreen";
        Display display("Platform renderer", 800, 600, fullscreen);
        Renderer renderer(display);
        Mesh platform(primitive::box()), floor(primitive::plane()), token(primitive::cylinder());
        Material stone{{0.21f,0.53f,0.64f}, {}};
        Material ground{{0.18f,0.24f,0.30f}, {}};
        Material gold{{1.f,0.66f,0.18f}, {}};
        for (;;) {
            SDL_Event event;
            while (SDL_PollEvent(&event)) {
                if (event.type == SDL_QUIT ||
                    (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE))
                    return 0;
            }
            int width, height;
            SDL_GL_GetDrawableSize(display.window(), &width, &height);
            if (width < 1 || height < 1) { SDL_Delay(16); continue; }
            renderer.beginFrame(platformView(float(width)/height));
            renderer.draw(floor, place({0,-0.75f,0}, {6,1,4}), ground);
            for (int i = 0; i < 3; ++i) {
                float x = (i-1)*1.7f;
                float height = 0.36f + 0.40f*i;
                renderer.draw(platform, place({x, -0.75f+height/2, 0}, {1.35f,height,1.5f}), stone);
            }
            float t = SDL_GetTicks() * 0.001f;
            renderer.draw(token, place({1.7f,0.92f+0.10f*std::sin(t*2),0}, {0.65f,0.3f,0.65f}, t), gold);
            display.present();
        }
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
