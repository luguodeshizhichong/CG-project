#pragma once
#include <SDL_video.h>

namespace render {
class Display {
public:
    Display(const char* title, int width, int height, bool fullscreen = false);
    ~Display();
    Display(const Display&) = delete;
    Display& operator=(const Display&) = delete;

    SDL_Window* window() const { return window_; }

    void present() const;

private:
    SDL_Window* window_{};
    SDL_GLContext context_{};
};
} // namespace render
