# Getting Started 教程（01 章）

从 [LearnOpenGL](https://learnopengl.com/) 的 Getting Started 开始，先创建窗口，再把顶点、着色器、纹理和摄像机放进同一条渲染管线。

本章有 10 篇教程、7 个主示例，另有 1 个文件着色器教学目标和 3 个练习目标，共 11 个可执行目标。第 1–4 批已提交，详见[当前进度](coverage.md#当前进度)、[内容复审](coverage.md#第-20-批内容复审)、[Debug 回归](coverage.md#第-21-批统一回归)、[Release 回归](coverage.md#第-22-批-release-回归)和[待验收项](coverage.md#待验收项)。

教程以 [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/) 为底本，术语和案例结合英文原文、规范及本仓库实现核校。

- **修正**：修正译文中术语不准确（如"连接器"→"链接器"、"返回键"→"退出键"）、病句、笔误等表述问题，统一专业术语。
- **完善**：从局部到整体的视角补充讲解——每个关键概念先给"一句话核心"，再明确职责边界（OpenGL 规范 / GLFW / 显卡驱动 / 应用程序各自负责什么），配全景链路图说明概念在整个渲染管线中的位置，并用本仓库实际代码逐段讲解。

## 篇章列表

| 篇 | 教程 | 本仓库示例 | 核心内容 |
|---|---|---|---|
| 01 | [OpenGL](01_opengl.md) | — | OpenGL 是什么、规范/实现/驱动分层、状态机、对象模型 |
| 02 | [创建窗口](02_creating_a_window.md) | — | GLFW/GLAD 的作用与职责边界；本仓库用 Conan 2 管理依赖 |
| 03 | [你好，窗口](03_hello_window.md) | `apps/01_getting_started/01_hello_window/` | 窗口创建、GLAD 初始化、视口、渲染循环、双缓冲 |
| 04 | [你好，三角形](04_hello_triangle.md) | `apps/01_getting_started/02_hello_triangle/` | 顶点输入、VBO/VAO/EBO、着色器编译、链接、绘制 |
| 05 | [着色器](05_shaders.md) | `apps/01_getting_started/03_shaders/` | GLSL 语言、顶点/片元着色器、uniform、顶点属性插值、文件读取和练习 |
| 06 | [纹理](06_textures.md) | `apps/01_getting_started/04_textures/` | 纹理坐标/采样/环绕/过滤、stb_image 加载、纹理单元 |
| 07 | [变换](07_transformations.md) | `apps/01_getting_started/05_transformations/` | GLM 数学库、平移/旋转/缩放、模型矩阵、时间驱动动画 |
| 08 | [坐标系](08_coordinate_systems.md) | `apps/01_getting_started/06_coordinate_systems/` | 局部→世界→观察→裁剪→屏幕坐标管线、MVP 矩阵、深度测试 |
| 09 | [摄像机](09_camera.md) | `apps/01_getting_started/07_camera/` | 观察矩阵、欧拉角、第一人称相机、delta_time、鼠标/滚轮回调 |
| 10 | [复习](10_review.md) | — | 全章知识回顾与学习路线串联 |

## 如何跟随学习

1. 按篇章顺序阅读；每篇末尾的"本章整体回顾"会说明该章在整个管线中的位置。
2. 有对应示例的篇章（03–09）在"本仓库示例"小节给出示例路径、构建与运行命令。
3. 构建与运行方式总览见 [`docs/build.md`](../build.md)（Conan 2 + CMake presets，默认 `mingw-gcc-debug`）。

运行示例（默认 MinGW GCC Debug）：

```powershell
conan install . -of build/mingw-gcc-debug -pr:h conan/profiles/mingw-gcc -pr:b conan/profiles/mingw-gcc -s build_type=Debug --build=missing
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug
.\build\mingw-gcc-debug\apps\01_getting_started\03_shaders\01_getting_started__03_shaders.exe
```

## 窗口操作

直接启动主示例，按 **Esc** 退出。下面的编号是示例目录编号，第一列链接到相应教程的运行说明。

| 主示例 | 空格切换 | 其他操作 |
| --- | --- | --- |
| [01 窗口](03_hello_window.md#本仓库示例) | 黑色与彩色清屏 | 调整窗口尺寸观察视口 |
| [02 三角形](04_hello_triangle.md#本仓库示例) | 三角形、EBO 矩形、填充与线框对照 | — |
| [03 着色器](05_shaders.md#本仓库示例) | 顶点颜色插值与动态 uniform | 文件读取和练习另有独立程序 |
| [04 纹理](06_textures.md#本仓库示例) | 当前组内的案例 | 数字键 1–5 依次选择坐标、环绕、过滤、应用和纹理单元 |
| [05 变换](07_transformations.md#本仓库示例) | 组合变换、旋转与缩放、偏移后自转 | T 在控制台打印平移结果 |
| [06 坐标系统](08_coordinate_systems.md#本仓库示例) | 十个立方体、倾斜平面、关闭和开启深度测试的立方体 | — |
| [07 摄像机](09_camera.md#本仓库示例) | 自由观察、环绕、键盘固定步幅和按时间移动 | 默认用 WASD 移动、鼠标转向、滚轮改变视野。固定步幅模式下先轻点 W，高帧率时长按可能越过场景，按空格切换模式可复位 |

在 `03_shaders` 的构建目录下，运行 `01_getting_started__03_shaders_files`，可拖入单个 `.vs` 或 `.fs` 文件，也可以同时拖入一对顶点与片段着色器文件。三个练习目标是 `01_getting_started__03_shaders_exercise1`、`01_getting_started__03_shaders_exercise2` 和 `01_getting_started__03_shaders_exercise3`。

下一章从[颜色](../02_lighting/01_colors.md)开始。
