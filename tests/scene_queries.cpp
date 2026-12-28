#include "scene/Scene.hpp"
#include <cmath>
#include <fstream>
#include <iostream>
using namespace scene;
void check(bool result, const char *why) {
    if (!result)
        throw std::runtime_error(why);
}
int main(int argc, char **argv) try {
    Scene level;
    level.load(argv[1]);
    check(level.getSpawnPoint().value() == Vec3{0, .4f, 0} && level.getGoal() == level.find(10),
          "level markers");
    check(level.findByType("coin").size() == 3, "coin query");
    const Vec3 centers[] = {
        {0, 0, 0}, {3.5f, .35f, 0}, {6.5f, .75f, -1}, {7, 1.1f, -4}, {10.5f, 1.5f, -4}};
    const float radii[] = {1.5f, 1.25f, 1.f, 1.25f, 1.5f};
    check(level.findByType("platform").size() == 5, "platform count");
    for (unsigned i = 0; i < 5; i++) {
        auto b = level.worldBounds(i + 2);
        for (int axis = 0; axis < 3; axis++) {
            float r = axis == 1 ? .4f : radii[i];
            check(std::abs(b.min[axis] - (centers[i][axis] - r)) < .0001f &&
                      std::abs(b.max[axis] - (centers[i][axis] + r)) < .0001f,
                  "preserved platform AABB");
        }
    }
    level.setParent(7, 3);
    level.setParent(3, 2);
    auto before = level.worldBounds(7);
    level.find(2)->transform.position[1] += 2;
    check(std::abs(level.worldBounds(7).min[1] - before.min[1] - 2) < .001f, "nested bounds");
    try {
        level.setParent(2, 7);
        return 2;
    } catch (const std::invalid_argument &) {
    }
    level.save("nested.scene");
    level.resetScene();
    check(!level.parent(7) && level.find(2)->transform.position[1] == 0, "reset");
    level.load("nested.scene");
    check(level.parent(7) == 3 && level.parent(3) == 2, "hierarchy roundtrip");
    level.remove(3);
    check(!level.parent(7), "detach");
    Scene s;
    Camera c;
    c.yaw = c.pitch = 0;
    auto far = s.add({"platform", "box"});
    Object player{"player", "box"};
    player.transform.position[2] = 3;
    auto near = s.add(player);
    check(s.pick(c.ray(0, 0)) == near, "nearest");
    s.find(near)->enabled = false;
    check(s.pick(c.ray(0, 0)) == far && !s.pick(c.ray(1, 1)), "skip disabled and miss");
    check(intersects(c.viewProjection(), s.worldBounds(far)) &&
              !intersects(c.viewProjection(), {{0, 0, 15}, {1, 1, 16}}),
          "behind camera");
    s.find(near)->enabled = true;
    for (int i = 0; i < 120; i++) {
        auto &t = s.find(near)->transform;
        t.position[0] = i * .02f;
        c.follow(t.position, 1.f / 60);
        check(intersects(c.viewProjection(), s.worldBounds(near)), "moving target");
    }
    check(std::abs(c.target[0] - 2.38f) < .2f, "follow");
    std::ofstream("one.mtl") << "newmtl red\nKd 1 0 0\n";
    std::ofstream("two.mtl") << "newmtl blue\nKd 0 0 1\n";
    std::ofstream("dual.obj") << "mtllib one.mtl\nmtllib two.mtl\nv 0 0 0\nv 1 0 0\nv 0 1 "
                                 "0\nusemtl red\nf 1 2 3\nusemtl blue\nf 3 2 1\n";
    Model::load("dual.obj").exportObj("dual-out.obj");
    auto parts = Model::load("dual-out.obj").parts;
    check(parts.at(0).surface.diffuse == Vec3{1, 0, 0} &&
              parts.at(1).surface.diffuse == Vec3{0, 0, 1},
          "multi library");
    // Concavity, winding, a closing duplicate and mixed negative indices.
    for (bool reverse : {false, true}) {
        std::ofstream("notch.obj") << "\xef\xbb\xbf"
                                      "mtllib one.mtl two.mtl\nusemtl blue\n"
                                      "v 0 0 0\nv 3 0 0\nv 3 3 0\nv 2 1 0\nv 0 3 0\n"
                                   << (reverse ? "f 5 4 3 2 1\n" : "f 1 2 3 -2 -1 1\n");
        auto geometry = Model::load("notch.obj").parts.at(0).geometry;
        check(geometry.indices.size() == 9, "ear count");
        float total = 0;
        for (size_t i = 0; i < 9; i += 3) {
            auto p = [&](int j) {
                return geometry.vertices.at(geometry.indices.at(i + j)).position;
            };
            float area = cross(p(1) - p(0), p(2) - p(0))[2] * .5f;
            check(reverse ? area < 0 : area > 0, "ear winding");
            total += std::abs(area);
        }
        check(std::abs(total - 6) < .001f, "notch area");
    }
    std::ofstream("flat.obj") << "v 0 0 0\nv 1 0 0\nv 2 0 0\nv 2 1 0\nv 0 1 0\nf 1 2 3 4 5\n";
    check(Model::load("flat.obj").parts.at(0).geometry.indices.size() == 9,
          "collinear first corners");
    return 0;
} catch (const std::exception &ex) {
    std::cerr << ex.what() << '\n';
    return 1;
}
