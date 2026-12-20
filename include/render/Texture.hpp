#pragma once
#include <cstdint>
#include <memory>
#include <string>

namespace render {
class Texture {
public:
    // Tight RGBA8 rows, first row at texture coordinate v=0.
    Texture(int width, int height, const std::uint8_t* rgba);
    ~Texture();
    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;
    static std::shared_ptr<Texture> loadBMP(const std::string& path);
    void update(int x, int y, int width, int height, const std::uint8_t* rgba);
    void bind() const;

private:
    unsigned id_{};
    int width_, height_;
};
} // namespace render
