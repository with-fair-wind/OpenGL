# 构建指南

本文记录 OpenGL Lab 的全部构建 preset、Conan 安装方式，以及单配置/多配置生成器的差异。

## 构建模型

本项目把 CMake preset 按生成器类型分成两类：

- 单配置生成器：`Ninja`。`Debug` / `Release` 在 configure 阶段由 `CMAKE_BUILD_TYPE` 决定，所以 configure preset 会区分 `*-debug` 和 `*-release`。
- 多配置生成器：`Ninja Multi-Config`、`Visual Studio 18 2026`。一次 configure 会生成多个配置，`Debug` / `Release` 在 build 阶段由 build preset 的 `configuration` 决定。本项目把多配置生成器的 `CMAKE_CONFIGURATION_TYPES` 限定为 `Debug;Release`，和 Conan 安装步骤保持一致。

对应关系：

| 类型 | Configure preset | Build preset |
| --- | --- | --- |
| 单配置 | `mingw-gcc-debug` | `mingw-gcc-debug` |
| 单配置 | `mingw-gcc-release` | `mingw-gcc-release` |
| 单配置 | `mingw-clang-debug` | `mingw-clang-debug` |
| 单配置 | `mingw-clang-release` | `mingw-clang-release` |
| 单配置 | `msvc-ninja-debug` | `msvc-ninja-debug` |
| 单配置 | `msvc-ninja-release` | `msvc-ninja-release` |
| 单配置 | `clang-cl-debug` | `clang-cl-debug` |
| 单配置 | `clang-cl-release` | `clang-cl-release` |
| 多配置 | `msvc-ninja-multi` | `msvc-ninja-multi-debug` / `msvc-ninja-multi-release` |
| 多配置 | `clang-cl-ninja-multi` | `clang-cl-ninja-multi-debug` / `clang-cl-ninja-multi-release` |
| 多配置 | `msvc-vs2026` | `msvc-vs2026-debug` / `msvc-vs2026-release` |

## 工具链要求

`CMakePresets.json` 和 `conan/profiles/*` 不写本机绝对路径。请先确保对应工具链在当前终端的 `PATH` 上。

- MinGW GCC: 需要 MSYS2 `ucrt64/bin`，并能找到 `x86_64-w64-mingw32-g++`。
- MSYS2 Clang: 需要 MSYS2 `clang64/bin`，并能找到 `x86_64-w64-mingw32-clang++`。
- MSVC + Ninja: 需要在 Visual Studio Developer PowerShell/Command Prompt 中运行，并能找到 `cl` 和 `ninja`。
- clang-cl + Ninja: 需要在 Visual Studio Developer PowerShell/Command Prompt 中运行，并能找到 `clang-cl` 和 `ninja`。
- MSVC + Visual Studio 18 2026: 需要安装 Visual Studio 18 2026，CMake generator 使用 `Visual Studio 18 2026`。

## clangd 与 compile_commands.json

项目开启了 `CMAKE_EXPORT_COMPILE_COMMANDS`。对 `Ninja` 和 `Ninja Multi-Config` 这类会生成编译数据库的生成器，CMake 会在构建时通过 `opengl_lab_mirror_compile_commands` 目标把 `build/<preset>/compile_commands.json` 镜像到源码根目录：

```text
compile_commands.json
```

根目录的 `.clangd` 已设置为从源码根目录读取编译数据库：

```yaml
CompileFlags:
  CompilationDatabase: .
```

因此通常只需要先完成对应 preset 的 configure/build，clangd 就能从源码根目录读到最新的编译参数。Visual Studio 生成器本身不导出 `compile_commands.json`，需要 clangd 时优先使用 `Ninja` 或 `Ninja Multi-Config` preset 生成编译数据库。

## Conan 与多配置生成器

单配置生成器每个 build type 使用独立输出目录，例如：

```text
build/mingw-gcc-debug
build/mingw-gcc-release
```

因为 `CMAKE_BUILD_TYPE` 在 configure 阶段已经固定，Debug 和 Release 本来就应该是两棵不同的构建树。

多配置生成器使用同一个输出目录，例如：

```text
build/msvc-vs2026
build/msvc-ninja-multi
build/clang-cl-ninja-multi
```

“分别为 Debug/Release 安装依赖到同一个 Conan 输出结构里”的意思是：对同一个 `-of build/<preset>` 连续运行两次 `conan install`，一次安装 Debug 依赖，一次安装 Release 依赖。Conan 会把两种配置的 CMakeDeps/CMakeToolchain 文件放进同一棵 `build/<preset>/build/generators` 中，CMake configure 时只需要指向这一处 `conan_toolchain.cmake`。

例如 `msvc-vs2026`：

```powershell
conan install . -of build/msvc-vs2026 -pr:h conan/profiles/msvc-vs2026 -pr:b conan/profiles/msvc-vs2026 -s:h build_type=Debug -s:b build_type=Debug -s:h compiler.runtime_type=Debug -s:b compiler.runtime_type=Debug --build=missing
conan install . -of build/msvc-vs2026 -pr:h conan/profiles/msvc-vs2026 -pr:b conan/profiles/msvc-vs2026 -s:h build_type=Release -s:b build_type=Release -s:h compiler.runtime_type=Release -s:b compiler.runtime_type=Release --build=missing
```

这样生成的文件会集中在类似下面的位置：

```text
build/msvc-vs2026/build/generators/conan_toolchain.cmake
build/msvc-vs2026/build/generators/*-config.cmake
build/msvc-vs2026/build/generators/*-Target-debug.cmake
build/msvc-vs2026/build/generators/*-Target-release.cmake
```

如果把 Debug 和 Release 分别安装到 `build/msvc-vs2026-debug` 和 `build/msvc-vs2026-release`，那么一个多配置 configure preset 只能指向其中一个 `conan_toolchain.cmake`，就失去了多配置生成器“一次 configure，多次 build”的意义。

## 单配置构建

单配置流程固定是：安装当前 build type 的 Conan 依赖，configure 当前 build type，build 当前 build type。

### MinGW GCC + Ninja

Debug:

```powershell
conan install . -of build/mingw-gcc-debug -pr:h conan/profiles/mingw-gcc -pr:b conan/profiles/mingw-gcc -s build_type=Debug --build=missing
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug
```

Release:

```powershell
conan install . -of build/mingw-gcc-release -pr:h conan/profiles/mingw-gcc -pr:b conan/profiles/mingw-gcc -s build_type=Release --build=missing
cmake --preset mingw-gcc-release
cmake --build --preset mingw-gcc-release
```

### MSYS2 Clang + Ninja

Debug:

```powershell
conan install . -of build/mingw-clang-debug -pr:h conan/profiles/mingw-clang -pr:b conan/profiles/mingw-clang -s build_type=Debug --build=missing
cmake --preset mingw-clang-debug
cmake --build --preset mingw-clang-debug
```

Release:

```powershell
conan install . -of build/mingw-clang-release -pr:h conan/profiles/mingw-clang -pr:b conan/profiles/mingw-clang -s build_type=Release --build=missing
cmake --preset mingw-clang-release
cmake --build --preset mingw-clang-release
```

### MSVC + Ninja

Debug:

```powershell
conan install . -of build/msvc-ninja-debug -pr:h conan/profiles/msvc-ninja -pr:b conan/profiles/msvc-ninja -s:h build_type=Debug -s:b build_type=Debug -s:h compiler.runtime_type=Debug -s:b compiler.runtime_type=Debug --build=missing
cmake --preset msvc-ninja-debug
cmake --build --preset msvc-ninja-debug
```

Release:

```powershell
conan install . -of build/msvc-ninja-release -pr:h conan/profiles/msvc-ninja -pr:b conan/profiles/msvc-ninja -s:h build_type=Release -s:b build_type=Release -s:h compiler.runtime_type=Release -s:b compiler.runtime_type=Release --build=missing
cmake --preset msvc-ninja-release
cmake --build --preset msvc-ninja-release
```

### clang-cl + Ninja

Debug:

```powershell
conan install . -of build/clang-cl-debug -pr:h conan/profiles/clang-cl -pr:b conan/profiles/clang-cl -s:h build_type=Debug -s:b build_type=Debug -s:h compiler.runtime_type=Debug -s:b compiler.runtime_type=Debug --build=missing
cmake --preset clang-cl-debug
cmake --build --preset clang-cl-debug
```

Release:

```powershell
conan install . -of build/clang-cl-release -pr:h conan/profiles/clang-cl -pr:b conan/profiles/clang-cl -s:h build_type=Release -s:b build_type=Release -s:h compiler.runtime_type=Release -s:b compiler.runtime_type=Release --build=missing
cmake --preset clang-cl-release
cmake --build --preset clang-cl-release
```

## 多配置构建

多配置流程固定是：先把 Debug 和 Release 的 Conan 依赖安装到同一个输出目录，再 configure 一次，然后按需要 build Debug 或 Release。

### MSVC + Ninja Multi-Config

安装 Debug 和 Release 依赖：

```powershell
conan install . -of build/msvc-ninja-multi -pr:h conan/profiles/msvc-ninja-multi -pr:b conan/profiles/msvc-ninja-multi -s:h build_type=Debug -s:b build_type=Debug -s:h compiler.runtime_type=Debug -s:b compiler.runtime_type=Debug --build=missing
conan install . -of build/msvc-ninja-multi -pr:h conan/profiles/msvc-ninja-multi -pr:b conan/profiles/msvc-ninja-multi -s:h build_type=Release -s:b build_type=Release -s:h compiler.runtime_type=Release -s:b compiler.runtime_type=Release --build=missing
```

配置一次：

```powershell
cmake --preset msvc-ninja-multi
```

分别构建：

```powershell
cmake --build --preset msvc-ninja-multi-debug
cmake --build --preset msvc-ninja-multi-release
```

### clang-cl + Ninja Multi-Config

安装 Debug 和 Release 依赖：

```powershell
conan install . -of build/clang-cl-ninja-multi -pr:h conan/profiles/clang-cl-ninja-multi -pr:b conan/profiles/clang-cl-ninja-multi -s:h build_type=Debug -s:b build_type=Debug -s:h compiler.runtime_type=Debug -s:b compiler.runtime_type=Debug --build=missing
conan install . -of build/clang-cl-ninja-multi -pr:h conan/profiles/clang-cl-ninja-multi -pr:b conan/profiles/clang-cl-ninja-multi -s:h build_type=Release -s:b build_type=Release -s:h compiler.runtime_type=Release -s:b compiler.runtime_type=Release --build=missing
```

配置一次：

```powershell
cmake --preset clang-cl-ninja-multi
```

分别构建：

```powershell
cmake --build --preset clang-cl-ninja-multi-debug
cmake --build --preset clang-cl-ninja-multi-release
```

### MSVC + Visual Studio 18 2026

安装 Debug 和 Release 依赖：

```powershell
conan install . -of build/msvc-vs2026 -pr:h conan/profiles/msvc-vs2026 -pr:b conan/profiles/msvc-vs2026 -s:h build_type=Debug -s:b build_type=Debug -s:h compiler.runtime_type=Debug -s:b compiler.runtime_type=Debug --build=missing
conan install . -of build/msvc-vs2026 -pr:h conan/profiles/msvc-vs2026 -pr:b conan/profiles/msvc-vs2026 -s:h build_type=Release -s:b build_type=Release -s:h compiler.runtime_type=Release -s:b compiler.runtime_type=Release --build=missing
```

配置一次：

```powershell
cmake --preset msvc-vs2026
```

分别构建：

```powershell
cmake --build --preset msvc-vs2026-debug
cmake --build --preset msvc-vs2026-release
```

也可以直接打开生成的 Visual Studio solution：

```text
build/msvc-vs2026/OpenGLLab.sln
```

## 运行示例

构建完成后运行对应 preset 目录下的可执行文件。单配置生成器示例：

```powershell
.\build\mingw-gcc-debug\apps\01_getting_started\01_hello_window\01_getting_started__01_hello_window.exe
.\build\mingw-gcc-debug\apps\01_getting_started\02_hello_triangle\01_getting_started__02_hello_triangle.exe
.\build\mingw-gcc-debug\apps\01_getting_started\03_shaders\01_getting_started__03_shaders.exe
.\build\mingw-gcc-debug\apps\01_getting_started\04_textures\01_getting_started__04_textures.exe
.\build\mingw-gcc-debug\apps\01_getting_started\05_transformations\01_getting_started__05_transformations.exe
.\build\mingw-gcc-debug\apps\01_getting_started\06_coordinate_systems\01_getting_started__06_coordinate_systems.exe
.\build\mingw-gcc-debug\apps\01_getting_started\07_camera\01_getting_started__07_camera.exe
.\build\mingw-gcc-debug\apps\02_lighting\01_colors\02_lighting__01_colors.exe
.\build\mingw-gcc-debug\apps\02_lighting\02_basic_lighting\02_lighting__02_basic_lighting.exe
.\build\mingw-gcc-debug\apps\02_lighting\03_materials\02_lighting__03_materials.exe
.\build\mingw-gcc-debug\apps\02_lighting\04_lighting_maps\02_lighting__04_lighting_maps.exe
.\build\mingw-gcc-debug\apps\02_lighting\05_light_casters\02_lighting__05_light_casters.exe
.\build\mingw-gcc-debug\apps\02_lighting\06_multiple_lights\02_lighting__06_multiple_lights.exe
.\build\mingw-gcc-debug\apps\03_model_loading\01_assimp\03_model_loading__01_assimp.exe
.\build\mingw-gcc-debug\apps\03_model_loading\02_mesh\03_model_loading__02_mesh.exe
.\build\mingw-gcc-debug\apps\03_model_loading\03_model\03_model_loading__03_model.exe
```

多配置生成器通常会在目标目录下多一层配置名，例如 `Debug` 或 `Release`。以 Ninja Multi-Config 为例：

```powershell
.\build\msvc-ninja-multi\apps\01_getting_started\01_hello_window\Debug\01_getting_started__01_hello_window.exe
.\build\msvc-ninja-multi\apps\01_getting_started\02_hello_triangle\Debug\01_getting_started__02_hello_triangle.exe
.\build\msvc-ninja-multi\apps\01_getting_started\03_shaders\Debug\01_getting_started__03_shaders.exe
.\build\msvc-ninja-multi\apps\01_getting_started\04_textures\Debug\01_getting_started__04_textures.exe
.\build\msvc-ninja-multi\apps\01_getting_started\05_transformations\Debug\01_getting_started__05_transformations.exe
.\build\msvc-ninja-multi\apps\01_getting_started\06_coordinate_systems\Debug\01_getting_started__06_coordinate_systems.exe
.\build\msvc-ninja-multi\apps\01_getting_started\07_camera\Debug\01_getting_started__07_camera.exe
.\build\msvc-ninja-multi\apps\02_lighting\01_colors\Debug\02_lighting__01_colors.exe
.\build\msvc-ninja-multi\apps\02_lighting\02_basic_lighting\Debug\02_lighting__02_basic_lighting.exe
.\build\msvc-ninja-multi\apps\02_lighting\03_materials\Debug\02_lighting__03_materials.exe
.\build\msvc-ninja-multi\apps\02_lighting\04_lighting_maps\Debug\02_lighting__04_lighting_maps.exe
.\build\msvc-ninja-multi\apps\02_lighting\05_light_casters\Debug\02_lighting__05_light_casters.exe
.\build\msvc-ninja-multi\apps\02_lighting\06_multiple_lights\Debug\02_lighting__06_multiple_lights.exe
.\build\msvc-ninja-multi\apps\03_model_loading\01_assimp\Debug\03_model_loading__01_assimp.exe
.\build\msvc-ninja-multi\apps\03_model_loading\02_mesh\Debug\03_model_loading__02_mesh.exe
.\build\msvc-ninja-multi\apps\03_model_loading\03_model\Debug\03_model_loading__03_model.exe
```

窗口打开后，按 `Esc` 退出。摄像机示例会捕获鼠标光标，使用 `W/A/S/D` 移动、鼠标移动调整视角、滚轮调整 FOV。纹理相关示例会从源码树的 `assets/textures/` 加载图片。如果移动仓库目录，请重新 configure/build，让 `OPENGL_LAB_ASSET_ROOT` 更新为新的路径。

模型加载章的[三个示例](03_model_loading/README.md#窗口对照)共有 7 页，按空格切换。`01_assimp` 比较法线和 UV，`02_mesh` 比较不同贴图组合，`03_model` 比较背包和舞台的光照。控制台分别打印场景统计、网格与贴图数量、文件上传与缓存命中及回退次数。两个导入示例使用 `assets/models/` 下的资源。

光照章的[六个示例](02_lighting/README.md#窗口对照)共有 22 页左右对照。按空格翻页，窗口标题依次列出左右两侧的效果。投光物和多光源用 WASD 移动，方向键转向，R 复位。后三例读取 `assets/textures/lighting/` 下的贴图。

入门章的三角形、着色器、变换、坐标系统和摄像机示例均用空格循环切换案例。在变换示例中按 `T` 可在控制台查看点的平移结果。纹理示例按 `1`–`5` 选择教学类别，按空格切换组内画面。窗口标题显示当前案例及左右对照的顺序。文件着色器目标可将 `.vs` 或 `.fs` 拖入窗口，详见[着色器示例](01_getting_started/05_shaders.md#本仓库示例)。

注意从 MSYS2 Git Bash 运行时，Git 自带的 `mingw64/bin` 可能排在 `ucrt64/bin` 之前，导致 exe 加载到不匹配的 `libstdc++-6.dll`/`libgcc_s_seh-1.dll` 而立即退出（退出码 127）。此时把 `ucrt64/bin` 提到 PATH 最前，或改用 PowerShell/CMD 运行。

## 高级 OpenGL 示例

`apps/04_advanced_opengl/` 的 11 个独立目标沿用上述全部构建 preset，使用已有的 GLAD、GLFW、GLM，以及透明贴图/模型示例需要的 stb_image 和 Assimp，无需新增 Conan 包。完整教程与上游覆盖记录见[高级 OpenGL 索引](04_advanced_opengl/README.md)和[覆盖清单](04_advanced_opengl/coverage.md)。

| 示例目录 | 目标名称 | 空格切换 |
| --- | --- | --- |
| `01_depth_testing` | `04_advanced_opengl__01_depth_testing` | 深度比较 / 写掩码 / 深度可视化 / 共面与分离 |
| `02_stencil_testing` | `04_advanced_opengl__02_stencil_testing` | 空心矩形模板 / 双箱轮廓 / 合并与逐个描边 |
| `03_blending` | `04_advanced_opengl__03_blending` | 草叶丢弃 / 玻璃深度写入 / 玻璃排序 |
| `04_face_culling` | `04_advanced_opengl__04_face_culling` | 正面定义 / 剔除目标与正反面着色 / 箱内视角 |
| `05_framebuffers` | `04_advanced_opengl__05_framebuffers` | 直接绘制与回贴 / 线框 / 反相 / 两种灰度 / 锐化 / 模糊 / 边缘检测 |
| `06_cubemaps` | `04_advanced_opengl__06_cubemaps` | 观察平移 / 天空盒先画与后画 / 箱子反射与折射 / 模型反射与折射 |
| `07_advanced_data` | `04_advanced_opengl__07_advanced_data` | 交错与分块布局，右边依次为范围映射 / 整体映射，按 C 换色 |
| `08_advanced_glsl` | `04_advanced_opengl__08_advanced_glsl` | 点大小与顶点编号 / 窗口坐标 / 正反面纹理 / 深度输出 / 四程序共享 UBO |
| `09_geometry_shader` | `04_advanced_opengl__09_geometry_shader` | 直绘与点传递 / 水平线 / 绿房子 / 彩色房子 / 雪顶 / 模型爆破 / 法线叠加 |
| `10_instancing` | `04_advanced_opengl__10_instancing` | 普通绘制与 uniform 数组 / 实例属性 / 按编号缩放 / 1000 块岩石两种提交 / 1000 与 100000 个实例 |
| `11_anti_aliasing` | `04_advanced_opengl__11_anti_aliasing` | 窗口 MSAA 开关 / 离屏单采样与多采样 / 两种解析 / 灰度 / 局部放大 |

本章 11 个示例都在同一窗口左右对照，按空格逐页循环。三维场景按 `R` 复位相机和视野，07 按 `C` 更新两侧顶点颜色。详见[窗口对照](04_advanced_opengl/README.md#窗口对照)。

三维示例使用 `W/A/S/D` 移动、鼠标转向、滚轮改变 FOV；`07_advanced_data` 为固定二维视图，不捕获鼠标。09 的第 6、7 页和 10 的第 4、5 页可移动相机，其余页为固定二维画面。全部支持 `Esc` 退出。格纹由程序生成；03 读取草/玻璃 PNG，06 读取六张天空盒 JPG 及场景模型，09 读取木箱 OBJ/贴图，10 读取自制行星/岩石 OBJ。路径由 `OPENGL_LAB_ASSET_ROOT` 定位，来源见[资源记录](../assets/chapter04_resources.md)。

例如，在已安装依赖后构建并运行帧缓冲示例：

```powershell
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug --target 04_advanced_opengl__05_framebuffers
.\build\mingw-gcc-debug\apps\04_advanced_opengl\05_framebuffers\04_advanced_opengl__05_framebuffers.exe
```

多配置目录仍在目标目录下增加配置层，例如：

```powershell
.\build\msvc-ninja-multi\apps\04_advanced_opengl\05_framebuffers\Debug\04_advanced_opengl__05_framebuffers.exe
```

全部从第 1 页开始。按空格依表中的顺序循环切换。

GLFW/GLAD 初始化、着色器编译链接、必需 uniform、缓冲映射、FBO 完整性或帧内 OpenGL 错误会报告失败并返回非零退出码。离屏 MSAA 会打印请求的采样数，并检查帧缓冲附件是否完整。

## 高级光照示例

第 05 章沿用相同 preset 与依赖，共 10 个独立目标，共 63 页左右对照。完整教程与上游对应见[章节索引](05_advanced_lighting/README.md)和[覆盖清单](05_advanced_lighting/coverage.md)。GLSL 仍内嵌，资源从编译时 `OPENGL_LAB_ASSET_ROOT` 解析，不依赖启动目录。

| 示例目录 | 目标名称 | 对照页数与主要观察项 |
| --- | --- | --- |
| `01_advanced_lighting` | `05_advanced_lighting__01_advanced_lighting` | 4 页，Phong 与 Blinn-Phong 的低指数和高指数对照 |
| `02_gamma_correction` | `05_advanced_lighting__02_gamma_correction` | 6 页，未校正与校正、输入解码、输出编码、重复编码与衰减 |
| `03_shadow_mapping` | `05_advanced_lighting__03_shadow_mapping` | 11 页，偏移、正面剔除、环绕、远平面、PCF 与投影深度 |
| `04_point_shadows` | `05_advanced_lighting__04_point_shadows` | 6 页，径向距离、采样方向、半径与逐面六遍/分层绘制 |
| `05_normal_mapping` | `05_advanced_lighting__05_normal_mapping` | 5 页，正面与旋转平面、两种光照空间、Assimp 模型 |
| `06_parallax_mapping` | `05_advanced_lighting__06_parallax_mapping` | 6 页，基本偏移、偏移限制、边界、分层与两种材质的 POM |
| `07_hdr` | `05_advanced_lighting__07_hdr` | 5 页，定点与浮点存储、直通、色调映射和曝光 |
| `08_bloom` | `05_advanced_lighting__08_bloom` | 5 页，亮区提取、水平和垂直模糊、合成与曝光 |
| `09_deferred_shading` | `05_advanced_lighting__09_deferred_shading` | 8 页，G 缓冲、32 灯、正向标记、深度复制、半径测试与球形光体积 |
| `10_ssao` | `05_advanced_lighting__10_ssao` | 7 页，环境遮蔽开关、深度与法线、采样核旋转、范围权重、模糊、半径与强度 |

```powershell
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug --target 05_advanced_lighting__10_ssao
.\build\mingw-gcc-debug\apps\05_advanced_lighting\10_ssao\05_advanced_lighting__10_ssao.exe
```

所有示例 Esc 退出，WASD/鼠标控制相机，滚轮缩放 FOV。全部示例按空格从第 1 页循环翻页，按 `R` 复位相机和视野，见[窗口对照](05_advanced_lighting/README.md#窗口对照)。05_normal_mapping 按 L 启停光源移动，第 2–4 页按 G 切换地面、T 启停墙面旋转。06_parallax_mapping 的 Q/E 减少/增加深度尺度，范围为 0–0.25。两例按 R 也会恢复演示参数。07_hdr 和 08_bloom 按住 Q/E 调基准曝光（0.05–10），R 恢复为 1。07_hdr 第 2 页不用曝光，按 P 切换左侧直通与截断，R 关闭直通。10_ssao 按 K 切换 64 和 16 个样本，按 R 恢复 64 个样本。多配置生成器运行路径在目标目录下增加 `Debug/Release` 层。

02_gamma_correction 使用明确的 GL_SRGB8_ALPHA8 离屏附件演示硬件输出编码，随后关闭 sRGB 转换并复制编码值到窗口；不假设默认后缓冲响应 GLFW sRGB 请求。09_deferred_shading 在同尺寸、同 D24S8 格式的两个自建目标之间复制深度，再画正向光源标记，最后统一输出。所有需要可变尺寸附件的目标按帧缓冲物理像素更新，最小化时暂停绘制。

05_normal_mapping、09_deferred_shading 与 10_ssao 使用已有 Assimp 包；所有例子复用 stb_image。新增材质资源与切线/图片方向约定见[资源记录](../assets/chapter05_resources.md)。程序会报告着色器、资源加载、帧缓冲与 OpenGL 错误。

## PBR 示例

第 06 章包含 4 篇教程与 3 个独立目标；理论篇没有独立可执行程序。沿用既有 preset 和 Conan 依赖，GLSL 内嵌在各例 main.cpp，helper 逐例复制。完整内容、页码与验证边界见 [PBR 索引](06_pbr/README.md)及[覆盖清单](06_pbr/coverage.md)。

| 示例目录 | 目标名称 | 页数与主要观察项 |
| --- | --- | --- |
| `02_lighting` | `06_pbr__02_lighting` | 5 页左右对照：输出变换、环境项、金属度、粗糙度、锈铁法线 |
| `03_diffuse_irradiance` | `06_pbr__03_diffuse_irradiance` | 5 页左右对照：HDR 全景与环境立方体、E/π 背景、菲涅尔权重、加入间接光或直接光 |
| `04_specular_ibl` | `06_pbr__04_specular_ibl` | 12 页左右对照：GGX 五级预过滤、接缝与源 mip、BRDF LUT、光照组合、五材质和模型的双环境对比 |

```powershell
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug --target 06_pbr__02_lighting 06_pbr__03_diffuse_irradiance 06_pbr__04_specular_ibl
.\build\mingw-gcc-debug\apps\06_pbr\04_specular_ibl\06_pbr__04_specular_ibl.exe
```

Esc 退出，WASD 和鼠标控制相机，滚轮改变 FOV。三例都从第 1 页开始，空格循环翻页，R 恢复相机和 FOV 并保留当前页。03 第 1 页左侧全景图固定，右侧可从外部观察立方体。04 第 1–4 页面向立方体的面交界，平移不改变天空盒。第 3 页仅在绘制左侧时关闭无缝过滤。第 6 页固定显示查找表及其白色环境响应。多配置生成器在目标目录下增加 `Debug/Release` 层。

03、04 在启动时计算环境 cubemap 和 E/π 卷积，04 为两张环境图分别预过滤，并为阁楼另算一份只读源图第 0 级的结果，两张环境图共用 BRDF LUT，第一帧前可能需要等待。512² 环境普通 mip 与 128² 五层 GGX 输出有不同用途；32² 漫反射纹理存 E/π，LUT 使用 512² RG16F。除 02 第 1 页左侧、04 第 4 页右侧差值和第 6 页查找表演示外，颜色在 shader 合成后统一做 Reinhard 与近似输出编码，关闭 `GL_FRAMEBUFFER_SRGB` 避免重复编码。

资源由 `OPENGL_LAB_ASSET_ROOT` 定位。五套材质共 25 张图片、两张 HDR 和自制模型来源见[资源记录](../assets/chapter06_resources.md)；原始材质保留上游分辨率，镜面程序同时加载五套材质。04 使用已有 Assimp 导入多部件模型，按 MTL 名称映射到明确材质集合，不假定 OBJ/MTL 自带统一 PBR 语义。帧缓冲不完整、必需 uniform 缺失、着色器或资源加载错误都会报告失败。最小化时暂停绘制，恢复后按实际帧缓冲尺寸设置视口。

## 实战示例

工程新增 `freetype/2.14.3`。旧的构建目录需要重新生成 Conan 依赖文件。以 MinGW GCC Debug 为例，在仓库根目录执行以下命令。

```powershell
conan install . -of build/mingw-gcc-debug -pr:h conan/profiles/mingw-gcc -pr:b conan/profiles/mingw-gcc -s build_type=Debug --build=missing
cmake --preset mingw-gcc-debug
```

[文本渲染](07_in_practice/02_text_rendering.md)通过 `Freetype::Freetype` 链接 FreeType，读取[仓库内的 Lato](../assets/fonts/lato/README.md)。只使用 TrueType 轮廓，关闭此包的 PNG、zlib、bzip2 和 Brotli 选项。按空格切换图集、基线对照和两行文本，第 3 页按 B 切换混合，Esc 退出。

```powershell
cmake --build --preset mingw-gcc-debug --target 07_in_practice__02_text_rendering
.\build\mingw-gcc-debug\apps\07_in_practice\02_text_rendering\07_in_practice__02_text_rendering.exe
```

[调试](07_in_practice/01_debugging.md)沿用已有依赖。配置后在终端执行以下命令。

```powershell
cmake --build --preset mingw-gcc-debug --target 07_in_practice__01_debugging
.\build\mingw-gcc-debug\apps\07_in_practice\01_debugging\07_in_practice__01_debugging.exe
```

保留终端观察日志。按 D 重放错误，C 有意编译一段无效的 GLSL，两者都保留正在绘制的程序。M 切换可用路径，F 切换消息过滤。没有调试输出扩展也可以使用错误轮询和三页画面。空格翻页，R 切换观察方向，Esc 退出。详见[窗口操作](07_in_practice/README.md#窗口操作)。

[准备工作](07_in_practice/04_setting_up.md)复用已有依赖和入门章的木箱纹理。`OPENGL_LAB_SHADER_DIR` 指向示例目录，`OPENGL_LAB_ASSET_ROOT` 指向仓库资源目录。运行时要保留两个着色器文件和纹理。第 1 页只清屏，按空格切换资源预览，A、D 移动，R 复位，Esc 退出。

```powershell
cmake --build --preset mingw-gcc-debug --target 07_in_practice__04_setting_up
.\build\mingw-gcc-debug\apps\07_in_practice\04_setting_up\07_in_practice__04_setting_up.exe
```

[渲染精灵](07_in_practice/05_rendering_sprites.md)沿用上一例的资源路径约定，读取示例目录内的 `sprite.vs`、`sprite.fs` 和[本节的 RGBA 纹理](../assets/textures/in_practice/awesomeface.png)。按空格切换原例、旋转支点和颜色对照。第 2 页按 A、D 调角度，R 复位。Esc 退出。

```powershell
cmake --build --preset mingw-gcc-debug --target 07_in_practice__05_rendering_sprites
.\build\mingw-gcc-debug\apps\07_in_practice\05_rendering_sprites\07_in_practice__05_rendering_sprites.exe
```

[关卡](07_in_practice/06_levels.md)读取示例目录内的 `sprite.vs`、`sprite.fs`、[关卡文件](../assets/levels/)与[实战纹理](../assets/textures/in_practice/)。按 1–5 选页或空格翻页，前四页用 P 切换挡板状态，按住 A、D 左右移动。X、C 移除一块或全部可破坏砖，R 重读当前关卡，Esc 退出。

```powershell
cmake --build --preset mingw-gcc-debug --target 07_in_practice__06_levels
.\build\mingw-gcc-debug\apps\07_in_practice\06_levels\07_in_practice__06_levels.exe
```

[球](07_in_practice/07_ball.md)加载示例目录内的 `sprite.vs`、`sprite.fs`，复用关卡文件和[球纹理](../assets/textures/in_practice/awesomeface.png)。按 A、D 移动挡板，空格发射。贴板时按 F 切换方向，飞行时按 P 暂停或继续。R 复位，1–4 选布局，Esc 退出。

```powershell
cmake --build --preset mingw-gcc-debug --target 07_in_practice__07_ball
.\build\mingw-gcc-debug\apps\07_in_practice\07_ball\07_in_practice__07_ball.exe
```

[碰撞检测](07_in_practice/08_collision_detection.md)加载本例目录内的 `sprite.vs`、`sprite.fs`，与上一节共用纹理和关卡文件。1–4 选布局，A/D 移动，F 切换发射方向，空格发射，P 暂停或继续。按 C 循环查看砖角间隙、相切、重叠并返回，R 复位，Esc 退出。

```powershell
cmake --build --preset mingw-gcc-debug --target 07_in_practice__08_collision_detection
.\build\mingw-gcc-debug\apps\07_in_practice\08_collision_detection\07_in_practice__08_collision_detection.exe
```

[碰撞处理](07_in_practice/09_collision_resolution.md)从示例目录加载 `sprite.vs`、`sprite.fs`，复用关卡文件和实战纹理。1–4 选择完整模式的布局，A/D 移动，F 切换发射方向，空格发射。B 切换仅处理砖块的模式，C 切换粘板对照，空格播放对照。P 暂停或继续，N 单步，R 复位，Esc 退出。

```powershell
cmake --build --preset mingw-gcc-debug --target 07_in_practice__09_collision_resolution
.\build\mingw-gcc-debug\apps\07_in_practice\09_collision_resolution\07_in_practice__09_collision_resolution.exe
```

[粒子](07_in_practice/10_particles.md)从示例目录加载 `sprite.vs`、`sprite.fs`、`particle.vs` 和 `particle.fs`，使用 `assets/textures/in_practice/glow.png`。1–4 选布局，A/D 移动，贴板时 F 换向，空格发射。P 暂停或继续，N 单步，B 切换混合方式，T 隐藏或显示拖尾，R 复位，Esc 退出。

[后期处理](07_in_practice/11_postprocessing.md)从示例目录加载精灵、粒子以及 `postprocessing.vs`、`postprocessing.fs` 三对着色器。沿用粒子示例的发射、移动和暂停操作。S 预览晃动，C 反色倒转，H 混沌，I 从第二份布局发射并在撞击时暂停，N 单步。R 复位并关闭预览，Esc 退出。

[道具](07_in_practice/12_powerups.md)从示例目录加载精灵、粒子和后期处理三对着色器，另读 `assets/textures/in_practice/powerups/` 下六张灰度纹理。A/D 移动，贴板时 F 换向、空格发射、V 竖直发射。1–6 指定掉落，G 展示全部，L 换布局。P 暂停或继续，N 单步，R 复位，Esc 退出。

[音效](07_in_practice/13_audio.md)沿用道具示例的资源和操作。目标使用 Windows 10 及以上系统的 Media Foundation 和 XAudio2 2.9，需有相应的系统媒体组件及开发头文件、导入库。MinGW 链接 `xaudio2_9`，MSVC 工具链链接 `xaudio2`，两者都链接 `mfplat`、`mfreadwrite`、`mfuuid` 和 `ole32`。无需新增 Conan 包或安装 irrKlang。编译时通过 `OPENGL_LAB_ASSET_ROOT` 定位 [MP3 和 WAV 文件](img/07/README.md#13-音效)。M 暂停或继续背景音乐，7、8、9、0 试听，Esc 退出。

```powershell
cmake --build --preset mingw-gcc-debug --target 07_in_practice__13_audio
.\build\mingw-gcc-debug\apps\07_in_practice\13_audio\07_in_practice__13_audio.exe
```

[渲染文本](07_in_practice/14_render_text.md)沿用上一例的 Windows 音频组件和三对着色器，在自己的示例目录中另读 `text.vs`、`text.fs`。复用 FreeType 和 [Lato](../assets/fonts/lato/README.md)。如果本地构建目录仍使用旧的 Assimp 配置，请按对应预设重跑 `conan install`，当前配置关闭了 3MF 导出器。启动后用 W/S 选关，Enter 开始，空格发射。按 K 再按 V 可验证胜利提示，Enter 返回菜单，Esc 退出。

```powershell
cmake --build --preset mingw-gcc-debug --target 07_in_practice__14_render_text
.\build\mingw-gcc-debug\apps\07_in_practice\14_render_text\07_in_practice__14_render_text.exe
```
