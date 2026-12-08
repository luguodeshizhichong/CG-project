#include "render/Renderer.hpp"
#include "gl.hpp"
#include <cmath>
#include <stdexcept>

namespace render {
namespace {
#ifdef RENDER_GLES2
constexpr char vertexHeader[] =
    "#version 100\n#define ATTR attribute\n#define OUT varying mediump\n";
constexpr char fragmentHeader[] =
    "#version 100\nprecision mediump float;\n#define IN varying mediump\n"
    "#define SAMPLE texture2D\n#define PIXEL gl_FragColor\n";
#else
constexpr char vertexHeader[] =
    "#version 150\n#define ATTR in\n#define OUT out\n";
constexpr char fragmentHeader[] =
    "#version 150\n#define IN in\nout vec4 pixel;\n#define SAMPLE texture\n#define PIXEL pixel\n";
#endif
constexpr char vertexBody[] = R"(
ATTR vec3 aPosition;
ATTR vec3 aNormal;
ATTR vec2 aUV;
uniform mat4 uVP, uModel;
uniform mat3 uNormal;
uniform vec3 uSun, uLightColor;
uniform float uAmbient;
OUT vec2 vUV;
OUT vec3 vLight;
void main() {
    gl_Position = uVP * uModel * vec4(aPosition, 1.0);
    vec3 normal = normalize(uNormal * aNormal);
    vLight = vec3(uAmbient) + uLightColor * max(dot(normal, uSun), 0.0);
    vUV = aUV;
}
)";
constexpr char fragmentBody[] = R"(
IN vec2 vUV;
IN vec3 vLight;
uniform sampler2D uTexture;
uniform vec3 uDiffuse;
void main() {
    vec4 texel = SAMPLE(uTexture, vUV);
    PIXEL = vec4(texel.rgb * uDiffuse * vLight, texel.a);
}
)";
constexpr std::uint8_t whitePixel[]{255,255,255,255};

Vec3 cross(Vec3 a, Vec3 b) {
    return {a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0]};
}
// Inverse transpose of the model's linear part, stored by column.
std::array<float, 9> normalMatrix(const Mat4& m) {
    Vec3 x{m[0],m[1],m[2]}, y{m[4],m[5],m[6]}, z{m[8],m[9],m[10]};
    Vec3 a = cross(y,z), b = cross(z,x), c = cross(x,y);
    float det = x[0]*a[0] + x[1]*a[1] + x[2]*a[2];
    if (!std::isfinite(det) || det == 0) throw std::invalid_argument("singular model matrix");
    return {a[0]/det,a[1]/det,a[2]/det, b[0]/det,b[1]/det,b[2]/det, c[0]/det,c[1]/det,c[2]/det};
}
}
Renderer::Renderer(const Display& display)
    : display_(display),
      shader_(std::string(vertexHeader)+vertexBody, std::string(fragmentHeader)+fragmentBody),
      white_(1, 1, whitePixel),
      vp_(shader_.uniform("uVP")), model_(shader_.uniform("uModel")),
      normal_(shader_.uniform("uNormal")), diffuse_(shader_.uniform("uDiffuse")),
      sun_(shader_.uniform("uSun")), lightColor_(shader_.uniform("uLightColor")),
      ambient_(shader_.uniform("uAmbient")) {
    shader_.use();
    glUniform1i(shader_.uniform("uTexture"), 0);
}
void Renderer::beginFrame(const Mat4& viewProjection, const Light& light, Vec3 background) {
    int width, height;
    SDL_GL_GetDrawableSize(display_.window(), &width, &height);
    glViewport(0, 0, width, height);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glClearColor(background[0], background[1], background[2], 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    shader_.use();
    glUniformMatrix4fv(vp_, 1, GL_FALSE, viewProjection.data());
    const auto& d = light.towardLight;
    float length = std::hypot(d[0], d[1], d[2]);
    if (!std::isfinite(length) || length == 0) throw std::invalid_argument("invalid light direction");
    glUniform3f(sun_, d[0]/length, d[1]/length, d[2]/length);
    glUniform3fv(lightColor_, 1, light.color.data());
    glUniform1f(ambient_, light.ambient);
}
void Renderer::draw(const Mesh& mesh, const Mat4& model, const Material& material) {
    auto normals = normalMatrix(model);
    glUniformMatrix4fv(model_, 1, GL_FALSE, model.data());
    glUniformMatrix3fv(normal_, 1, GL_FALSE, normals.data());
    glUniform3fv(diffuse_, 1, material.diffuse.data());
    (material.texture ? *material.texture : white_).bind();
    mesh.draw();
}
}
