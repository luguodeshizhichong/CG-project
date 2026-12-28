#include "scene/Scene.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
namespace scene {
Vec3 operator-(Vec3 a, Vec3 b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }
static float dot(Vec3 a, Vec3 b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
Vec3 cross(Vec3 a, Vec3 b) {
    return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
}
Vec3 unit(Vec3 a) {
    float n = std::sqrt(dot(a, a));
    if (!(n > 0))
        throw std::invalid_argument("degenerate vector");
    return {a[0] / n, a[1] / n, a[2] / n};
}
Mat4 multiply(const Mat4 &a, const Mat4 &b) {
    Mat4 out{};
    for (int c = 0; c < 4; ++c)
        for (int r = 0; r < 4; ++r)
            for (int k = 0; k < 4; ++k)
                out[4 * c + r] += a[4 * k + r] * b[4 * c + k];
    return out;
}
Vec3 point(const Mat4 &m, Vec3 p) {
    Vec3 v{};
    for (int i = 0; i < 3; ++i)
        v[i] = m[i] * p[0] + m[i + 4] * p[1] + m[i + 8] * p[2] + m[i + 12];
    return v;
}
Mat4 Transform::matrix() const {
    auto m = render::identity;
    for (int i = 0; i < 3; i++) {
        if (scale[i] == 0)
            throw std::invalid_argument("zero scale");
        m[5 * i] = scale[i];
    }
    for (int i = 0; i < 3; i++) {
        auto r = render::identity;
        int a = (i + 1) % 3, b = (i + 2) % 3;
        r[a * 5] = r[b * 5] = std::cos(rotation[i]);
        r[4 * a + b] = std::sin(rotation[i]);
        r[4 * b + a] = -r[4 * a + b];
        m = multiply(r, m);
    }
    std::copy(position.begin(), position.end(), m.begin() + 12);
    return m;
}
void AABB::include(Vec3 p) {
    for (int i = 0; i < 3; i++) {
        min[i] = std::min(min[i], p[i]);
        max[i] = std::max(max[i], p[i]);
    }
}
AABB AABB::transformed(const Mat4 &m) const {
    Vec3 p = point(m, min);
    AABB box{p, p};
    for (int mask = 1; mask < 8; mask++)
        box.include(point(m, {mask & 1 ? max[0] : min[0], mask & 2 ? max[1] : min[1],
                              mask & 4 ? max[2] : min[2]}));
    return box;
}
static Vec3 back(const Camera &c) {
    return {std::sin(c.yaw) * std::cos(c.pitch), std::sin(c.pitch),
            std::cos(c.yaw) * std::cos(c.pitch)};
}
Mat4 Camera::viewProjection() const {
    Vec3 z = back(*this), x = unit(cross({0, 1, 0}, z)), y = cross(z, x);
    Mat4 v{x[0],
           y[0],
           z[0],
           0,
           x[1],
           y[1],
           z[1],
           0,
           x[2],
           y[2],
           z[2],
           0,
           -dot(x, target),
           -dot(y, target),
           -dot(z, target) - distance,
           1};
    float f = 1 / std::tan(fov / 2), n = .01f * distance, far = distance * 10 + 100;
    Mat4 p{f / aspect,
           0,
           0,
           0,
           0,
           f,
           0,
           0,
           0,
           0,
           (far + n) / (n - far),
           -1,
           0,
           0,
           2 * far * n / (n - far),
           0};
    return multiply(p, v);
}
void Camera::orbit(float dx, float dy) {
    yaw += dx;
    pitch = std::clamp(pitch + dy, -1.55f, 1.55f);
}
void Camera::pan(float dx, float dy) {
    Vec3 z = back(*this), x = unit(cross({0, 1, 0}, z)), y = cross(z, x);
    for (int i = 0; i < 3; i++)
        target[i] += (dx * x[i] + dy * y[i]) * distance;
}
void Camera::zoom(float steps) {
    distance = std::clamp(distance * std::exp(-.12f * steps), .05f, 10000.f);
}
void Camera::fit(AABB b) {
    Vec3 d = b.max - b.min;
    for (int i = 0; i < 3; i++)
        target[i] = b.min[i] + d[i] / 2;
    float half = std::atan(std::tan(fov / 2) * std::min(1.f, aspect));
    distance = std::max(.05f, .55f * std::sqrt(dot(d, d)) / std::sin(half));
}
void Camera::follow(Vec3 focus, float dt) {
    for (int i = 0; i < 3; i++)
        target[i] += (focus[i] - target[i]) * (1 - std::exp(-8 * dt));
}
Ray Camera::ray(float u, float v) const {
    Vec3 z = back(*this), x = unit(cross({0, 1, 0}, z)), y = cross(z, x);
    float t = std::tan(fov / 2);
    Ray r{target, {}, distance * 10 + 100 - .01f * distance};
    for (int i = 0; i < 3; i++) {
        r.direction[i] = t * (u * aspect * x[i] + v * y[i]) - z[i];
        r.origin[i] += distance * (z[i] + .01f * r.direction[i]);
    }
    return r;
}
} // namespace scene
