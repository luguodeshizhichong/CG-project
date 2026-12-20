#pragma once
#include "Primitive.hpp"

namespace render {
class Mesh {
public:
    explicit Mesh(const Geometry& geometry);
    ~Mesh();
    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;
    void draw() const;

private:
    unsigned buffers_[2]{};
    [[maybe_unused]] unsigned vertexArray_{}; // Desktop core profile only.
    int indexCount_{};
};
} // namespace render
