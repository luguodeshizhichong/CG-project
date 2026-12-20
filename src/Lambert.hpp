#pragma once

// Share one lighting model between GLSL ES 1.00 and desktop GLSL 1.50.
namespace render::lambert {
#ifdef RENDER_GLES2
constexpr char vertexHeader[] =
    "#version 100\n#define ATTR attribute\n#define OUT varying mediump\n";
constexpr char fragmentHeader[] =
    "#version 100\nprecision mediump float;\n#define IN varying mediump\n"
    "#define SAMPLE texture2D\n#define PIXEL gl_FragColor\n";
#else
constexpr char vertexHeader[] = "#version 150\n#define ATTR in\n#define OUT out\n";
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
} // namespace render::lambert
