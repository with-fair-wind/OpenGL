# 模型加载教程（03 章）

本章对应 [LearnOpenGL](https://learnopengl.com/) 的 Model Loading 部分，依次学习场景导入、单个网格的绘制和多网格模型的加载。

本章有 3 篇教程、3 个主示例，共 7 页左右对照。[模型加载章验收记录](coverage.md#第-42-批模型加载章验收)列出窗口实测、资源副本实验和[待验收项](coverage.md#待验收项)。

正文以 [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/) 为底本，术语和案例结合英文原文、Assimp 与本仓库实现核校。

- **修正**：修正译文中术语不准确、病句、笔误等表述问题，统一专业术语（如「渲染」而非「呈现」、Esc = 退出键）。
- **完善**：从局部到整体的视角补充讲解——每个关键概念先给"一句话核心"，再明确职责边界（Assimp / OpenGL / 应用程序各自负责什么），配全景链路图说明概念在渲染管线中的位置，并用本仓库实际代码逐段讲解。

## 篇章列表

| 篇 | 教程 | 本仓库示例 | 核心内容 |
|---|---|---|---|
| 01 | [Assimp](01_assimp.md) | `apps/03_model_loading/01_assimp/` | aiScene/aiNode/aiMesh/aiMaterial 数据模型、后处理标志、节点树递归渲染 |
| 02 | [Mesh](02_mesh.md) | `apps/03_model_loading/02_mesh/` | 完整顶点复用、VAO 与 EBO 绑定、五张贴图按类型编号 |
| 03 | [Model](03_model.md) | `apps/03_model_loading/03_model/` | 递归加载多 mesh/多材质、节点变换、路径缓存、无贴图回退与光照对照 |

## 如何跟随学习

1. 按篇章顺序阅读；每篇末尾的"本章整体回顾"会串起本节在完整管线中的位置。
2. 每篇都有对应的仓库示例，在"本仓库示例"小节给出示例路径、构建与运行命令。
3. 构建与运行方式总览见 [`docs/build.md`](../build.md)（Conan 2 + CMake presets，默认 `mingw-gcc-debug`）。

运行示例（默认 MinGW GCC Debug）：

```powershell
conan install . -of build/mingw-gcc-debug -pr:h conan/profiles/mingw-gcc -pr:b conan/profiles/mingw-gcc -s build_type=Debug --build=missing
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug
.\build\mingw-gcc-debug\apps\03_model_loading\01_assimp\03_model_loading__01_assimp.exe
```

## 窗口对照

直接启动示例，按 **空格** 循环翻页，按 **Esc** 退出。三例均固定相机，窗口标题显示当前页和左右两侧的内容。

| 示例 | 页 | 左侧 | 右侧 |
| --- | --- | --- | --- |
| Assimp | 1 / 2 | 静止箱子的世界空间法线 | 同一箱子的 UV |
| Assimp | 2 / 2 | 自转时法线颜色随朝向改变 | UV 跟着箱子转动 |
| Mesh | 1 / 3 | 木箱和一张镜面贴图 | 沿 u 分区显示三张漫反射贴图 |
| Mesh | 2 / 3 | 同一基准材质 | 沿 v 分区显示两张镜面贴图 |
| Mesh | 3 / 3 | 两张贴图，箱子自转 | 同步自转，五张贴图一起参与取色 |
| Model | 1 / 2 | [自制背包](../../assets/models/trail_pack/README.md)的漫反射贴图 | 冷暖双光源和镜面高光 |
| Model | 2 / 2 | 舞台的漫反射贴图及纯色回退 | 环绕光源下的地面、箱子和八面体 |

`01_assimp` 和 `03_model` 从 `assets/models/` 加载模型。`02_mesh` 用手写顶点和 `assets/textures/` 中的图片，单独展示一个网格如何绑定多张贴图。

跟着示例排查问题时，可以从控制台开始。先在 [Assimp](01_assimp.md#上传与渲染遍历节点树) 确认场景里有三角形，再在 [Mesh](02_mesh.md#渲染) 区分纹理对象和采样器位置。最后用 [Model 的练习](03_model.md#练习)对照文件上传次数、缓存命中数和纯色回退数。

## 章节主线

一条贯穿全章的抽象阶梯：**从文件到可渲染对象** →

```mermaid
flowchart LR
    A["01 Assimp<br/>文件 → aiScene 数据模型"] --> B["02 Mesh<br/>一份几何 + 材质 = 一个对象"]
    B --> C["03 Model<br/>节点树 → Mesh 集合 + 贴图加载"]
```

本章依赖前两章的全部积累：顶点布局与 VAO/VBO/EBO（Getting Started）、Phong 光照 + 贴图材质（Lighting）。合流之后，入门三部曲闭环。

上一章：[光照](../02_lighting/README.md) · 下一章：[高级 OpenGL](../04_advanced_opengl/README.md)。
