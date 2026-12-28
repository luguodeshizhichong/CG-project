#include "gl.hpp"
#include "scene/Scene.hpp"
#include <iostream>

int main(int argc, char **argv) try {
    render::Display display("Level rendering check", 400, 300);
    render::Renderer renderer(display);
    scene::Scene level;
    level.load(argv[1]);
    int w, h;
    SDL_GL_GetDrawableSize(display.window(), &w, &h);
    if (w <= 0 || h <= 0)
        return 1;
    scene::Camera camera;
    camera.aspect = float(w) / h;
    camera.fit(level.bounds());
    renderer.beginFrame(camera.viewProjection());
    auto vp = camera.viewProjection();
    scene::Object distant{"platform", "box"};
    distant.transform.position = {10000, 0, 0};
    level.add(distant);
    level.draw(renderer, 0, &vp);
    if (level.drawnCount() + 2 != level.entries().size())
        return 2;
    std::vector<unsigned char> pixels(size_t(w) * h * 4);
    glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    int platforms = 0, coins = 0, flag = 0;
    for (size_t i = 0; i < pixels.size(); i += 4) {
        int r = pixels[i], g = pixels[i + 1], b = pixels[i + 2];
        if (g > r * 2 && g > 60)
            ++platforms;
        if (r > 100 && g > r / 2 && b < r / 4)
            ++coins;
        if (r > 100 && g < r / 3 && b < r / 3)
            ++flag;
    }
    std::cout << "platform pixels " << platforms << ", coin pixels " << coins << ", flag pixels "
              << flag << '\n';
    return glGetError() != GL_NO_ERROR || platforms < 100 || coins < 5 || flag < 5;
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
