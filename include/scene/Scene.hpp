#pragma once
#include "render/Renderer.hpp"
#include <filesystem>
#include <map>
#include <optional>

namespace scene {
using render::Mat4;
using render::Vec3;
using Path = std::filesystem::path;

Mat4 multiply(const Mat4 &, const Mat4 &);
Vec3 point(const Mat4 &, Vec3);
Vec3 cross(Vec3, Vec3);
Vec3 unit(Vec3);
Vec3 operator-(Vec3, Vec3);

struct Transform {
    Vec3 position{}, rotation{}, scale{1, 1, 1}; // radians, applies X then Y then Z
    Mat4 matrix() const;
};
struct AABB {
    Vec3 min, max;
    void include(Vec3);
    AABB transformed(const Mat4 &) const;
};
struct Ray {
    Vec3 origin, direction;
    float range;
};
bool intersects(const Mat4 &, AABB);
struct Camera {
    Ray ray(float ndcX, float ndcY) const;
    Vec3 target{};
    float yaw = .65f, pitch = .52f, distance = 12, aspect = 4.f / 3, fov = 1.0472f;
    Mat4 viewProjection() const;
    void orbit(float dx, float dy);
    void pan(float dx, float dy);
    void zoom(float steps);
    void fit(AABB);
    void follow(Vec3 focus, float dt);
};

struct Part {
    render::Geometry geometry;
    std::string material;
    render::Material surface;
    mutable std::shared_ptr<render::Mesh> mesh;
};
struct Model {
    std::vector<Part> parts;
    std::vector<Path> libraries;
    AABB bounds() const;
    static Model load(const Path &);
    void exportObj(const Path &) const;
};
struct Object {
    std::string type, asset;
    Transform transform;
    Vec3 tint{1, 1, 1};
    bool visible = true, enabled = true;
    std::shared_ptr<const Model> model;
    AABB localBounds{};
    AABB worldBounds() const;
};
class Scene {
    std::map<unsigned, Object> objects;
    std::map<Path, std::shared_ptr<Model>> cache;
    unsigned next = 1;
    Path base, source;
    std::map<unsigned, unsigned> parents;
    unsigned drawn = 0;

public:
    const auto &entries() const { return objects; }
    Object *find(unsigned id);
    unsigned add(Object obj);
    void remove(unsigned id);
    unsigned parent(unsigned id) const;
    void setParent(unsigned id, unsigned parentId);
    Mat4 worldMatrix(unsigned id) const;
    AABB worldBounds(unsigned id) const;
    unsigned pick(const Ray &) const;
    std::vector<unsigned> findByType(const std::string &) const;
    std::optional<Vec3> getSpawnPoint() const;
    Object *getGoal();
    void resetScene();
    unsigned drawnCount() const { return drawn; }
    void load(const Path &);
    void save(const Path &) const;
    void draw(render::Renderer &, unsigned selected = 0, const Mat4 *vp = nullptr);
    AABB bounds() const;
};
} // namespace scene
