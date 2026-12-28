#pragma once
#include <cmath>
// Logical SDL pixels. Use the same projected handles for hit testing and drawing.
struct Gizmo {
    struct Handle {
        float x = 0, y = 0, dx = 0, dy = 0, pixels = 0, depthSlope = 0;
        float along(float mx, float my) const { return (mx - x) * dx + (my - y) * dy; }
    };
    static constexpr float length = 68;
    static Handle handle(const SceneEditor &e, int axis, float width, float height) {
        if (!e.selected)
            return {};
        auto p = point(e.scene.worldMatrix(e.selected), {});
        auto parent = e.scene.parent(e.selected);
        auto basis = parent ? e.scene.worldMatrix(parent) : render::identity;
        auto vp = e.projection();
        auto m = multiply(vp, basis);
        auto q = point(vp, p);
        float w = vp[3] * p[0] + vp[7] * p[1] + vp[11] * p[2] + vp[15];
        if (w <= 0 || q[2] < -w || q[2] > w)
            return {};
        float x = q[0] / w, y = q[1] / w;
        // Derivative of the perspective divide along one parent-space unit.
        float z = m[4 * axis + 3];
        float dx = (m[4 * axis] - x * z) * width / (2 * w),
              dy = (y * z - m[4 * axis + 1]) * height / (2 * w);
        float scale = std::hypot(dx, dy);
        if (scale < .001f)
            return {};
        return {(x + 1) * width / 2, (1 - y) * height / 2, dx / scale, dy / scale, scale, z / w};
    }
    static int hit(const SceneEditor &e, float x, float y, float width, float height) {
        float best = 9;
        int found = -1;
        for (int i = 0; i < 3; i++) {
            auto h = handle(e, i, width, height);
            float t = h.along(x, y);
            if (t < 12 || t > length + 8)
                continue;
            float d = std::abs((x - h.x) * h.dy - (y - h.y) * h.dx);
            if (d < best) {
                found = i;
                best = d;
            }
        }
        return found;
    }
    Handle start;
    float offset = 0;
    Transform original;
    bool active = false, changed = false;
    bool begin(SceneEditor &e, float x, float y, float width, float height) {
        int a = hit(e, x, y, width, height);
        if (a < 0)
            return false;
        e.axis = a;
        start = handle(e, a, width, height);
        offset = start.along(x, y);
        original = e.scene.find(e.selected)->transform;
        active = true;
        changed = false;
        return true;
    }
    void move(SceneEditor &e, float x, float y) {
        float delta = start.along(x, y) - offset;
        if (!changed && std::abs(delta) < 1)
            return;
        if (!changed) {
            e.record();
            changed = true;
        }
        auto &t = e.scene.find(e.selected)->transform;
        int i = e.axis;
        if (e.mode == SDLK_r)
            t.rotation[i] = original.rotation[i] + delta * .015f;
        else if (e.mode == SDLK_s)
            t.scale[i] = original.scale[i] * std::exp(std::clamp(delta / 100.f, -5.f, 5.f));
        else {
            float denominator = start.pixels - delta * start.depthSlope;
            if (denominator > start.pixels * .05f)
                t.position[i] = original.position[i] + delta / denominator;
        }
    }
    void end() { active = false; }
};
