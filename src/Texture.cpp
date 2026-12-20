#include "render/Texture.hpp"
#include "gl.hpp"
#include <SDL.h>
#include <algorithm>
#include <stdexcept>
#include <vector>

namespace render {
Texture::Texture(int width, int height, const std::uint8_t* rgba) : width_(width), height_(height) {
    GLint limit;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &limit);
    if (!rgba || width <= 0 || height <= 0 || width > limit || height > limit) {
        throw std::invalid_argument("invalid texture data or dimensions");
    }
    glGenTextures(1, &id_);
    bind();
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
}

Texture::~Texture() {
    glDeleteTextures(1, &id_);
}

void Texture::bind() const {
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, id_);
}

void Texture::update(int x, int y, int width, int height, const std::uint8_t* rgba) {
    if (!rgba || x < 0 || y < 0 || width <= 0 || height <= 0 || x > width_ - width ||
        y > height_ - height) {
        throw std::invalid_argument("texture update outside image");
    }
    bind();
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexSubImage2D(GL_TEXTURE_2D, 0, x, y, width, height, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
}

std::shared_ptr<Texture> Texture::loadBMP(const std::string& path) {
    using Surface = std::unique_ptr<SDL_Surface, decltype(&SDL_FreeSurface)>;
    Surface source(SDL_LoadBMP(path.c_str()), SDL_FreeSurface);
    if (!source) {
        throw std::runtime_error(path + ": " + SDL_GetError());
    }
    Surface image(SDL_ConvertSurfaceFormat(source.get(), SDL_PIXELFORMAT_RGBA32, 0),
                  SDL_FreeSurface);
    if (!image) {
        throw std::runtime_error(SDL_GetError());
    }
    std::size_t row = static_cast<std::size_t>(image->w) * 4;
    std::vector<std::uint8_t> pixels(row * image->h);
    if (SDL_LockSurface(image.get()) != 0) {
        throw std::runtime_error(SDL_GetError());
    }
    for (int y = 0; y < image->h; ++y) {
        auto* src = static_cast<std::uint8_t*>(image->pixels) + std::size_t(y) * image->pitch;
        std::copy_n(src, row, pixels.data() + (image->h - 1 - y) * row);
    }
    SDL_UnlockSurface(image.get());
    return std::make_shared<Texture>(image->w, image->h, pixels.data());
}
} // namespace render
