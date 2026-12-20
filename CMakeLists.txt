cmake_minimum_required(VERSION 3.16)
project(platform_graphics LANGUAGES CXX)

option(RENDER_GLES2 "Use OpenGL ES 2.0 (Brick Pro)" OFF)
option(RENDER_BUILD_DEMO "Build the platform rendering example" ON)
option(RENDER_BUILD_TESTS "Build the GPU readback regression test" OFF)

find_package(SDL2 CONFIG QUIET)
if(NOT TARGET SDL2::SDL2)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(SDL2 REQUIRED IMPORTED_TARGET GLOBAL sdl2)
    add_library(SDL2::SDL2 ALIAS PkgConfig::SDL2)
endif()

# Only the renderer and its GPU tests access GL directly.
add_library(render_backend INTERFACE)
if(RENDER_GLES2)
    find_library(GLES_LIBRARY GLESv2)
    if(NOT GLES_LIBRARY)
        message(FATAL_ERROR "The target sysroot needs libGLESv2 and GLES2/gl2.h")
    endif()
    target_compile_definitions(render_backend INTERFACE RENDER_GLES2)
    target_link_libraries(render_backend INTERFACE ${GLES_LIBRARY})
else()
    find_package(OpenGL REQUIRED)
    target_link_libraries(render_backend INTERFACE OpenGL::GL)
endif()

add_library(platform_render
    src/Display.cpp
    src/Material.cpp
    src/Mesh.cpp
    src/Primitive.cpp
    src/Renderer.cpp
    src/Shader.cpp
    src/Texture.cpp
)
target_include_directories(platform_render PUBLIC include)
target_compile_features(platform_render PUBLIC cxx_std_17)
target_link_libraries(platform_render PUBLIC SDL2::SDL2 PRIVATE render_backend)

if(RENDER_BUILD_DEMO)
    add_executable(render_demo examples/platforms.cpp)
    target_link_libraries(render_demo PRIVATE platform_render)
endif()

if(RENDER_BUILD_TESTS)
    enable_testing()
    add_executable(render_check tests/render_check.cpp)
    target_link_libraries(render_check PRIVATE platform_render render_backend)
    target_include_directories(render_check PRIVATE src)
    add_test(NAME render_pixels COMMAND render_check)
endif()

if(RENDER_GLES2 AND RENDER_BUILD_TESTS AND RENDER_BUILD_DEMO)
    install(TARGETS render_demo render_check RUNTIME DESTINATION BrickRender)
    install(PROGRAMS tools/BrickRender/launch.sh DESTINATION BrickRender)
    install(FILES tools/BrickRender/config.json tools/BrickRender/icon.png DESTINATION BrickRender)
endif()
