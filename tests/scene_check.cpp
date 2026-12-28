#include "scene/Scene.hpp"
#include <cmath>
#include <fstream>
#include <iostream>
using namespace scene;
void check(bool ok, const char *message) {
    if (!ok)
        throw std::runtime_error(message);
}
int main(int argc, char **argv) try {
    Transform t{{1, 2, 3}, {0, 0, 1.5707963f}, {2, 3, 4}};
    auto p = point(t.matrix(), {1, 0, 0});
    check(std::abs(p[0] - 1) < .001 && std::abs(p[1] - 4) < .001, "TRS");
    auto b = AABB{{-1, -1, -1}, {1, 1, 1}}.transformed(t.matrix());
    check(std::abs(b.min[0] + 2) < .001 && std::abs(b.max[1] - 4) < .001, "bounds");
    Camera c;
    c.aspect = .5f;
    c.orbit(.2f, 2);
    c.fit(b);
    auto m = c.viewProjection();
    for (auto q : {b.min, b.max}) {
        auto v = point(m, q);
        float w = m[3] * q[0] + m[7] * q[1] + m[11] * q[2] + m[15];
        for (float x : v)
            check(std::abs(x) < w, "fit");
    }
    auto d = c.distance;
    c.pan(.1f, 0);
    c.zoom(1);
    check(c.distance < d && c.target != t.position, "pan/zoom");
    Scene s;
    s.load(argv[1]);
    auto count = s.entries().size();
    check(count >= 10 && s.find(2)->model == s.find(3)->model, "cache");
    auto flag = s.find(10)->model;
    check(flag->parts.size() == 2 && flag->parts[1].geometry.indices.size() == 6, "materials");
    flag->exportObj("flag-test.obj");
    check(Model::load("flag-test.obj").parts[0].surface.diffuse[1] == .15f, "MTL round trip");
    s.remove(3);
    s.save("roundtrip.scene");
    s.load("roundtrip.scene");
    check(!s.find(3) && s.find(10) && !s.find(1)->visible, "scene round trip");
    std::ofstream("quad-test.obj") << "v 0 0 0\nv 1 0 0\nv 1 1 0\nv 0 1 0\nf -4 -3 -2 -1\n";
    auto quad = Model::load("quad-test.obj");
    check(quad.parts[0].geometry.vertices.at(0).normal[2] == 1, "generated normal");
    std::ofstream("bad-test.obj") << "v 0 0 0\nf 0 2 3\n";
    try {
        Model::load("bad-test.obj");
        return 2;
    } catch (const std::runtime_error &) {
    }
    std::ofstream("bad.scene") << "1 broken";
    try {
        s.load("bad.scene");
        return 3;
    } catch (const std::runtime_error &) {
    }
    check(s.entries().size() + 1 == count, "failed load preserved scene");
    return 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
