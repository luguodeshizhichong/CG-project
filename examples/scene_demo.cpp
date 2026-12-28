#include "scene/Scene.hpp"
#include <SDL.h>
#include <deque>
#include <iostream>
#ifdef SCENE_GUI
#include <SDL_opengl.h>
#include <algorithm>
#include <backends/imgui_impl_opengl3.h>
#include <backends/imgui_impl_sdl2.h>
#include <imgui.h>
static void capture(const char *path, int w, int h) {
    if (std::filesystem::exists(path))
        throw std::runtime_error("preview already exists");
    std::vector<unsigned char> pixels(size_t(w) * h * 4);
    glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    for (int i = 0; i < h / 2; i++)
        std::swap_ranges(pixels.begin() + i * w * 4, pixels.begin() + (i + 1) * w * 4,
                         pixels.begin() + (h - 1 - i) * w * 4);
    auto surface =
        SDL_CreateRGBSurfaceWithFormatFrom(pixels.data(), w, h, 32, w * 4, SDL_PIXELFORMAT_RGBA32);
    if (!surface)
        throw std::runtime_error(SDL_GetError());
    int result = SDL_SaveBMP(surface, path);
    SDL_FreeSurface(surface);
    if (result)
        throw std::runtime_error(SDL_GetError());
}
#endif
using namespace scene;
struct SceneEditor {
    Scene scene;
    Camera camera;
    unsigned selected = 0;
    int axis = 0;
    SDL_Keycode mode = SDLK_g;
    Path file;
    struct Snapshot {
        Scene scene;
        unsigned selected;
    };
    std::deque<Snapshot> undo, redo;
    void record() {
        if (undo.size() >= 64)
            undo.pop_front();
        undo.push_back({scene, selected});
        redo.clear();
    }
    void restore(bool forward) {
        auto &from = forward ? redo : undo;
        auto &to = forward ? undo : redo;
        if (from.empty())
            return;
        to.push_back({scene, selected});
        scene = std::move(from.back().scene);
        selected = from.back().selected;
        from.pop_back();
    }
    float sx = 1, sy = 1, ox = 0, oy = 0;
    void click(float x, float y) {
        selected = scene.pick(camera.ray((x - ox) / sx, (y - oy) / sy));
    }
    Mat4 projection() const {
        Mat4 crop = render::identity;
        crop[0] = sx;
        crop[5] = sy;
        crop[12] = ox;
        crop[13] = oy;
        return multiply(crop, camera.viewProjection());
    }
    void command(SDL_Keycode k, bool ctrl = false) {
        SDL_Event e{};
        e.type = SDL_KEYDOWN;
        e.key.keysym.sym = k;
        e.key.keysym.mod = ctrl ? KMOD_CTRL : 0;
        event(e);
    }
    void reload() {
        scene.load(file);
        undo.clear();
        redo.clear();
        selected = 0;
        camera.fit(scene.bounds());
    }
    void event(const SDL_Event &e) {
        if (e.type == SDL_MOUSEWHEEL)
            camera.zoom(e.wheel.y);
        if (e.type == SDL_MOUSEMOTION) {
            auto &m = e.motion;
            if (m.state & SDL_BUTTON_RMASK)
                camera.orbit(-m.xrel * .01f, m.yrel * .01f);
            if (m.state & SDL_BUTTON_MMASK)
                camera.pan(-m.xrel * .002f, m.yrel * .002f);
        }
        if (e.type == SDL_DROPFILE) {
            Path path(e.drop.file);
            SDL_free(e.drop.file);
            if (path.extension() == ".obj" || path.extension() == ".OBJ") {
                Object obj{"decoration", std::filesystem::absolute(path).string()};
                // Stage imports so a bad file leaves selection and redo history intact.
                Scene staged = scene;
                unsigned id = staged.add(obj);
                auto *imported = staged.find(id);
                auto bounds = imported->localBounds;
                for (int i = 0; i < 3; i++)
                    imported->transform.position[i] =
                        camera.target[i] - (bounds.min[i] + bounds.max[i]) * .5f;
                record();
                scene = std::move(staged);
                selected = id;
                camera.fit(scene.worldBounds(id));
            }
        }
        if (e.type != SDL_KEYDOWN)
            return;
        auto key = e.key.keysym.sym;
        auto *o = scene.find(selected);
        if (e.key.keysym.mod & KMOD_CTRL) {
            if (key == SDLK_z || key == SDLK_y)
                restore(key == SDLK_y);
            if (key == SDLK_s)
                scene.save(file);
            if (key == SDLK_o)
                reload();
            if (key == SDLK_d && o) {
                record();
                auto copy = *o;
                copy.transform.position[axis] += .5f;
                selected = scene.add(copy);
            }
            return;
        }
        if (key == SDLK_TAB) {
            auto it = scene.entries().upper_bound(selected);
            selected = it == scene.entries().end() ? 0 : it->first;
        }
        if (key == SDLK_b) {
            record();
            Object box{"platform", "box"};
            box.transform.position = camera.target;
            selected = scene.add(box);
        }
        if (key == SDLK_f)
            camera.fit(o ? scene.worldBounds(selected) : scene.bounds());
        if (key == SDLK_g || key == SDLK_r || key == SDLK_s)
            mode = key;
        if (key >= SDLK_x && key <= SDLK_z)
            axis = key - SDLK_x;
        if (!o)
            return;
        if (key == SDLK_c || key == SDLK_v || key == SDLK_LEFT || key == SDLK_RIGHT ||
            key == SDLK_DELETE)
            record();
        if (key == SDLK_c)
            o->tint = o->tint == render::Vec3{1, 1, 1}           ? render::Vec3{.25f, .65f, .9f}
                      : o->tint == render::Vec3{.25f, .65f, .9f} ? render::Vec3{1, .7f, .2f}
                                                                 : render::Vec3{1, 1, 1};
        if (key == SDLK_v)
            o->visible = !o->visible;
        if (key == SDLK_LEFT || key == SDLK_RIGHT) {
            float step = key == SDLK_LEFT ? -.1f : .1f;
            auto &t = o->transform;
            if (mode == SDLK_g)
                t.position[axis] += step;
            if (mode == SDLK_r)
                t.rotation[axis] += step;
            if (mode == SDLK_s)
                t.scale[axis] = std::max(.05f, t.scale[axis] + step);
        }
        if (key == SDLK_DELETE) {
            scene.remove(selected);
            selected = 0;
        }
    }
};
#ifdef SCENE_GUI
#include "Gizmo.hpp"
#include "Inspector.hpp"
#endif
int main(int argc, char **argv) try {
    render::Display display("Scene editor", 1240, 760);
    render::Renderer renderer(display);
    SceneEditor editor;
#ifdef SCENE_GUI
    Inspector panel(display.window());
#endif
    bool smoke = argc > 1 && std::string(argv[1]) == "--smoke";
    editor.file = argc > 1 && !smoke ? argv[1] : "assets/levels/level01.scene";
    editor.reload();
    if (smoke) {
#ifdef SCENE_GUI
        // Exercise the same hit, update and history paths used by SDL pointer events.
        SceneEditor probe;
        auto parent = probe.scene.add({"group", "box"});
        probe.scene.find(parent)->transform.scale = {2, 1, 3};
        probe.scene.find(parent)->transform.rotation[1] = .14f;
        probe.selected = probe.scene.add({"platform", "box"});
        probe.scene.setParent(probe.selected, parent);
        for (auto mode : {SDLK_g, SDLK_r, SDLK_s})
            for (int i = 0; i < 3; ++i) {
                probe.mode = mode;
                auto h = Gizmo::handle(probe, i, 800, 600);
                Gizmo g;
                if (!g.begin(probe, h.x + 55 * h.dx, h.y + 55 * h.dy, 800, 600) || probe.axis != i)
                    return 7;
                for (float offset : {60.f, 75.f})
                    g.move(probe, h.x + offset * h.dx, h.y + offset * h.dy);
                g.end();
                auto t = probe.scene.find(probe.selected)->transform;
                if (probe.undo.size() != 1 || (mode == SDLK_g   ? t.position[i] <= 0
                                               : mode == SDLK_r ? t.rotation[i] <= 0
                                                                : t.scale[i] <= 1))
                    return 8;
                if (mode == SDLK_g) {
                    auto moved = Gizmo::handle(probe, i, 800, 600);
                    if (std::abs(h.along(moved.x, moved.y) - 20) > .01f)
                        return 9;
                }
                probe.restore(false);
                if (probe.scene.find(probe.selected)->transform.matrix() != render::identity)
                    return 10;
            }
#endif
        auto originalSize = editor.scene.entries().size();
        SDL_Event key{};
        key.type = SDL_KEYDOWN;
        for (auto k : {SDLK_b, SDLK_RIGHT, SDLK_DELETE}) {
            key.key.keysym.sym = k;
            editor.event(key);
            if (k == SDLK_RIGHT && editor.scene.find(editor.selected)->transform.position[0] <=
                                       editor.camera.target[0])
                return 2;
        }
        editor.command(SDLK_z, true);
        if (editor.scene.entries().size() != originalSize + 1 ||
            !editor.scene.find(editor.selected))
            return 5;
        editor.command(SDLK_y, true);
        editor.selected = 3;
        if (editor.scene.entries().size() != originalSize)
            return 3;
    }
    int frames = 0;
    do {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT || (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE))
                return 0;
            try {
#ifdef SCENE_GUI
                ImGui_ImplSDL2_ProcessEvent(&e);
                if (panel.drag.active) {
                    if (e.type == SDL_MOUSEMOTION)
                        panel.drag.move(editor, e.motion.x, e.motion.y);
                    if ((e.type == SDL_MOUSEBUTTONUP && e.button.button == SDL_BUTTON_LEFT) ||
                        (e.type == SDL_WINDOWEVENT && e.window.event == SDL_WINDOWEVENT_FOCUS_LOST))
                        panel.drag.end();
                    if (e.type != SDL_DROPFILE)
                        continue;
                    panel.drag.end();
                }
                if (!ImGui::GetIO().WantCaptureMouse && e.type == SDL_MOUSEBUTTONDOWN &&
                    e.button.button == SDL_BUTTON_LEFT) {
                    int w, h;
                    SDL_GetWindowSize(display.window(), &w, &h);
                    if (panel.drag.begin(editor, e.button.x, e.button.y, w, h))
                        continue;
                }
                if ((ImGui::GetIO().WantCaptureMouse && e.type >= SDL_MOUSEMOTION &&
                     e.type <= SDL_MOUSEWHEEL) ||
                    (ImGui::GetIO().WantCaptureKeyboard && e.type == SDL_KEYDOWN))
                    continue;
#endif
                if (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_LEFT) {
                    int width, height;
                    SDL_GetWindowSize(display.window(), &width, &height);
                    if (width && height)
                        editor.click(2.f * e.button.x / width - 1, 1 - 2.f * e.button.y / height);
                }
                editor.event(e);
            } catch (const std::exception &error) {
#ifdef SCENE_GUI
                panel.message = error.what();
#endif
                std::cerr << error.what() << '\n';
            }
        }
        int w, h;
        SDL_GL_GetDrawableSize(display.window(), &w, &h);
        if (w <= 0 || h <= 0) {
            SDL_Delay(20);
            continue;
        }
        editor.camera.aspect = float(w) / h;
#ifdef SCENE_GUI
        int width, height;
        SDL_GetWindowSize(display.window(), &width, &height);
        editor.sx = std::max(.1f, 1 - 424.f / width);
        editor.ox = -54.f / width;
        editor.sy = std::max(.1f, 1 - 40.f / height);
        editor.oy = -40.f / height;
        editor.camera.aspect *= editor.sx / editor.sy;
        if (!frames) {
            editor.camera.fit(editor.scene.bounds());
            // Leave room for the panels, but use the central viewport for a wide course.
            if (editor.file.filename() == "level01.scene" && editor.camera.aspect > 1.f)
                editor.camera.zoom(2);
        }
        panel.frame(editor);
#endif
        auto *o = editor.scene.find(editor.selected);
        auto title = std::string("Scene | ") +
                     (o ? std::to_string(editor.selected) + " " + o->type : "All") + " | " +
                     char(editor.mode) + " / " + char('X' + editor.axis) +
                     " | Tab select, F fit, Ctrl+S save";
        SDL_SetWindowTitle(display.window(), title.c_str());
        auto vp = editor.projection();
        renderer.beginFrame(vp, {{.35f, 1, .5f}, {1, .97f, .9f}, .38f}, {.56f, .81f, .94f});
#ifdef SCENE_GUI
        auto frustum = editor.camera.viewProjection();
        editor.scene.draw(renderer, 0, &frustum);
        panel.finish(editor, vp);
        if (smoke && argc == 3 && frames == 2)
            capture(argv[2], w, h);
#else
        editor.scene.draw(renderer, editor.selected, &vp);
#endif
        if (smoke && frames == 1) {
            auto center = point(editor.scene.worldMatrix(3), {});
            float depth = vp[3] * center[0] + vp[7] * center[1] + vp[11] * center[2] + vp[15];
            auto clip = point(vp, center);
            editor.selected = 0;
            editor.click(clip[0] / depth, clip[1] / depth);
            if (editor.selected != 3)
                return 6;
        }
        if (smoke && !editor.scene.drawnCount())
            return 4;
        display.present();
        SDL_Delay(10);
        ++frames;
    } while (!smoke || frames < 3);
    return 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
