#include "render/Material.hpp"
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace render {
Material Material::load(const std::string& path, const std::string& name) {
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("Cannot open " + path);
    }
    Material material;
    bool active = false;
    std::string line;
    while (std::getline(file, line)) {
        line = line.substr(0, line.find('#'));
        std::istringstream fields(line);
        std::string key;
        fields >> key;
        if (key == "newmtl") {
            if (active) {
                break;
            }
            std::string entry;
            fields >> entry;
            active = entry == name;
        } else if (active && key == "Kd") {
            auto& c = material.diffuse;
            if (!(fields >> c[0] >> c[1] >> c[2])) {
                throw std::runtime_error(path + ": invalid Kd");
            }
        } else if (active && key == "map_Kd") {
            std::string image;
            std::getline(fields >> std::ws, image);
            image.erase(image.find_last_not_of(" \t\r") + 1);
            if (image.empty()) {
                throw std::runtime_error(path + ": missing map_Kd path");
            }
            const auto separator = path.find_last_of('/');
            if (image.front() != '/' && separator != std::string::npos) {
                image = path.substr(0, separator + 1) + image;
            }
            material.texture = Texture::loadBMP(image);
        }
    }
    if (!active) {
        throw std::runtime_error(path + ": unknown material " + name);
    }
    return material;
}
} // namespace render
