#pragma once
#include <string>

namespace render {
class Shader {
public:
    // Attribute locations 0, 1, 2 correspond to aPosition, aNormal, aUV.
    Shader(const std::string& vertexSource, const std::string& fragmentSource);
    ~Shader();
    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;
    void use() const;
    int uniform(const char* name) const;

private:
    unsigned program_{};
};
} // namespace render
