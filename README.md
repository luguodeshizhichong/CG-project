# 3D 平台跳跃游戏 · 渲染核心

`platform_render` 是成员 A 的 C++17 库。窗口、上下文、交换缓冲和 BMP 解码使用 SDL2，几何生成、网格上传、着色器管理、材质、光照和绘制由本库实现。示例展示同一个立方体网格构成的三级平台，以及圆柱形收集物。

## 代码入口

| 任务 | 文件 |
| --- | --- |
| 构造顶点、索引和预制几何体 | `include/render/Geometry.hpp`、`src/Primitive.cpp` |
| 管理窗口、上传网格、提交绘制 | `src/Display.cpp`、`src/Mesh.cpp`、`src/Renderer.cpp` |
| 修改光照模型、编译着色器 | `src/Lambert.hpp`、`src/Shader.cpp` |
| 加载材质、更新纹理 | `src/Material.cpp`、`src/Texture.cpp` |
| 查看调用示例、验证渲染结果 | `examples/platforms.cpp`、`tests/render_check.cpp` |

## 在 Mac 上运行

需要 CMake、C++17 编译器和 SDL2 开发包。在本目录执行：

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DRENDER_BUILD_TESTS=ON
cmake --build build -j
ctest --test-dir build --output-on-failure
./build/render_demo
```

按 Esc 或关闭窗口退出。使用 `./build/render_demo --benchmark` 运行 10 秒并打印平均帧率。像素测试需要可创建图形上下文的环境，会在四个绘制步骤后读回像素以验证深度遮挡、纹理局部更新、材质和光照。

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
  -DRENDER_GLES2=ON -DRENDER_BUILD_TESTS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-brick -j
cmake --install build-brick --prefix build-brick
```

设备端示例参数为 `render_demo --fullscreen`。建议经掌机系统菜单启动，让系统完成主菜单与游戏的显示交接。桌面默认使用 OpenGL 3.2 Core，掌机配置请求 ES 2.0，采用 GLSL ES 1.00 与 16 位索引。

### 在原厂系统上做全屏回归测试

安装命令会将测试程序、示例、启动脚本和图标放入 `build-brick/BrickRender/`。上传后，在掌机「应用」里启动 **Brick Render**。启动脚本检查 MainUI 是否已让出显示，日志写入应用目录的 `render.log`，每次运行覆盖上一次日志。

测试先打印视频驱动、绘制尺寸、深度位数、交换间隔、GPU 和 GL 版本，再用四帧读回检查遮挡、纹理更新、跨帧状态恢复、环境光和非均匀缩放下的法线。通过后进入 10 秒平台场景，记录提交帧数和平均 FPS，显示 `PASS benchmark` 后返回菜单。帧率包含交换缓冲的等待时间。读回结果只验证绘制缓冲区，实际屏幕是否闪烁需要在掌机上观察。

从项目根目录用 SSH 传输。将以下示例中的地址替换成掌机当前的 IP。

```sh
brick=root@192.168.137.108
COPYFILE_DISABLE=1 tar -C build-brick -cf - BrickRender |
  ssh "$brick" 'mkdir -p /mnt/SDCARD/Apps && cd /mnt/SDCARD/Apps &&
    tar -xf - && chmod +x BrickRender/launch.sh BrickRender/render_check BrickRender/render_demo'

# 从掌机菜单运行完成后读取日志
ssh "$brick" 'cat /mnt/SDCARD/Apps/BrickRender/render.log'
```

### 2026-12-20 真机基准

Brick Pro 原厂系统从应用菜单启动，SDL 视频驱动为 `mali`，GPU 报告为 PowerVR Rogue GE8300，OpenGL ES 3.2，深度缓冲 24 位。1024 × 768、交换间隔 1 下，四帧像素测试通过，三级平台示例在 10.0103 秒内提交 601 帧，平均 60.04 FPS。该数值只代表当前示例的平均帧率。系统提示缺少 `setterm`，两项测试均运行到 PASS。

## 成员 B · 场景与模型系统

在 WSL Ubuntu 的仓库根目录运行下列命令。基础版依赖与渲染核心相同。桌面属性面板的构建方法见下文。

```bash
cmake -S . -B ~/build/cg-project -DRENDER_BUILD_TESTS=ON
cmake --build ~/build/cg-project -j4
ctest --test-dir ~/build/cg-project --output-on-failure
~/build/cg-project/scene_demo assets/levels/level01.scene
```

另建 ~/build/cg-project-es 并配置 -DRENDER_GLES2=ON 可测试 GLES 后端。

### 编辑关卡

默认打开 assets/levels/level01.scene。Ctrl+S 会覆盖当前关卡，试验前可在同目录复制一份并将副本路径传给 scene_demo。退出和重载会丢弃未保存修改。

| 操作 | 按键 |
| --- | --- |
| 环绕、平移、缩放 | 右键拖动、中键拖动、滚轮 |
| 选择下一个对象 | Tab，最后一个之后取消选择，标题栏显示 ID 与类型 |
| 聚焦选中对象或整个场景 | F |
| 在观察目标处添加平台或模型 | B 或拖入 .obj 文件 |
| 移动、旋转、缩放 | G、R、S 选择模式，再按 X/Y/Z 和左右方向键 |
| 预设颜色、显隐 | C、V，取消选择后可见实际颜色 |
| 复制、删除 | Ctrl+D、Delete |
| 保存、重新载入、退出 | Ctrl+S、Ctrl+O、Esc |

### 场景接口

游戏目标链接 platform_scene 并包含 scene/Scene.hpp。先创建 Display 和 Renderer，再创建 Scene，确保 GPU 资源先于窗口销毁。每帧更新 Camera::aspect 和 Camera::follow，调用 renderer.beginFrame(camera.viewProjection())、scene.draw(renderer)、display.present()。通过 entries() 遍历，find(id) 修改对象，Scene::worldBounds(id) 取得包含父级变换的世界 AABB。重载后重新查询对象。visible 控制显示，enabled 用于停用对象，碰撞逻辑应另外检查类型和 enabled。

.scene 每行一个对象，依次为正整数 ID、类型、资源、位置 XYZ、旋转 XYZ（弧度）、缩放 XYZ、RGB 乘色、可见和启用标志（0 或 1），最后可选父对象 ID（0 表示根节点）。资源可以是 box、plane、cylinder 或相对关卡文件的 OBJ 路径，有空格时加双引号。spawn 是隐藏出生标记，goal 是终点。平台距离尚需搭配玩家跳跃参数验证。

拖入 .obj 或 .OBJ 时，编辑器将几何中心放在当前观察目标处并聚焦模型，保留原始尺寸。加载失败时保留原场景和撤销历史。OBJ 支持负索引、UTF-8 BOM、续行、同一行或多行引用多个 MTL 库。缺失法线时按整个面的面积向量生成平面法线。凸面使用扇形三角化，简单平面凹多边形投影后使用耳切法。带孔和自相交面应在建模软件中先处理。材质沿用 A 的 Kd 和 BMP map_Kd，加载贴图前需有 GL 上下文。Model::exportObj 输出局部空间几何并引用原 MTL，不打包贴图。请保留资源目录结构。

### 桌面可视化编辑器

当前 Ubuntu 工作区已启用面板，在项目根目录直接运行 `~/build/cg-project/scene_demo`。新环境可安装 Ubuntu 24.04 的 libimgui-dev 和 libstb-dev，再使用以下命令。当前机器使用独立解包的库，若重新配置构建目录，请附加 `-DCMAKE_PREFIX_PATH="$HOME/build/cg-ui/usr"`。

```bash
cmake -S . -B ~/build/cg-project -DSCENE_GUI=ON -DRENDER_BUILD_TESTS=ON -DRENDER_GLES2=OFF
cmake --build ~/build/cg-project -j4
ctest --test-dir ~/build/cg-project --output-on-failure
~/build/cg-project/scene_demo assets/levels/level01.scene
```

默认新构建关闭 SCENE_GUI。GLES 版不链接 ImGui，保留键盘编辑、鼠标拾取和撤销重做。桌面版可用 `scene_demo --smoke preview.bmp` 生成一张默认关卡预览，输出文件必须尚不存在。

- 左键点击视口，按射线与世界包围盒的交点选最近的可见启用对象。稀疏模型的空白部分也可能命中。隐藏的出生点可在 Hierarchy 列表中选中。
- 金色线框表示世界包围盒，红、绿、蓝分别对应 X、Y、Z 分量。根对象使用世界轴，子对象沿父级坐标系显示手柄。Inspector 可修改类型、父对象、局部变换、乘色和状态。拖动数值调整，Ctrl+单击数值可键入。
- 在桌面面板选择 Move / Rotate / Scale 或按 G / R / S，左键沿彩色手柄拖动。箭头控制平移，圆环调节对应欧拉角，方块调节单轴缩放。一次拖拽对应一步撤销。轴朝向相机时可先右键环绕调整视角。
- 父级关系只传递变换。更换父级保留局部坐标，删除父级会将直接子对象移至根层，世界位置可能改变。禁止循环引用。
- Ctrl+Z 撤销，Ctrl+Y 重做，保留最近 64 步。重载清空历史。Export OBJ 导出选中模型的局部网格，不包含实例变换或乘色，目标文件须为新文件。
- 跨目录分发关卡时要同时复制所引用的模型、材质和贴图。导入文件不会自动复制到项目内。

### 第一关 · 林间浮岛

level01.scene 使用五座草地浮岛、三枚星纹金币和终点旗。岩锥、松树、花和水晶均为平台下的 decoration 子对象。碰撞系统只使用 platform 的世界包围盒，忽略这些装饰。五个平台的中心、外包围盒、出生点和终点保持原布局，草地边角有视觉倒角。

### 成员 C 接入示例

```cmake
target_link_libraries(your_game PRIVATE platform_scene)
```

```cpp
// 初始化一次。Display、Renderer 已经创建。
scene::Scene level;
level.load("assets/levels/level01.scene");
scene::Camera camera;
if (auto spawn = level.getSpawnPoint()) camera.target = *spawn;
auto platforms = level.findByType("platform");

// 每帧由游戏模块提供 playerPosition、dt（秒）、drawableWidth 和 drawableHeight。
if (drawableWidth > 0 && drawableHeight > 0) {
    camera.aspect = float(drawableWidth) / drawableHeight;
    camera.follow(playerPosition, dt);
    for (unsigned id : platforms) {
        auto* object = level.find(id);
        if (!object || !object->enabled) continue;
        auto bounds = level.worldBounds(id);
        // 将 bounds 传给碰撞系统。
    }
    auto vp = camera.viewProjection();
    renderer.beginFrame(vp);
    level.draw(renderer, 0, &vp);
    display.present();
}
```

`findByType` 包含停用对象。可用 `find(id)->enabled = false` 标记已收集金币，操作前检查指针。getGoal() 返回首个启用的终点或 nullptr。resetScene() 从上一次加载的文件恢复关卡，切关用 load(path)，两者都需要重新获取 ID 列表及对象指针。不要用可见性或视锥体裁剪结果判断是否碰撞。drawnCount() 统计最近一次提交的对象数。

### 自测覆盖

| CTest | 检查内容 |
| --- | --- |
| render_pixels | 渲染核心回归 |
| scene_data | 变换、相机、OBJ 与关卡读写、失败时保留旧场景 |
| scene_queries | 层级与循环检测、射线、出生点与终点、重置、模拟跟随、多 MTL 读写、凹面绕序和面积、平台范围 |
| scene_pixels | 丢弃视野外测试对象，读取平台、金币、旗帜像素 |
| scene_editor | 新增、移动、删除、撤销、重做及多帧绘制，桌面 GUI 另测三轴三种拖拽模式 |
