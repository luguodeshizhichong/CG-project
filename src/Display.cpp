#include "render/Display.hpp"
#include <SDL.h>
#include <stdexcept>

namespace render {
Display::Display(const char* title, int width, int height, bool fullscreen) {
    if (SDL_InitSubSystem(SDL_INIT_VIDEO) != 0) {
        throw std::runtime_error(SDL_GetError());
    }
    try {
#ifdef RENDER_GLES2
        constexpr int profile = SDL_GL_CONTEXT_PROFILE_ES, major = 2, minor = 0;
#else
        constexpr int profile = SDL_GL_CONTEXT_PROFILE_CORE, major = 3, minor = 2;
#endif
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, profile);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, major);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, minor);
        SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 16);
        SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
        Uint32 flags = SDL_WINDOW_OPENGL | SDL_WINDOW_ALLOW_HIGHDPI;
        flags |= fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : SDL_WINDOW_RESIZABLE;
        window_ = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, width,
                                   height, flags);
        if (!window_) {
            throw std::runtime_error(SDL_GetError());
        }
        context_ = SDL_GL_CreateContext(window_);
        if (!context_) {
            throw std::runtime_error(SDL_GetError());
        }
        int depthBits = 0;
        if (SDL_GL_GetAttribute(SDL_GL_DEPTH_SIZE, &depthBits) != 0) {
            throw std::runtime_error(SDL_GetError());
        }
        if (depthBits < 16) {
            throw std::runtime_error("3D rendering needs a depth buffer of at least 16 bits");
        }
        if (SDL_GL_SetSwapInterval(1) != 0) {
            SDL_Log("VSync unavailable: %s", SDL_GetError());
        }
    } catch (...) {
        if (context_) {
            SDL_GL_DeleteContext(context_);
        }
        if (window_) {
            SDL_DestroyWindow(window_);
        }
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
        throw;
    }
}

Display::~Display() {
    SDL_GL_DeleteContext(context_);
    SDL_DestroyWindow(window_);
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
}

void Display::present() const {
    SDL_GL_SwapWindow(window_);
}
} // namespace render
