# 光照教程（02 章）

本章对应 [LearnOpenGL](https://learnopengl.com/) 的 Lighting 部分。从光源颜色和物体颜色出发，逐步加入材质、贴图和多种光源。

本章有 7 篇教程、6 个主示例，共 22 页左右对照。末篇《复习》没有独立程序。第 5–6 批已提交，详见[当前进度](coverage.md#当前进度)、[内容复审](coverage.md#第-20-批内容复审)、[Debug 回归](coverage.md#第-21-批统一回归)、[Release 回归](coverage.md#第-22-批-release-回归)和[待验收项](coverage.md#待验收项)。

正文以 [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/) 为底本，术语和案例结合英文原文、规范及本仓库实现核校。

- **修正**：修正译文中术语不准确、病句、笔误等表述问题，统一专业术语（如「渲染」而非「呈现」、Esc = 退出键）。
- **完善**：从局部到整体的视角补充讲解——每个关键概念先给"一句话核心"，再明确职责边界（OpenGL 规范 / GLFW / 显卡驱动 / 应用程序各自负责什么），配全景链路图说明概念在整个渲染管线中的位置，并用本仓库实际代码逐段讲解。

## 篇章列表

| 篇 | 教程 | 本仓库示例 | 核心内容 |
|---|---|---|---|
| 01 | [颜色](01_colors.md) | `apps/02_lighting/01_colors/` | 光源颜色 × 物体颜色、吸收-反射直觉、光源标记立方体 |
| 02 | [基础光照](02_basic_lighting.md) | `apps/02_lighting/02_basic_lighting/` | 冯氏光照模型、法线、法线矩阵、环境光、漫反射、镜面高光与反光度指数 |
| 03 | [材质](03_materials.md) | `apps/02_lighting/03_materials/` | Material/Light 结构体 uniform、光源强度、材质镜面响应与动态光色 |
| 04 | [光照贴图](04_lighting_maps.md) | `apps/02_lighting/04_lighting_maps/` | 漫反射、镜面、反转与彩色高光、自发光贴图 |
| 05 | [投光物](05_light_casters.md) | `apps/02_lighting/05_light_casters/` | 平行光、点光源距离衰减（二次多项式）、聚光灯锥角 |
| 06 | [多光源](06_multiple_lights.md) | `apps/02_lighting/06_multiple_lights/` | GLSL 光照函数组合、uniform 数组、六盏灯与四种场景氛围 |
| 07 | [复习](07_review.md) | — | 完整术语表、光照模型与数据流回顾 |

## 如何跟随学习

1. 按篇章顺序阅读；每篇末尾的"本章整体回顾"会串起本节在整个光照管线中的位置。
2. 第 01–06 篇有对应的仓库示例，在"本仓库示例"小节给出示例路径、构建与运行命令。
3. 构建与运行方式总览见 [`docs/build.md`](../build.md)（Conan 2 + CMake presets，默认 `mingw-gcc-debug`）。

运行示例（默认 MinGW GCC Debug）：

```powershell
conan install . -of build/mingw-gcc-debug -pr:h conan/profiles/mingw-gcc -pr:b conan/profiles/mingw-gcc -s build_type=Debug --build=missing
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug
.\build\mingw-gcc-debug\apps\02_lighting\01_colors\02_lighting__01_colors.exe
```

## 窗口对照

直接启动示例。六个示例都使用同一视角并排绘制两次，标题按从左到右的顺序列出当前效果。按 **空格** 切换到下一页，末页后回到第 1 页。按 **Esc** 退出。

| 示例 | 第 1 页 | 第 2 页 | 第 3 页 | 第 4 页 |
| --- | --- | --- | --- | --- |
| [颜色](01_colors.md) | 白光与绿光 | 白光与深橄榄绿光 | — | — |
| [基础光照](02_basic_lighting.md) | 环境光与加入漫反射 | 加入镜面高光前后 | 高光指数 8 与 128 | — |
| [材质](03_materials.md) | 单独减弱环境光 | 同时调整环境光和漫反射 | 镜面系数 0 与 0.5 | 白光与动态光色 |

| 示例 | 第 1 页 | 第 2 页 | 第 3 页 | 第 4 页 | 第 5 页 |
| --- | --- | --- | --- | --- | --- |
| [光照贴图](04_lighting_maps.md) | 常量与漫反射贴图 | 常量高光与镜面贴图 | 反转镜面强度 | 彩色镜面 | 自发光 |
| [投光物](05_light_casters.md) | 定向光与点光源 | 固定灯衰减 | 硬边与软边手电筒 | 环绕灯衰减 | — |
| [多光源](06_multiple_lights.md) | 加入四盏点光源 | 加入手电筒 | 沙漠与工厂 | 恐怖场景与实验室 | — |

投光物和多光源还可用 **WASD** 移动、**方向键** 转向，按 **R** 复位。后三例使用[光照贴图资源](../../assets/textures/lighting/README.md)。

## 章节主线

一条贯穿全章的递进线索：**光的颜色如何变成物体的颜色** →

```mermaid
flowchart LR
    A["01 颜色<br/>light × object"] --> B["02 法线<br/>明暗随朝向"]
    B --> C["03 材质<br/>参数化表面响应"]
    C --> D["04 贴图<br/>逐像素材质"]
    D --> E["05 投光物<br/>方向/衰减/锥角"]
    E --> F["06 多光源<br/>组合与叠加"]
```

下一章：[模型加载](../03_model_loading/01_assimp.md)（用 Assimp 把真实模型装进这套光照管线）。
