# 3D 平台跳跃游戏 · 渲染核心

`platform_render` 是成员 A 的 C++17 库。窗口、上下文、交换缓冲和 BMP 解码使用 SDL2，几何生成、网格上传、着色器管理、材质、光照和绘制由本库实现。示例展示同一个立方体网格构成的三级平台，以及圆柱形收集物。

## 在 Mac 上运行

需要 CMake、C++17 编译器和 SDL2 开发包。在本目录执行：

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DRENDER_BUILD_TESTS=ON
cmake --build build -j
ctest --test-dir build --output-on-failure
./build/render_demo
```

按 Esc 或关闭窗口退出。像素测试需要可创建图形上下文的环境，会在三个绘制步骤后读回像素以验证深度遮挡、纹理局部更新、材质和光照。

## 给场景与逻辑模块的接口

游戏可执行目标通过 `target_link_libraries(your_game PRIVATE platform_render)` 链接。模型模块填充 `render::Geometry`（位置、法线、UV、三角形索引），加载时构造一次 `Mesh`。每个网格使用 16 位索引，单个网格最多可寻址 65536 个顶点。预制几何体有 `primitive::plane()`、`box()` 和 `cylinder(sides)`。

```cpp
#include "render/Renderer.hpp"
using namespace render;

// 初始化一次。Display 的生命周期要覆盖所有 GPU 资源。
Display display("Platform Game", 800, 600);
Renderer renderer(display);
Mesh platform(primitive::box());
Material stone{{0.25f, 0.55f, 0.65f}, {}};

// 放入游戏循环。viewProjection 和 model 由场景模块提供。
renderer.beginFrame(viewProjection, light);
renderer.draw(platform, model, stone);  // 每个可见对象一次
display.present();
```

- **坐标与光照** 使用 Y 轴向上的世界坐标，矩阵以列优先存储，顶点按 `projection * view * model * position` 变换。模型矩阵允许非均匀缩放，各轴缩放须非零。默认着色器计算环境光与 Lambert 平行光，`Light::towardLight` 从表面指向光源。当前管线用于不透明物体。
- **材质与纹理** 可直接修改 `Material::diffuse`，也可通过 `Material::load("level.mtl", "stone")` 读取指定的 `newmtl` 条目。支持 `Kd r g b` 和 `map_Kd tiles.bmp`，相对路径基于 MTL 所在目录。纹理可共享，支持 BMP、内存 RGBA8 和矩形子区域更新。传入像素的第一行对应 UV 的底边。
- **渲染开销** 网格顶点与索引仅在构造时上传，实例共享同一份网格。着色器编译、链接和 uniform 查找均在初始化时完成。无纹理物体共用白色纹理。窗口变化时按实际 drawable 尺寸设置视口，场景模块负责相机宽高比。
- **上下文** 在创建 Display 的线程上创建、绘制和销毁 GPU 资源。调用自定义 Shader 绘制后，下一帧的 `beginFrame` 会重新绑定内置程序。

## Brick Pro

使用掌机匹配的 AArch64 Linux 工具链与 sysroot。sysroot 中需要 SDL2 开发文件、OpenGL ES 2.0 头文件和 `libGLESv2`。指定工具链文件的实际路径，单独构建设备版：

```sh
cmake -S . -B build-brick \
  -DCMAKE_TOOLCHAIN_FILE=/path/to/brick-toolchain.cmake \
  -DRENDER_GLES2=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-brick -j
```

设备端示例参数为 `render_demo --fullscreen`。建议经掌机系统菜单启动，让系统完成主菜单与游戏的显示交接。桌面默认使用 OpenGL 3.2 Core，掌机配置请求 ES 2.0，采用 GLSL ES 1.00 与 16 位索引。实际设备的 SDL 视频驱动、显示与帧率需要上机验证。
