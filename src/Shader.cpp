#include "render/Shader.hpp"
#include "gl.hpp"
#include <algorithm>
#include <stdexcept>

namespace render {
namespace {
void attachShader(GLuint program, GLenum type, const std::string& source) {
    GLuint shader = glCreateShader(type);
    const char* text = source.c_str();
    glShaderSource(shader, 1, &text, nullptr);
    glCompileShader(shader);
    GLint ok, length;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
        std::string log(std::max(length, 1), '\0');
        glGetShaderInfoLog(shader, length, nullptr, log.data());
        glDeleteShader(shader);
        throw std::runtime_error(
            std::string(type == GL_VERTEX_SHADER ? "Vertex shader: " : "Fragment shader: ") + log);
    }
    glAttachShader(program, shader);
    glDeleteShader(shader); // The program retains the attached shader until deletion.
}
} // namespace

Shader::Shader(const std::string& vertexSource, const std::string& fragmentSource) {
    program_ = glCreateProgram();
    try {
        attachShader(program_, GL_VERTEX_SHADER, vertexSource);
        attachShader(program_, GL_FRAGMENT_SHADER, fragmentSource);
        glBindAttribLocation(program_, 0, "aPosition");
        glBindAttribLocation(program_, 1, "aNormal");
        glBindAttribLocation(program_, 2, "aUV");
        glLinkProgram(program_);
        GLint ok, length;
        glGetProgramiv(program_, GL_LINK_STATUS, &ok);
        if (!ok) {
            glGetProgramiv(program_, GL_INFO_LOG_LENGTH, &length);
            std::string log(std::max(length, 1), '\0');
            glGetProgramInfoLog(program_, length, nullptr, log.data());
            throw std::runtime_error("Shader link: " + log);
        }
    } catch (...) {
        glDeleteProgram(program_);
        throw;
    }
}

Shader::~Shader() {
    glDeleteProgram(program_);
}

void Shader::use() const {
    glUseProgram(program_);
}

int Shader::uniform(const char* name) const {
    int location = glGetUniformLocation(program_, name);
    if (location < 0) {
        throw std::runtime_error(std::string("Missing shader uniform: ") + name);
    }
    return location;
}
} // namespace render
