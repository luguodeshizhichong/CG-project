#include "render/Mesh.hpp"
#include "gl.hpp"
#include <algorithm>
#include <cstddef>
#include <limits>
#include <stdexcept>

namespace render {
namespace {
void bindLayout(const unsigned* buffers) {
    glBindBuffer(GL_ARRAY_BUFFER, buffers[0]);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, buffers[1]);
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), nullptr);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void*>(offsetof(Vertex, normal)));
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void*>(offsetof(Vertex, uv)));
}
} // namespace

Mesh::Mesh(const Geometry& g) {
    if (g.indices.empty() || g.indices.size() % 3 ||
        g.indices.size() > std::numeric_limits<int>::max() ||
        *std::max_element(g.indices.begin(), g.indices.end()) >= g.vertices.size()) {
        throw std::invalid_argument("invalid indexed triangle mesh");
    }
    indexCount_ = static_cast<int>(g.indices.size());
#ifndef RENDER_GLES2
    glGenVertexArrays(1, &vertexArray_);
    glBindVertexArray(vertexArray_);
#endif
    glGenBuffers(2, buffers_);
    bindLayout(buffers_);
    glBufferData(GL_ARRAY_BUFFER, g.vertices.size() * sizeof(Vertex), g.vertices.data(),
                 GL_STATIC_DRAW);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, g.indices.size() * sizeof(g.indices[0]), g.indices.data(),
                 GL_STATIC_DRAW);
}

Mesh::~Mesh() {
#ifndef RENDER_GLES2
    glDeleteVertexArrays(1, &vertexArray_);
#endif
    glDeleteBuffers(2, buffers_);
}

void Mesh::draw() const {
#ifndef RENDER_GLES2
    glBindVertexArray(vertexArray_);
#else
    bindLayout(buffers_);
#endif
    glDrawElements(GL_TRIANGLES, indexCount_, GL_UNSIGNED_SHORT, nullptr);
}
} // namespace render
