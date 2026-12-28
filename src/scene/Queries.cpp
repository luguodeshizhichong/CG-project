#include "scene/Scene.hpp"
#include <cmath>
#include <stdexcept>
namespace scene {
unsigned Scene::parent(unsigned id) const {
    auto it = parents.find(id);
    return it == parents.end() ? 0 : it->second;
}
void Scene::setParent(unsigned id, unsigned p) {
    if (!find(id) || (p && !find(p)))
        throw std::invalid_argument("unknown object");
    for (auto ancestor = p; ancestor; ancestor = parent(ancestor))
        if (ancestor == id)
            throw std::invalid_argument("cyclic hierarchy");
    if (p)
        parents[id] = p;
    else
        parents.erase(id);
}
void Scene::remove(unsigned id) {
    objects.erase(id);
    parents.erase(id);
    for (auto it = parents.begin(); it != parents.end();) {
        if (it->second == id)
            it = parents.erase(it);
        else
            ++it;
    }
}
Mat4 Scene::worldMatrix(unsigned id) const {
    Mat4 m = objects.at(id).transform.matrix();
    for (auto p = parent(id); p; p = parent(p))
        m = multiply(objects.at(p).transform.matrix(), m);
    return m;
}
AABB Scene::worldBounds(unsigned id) const {
    return objects.at(id).localBounds.transformed(worldMatrix(id));
}
std::vector<unsigned> Scene::findByType(const std::string &type) const {
    std::vector<unsigned> result;
    for (auto &[id, o] : objects)
        if (o.type == type)
            result.push_back(id);
    return result;
}
std::optional<Vec3> Scene::getSpawnPoint() const {
    for (auto &[id, o] : objects)
        if (o.type == "spawn" && o.enabled)
            return point(worldMatrix(id), {});
    return {};
}
Object *Scene::getGoal() {
    for (auto &[id, o] : objects)
        if (o.type == "goal" && o.enabled)
            return &o;
    return nullptr;
}
void Scene::resetScene() {
    if (source.empty())
        throw std::logic_error("no level loaded");
    load(source);
}
// The six clip inequalities are row 3 +/- each spatial row.
bool intersects(const Mat4 &m, AABB b) {
    for (int row = 0; row < 3; row++)
        for (int sign : {-1, 1}) {
            float d = m[15] + sign * m[12 + row];
            for (int i = 0; i < 3; i++) {
                float n = m[4 * i + 3] + sign * m[4 * i + row];
                d += n * (n >= 0 ? b.max[i] : b.min[i]);
            }
            if (d < 0)
                return false;
        }
    return true;
}
unsigned Scene::pick(const Ray &ray) const {
    unsigned hit = 0;
    float closest = ray.range;
    for (auto &[id, o] : objects) {
        if (!o.visible || !o.enabled)
            continue;
        auto b = worldBounds(id);
        float lo = 0, hi = closest;
        for (int i = 0; i < 3; i++) {
            float d = ray.direction[i], x = ray.origin[i];
            if (std::abs(d) < 1e-8f) {
                if (x < b.min[i] || x > b.max[i]) {
                    hi = -1;
                    break;
                }
                continue;
            }
            float a = (b.min[i] - x) / d, c = (b.max[i] - x) / d;
            lo = std::max(lo, std::min(a, c));
            hi = std::min(hi, std::max(a, c));
        }
        if (lo <= hi && lo < closest) {
            closest = lo;
            hit = id;
        }
    }
    return hit;
}
} // namespace scene
