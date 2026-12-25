# 第 01 章上游覆盖与核验清单

## 当前进度

第 1–4 批已提交。10 篇教程有 112 项底本标题映射。7 个主示例之外，文件着色器与 3 个练习各有独立目标，共 11 个可执行目标。操作见[窗口操作](README.md#窗口操作)，从[认识 OpenGL](#01--opengl)查看逐节映射。

- **中文站发布稿**：[LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/) 的 10 篇「入门」文章。实际取得的页面与发布仓库 `LearnOpenGL-CN/learnopengl-cn.github.io` 的 `master` 分支提交 `31958b28800aa5236c0283f82bffd52b9abead39` 中 `01 Getting started/<编号与标题>/index.html` 逐字节一致。[发布快照](https://github.com/LearnOpenGL-CN/learnopengl-cn.github.io/tree/31958b28800aa5236c0283f82bffd52b9abead39/01%20Getting%20started)
- **中文 Markdown 源码**：沿用 `LearnOpenGL-CN/LearnOpenGL-CN` 的 `new-theme` 分支提交 `331560886468e28f28326429334fc48470f9c27b`。10 份文件均核对 Git blob，逐篇源文件路径见下文各节。小节映射同时保留源码层级和中文站发布稿的教学顺序。
- **技术依据**：[LearnOpenGL 英文原文](https://learnopengl.com/) · [OpenGL 3.3 Core](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) · [GLSL 3.30](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf) · [GLFW 3.4 指南](https://www.glfw.org/docs/3.4/) · [GLM 1.0.1 变换实现](https://github.com/g-truc/glm/blob/1.0.1/glm/ext/matrix_transform.inl) · [GLM 1.0.1 投影实现](https://github.com/g-truc/glm/blob/1.0.1/glm/ext/matrix_clip_space.inl) · [stb_image](https://github.com/nothings/stb/blob/master/stb_image.h)。

## 待验收项

- **[第 47 批全仓回归](../../README.md#第-47-批全仓回归与交付审查)**　11 个正式目标各配置采集 33 个状态。uniform、变换、坐标系统和相机环绕共 7 对画面在统一时钟后匹配。水平偏移练习的三角形只占右半幅，左半幅为背景。97 段摘录逐字匹配，另有 9 段独立示例或变体。
- **[第 40 批入门章验收](#第-40-批入门章验收)**　已提交（[`87fa131`](https://github.com/with-fair-wind/OpenGL/commit/87fa131385ee570fc748dfd39ad44c02b4740328)）。已复核本章 10 篇的案例与术语，检查 11 个目标的窗口画面和选定交互。译义、讲解深度与画面是否达到教学目标仍待人工确认。
- **[第 39 批全量回归](#第-39-批全量回归)**　已提交（[`a9cfe72`](https://github.com/with-fair-wind/OpenGL/commit/a9cfe72ea14194c4755561a9cce27f7dfb31c813)）。已核对本机两种配置的窗口和选定交互。画面语义和教程内容仍待人工验收。
- **[第 38 批源码与资源复审](#第-38-批源码与资源复审)**　已提交（[`aff1fe8`](https://github.com/with-fair-wind/OpenGL/commit/aff1fe8b04c2b28fd8c8d0ea967cd3cc9b7bf8ed)）。两套 MinGW GCC 配置均构建通过。[本批核对范围](../../README.md#第-38-批源码与资源核对范围)不含整章交互和画面验收。
- **[第 37 批内容复审](#第-37-批内容复审)**　已提交（[`7e6f07a`](https://github.com/with-fair-wind/OpenGL/commit/7e6f07a1496c9d0b53ca296eda92207ab21d902c)）。已核对底本结构、图序与源码摘录。正文、译注和案例适配仍待逐项人工验收。[构建核对](../../README.md#验证范围)覆盖 Debug 和 Release，本批未运行示例。
- **内容**　[第 20 批复审](#第-20-批内容复审)已提交（`6101fee`）。重点看裁剪和插值补充、九段独立示例与源码的界限。第 40 批已读到 Code::Blocks 和 Autotools 两份历史资料，未按旧环境重建。
- **实现**　[第 21 批 Debug](#第-21-批统一回归)（`ecd3a21`）与[第 22 批 Release](#第-22-批-release-回归)均覆盖 11 个目标。第 40 批补测正式窗口客户区。尚未人工核对最终桌面显示效果、从文件管理器手动拖放或在不同 DPI 的屏幕间切换。

## 第 40 批入门章验收

以第 39 批的 `a9cfe72` 为基准，沿用本章固定的中文底本与 112 项小节映射。复核 10 份底本文件的 Git 对象，57 处原图引用的文件内容与顺序一致。97 段源码摘录仍与示例逐字匹配，另有 9 段独立示例或变体。下表记录本次对照原文、示例与窗口画面时关注的内容。原教程练习仍按题目保留，只有《着色器》的三道练习各有独立目标。

| 篇目 | 教程核对与本机观察 |
| --- | --- |
| [01 OpenGL](01_opengl.md) | 对照规范、驱动、状态与对象的职责。对象结构是概念示意，无独立程序。 |
| [02 创建窗口](02_creating_a_window.md) | 核对 CMake 生成器和预设。Code::Blocks 资料用旧版 GLFW 头文件，Wouter Verhelst 的 Autotools 示例用 GLEW。保留两份资料并注明与本仓库的差异。 |
| [03 你好，窗口](03_hello_window.md) | 核对当前上下文、加载函数与视口的顺序，修正工具链文件的接入说明。按空格后，蓝灰色背景变黑。 |
| [04 你好，三角形](04_hello_triangle.md) | 修正阶段接口匹配条件及链接后的调用顺序。空格从橙色三角形切到实心矩形，最后的线框对照能看到两个三角形共用的对角线。 |
| [05 着色器](05_shaders.md#练习) | 主例切换顶点插值和 uniform 变色。三道练习依次观察蓝色顶点翻到下方、三角形右移 100 像素，以及位置插值后左下区域变黑。文件替换另测如下。 |
| [06 纹理](06_textures.md) | 走完五组共 11 个案例。检查砖墙与棋盘坐标、重复与镜像、边缘与边框、最近点与线性过滤、放大与缩小、mipmap、木箱着色、笑脸翻转和双纹理混合。 |
| [07 变换](07_transformations.md) | 观察组合变换、旋转 90° 后的半尺寸矩形与偏移位置的自转。按 T 的数值输出为 `(2, 1, 0)`。 |
| [08 坐标系统](08_coordinate_systems.md) | 核对十个立方体和倾斜平面。关闭深度测试时后画的远面可覆盖近面，打开后按深度遮挡。 |
| [09 摄像机](09_camera.md#缩放) | 依次切换键鼠、环绕、每帧定距与按时间移动。补充竖直视野角与正面投影高度的计算，并区分滚轮缩放与前进。 |
| [10 复习](10_review.md) | 对照词汇表与前文的坐标变换、缓冲对象和 uniform。循环为独立示例，无独立目标。 |

**正式窗口。** 在第 39 批两个构建目录分别增量构建 `apps/01_getting_started/all`，沿用 MinGW GCC Debug、Release 和警告即错误。每套配置均启动 11 个目标，通过 Windows 消息操作，在 400×300 客户区采集 42 个状态，再对每个目标采集 640×360 和 320×400 两种尺寸，恢复至 800×600 后按 Esc，全部以 0 退出。两套配置的 64 对客户区画面中有 53 对逐字节一致，其余 11 对涉及旋转、环绕或按时间移动，采集时未同步时钟。正文新增的三张练习图和两张视野角对照图均取自这次 Release 正式窗口，保留原始尺寸。

- **文件替换**　用 `WM_DROPFILES` 传入教程中的暗红色顶点着色器，中心像素为 RGB（128，0，0）。再传入缺少活动 uniform `brightness` 的片段着色器，程序报告失败并保留原画面。按 `triangle.fs`、`triangle.vs` 的顺序同时传入仓库文件，画面与启动时逐字节一致。
- **视野角与移动**　滚轮竖直输入 +15，视野角从 45° 减至 30°，中央立方体正面由 144×144 增至 224×224 像素。反向滚动后恢复原图。移动光标和按 W 均使视图变化，空格切换一轮后恢复初始画面。

**首帧视口。** 着色器主例、三个练习和变换示例改为查询帧缓冲的实际像素尺寸。上述五个目标及坐标系统、摄像机都在 GLAD 加载成功后注册尺寸回调。另用临时副本将初始窗口改为 512×320，在第一次交换缓冲前读取 `GL_VIEWPORT`，两种配置各 7 个目标均返回 `(0, 0, 512, 320)`。该检查只验证初始尺寸变化，未模拟跨屏 DPI 切换。

## 第 39 批全量回归

本章 11 个正式目标在 MinGW GCC Debug 和 Release 下均通过启动、缩放、恢复与 Esc 退出检查。每套配置记录 33 个状态，26 对客户区画面摘要一致。另有 7 对动态画面在临时副本中对齐时间后摘要一致。[构建、采集与对照方法](../../README.md#第-39-批回归方法与结果)

空窗口按空格后，中心像素由 RGB（25，36，46）变为黑色。核对三角形、两个矩形状态、着色器主例和四个附加目标。纹理用 1–5 切组，空格走完 11 个案例。变换、坐标系统与摄像机分别切换 3、4、4 种模式。

动态差异集中在 uniform 变色、两种旋转变换、十个立方体、开关深度测试的旋转立方体及相机环绕。本批未重测文件拖放、鼠标视角与滚轮。

## 第 38 批源码与资源复审

11 个目标中，[文件着色器](../../apps/01_getting_started/03_shaders/files/main.cpp)的目录宏指向 `03_shaders/files/`，默认的 `triangle.vs` 与 `triangle.fs` 编译、链接通过，活动 uniform 为 `brightness`。另有 21 段内嵌着色器编译通过。

`04_textures` 的木箱、笑脸和砖墙均为 512 × 512，笑脸带透明通道。4 × 4 的 `checker.ppm` 还用于变换、坐标系统和摄像机。四个文件均能解码。本次没有复测拖放替换。

## 第 37 批内容复审

本章 10 篇中文底本的 Git 对象与固定提交一致。按正文顺序核对 112 个标题及其层级，定位 54 个提示块。下表按引用次数统计与底本文件一致的图片（含普通链接）和逐字匹配本章示例文件的 C++、GLSL 代码块。各篇原有逐节映射和历史验证记录保留。

| 教程 | 底本标题 | 图片 | 源码摘录 | 复审要点与修订 |
| --- | ---: | ---: | ---: | --- |
| [01 认识 OpenGL](01_opengl.md) | 7 | 1 | 0 | 从规范、核心模式到状态与对象。对象结构体是概念示例。 |
| [02 创建窗口](02_creating_a_window.md) | 12 | 5 | 2 | 区分窗口库与函数加载器。手工构建和链接说明与仓库的 Conan 流程分开。 |
| [03 你好，窗口](03_hello_window.md) | 7 | 2 | 13 | 当前上下文、函数加载、帧缓冲像素尺寸和输入循环。 |
| [04 你好，三角形](04_hello_triangle.md) | 12 | 7 | 14 | 三角形到索引矩形。三题逐步改变绘制、顶点数组和程序。 |
| [05 着色器](05_shaders.md) | 10 | 3 | 16 | 输入输出、重组、uniform、文件加载和三题。区分可拖入的变体与默认文件。 |
| [06 纹理](06_textures.md) | 10 | 16 | 20 | 从环绕、过滤和 mipmap 到双纹理混合。四题保留局部放大与交互调权。 |
| [07 变换](07_transformations.md) | 23 | 10 | 5 | 补点乘正负、同形矩阵、单位矩阵逐行计算和二维缩放过程。保留变换次序与第二次绘制两题。 |
| [08 坐标系统](08_coordinate_systems.md) | 14 | 8 | 11 | 补视野角、裁剪边界和 Blender 正射视图读图方法。三题涉及投影、观察与逐物体变换。 |
| [09 摄像机](09_camera.md) | 15 | 5 | 16 | 补焦点译注和首次光标偏移算例。两题分别限制移动平面和手写观察矩阵。 |
| [10 复习](10_review.md) | 2 | 0 | 0 | 对照词汇表中的坐标空间、缓冲对象与 uniform。循环片段为独立示例。 |
| **合计** | **112** | **57** | **97** | |

与第 20 批的 53 处相比，本次还核对了 3 个 HTML `<img>` 引用（OpenGL 标志、矩阵乘法图、GLM 标志）和 1 个带标题的 Markdown 引用（`ndc.png`），共 57 处。这四幅图都已在本地正文中。

入门章另有 9 段独立示例、占位结构或练习变体，分布在 01、02、05、10 篇，未列入摘录。第 04–09 篇的底本练习依次为 3、3、4、2、3、2 题。光标回调的算例按本例 `0.10F` 的灵敏度计算，参见 [GLFW 3.4 输入指南](https://www.glfw.org/docs/3.4/input_guide.html#cursor_mode)。

## 第 22 批 Release 回归

[MinGW GCC Release](../../README.md#验证范围) 基于 `ecd3a21`。11 个正式目标均无参数启动，缩放再恢复，Esc 退出码均为 0，标准错误为空。用清屏与纹理示例验证了两块 96 DPI 屏幕间的窗口移动。以下画面和异常路径用临时副本核对，画面取自交换前的后缓冲。

清屏色从 RGB (25, 36, 46) 切到黑色再恢复。三角形、EBO 矩形、填充与线框对照、三色插值、动态绿色、三道练习和文件着色器都能复现。纹理五组分别走完 2、2、3、2、2 个案例。变换按 T 输出 `(2, 1, 0)`。坐标系统和摄像机各切换四种模式。

- **摄像机复测**　第三种模式每帧前进 0.05 个单位。临时副本记录到一次短按 W 移动了 27 步，画面中仍有立方体。继续按住时又移动了 2598 步，越过最远的立方体，只剩清屏色。切换到按时间移动的模式后恢复初始机位。这是固定步幅受帧率影响的教学案例。
- **着色器与纹理**　模拟 `WM_DROPFILES`，单文件替换成功。缺文件、编译失败、链接失败、uniform 不活跃、类型不符和重复阶段均保留原程序绘制的红色三角形，随后可换成绿色并成对恢复默认文件。缺启动着色器返回 1。04–07 的上传和 mip 链失败均返回 1，删除失败纹理并恢复解包对齐。05–07 也验证了缺图。

## 第 21 批统一回归

以 `6101fee` 和第 21 批修复为基准，使用 [Windows MinGW GCC Debug](../../README.md#验证范围) 与 GTX 1660。11 个目标均无参数启动，客户区从 800×600 缩至 649×503 后恢复，Esc 退出码均为 0，标准错误为空。

| 目标后缀 | 窗口操作与画面 |
|---|---|
| [`01_hello_window`](../../apps/01_getting_started/01_hello_window/main.cpp) | 清屏色与黑色互换，再按空格恢复。彩色帧中心 RGB 为 (25, 36, 46)。 |
| [`02_hello_triangle`](../../apps/01_getting_started/02_hello_triangle/main.cpp) | 三角形、索引矩形、填充与线框并排，循环回到三角形。 |
| [`03_shaders`](../../apps/01_getting_started/03_shaders/main.cpp) | 三色插值切到动态绿色，间隔取样确认绿色分量变化。 |
| [`03_shaders_exercise1`](../../apps/01_getting_started/03_shaders/exercise1.cpp) | 翻转 Y 后三角形尖端朝下，颜色随顶点翻转。 |
| [`03_shaders_exercise2`](../../apps/01_getting_started/03_shaders/exercise2.cpp) | 横移 0.5 后三角形移到右侧。 |
| [`03_shaders_exercise3`](../../apps/01_getting_started/03_shaders/exercise3.cpp) | 用位置分量着色，负值区域呈黑色，正 X、Y 方向分别出现红、绿。 |
| [`03_shaders_files`](../../apps/01_getting_started/03_shaders/files/main.cpp) | 默认渐变。单文件替换、成对恢复和异常回退见下文。 |
| [`04_textures`](../../apps/01_getting_started/04_textures/main.cpp) | 数字键 1–5 选组，空格逐组走完 2、2、3、2、2 个案例并回绕。核对边框、缩小、mipmap 和翻转。 |
| [`05_transformations`](../../apps/01_getting_started/05_transformations/main.cpp) | 三种变换循环，按 T 得到 `(2, 1, 0)`。 |
| [`06_coordinate_systems`](../../apps/01_getting_started/06_coordinate_systems/main.cpp) | 十个立方体、倾斜平面、深度测试关闭与开启。比较旋转时的遮挡。 |
| [`07_camera`](../../apps/01_getting_started/07_camera/main.cpp) | 四种模式循环。自由观察下 W、鼠标和滚轮分别改变画面，两种键盘模式下 W 均能移动。 |

- **文件着色器**　临时副本通过 Windows 的 `WM_DROPFILES` 消息进入 GLFW 文件回调。拖入教程中的 `solid_red.vs` 后中心 RGB 为 `(127, 0, 0)`。缺文件、编译错误、跨阶段同名 uniform 类型冲突导致链接失败、缺少活动 `brightness`、类型为 `vec3` 和重复顶点文件共六次失败，标题均提示保留原程序，整帧 RGB 与暗红色帧相同。之后单独换入绿色片段着色器成功，成对传回默认文件后恢复初始渐变。缺少启动文件时返回 1。
- **纹理上传**　04 的临时副本分别使 `glTexImage2D` 与 `glGenerateMipmap` 失败，返回 1，删除失败纹理并恢复解包对齐 4。05–07 原先未检查上传结果。本批补上错误检查、双通道格式和紧密行处理。三例分别模拟读图、上传和生成 mip 链失败，均报告路径并返回 1。后两种失败还验证了纹理删除及解包对齐恢复到预设的 8。

## 第 20 批内容复审

以[第 19 批](../../README.md#验证范围)提交 `f7ccb98` 为基准，按固定中文底本检查 10 篇的 112 项标题和媒体顺序。97 段源码摘录逐字匹配对应文件，53 处底本媒体引用的文件内容与固定版本一致。

| 教程 | 源码摘录 | 独立示例或变体 | 底本媒体引用 | 复审要点与修订 |
|---|---:|---:|---:|---|
| [01 认识 OpenGL](01_opengl.md) | 0 | 1 | 0 | 立即提交顶点与固定功能管线分开解释，保留兼容性说明和对象伪代码。 |
| [02 创建窗口](02_creating_a_window.md) | 2 | 1 | 5 | 核对 GLFW、GLAD、构建和链接步骤。函数地址查询是独立示意，实际初始化见下一篇。 |
| [03 你好，窗口](03_hello_window.md) | 13 | 0 | 2 | 核对当前上下文、帧缓冲尺寸回调、清屏和 Esc。初始化与退出摘录各自闭合。 |
| [04 你好，三角形](04_hello_triangle.md) | 14 | 0 | 6 | 核对 VAO、VBO、EBO 的绑定顺序、空格切换和三道练习。修复职责列表的加粗。 |
| [05 着色器](05_shaders.md) | 16 | 6 | 3 | 暗红色案例改为无参数启动后拖入 `solid_red.vs`，修正概念声明中的 `~shader_program()`，恢复三处源码排版。核对 uniform、插值与三题。 |
| [06 纹理](06_textures.md) | 20 | 0 | 16 | 区分纹理坐标与几何边界，核对环绕、过滤、mipmap、纹理单元和四道练习。 |
| [07 变换](07_transformations.md) | 5 | 0 | 8 | 补回行列与图像坐标的换序示例，注明从 1 开始编号。核对矩阵乘法顺序及两题。 |
| [08 坐标系统](08_coordinate_systems.md) | 11 | 0 | 8 | 恢复十个立方体位置数组的源码排版。核对齐次裁剪、透视除法、深度测试与三题。 |
| [09 摄像机](09_camera.md) | 16 | 0 | 5 | 分开摘录计时起点与帧间隔，补充输入焦点说明。核对环绕、步幅、鼠标、滚轮和两题。 |
| [10 复习](10_review.md) | 0 | 1 | 0 | 对照 26 个复习词条，循环仅作概念示例。下一节进入《颜色》。 |

单列的 9 段包括对象示例、入口查询、着色器结构、属性上限查询、两段向量示例、拖入窗口的顶点着色器变体、类声明示意和复习循环。5 段 C++ 补齐头文件与调用上下文后通过 MinGW GCC 的 `-fsyntax-only` 检查。另 4 段 GLSL 包括带占位符的模板、两段向量运算和暗红色变体，本批只检查语法意图及接口，未在窗口重载。

第 20 批只做文档和源码静态复审。下列运行与画面记录来自此前各批。

## 分批验证记录

| 批次 | 提交 | 已有验证 |
| --- | --- | --- |
| 1 | `6835f41` | 内嵌与文件着色器、动态 uniform、活动变量类型、编译和链接失败。拖放回调见后续窗口复验。 |
| 2 | `c80d52d` | 变换、坐标系统、摄像机的矩阵和深度状态。后续改为空格切换和 T 键输出。 |
| 3 | `37dfb0b` | 矩形、线框、纹理五组 11 个案例，逐页检查切换、纹理上传和 mip 生成失败。统一移除命令行入口。 |
| 4 | `117f79e` | 复核其余四篇，实测窗口、清屏、视口、主示例切换及退出。 |

## 历史记录

`606ca02` 是旧稿对照，`24e519b` 记录六章正文恢复。第 1、2 批的命令行和非法参数检查仅适用于当时版本。当前案例从窗口操作进入，各篇下方保留相应批次的验证证据。

### 六章正文修订 · `24e519b`

对照 `606ca02` 和从 `6835f411` 到 `117f79e` 的四次提交。保留当前示例、窗口操作、源码和图示，按中文站恢复准确的原句及案例过渡。下方旧审查标出的导语重复、编译与链接、顶点阶段、过滤操作和复习空格已处理。

| 本地教程与固定版原段 | 恢复或复核的讲解 | 技术纠错、代码适配与补充 |
| --- | --- | --- |
| [认识 OpenGL](01_opengl.md) · [底本 L24](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/01%20Getting%20started/01%20OpenGL.md?plain=1#L24) | 核心模式与立即模式的三段讲解，开发者需求、学习难度与选择 3.3 的理由 | 区分提交方式与固定功能管线，说明 3.0 至 3.2 的变化及被移除命令的错误行为。删除导语中重复的提问。 |
| [创建窗口](02_creating_a_window.md) · [底本 L17](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/01%20Getting%20started/02%20Creating%20a%20window.md?plain=1#L17) | 从窗口库、手工编译和链接到配置 GLAD | 区分头文件编译检查和需要程序入口的链接。GLFW 的其它客户端 API、Conan 与仓库构建流程另作补充。 |
| [你好，窗口](03_hello_window.md) · [底本 L60](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/01%20Getting%20started/03%20Hello%20Window.md?plain=1#L60) | 上下文、视口、渲染循环、输入和自定义清屏颜色 | 用 GLFW 的「当前上下文」，视口使用帧缓冲像素尺寸。保留窗口内的清屏对照与 Esc 操作。 |
| [你好，三角形](04_hello_triangle.md) · [底本 L409](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/01%20Getting%20started/04%20Hello%20Triangle.md?plain=1#L409) | 管线的两个部分、VAO 的引入、矩形重复顶点和索引绘制 | 顶点着色器是第一个可编程着色阶段，输出齐次裁剪坐标。另算索引所占字节，区分顶点数和总存储量。 |
| [着色器](05_shaders.md) · [底本 L136](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/01%20Getting%20started/05%20Shaders.md?plain=1#L136) | 从 uniform 与顶点属性的区别到逐顶点颜色、着色器类和文件读取 | 说明同一程序内声明匹配的 uniform 共享值及成功重新链接的影响。文件目标、拖入文件和接口检查按源码讲解。 |
| [纹理](06_textures.md) · [底本 L76](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/01%20Getting%20started/06%20Textures.md?plain=1#L76) | 纹理坐标、过滤、远近物体与多级渐远纹理、混合和练习 | 区分单点、双线性和跨级过滤。缩小对照按 3 再按一次空格。纹素覆盖、采样足迹和存储成本保留为补充。 |
| [变换](07_transformations.md) · [底本 L214](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/01%20Getting%20started/07%20Transformations.md?plain=1#L214) | 向量运算、矩阵乘法的行列推导和组合变换 | 区分代数定义与库的逐分量运算，说明矩阵尺寸、列向量的作用顺序和欧拉角奇异性。末例已是先旋转再位移，练习改为交换乘法顺序，比较中心轨迹。 |
| [坐标系统](08_coordinate_systems.md) · [底本 L40](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/01%20Getting%20started/08%20Coordinate%20Systems.md?plain=1#L40) | 由局部空间到世界空间的摆放例子、投影、平面到立方体 | 区分齐次裁剪、透视除法和视口变换。36 条顶点记录按本例非索引绘制计算。 |
| [摄像机](09_camera.md) · [底本 L147](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/01%20Getting%20started/09%20Camera.md?plain=1#L147) | 摄像机位置、观察矩阵、自由移动、时间差与缩放 | 帧时间以秒计，结合程序的输入和滚轮回调解释速度及视野。水平移动和手写观察矩阵的提示另列。 |
| [复习](10_review.md) · [底本 L13](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/01%20Getting%20started/10%20Review.md?plain=1#L13) | 章节收尾和原有 26 项词汇顺序 | 分开说明缓冲对象与 uniform 的用途，统一裁剪空间、NDC 和视口的定义。 |

**验证范围**　六章 45 篇的 455 个围栏块及 367 处媒体引用与修订前一致，本地链接和锚点可解析。按各章引用规则核对了 326 处源码摘录，另有 11 个独立概念或配置片段。本轮仅改文档，未重新构建或运行示例。

### 修订前复审记录 · 第 01 章重点

> **历史记录**　以下复审意见、本地行号和未改正文的篇数对应修订前的工作区。原段链接及依据保留供复查。正文处理结果见上表，当前范围见[待验收项](#待验收项)。

**10 篇均有正文修订，仍有待修段落。** 核心概念、主要案例、练习和既有工程说明有对应位置。立即模式段落已恢复底本的三段顺序，Uniform 也保留原有的提问、定义、声明和演示顺序。差异说明中的行号对应本次复审时的本地教程正文。

表中“中文底本”链接指向固定版 Markdown 对应源行。比较本地版本时只排除元数据表的「来源」和「原文」两行。与 `117f79e` 相比，六章有 23 篇改了正文，其余 22 篇分布在第 02、04、05、06 章。这 22 篇中，21 篇在「本仓库示例」之前的正文与 `606ca02` 相同，无示例节的按全文比较。《深度测试》另改了一处窗口操作指引。这些旧稿仍与中文底本有段落差异，不能按版本间无改动判定通过。

| 对应段落 | 与固定底本的差异及复审结论 | 依据 |
| --- | --- | --- |
| [认识 OpenGL](01_opengl.md)「核心模式与立即渲染模式」第 1–3 段、扩展及对象开头 · [中文底本 L26](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/01%20Getting%20started/01%20OpenGL.md?plain=1#L26) | 区分立即模式与固定功能、说明 3.0 弃用／3.1 移除／3.2 配置的改动成立。3.3 §E.2 直接规定被移除的函数如可调用会产生 `GL_INVALID_OPERATION`，并区分只移除了部分参数值的情况。扩展以当前上下文报告为准。对象开头将“实现都用 C 编写”修为 C 风格接口合理。对象工作流和学习动机均保留。**待修**　第 11、17 行重复引入“OpenGL 是什么”，底本只有一次。可保留首句，让第 17 行直接承接 API 的定义。 | [英文 OpenGL](https://learnopengl.com/Getting-started/OpenGL) · [OpenGL 3.3 Core §2.5、§6.1.6、附录 E.2](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) |
| [创建窗口](02_creating_a_window.md)「GLFW」开头、「构建 GLFW」与「配置 GLAD」末段 · [中文底本 L138](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/01%20Getting%20started/02%20Creating%20a%20window.md?plain=1#L138) | GLFW 支持多种客户端 API，保留对窗口、上下文和输入的解释有依据。Visual Studio 2019、x64、Debug 和旧生成器名称属于底本手工流程的条件，Conan 属项目补充。**待修**　第 196 行沿用底本的编译提示。从 Empty Project 加入 `glad.c` 和包含指令后便承诺编译无误。若执行完整生成且尚未添加应用入口，链接会失败。应区分单文件编译检查与构建可执行程序。单独编译只含这条指令的源文件可以检查头文件能否使用，不能证明库文件已正确链接。 | [英文 Creating a window](https://learnopengl.com/Getting-started/Creating-a-window) · [GLFW 3.4 构建指南](https://www.glfw.org/docs/3.4/compile_guide.html) · [GLAD 1（v0.1.36）](https://github.com/Dav1dde/glad/tree/v0.1.36) · [MSVC LNK1561](https://learn.microsoft.com/en-us/cpp/error-messages/tool-errors/linker-tools-error-lnk1561?view=msvc-170) |
| [你好，窗口](03_hello_window.md)「GLAD」「视口」「渲染循环」及「输入」 · [中文底本 L60](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/01%20Getting%20started/03%20Hello%20Window.md?plain=1#L60) | 按 GLFW 术语把英文原文的 main context 纠正为「当前上下文」。按帧缓冲像素尺寸设初始视口并在回调中更新，源码把注册放在 GLAD 成功之后。保留黑色窗口、清屏、处理输入及 Esc 退出的顺序。源码多一个深蓝灰和黑色的窗口内对照，因此保留自己的颜色说明。视口坐标例 `(-0.5,0.5) → (200,450)` 计算正确。 | [英文 Hello Window](https://learnopengl.com/Getting-started/Hello-Window) · [GLFW 上下文](https://www.glfw.org/docs/3.4/context_guide.html#context_current) · [GLFW 帧缓冲尺寸](https://www.glfw.org/docs/3.4/window_guide.html#window_fbsize) · [OpenGL 3.3 Core §2.13.1、§4.2.3](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) |
| [你好，三角形](04_hello_triangle.md)「图形渲染管线」第 1 段、着色器概览及 EBO 矩形 · [中文底本 L45](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/01%20Getting%20started/04%20Hello%20Triangle.md?plain=1#L45) | 装配与可选几何着色器的先后、裁剪生成新顶点、移除固定功能 alpha 测试、缓冲位置由实现决定均有依据。矩形以 4 个顶点和 6 个索引替换重复顶点沿用原教学目标。**待修**　第 71 行沿用底本的“第一个部分”和“另一种 3D 坐标”。应限定为第一个可编程着色阶段，顶点属性在此之前读取。本例写出的是四分量齐次裁剪坐标，需与第 95、103 行一致。第 154 行 VBO 过渡句「储存在VBO」也漏空格。 | [英文 Hello Triangle](https://learnopengl.com/Getting-started/Hello-Triangle) · [OpenGL 3.3 Core §2.8–2.9、§2.11–2.13、§2.19、附录 E.2](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) |
| [着色器](05_shaders.md)「数据类型」「输入与输出」「Uniform」「更多属性」 · [中文底本 L138](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/01%20Getting%20started/05%20Shaders.md?plain=1#L138) | 保留 3.30 下双精度保留字、阶段匹配、程序内同名 uniform 共享及成功重链接后重新查询位置与重新初始化值的修正。单一颜色到逐顶点颜色的过渡和两步示例均在。三角形颜色示例中三个顶点的 `w` 相同，默认透视校正插值与屏幕空间线性插值结果相同。尺子、近远端数值和条纹地面属于补充。位置和颜色交错的 24／12 字节与示例一致。第 46–56 行把属性上限明确为至少 16 个位置，给出查询前提及 mat4 占用四个位置的例子。第 160 行将“全局”限定到同一程序，有助于避免误解。两处均保留。 | [英文 Shaders](https://learnopengl.com/Getting-started/Shaders) · [GLSL 3.30 §3.6、§4.3.4–4.3.6、§4.3.9](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf) · [OpenGL 3.3 Core §2.8、§2.11、§3.5、§3.6.1](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) |
| [纹理](06_textures.md)「纹理环绕方式」「纹理过滤」「多级渐远纹理」「纹理单元」 · [中文底本 L107](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/01%20Getting%20started/06%20Textures.md?plain=1#L107) | 二维砖墙例、环绕/过滤及 mipmap 的故事、案例顺序保留。规范确实推荐方框过滤而不指定生成算法。LOD 基于坐标梯度，不按固定距离阈值。双线性最多涉及单级周围四个纹素，正方形二次幂的整链数据约多三分之一，带宽收益属于条件判断。**待修**　第 117 行“上一页过滤对照”指上一小节的第二个案例。应明确按 3 再按一次空格，观察右侧的缩小效果。仅按 3 时右侧演示线性放大。 | [英文 Textures](https://learnopengl.com/Getting-started/Textures) · [OpenGL 3.3 Core §3.8.8、§3.8.11–3.8.12、§3.8.14](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) |
| [变换](07_transformations.md)向量长度、矩阵相乘与「实践」导语 · [中文底本 L219](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/01%20Getting%20started/07%20Transformations.md?plain=1#L219) | 数学记号及应用提供矩阵的导语恢复合理，零向量和默认矩阵构造不能照抄旧译。GLM 的实际矩阵操作与仓库按键次序支持“右侧矩阵先作用”。向量与矩阵的算例沿用底本顺序，保留矩阵乘法一般不可交换的解释。 | [英文 Transformations](https://learnopengl.com/Getting-started/Transformations) · [GLM 1.0.1 变换实现](https://github.com/g-truc/glm/blob/1.0.1/glm/ext/matrix_transform.inl) · [OpenGL 3.3 Core §2.11.4](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) |
| [坐标系统](08_coordinate_systems.md)导语、概述与裁剪／投影 · [中文底本 L9](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/01%20Getting%20started/08%20Coordinate%20Systems.md?plain=1#L9) | 正文补回分空间运算的动机。中文底本把顶点着色器输出误写成 NDC，现改为齐次裁剪坐标，先裁剪再除以 `w_c`。投影参数与六平面、边交点及视口补图互相一致。正射试算与透视立方体分别标注，不能把独立正射算例计为一个现有窗口模式。 | [英文 Coordinate Systems](https://learnopengl.com/Getting-started/Coordinate-Systems) · [OpenGL 3.3 Core §2.13、§2.19](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) · [GLM 1.0.1 投影实现](https://github.com/g-truc/glm/blob/1.0.1/glm/ext/matrix_clip_space.inl) |
| [摄像机](09_camera.md)「摄像机位置」「Look At」及「摄像机类」 · [中文底本 L19](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/01%20Getting%20started/09%20Camera.md?plain=1#L19) | 开始位置 `(0,0,3)`、前向 `(0,0,-1)` 对应坐标系示例中的观察变换。区分前向和 LookAt 的后向轴、帧间隔、FOV 与捕获鼠标，保留原顺序。当前窗口用对象指针保存状态，属于本地代码适配。 | [英文 Camera](https://learnopengl.com/Getting-started/Camera) · [GLM 1.0.1 LookAt 实现](https://github.com/g-truc/glm/blob/1.0.1/glm/ext/matrix_transform.inl) · [GLFW 输入指南](https://www.glfw.org/docs/3.4/input_guide.html) |
| [复习](10_review.md)开头和词汇表 · [中文底本 L9](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/01%20Getting%20started/10%20Review.md?plain=1#L9) | 26 项原词汇和顺序可核对，NDC、视口和 uniform 的修正与本章其他篇一致。**待修**　第 11 行“完成了 本章”多出一个空格。同段将缓冲对象传入顶点数据与 uniform 传入参数分开是必要的澄清。第 37 行世界空间的定义与底本相同。 | [英文 Review](https://learnopengl.com/Getting-started/Review) · [OpenGL 3.3 Core §2.13、§2.19](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) |

**静态复核范围**　核对六章 45 篇的中文源码与发布页 Git blob。相比本轮恢复前，455 个围栏块及 367 处媒体引用的内容和顺序未变。按各章缩进规则比对，326 段 C++ 与 GLSL 摘录匹配，另有 11 段独立概念或配置示例，未计作源码摘录。本章另核对 26 个原词条的顺序。此次未重新构建或运行，以下历史验证记录保留各自范围。

**当时的核对范围**　案例、源码摘录与资源按该批版本核验。技术描述对照英文原文、适用规范和仓库实现。运行范围见下文。

### 中文站正文复核

**原文措辞复查。** 《认识 OpenGL》的「核心模式与立即渲染模式」在 `6835f411` 至 `37dfb0b` 之间没有变化，`117f79e` 压缩了原文前两段。现恢复原来三段的顺序及对开发者诉求、入门难度和学习理由的叙述。四处实质差异分别是立即模式与固定功能的关系、逐顶点调用开销、3.0 至 3.2 的版本顺序、已移除命令的错误行为。两条项目补充放在三段之后。另对照 `606ca02` 恢复了《创建窗口》《你好，窗口》《你好，三角形》《着色器》的原有句子和过渡，以及变换的向量记法、摄像机位置和复习中的坐标空间定义。本次检查用于确认这些具体修订，历史的覆盖、构建和运行记录见下文。

以 `6835f411f8be481996773772c8ba8e2bfe39025b` 的父提交 `606ca0218cd7d3546b3946405aea346a2b3f0c8c` 作为本仓库旧稿对照，检查从旧稿到 `117f79e` 的四次提交和当时的工作区。旧稿中与中文站一致且准确的表述优先恢复原句。需要修正术语、译义或技术细节时，在原句中修正。新增图解、概念算例与进阶内容接在对应正文之后。第 04–06 章在同一范围的历史改动涉及窗口操作、构建运行说明和对应的源码适配，进一步的正文对照与订正见各章本轮复核记录。

| 篇 | 本轮核对与修订 |
|---|---|
| [认识 OpenGL](01_opengl.md) | 从「OpenGL 是什么」引入 API 与实现，沿用阅读规范文档的建议。立即模式、固定管线、弃用与移除按 3.3 核心规范解释。 |
| [创建窗口](02_creating_a_window.md) | 恢复下载、查看源码包、手工加载开销与引入 GLAD 的过渡。GLAD 头文件路径按实际目录结构说明，仓库 Conan 路线仍放在原章节之后。 |
| [你好，窗口](03_hello_window.md) | 恢复黑色窗口的预期现象、渲染循环的引入、Esc 条件分支、使用自定义颜色测试和清屏步骤。空格切换和初始化视口使用仓库代码。 |
| [你好，三角形](04_hello_triangle.md) | 恢复从平面三角形三个顶点引出位置数据、从矩形沿对角线分解引出 EBO 的讲法。图元装配、缓冲存储和逐片段操作继续按规范解释。 |
| [着色器](05_shaders.md) | 从父提交恢复 GLSL 导语、向量分量访问与重组措辞，以及从 uniform 过渡到逐顶点颜色、计算步长和偏移的讲解。Uniform 保留用途、程序内全局、值持续保存及声明方式的顺序。按 3.30 修正同名声明匹配、插值限定、成功重链接初始化和位置缓存。 |
| [纹理](06_textures.md) | 从父提交恢复砖墙比喻、坐标越界提问、房间例子及图像库的引入。保留局部纹素覆盖、LOD、缓存与带宽、级间选择的解释，生成范围和采样细节按 OpenGL 3.3 核校。 |
| [变换](07_transformations.md) | 补回 Matrix 的译注、阅读数学内容的过渡、向量图前独立一段，以及从静态缩放转到动画的讲解。保留核校过的向量、矩阵和齐次坐标推导。 |
| [坐标系统](08_coordinate_systems.md) | 补回坐标空间概述的过渡、不同空间适用的操作和单立方体遮挡异常的讲解。倾斜平面用仓库源码依次展示构造模型、观察和投影矩阵，声明并使用着色器 uniform，再上传矩阵与绘制。独立的正射案例和齐次裁剪图解保留。 |
| [摄像机](09_camera.md) | 恢复用叉乘逐个构造坐标轴、给出固定机位、从环绕过渡到手动移动、由固定步幅引出帧间隔的解释。保留仓库前向与后向轴约定、输入回调和 FOV 适配。 |
| [复习](10_review.md) | 保留导语、动手建议和 26 个词条的顺序。视口、uniform 等词条保留技术订正。 |

**前序批次验证。** 核对发布稿的 112 个标题和 64 处媒体引用，以及本地教程的 94 段源码摘录。媒体按正文顺序比对，包含 4 个以链接展示的纹理资源或练习结果，全部与发布快照中的文件一致。概念示例单独核对。本地链接、锚点及下一节导航均通过检查。正射投影数值案例用 Conan 提供的 GLM 1.0.1 编译并执行，核对中心点、水平位移、近远平面及改变深度后横纵坐标不变。

**前序批次的提交前复核。** 再次比对中文站发布稿、`606ca02` 旧稿及 `6835f411^..37dfb0b` 的后续修改，逐节核对正文、练习、图文顺序和案例操作。明确透视投影参数为垂直视野角、透视除法对横纵投影尺寸的作用，以及纹理练习中的纹素。较长进阶块收束为核心解释，尺子示意图、插值计算、对象成组移动的例子和视口公式紧随对应段落。

**运行验证边界。** Windows MinGW GCC Debug 配置和构建通过。空窗口复验 OpenGL 3.3 Core、两次尺寸变化时的实际视口、七帧清屏颜色、Esc 和系统关闭按钮；三角形、内嵌着色器、纹理、变换、坐标系统与摄像机复验窗口切换及 Esc，着色器三项目标复验启动及 Esc。文件着色器拖放、纹理故障注入和其他工具链保留各自批次的既有验证记录。手工 Visual Studio 与 Linux 步骤按文档核校；历史 Code::Blocks 和 autotools 链接此次仍未能验证在线内容。

**本轮静态复核。** 对照旧稿恢复原句时保留源码摘录、媒体引用次序与导航。相对中文站的技术修正和工程适配见各篇对应条目。运行验证沿用上面的批次记录。

## 状态约定

- **已核验**：明确核对过该项内容与对应技术事实；不外推到整章。
- **待复核**：找到对应位置，但尚不能证明概念、推导与案例同等完整。
- **缺口**：确认缺少小节、案例、实现或原教学层级，必须补齐后重新验收。

本仓库新增的全景图、职责说明、进阶块与整体回顾均为补充，不替代底本条目。

## 01 · OpenGL

上游：[docs/01 Getting started/01 OpenGL.md](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/01%20Getting%20started/01%20OpenGL.md)；本地：[01_opengl.md](01_opengl.md)；源码目标：`概念篇，无独立程序`。

| 上游小节（保留原层级） | 本地小节 | 状态与说明 |
|---|---|---|
| H1 · OpenGL | 认识 OpenGL：规范、状态机与对象 | **已核验**。保留 API 与规范、厂商与软件实现的分工、驱动更新提示和规范查询方法。 |
| H2 · 核心模式与立即渲染模式 | 核心模式与立即渲染模式 | **三段措辞与技术点已核对**。保留发展背景、现代接口的学习难度及选择 3.3 Core 的理由。原段内订正立即模式与固定功能的关系、提交开销、弃用与移除、错误处理。顶点提交的 API 示例与加载器说明置于正文之后。 |
| H2 · 扩展 | 扩展 | **已核验**。保留运行时分支的概念示例，补明扩展名称枚举与头文件声明的区别。 |
| H2 · 状态机 | 状态机 | **已核验**。保留设置与使用对照，区分图元类型和多边形光栅化模式。 |
| H2 · 对象 | 对象 | **已核验**。保留结构体类比、创建到解绑的概念步骤、类型译注和资源复用，说明真实对象、VAO 绑定与生命周期。 |
| H2 · 让我们开始吧 | 让我们开始吧 | **已核验**。保留学习过渡及创建窗口的下一节链接。 |
| H2 · 附加资源 | 附加资源 | **已核验**。保留附加资源和原阅读用途。 |

| 非标题教学案例 | 对应位置与源码/效果 | 状态 |
|---|---|---|
| 规范、状态、对象与扩展伪代码 | 扩展、状态机和对象；概念篇。保留分支、设置与使用、对象绑定的完整教学过程。 | 已核验 |

媒体：1 次上游引用；公式：0 项；提示/译注：4 项；资源与练习链接：2 项。这些数量是盘点索引，不是验收结论。资源逐项去向见下表，其他教学条目见文末盘点。

| 上游媒体所在小节 | 本地资源 | 状态 |
|---|---|---|
| OpenGL | [opengl.jpg](../img/01/01/opengl.jpg) | **已核验**。与固定提交 Git blob 相同，保留在对应教学步骤。 |

## 02 · 创建窗口

上游：[docs/01 Getting started/02 Creating a window.md](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/01%20Getting%20started/02%20Creating%20a%20window.md)；本地：[02_creating_a_window.md](02_creating_a_window.md)；源码目标：`概念篇，无独立程序`。

| 上游小节（保留原层级） | 本地小节 | 状态与说明 |
|---|---|---|
| H1 · 创建窗口 | 创建窗口：准备环境与 OpenGL 上下文 | **已核验**。保留窗口库选择、平台职责、署名及 GLEW 历史存档译注。 |
| H2 · GLFW | GLFW | **已核验**。保留窗口、上下文与输入能力，说明共享对象和各自上下文状态。 |
| H2 · 构建GLFW | 构建 GLFW | **已核验**。保留源码包、头文件与库的去向、64 位配置及架构匹配。 |
| H3 · CMake | CMake | **已核验**。保留 GUI 图与源码目录、构建目录、Configure / Generate、x64 和静态库设置。 |
| H3 · 编译 | 编译 | **已核验**。保留 Debug 产物、两种目录组织方式及现代 Conan 对应路线。 |
| H2 · 我们的第一个工程 | 我们的第一个工程 | **已核验**。保留空项目、x64 和配置匹配步骤与原图。 |
| H2 · 链接 | 链接 | **已核验**。保留目录与附加依赖项三张图，补明静态库、导入库、DLL 部署与三类报错。 |
| H3 · Windows上的OpenGL库 | Windows 上的 OpenGL 库 | **已核验**。区分 Windows SDK 导入库、较新函数的运行时加载与项目的 CMake 目标链接。 |
| H3 · Linux上的OpenGL库 | Linux 上的 OpenGL 库 | **已核验**。保留历史 X11 链接参数并补充 CMake / pkg-config 方式。 |
| H2 · GLAD | GLAD | **已核验**。保留手动查询函数指针示例，补齐调用约定、地址校验及加载顺序。 |
| H3 · 配置GLAD | 配置 GLAD | **已核验**。保留 GLAD 1 的生成、导入、编译流程，核对本机 Conan 包的生成配置与运行时 Core 上下文。 |
| H2 · 附加资源 | 附加资源 | **已核验**。保留附加资源和原阅读用途。 |

| 非标题教学案例 | 对应位置与源码/效果 | 状态 |
|---|---|---|
| GLFW 源码构建、链接与 GLAD 加载 | 构建 GLFW、链接、配置 GLAD；保留原手工路线，附本仓库 Conan 对应。配置与解释按 GLFW 3.4 / GLAD v0.1.36 核校。 | 已核验内容，运行范围见下文 |

媒体：5 次上游引用；公式：0 项；提示/译注：3 项；资源与练习链接：6 项。这些数量是盘点索引，不是验收结论。资源逐项去向见下表，其他教学条目见文末盘点。

| 上游媒体所在小节 | 本地资源 | 状态 |
|---|---|---|
| CMake | [cmake.png](../img/01/02/cmake.png) | **已核验**。与固定提交 Git blob 相同，保留在对应教学步骤。 |
| 我们的第一个工程 | [x64.png](../img/01/02/x64.png) | **已核验**。与固定提交 Git blob 相同，保留在对应教学步骤。 |
| 链接 | [vc_directories.png](../img/01/02/vc_directories.png) | **已核验**。与固定提交 Git blob 相同，保留在对应教学步骤。 |
| 链接 | [include_directories.png](../img/01/02/include_directories.png) | **已核验**。与固定提交 Git blob 相同，保留在对应教学步骤。 |
| 链接 | [linker_input.png](../img/01/02/linker_input.png) | **已核验**。与固定提交 Git blob 相同，保留在对应教学步骤。 |

## 03 · 你好，窗口

上游：[docs/01 Getting started/03 Hello Window.md](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/01%20Getting%20started/03%20Hello%20Window.md)；本地：[03_hello_window.md](03_hello_window.md)；源码目标：`01_getting_started__01_hello_window`。

| 上游小节（保留原层级） | 本地小节 | 状态与说明 |
|---|---|---|
| H1 · 你好，窗口 | 你好，窗口 | **已核验**。保留包含头文件、初始化、上下文提示、创建与失败处理；区分请求版本和上下文实得版本。 |
| H2 · GLAD | 初始化 GLAD | **已核验**。先设当前上下文，按 GLAD 1 回调签名加载函数，失败时清理并返回。 |
| H2 · 视口 | 视口 | **已核验**。保留 NDC 800×600 映射例；源码在首帧查询实际帧缓冲大小，注册回调跟随变化。 |
| H1 · 准备好你的引擎 | 准备好你的引擎 | **已核验**。保留渲染循环、关闭标志、事件处理与双缓冲，纠正交换间隔的表述。 |
| H2 · 最后一件事 | 最后一件事 | **已核验**。位于输入与渲染前，保留清理、黑色阶段、截图和源码参考。 |
| H2 · 输入 | 输入 | **已核验**。保留 `process_input` 和 Esc 关闭过程，解释轮询缓存与回调。 |
| H2 · 渲染 | 渲染 | **已核验**。保留三类缓冲位、清屏颜色、彩色截图和源码参考；同窗口切换黑色与深蓝灰色。 |

| 非标题教学案例 | 对应位置与源码/效果 | 状态 |
|---|---|---|
| 上下文、视口、输入、清屏、双缓冲 | 准备好你的引擎、输入与渲染；`01_getting_started__01_hello_window`。GLFW 创建上下文，GLAD 后设置首帧视口，空格切换黑色和深蓝灰色，Esc 或关闭按钮退出。 | 已核验内容与运行 |

媒体：2 次上游引用；公式：0 项；提示/译注：5 项；参考源码：2 项。这些数量是盘点索引，不是验收结论。资源逐项去向见下表，其他教学条目见文末盘点。

| 上游媒体所在小节 | 本地资源 | 状态 |
|---|---|---|
| 最后一件事 | [hellowindow.png](../img/01/03/hellowindow.png) | **已核验**。与固定提交 Git blob 相同，保留在对应教学步骤。 |
| 渲染 | [hellowindow2.png](../img/01/03/hellowindow2.png) | **已核验**。与固定提交 Git blob 相同，保留在对应教学步骤。 |

**第 4 批运行记录。** MinGW GCC Debug 构建通过。实际示例窗口成功创建，客户区从 800×600 调整为 641×479、901×601。Esc 和系统关闭消息均触发正常退出。临时隐藏窗口在 NVIDIA GeForce GTX 1660 上确认 OpenGL 3.3 Core 与双缓冲，首帧显式查询尺寸，后续回调更新 `GL_VIEWPORT`。七帧分别从后缓冲中心和边缘读回颜色，得到深蓝灰色约 `(26, 36, 46, 255)` 或黑色 `(0, 0, 0, 255)`。长按空格不重复切换，未检测到 OpenGL 错误。

**验证边界。** 手工 Visual Studio、Linux 链接和 macOS 上下文步骤按官方文档核校。实际运行覆盖 Windows MinGW GCC Debug，未复测其它 preset、显卡或高 DPI 显示。历史 Code::Blocks 与 autotools 资源的原链接保留，本轮未能验证在线内容。

## 04 · 你好，三角形

上游：[docs/01 Getting started/04 Hello Triangle.md](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/01%20Getting%20started/04%20Hello%20Triangle.md)；本地：[04_hello_triangle.md](04_hello_triangle.md)；底本 Git blob：`d0b7408e496e5b6ae03192bf133bfd11f395bda3`；源码目标：`01_getting_started__02_hello_triangle`。

| 上游小节（保留原层级） | 本地小节 | 状态与说明 |
|---|---|---|
| H1 · 你好，三角形 | [你好，三角形](04_hello_triangle.md#你好三角形) | 保留管线原图、阶段分工、并行处理和译注。区分可编程着色器与固定功能阶段，明确图元装配、裁剪和光栅化的顺序。区分逐片段测试与混合，补充 Core 移除固定功能 alpha 测试。 |
| H2 · 顶点输入 | [顶点输入](04_hello_triangle.md#顶点输入) | 保留平面三角形的位置、深度译注、NDC 图和 VBO 步骤。限定 `w=1` 时的数值关系，核对 `glBufferData` 参数与三个用途提示。 |
| H2 · 顶点着色器 | [顶点着色器](04_hello_triangle.md#顶点着色器) | 保留 GLSL 版本、输入位置、向量和 `gl_Position`，使用示例实际 GLSL。 |
| H2 · 编译着色器 | [编译着色器](04_hello_triangle.md#编译着色器) | 保留创建、设置源码、编译和状态/日志检查，解释 `glShaderSource` 四个参数。 |
| H2 · 片段着色器 | [片段着色器](04_hello_triangle.md#片段着色器) | 保留固定颜色案例、RGBA 提示及阶段常量，本例使用仓库橙红色。 |
| H3 · 着色器程序 | [着色器程序](04_hello_triangle.md#着色器程序) | 保留创建、附加、链接、日志和激活，交代阶段对象的延迟删除。 |
| H2 · 链接顶点属性 | [链接顶点属性](04_hello_triangle.md#链接顶点属性) | 保留属性布局图、六个参数和 VBO 采集时机。 |
| H3 · 顶点数组对象 | [顶点数组对象](04_hello_triangle.md#顶点数组对象) | 保留 VAO 图和完整初始化，说明绑定恢复的是属性及 EBO 配置。 |
| H3 · 我们一直期待的三角形 | [我们一直期待的三角形](04_hello_triangle.md#我们一直期待的三角形) | 默认入口，保留 `glDrawArrays` 参数、结果图和参考源码。 |
| H2 · 元素缓冲对象 | [元素缓冲对象](04_hello_triangle.md#元素缓冲对象) | 用空格进入填充矩形和左右对照。保留六条非索引位置与四顶点六索引的对比、EBO 绑定、图示和线框。 |
| H2 · 附加资源 | [附加资源](04_hello_triangle.md#附加资源) | 原四项资源均保留，调试入口改用现行链接。 |
| H1 · 练习 | [练习](04_hello_triangle.md#练习) | 保留原三道题和各自的参考解答链接。 |

| 非标题教学案例 | 对应位置与源码/效果 | 状态 |
|---|---|---|
| 顺序绘制三角形 | `01_getting_started__02_hello_triangle` 启动时的画面 | 顺序读取三个顶点，画面与修改前逐字节一致。 |
| 索引矩形与线框 | 同一目标，第一次空格显示填充矩形，第二次并排显示填充和线框 | 两个等尺寸视口读取同一 VAO/EBO，读回索引 `0,1,3,1,2,3`、24 字节 EBO、零字节偏移及两种光栅化模式。 |

媒体：7 次上游引用；公式：0 项；提示/译注：15 项；资源与练习链接：7 项。这些数量是盘点索引，不是验收结论。资源逐项去向见下表，其他教学条目见文末盘点。

| 上游媒体所在小节 | 本地资源 | 状态 |
|---|---|---|
| 你好，三角形 | [pipeline.png](../img/01/04/pipeline.png) | 已复核本地引用、图文顺序与用途 |
| 顶点输入 | [ndc.png](../img/01/04/ndc.png) | 已复核本地引用、图文顺序与用途 |
| 链接顶点属性 | [vertex_attribute_pointer.png](../img/01/04/vertex_attribute_pointer.png) | 已复核本地引用、图文顺序与用途 |
| 顶点数组对象 | [vertex_array_objects.png](../img/01/04/vertex_array_objects.png) | 已复核本地引用、图文顺序与用途 |
| 我们一直期待的三角形 | [hellotriangle.png](../img/01/04/hellotriangle.png) | 已复核本地引用、图文顺序与用途 |
| 元素缓冲对象 | [vertex_array_objects_ebo.png](../img/01/04/vertex_array_objects_ebo.png) | 已复核本地引用、图文顺序与用途 |
| 元素缓冲对象 | [hellotriangle2.png](../img/01/04/hellotriangle2.png) | 已复核本地引用、图文顺序与用途 |

本仓库补充图：[填充与线框实测对照](../img/01/04/indexed_rectangle_modes.png)，与上游图示并列保留。技术核校见[英文 Hello Triangle](https://learnopengl.com/Getting-started/Hello-Triangle)和 [OpenGL 3.3 Core](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) §2.8、§2.9、§2.11、§2.13、§2.19。

## 05 · 着色器

上游：[docs/01 Getting started/05 Shaders.md](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/01%20Getting%20started/05%20Shaders.md)；本地：[05_shaders.md](05_shaders.md)；源码目标：`01_getting_started__03_shaders`、`01_getting_started__03_shaders_files`。

本篇以章首所列固定提交的中文文件逐段复核，Git blob 为 `9ac51425fa0301c6c13db34d690826f6133b1966`。沿用底本的叙述顺序、案例过程、提示和练习。下表记录仍有实质差异的段落、案例和原因。技术事实以英文教程和本仓库采用的规范版本核校。[英文 Shaders](https://learnopengl.com/Getting-started/Shaders) · [GLSL 3.30](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf) · [OpenGL 3.3 Core](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) · [GLFW 3.4 上下文指南](https://www.glfw.org/docs/3.4/context_guide.html#context_current)

| 上游小节 | 本地小节 | 保留的实质差异及原因 |
|---|---|---|
| H1 · 着色器 | [着色器](05_shaders.md#着色器) | 底本用“唯一的沟通”概括全部着色器。正文限定在本例的阶段接口，说明颜色通过匹配的输入和输出传递。上一课链接换成本地教程。 |
| H1 · GLSL | [GLSL](05_shaders.md#glsl) | 将“开头总是要声明版本”限定为本例显式使用 `#version 330 core`，并依 GLSL §3.3 说明省略时按 1.10 处理。将“16 个包含四分量的属性”表述为至少 16 个通用属性位置，每个位置最多四个分量，说明矩阵可能占多个位置。查询改用 `GLint` 并注明当前上下文和 GLAD 前置条件。 |
| H2 · 数据类型 | [数据类型](05_shaders.md#数据类型) | 底本把 `double` 连同 `float` 等列为基础类型。本篇按 GLSL §3.6 把 `double` 和 `dvec*` 作为 3.30 核心语言的保留字说明，并给出可用扩展。 |
| H3 · 向量 | [向量](05_shaders.md#向量) | 原表的 `dvecn` 移至版本说明。重组可读出的分量数随选择变化，纠正“与原向量一样长”的表述。重组示例给 `some_vec` 显式赋初值，避免从未初始化的变量读取；两个概念示例及原顺序保留。 |
| H2 · 输入与输出 | [输入与输出](05_shaders.md#输入与输出) | 底本把 `layout` 说成必需，正文保留省略后查询位置的提示并明确成功链接的前提。将“需要 vec4”和“渲染为黑或白”分别限定为本例的 RGBA 输出、未写值时结果未定义；按 GLSL 3.30 补上匹配的插值限定。暗红案例用顶点变体配实际 `triangle.fs`，颜色接口由 `vec4` 改成仓库的 `vec3` RGB，片段阶段补 alpha。原图在原案例后保留。 |
| H2 · Uniform | [Uniform](05_shaders.md#uniform) | 开篇沿用用途、与顶点属性的区别、值的保留以及声明与使用的叙述。按程序对象限定“全局”，要求参与阶段的同名声明匹配，说明成功重链接重置，以及无显式初值时成功链接置零。未使用的变量可能不活动，查询返回 `-1`。将 `ourColor` 等标识替为 `triangle_color`、`green`，将位置查询移到初始化，区分查询指定程序与写入当前程序；保留单次写值、后缀表、完整循环和转入顶点颜色的过程。 |
| H2 · 更多属性！ | [更多属性！](05_shaders.md#更多属性) | 以仓库的 `vertices`、`a_color`、`vertex_color` 和实际 VAO 配置替换代码；保留交错图、步长和偏移推导。明示 VBO 内偏移以及归一化参数对当前浮点数据无影响。配色左右角与底本相反，图注说明差异。将“片段着色器插值所有输入”修正为光栅化阶段按限定方式提供输入；保留 70% 颜色例子并明示相同 `w` 的条件。 |
| H1 · 我们自己的着色器类 | [我们自己的着色器类](05_shaders.md#我们自己的着色器类) | 底本定义于共享头文件中的 `Shader` 对应文件版 `main.cpp` 内的 `shader_program`。用概念声明保留接口和头文件保护示范，明确保护宏防止同一翻译单元重复定义。程序句柄采用私有独占所有权，由析构函数在有效的当前上下文内发起删除。 |
| H2 · 从文件读取 | [从文件读取](05_shaders.md#从文件读取) | 底本用 `rdbuf()` 和文件流异常掩码，本例用 `getline` 和流状态区分正常 EOF 与读取失败。用实际阶段编译函数、程序构造函数和日志调用替换源码，补明失败即退出构造及阶段对象的延迟删除。仓库实际 `set_float` 接受已激活程序上的更新，bool/int 以概念对照保留。亮度固定，在首次绘制前以及成功替换程序时激活并设值。默认文件名换为 `triangle.vs` 和 `triangle.fs`。自选文件须配合 VAO 的位置/颜色属性、阶段接口、颜色输出和活动 `float brightness`。 |
| H1 · 练习 | [练习](05_shaders.md#练习) | 沿用三个题目和解答链接。补充本地目标运行命令，便于对照仓库结果。已有像素验证，第 4 批已复验三个练习窗口的创建与 Esc 退出。 |

| 非标题教学案例 | 对应位置与源码/效果 | 状态 |
|---|---|---|
| 动态 uniform 颜色 | Uniform；`01_getting_started__03_shaders` 启动后按空格切换。 | 已实测，两个片段采样点同时变亮、变暗。 |
| Shader 封装与文件读取 | 从文件读取；`01_getting_started__03_shaders_files`。 | 默认读取仓库文件。拖入一个或一对着色器文件，替换通过校验的阶段组合。读取、编译、链接及 `brightness` 校验失败时保留上一程序。 |
| 颜色插值与三项练习 | 更多属性！、练习；默认 `03_shaders` 及 exercise1–3。 | 默认渐变与三个练习已有像素验证，第 4 批补验三个练习目标的实际窗口创建和 Esc 退出。 |

媒体：4 次上游引用；公式：0 项；提示/译注：4 项；参考源码和解答共 7 个不同链接（4 个源码页面、3 项练习解答）。这些数量是盘点索引，不是验收结论。媒体去向见下表，源码和解答分别保留在对应正文和练习中。

| 上游媒体所在小节 | 本地资源 | 状态 |
|---|---|---|
| 输入与输出 | [shaders.png](../img/01/05/shaders.png) | 已按原教学顺序引用 |
| Uniform | [shaders.mp4](../img/01/05/shaders.mp4) | 已按原教学顺序引用 |
| 更多属性！ | [vertex_attribute_pointer_interleaved.png](../img/01/05/vertex_attribute_pointer_interleaved.png) | 已按原教学顺序引用 |
| 更多属性！ | [shaders3.png](../img/01/05/shaders3.png) | 已按原教学顺序引用 |

仓库补充包括按 GFM 整理的单 H1 层级与提示、运行命令、职责和进阶说明、全景图与整体回顾。`perspective_ruler.png` 对比物理中点与屏幕中点，`perspective_interpolation.png` 模拟条纹地面，`uniform_green.png` 取自示例的两帧实际颜色缓冲。原视频使用本地 GFM 链接。

**历史验证（第 1 批）**　当时使用 MinGW GCC Debug。全项目构建通过，临时隐藏窗口分别运行默认、`--uniform`、文件版各三帧。在三角形内两点读回 RGB，默认版与文件版对应点一致；动态模式两点同色并随时间由中等绿色到亮绿、再到黑色。缺少文件、片段语法错误、跨阶段同名活动 uniform 类型不匹配均输出对应诊断并以失败状态退出。第 3 批起改用窗口操作，当前切换和拖放见下方复验。

**着色器篇核对记录**　用于对照的本地中文底本与官方固定提交一致，正文保留 10 个标题的顺序与层级、4 处提示、4 项原始媒体及 7 个不同的参考源码和解答链接。16 段实际代码逐段核对源文件，教学变体及概念代码单独标明。按文件着色器案例的源码摘录规则，片段代码取自目标实际加载的 `triangle.fs`。

**历史验证（窗口切换前）**　使用 MinGW GCC Debug 构建和临时隐藏窗口，分别验证默认渐变、默认文件、自选文件、暗红色变体、动态 uniform 和三个练习各三帧。默认文件与内嵌渐变的采样值一致，自选片段交换红蓝通道的结果符合预期。生产目标和临时验证目标均确认缺失或非活动的 `brightness`、`int`/`vec3` 类型不符、文件缺失、GLSL 语法错误和阶段链接冲突会输出相应诊断并以失败状态退出。类型不符在写 uniform 前返回，未再触发 `GL_INVALID_OPERATION`。手动窗口交互沿用之前的验证边界。

**窗口交互复验。** 临时隐藏窗口使用窗口按键依次切换渐变、动态 uniform、渐变，读回颜色确认两种路径。拖放回调分别验证单文件及双文件成功替换。文件缺失、编译失败、链接冲突、活动 uniform 缺失及类型错误均保留最后一次成功的画面并报告原因。

## 06 · 纹理

上游：[docs/01 Getting started/06 Textures.md](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/01%20Getting%20started/06%20Textures.md)；本地：[06_textures.md](06_textures.md)；底本 Git blob：`e6ac06c66acb5997b6a2a183c986708084376265`；源码目标：`01_getting_started__04_textures`。

| 上游小节（保留原层级） | 本地小节 | 状态与说明 |
|---|---|---|
| H1 · 纹理 | [纹理](06_textures.md#纹理) | 保留 SOIL 译注及档案链接、砖墙三角形、UV 示例和原图。说明片段收到光栅化插值后的坐标。 |
| H2 · 纹理环绕方式 | [纹理环绕方式](06_textures.md#纹理环绕方式) | 保留四种方式、原图、独立轴参数和边框色。补充线性过滤在边界附近的混合行为。 |
| H2 · 纹理过滤 | [纹理过滤](06_textures.md#纹理过滤) | 保留纹素译注、两种采样示意和效果图。恢复纹素与屏幕像素的比例示例。按底本并排对照缩小用 `GL_NEAREST`、放大用 `GL_LINEAR` 的成对配置。 |
| H3 · 多级渐远纹理 | [多级渐远纹理](06_textures.md#多级渐远纹理) | 保留 mip 链示意和四种组合。恢复棋盘走样、访问局部性与存储开销、级内与级间过滤、LOD 2.7 的权重示例。按 OpenGL 3.3 核校尺寸取整、LOD 推导及放大过滤限制。 |
| H1 · 加载与创建纹理 | [加载与创建纹理](06_textures.md#加载与创建纹理) | 保留文件格式与图像加载库的引入，子小节保持原顺序。 |
| H2 · stb_image.h | [stb_image.h](06_textures.md#stb_imageh) | 保留实现宏与加载参数。通过 Conan 获取头文件，说明返回内存的所有权和失败。 |
| H2 · 生成纹理 | [生成纹理](06_textures.md#生成纹理) | 对应本例完整上传函数。保留生成、绑定、逐个参数、级别生成、释放。区分源格式与内部格式，补充行对齐恢复和 GLAD 调试回调保留首个错误的处理。 |
| H2 · 应用纹理 | [应用纹理](06_textures.md#应用纹理) | 保留交错布局图、属性解释、插值坐标与两个片段着色器。先绘制单纹理，再乘上顶点颜色。 |
| H2 · 纹理单元 | [纹理单元](06_textures.md#纹理单元) | 保留纹理单元与 uniform 的步骤、双图插值和翻转对照。说明两个初始值，区分纹理对象名与 sampler 单元编号。 |
| H2 · 练习 | [练习](06_textures.md#练习) | 四道原题、参考解答及第二题结果图均保留。 |

| 非标题教学案例 | 对应位置与源码/效果 | 状态 |
|---|---|---|
| 砖墙三角形与木箱矩形 | `01_getting_started__04_textures`，按 `1` 看砖墙，按 `4` 看木箱 | 读回非索引三顶点和索引矩形。按 `1` 后再按空格可看到旧默认棋盘图，画面逐字节一致。 |
| 环绕方式 | 按 `2`，两页分别对照重复与镜像重复、边缘拉伸与边框 | 同一图片与 UV，读回四种环绕参数，实测边框为黄色。 |
| 邻近与线性放大 | 按 `3`，第一页 | 同一低分辨率图片放大，两边的驱动过滤状态与画面均不同。 |
| 分别配置放大与缩小过滤 | 过滤组第二页 | 两个视口读回相同的缩小、放大过滤参数，分别显示线性放大和邻近缩小。 |
| 第 0 级与 mip 链缩小 | 过滤组第三页 | 读回左右缩小过滤选择，实测边缘和纹理细节不同。 |
| 纹理乘颜色 | 按 `4` 后再按空格 | 两边使用同一张木箱及顶点数据，实测片段颜色调制效果。 |
| 双图与垂直翻转 | 按 `5`，左未翻转、右已翻转。再按空格放大全窗口观察 | 两个视口均读回 sampler 指向 0、1 和不同的纹理对象，像素与朝向对照符合预期。 |

媒体共 16 处，包含 12 幅正文图、3 张纹理资源图链接和 1 张练习结果图链接。其余练习、提示与资源见文末盘点。

| 上游媒体所在小节 | 本地资源 | 状态 |
|---|---|---|
| 纹理 | [wall.jpg](../img/01/06/wall.jpg) | 砖墙三角形使用的原图链接 |
| 纹理 | [textures.png](../img/01/06/textures.png) | 已复核本地引用、图文顺序与用途 |
| 纹理 | [tex_coords.png](../img/01/06/tex_coords.png) | 已复核本地引用、图文顺序与用途 |
| 纹理环绕方式 | [texture_wrapping.png](../img/01/06/texture_wrapping.png) | 已复核本地引用、图文顺序与用途 |
| 纹理过滤 | [filter_nearest.png](../img/01/06/filter_nearest.png) | 已复核本地引用、图文顺序与用途 |
| 纹理过滤 | [filter_linear.png](../img/01/06/filter_linear.png) | 已复核本地引用、图文顺序与用途 |
| 纹理过滤 | [texture_filtering.png](../img/01/06/texture_filtering.png) | 已复核本地引用、图文顺序与用途 |
| 多级渐远纹理 | [mipmaps.png](../img/01/06/mipmaps.png) | 已复核本地引用、图文顺序与用途 |
| stb_image.h | [container.jpg](../img/01/06/container.jpg) | 木箱图片加载原图链接 |
| 应用纹理 | [vertex_attribute_pointer_interleaved_textures.png](../img/01/06/vertex_attribute_pointer_interleaved_textures.png) | 已复核本地引用、图文顺序与用途 |
| 应用纹理 | [textures2.png](../img/01/06/textures2.png) | 已复核本地引用、图文顺序与用途 |
| 应用纹理 | [textures_funky.png](../img/01/06/textures_funky.png) | 已复核本地引用、图文顺序与用途 |
| 纹理单元 | [awesomeface.png](../img/01/06/awesomeface.png) | 第二张纹理原图链接 |
| 纹理单元 | [textures_combined.png](../img/01/06/textures_combined.png) | 已复核本地引用、图文顺序与用途 |
| 纹理单元 | [textures_combined2.png](../img/01/06/textures_combined2.png) | 已复核本地引用、图文顺序与用途 |
| 练习 | [textures_exercise2.png](../img/01/06/textures_exercise2.png) | 第 2 题的预期画面链接 |

运行图片为固定中文底本的原样副本：[砖墙](../../assets/textures/getting_started/wall.jpg)、[木箱](../../assets/textures/getting_started/container.jpg)、[笑脸](../../assets/textures/getting_started/awesomeface.png)。依次与 [wall.jpg](../img/01/06/wall.jpg)、[container.jpg](../img/01/06/container.jpg)、[awesomeface.png](../img/01/06/awesomeface.png) 逐字节比对。原图和署名留在正文，[七组同窗口实测对照](../img/01/06/texture_comparisons.png)是本仓库补充。技术核校见[英文 Textures](https://learnopengl.com/Getting-started/Textures)和 [OpenGL 3.3 Core 纹理规则](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)。

**补充内容复核。** 对照第 3 批改写前的版本，恢复预过滤、棋盘走样、纹素与屏幕像素的覆盖关系、级内与级间过滤的数值例，以及缓存局部性与完整 mip 链开销的区别。环绕与几何边界、解码与上传职责、显示异常排查、纹理单元初始值与共享绑定、sRGB 数值例和双贴图在光照篇中的应用均在对应小节。原有原理图与本仓库同窗口对照均保留。性能段只解释访问局部性，尚无缓存命中率或带宽测量。各向异性和 sRGB 段分别链接扩展规范和第 05 章相关教程。

**第 3 批验证。** MinGW GCC Debug 全项目构建通过。使用隐藏窗口向已注册的 GLFW 回调注入按下、长按重复和释放事件，复验三角形的三种画面、纹理五类共 11 页、循环与复位、Esc 退出和 `901×601` 奇数尺寸缩放。两目标共绘制 26 帧，无 GL 错误。读回 EBO、视口、绘制模式、纹理参数和采样器绑定。四边框、线框对角线及七组纹理对照已目视核查。

**上传与 mip 生成失败复验。** 在启用 GLAD 调试包装的窗口入口中，对初始砖墙图、切换到双纹理页时左侧及右侧的笑脸图，分别注入无效的上传级别和 mip 生成目标，共六组。程序均在绘制失败页面前以退出码 1 结束。诊断包含失败调用、OpenGL 错误和图片路径，所有已创建的纹理均被删除。手动键鼠、高 DPI、普通 GLAD 构建和其他工具链或 GPU 未复测。该次核验只覆盖第 04、06 篇及相关目标。

## 07 · 变换

上游：[docs/01 Getting started/07 Transformations.md](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/01%20Getting%20started/07%20Transformations.md)；本地：[07_transformations.md](07_transformations.md)；底本 Git blob：`8c5ef36bd0fb7cd3b9ebb5a70bcd37c1a93f03de`；源码目标：`01_getting_started__05_transformations`。

| 上游小节（保留原层级） | 本地小节 | 状态与说明 |
|---|---|---|
| H1 · 变换 | 变换 | 沿用静态物体引入矩阵变换的次序。 |
| H1 · 向量 | 向量 | 方向、大小与位置向量，原图保留。 |
| H2 · 向量与标量运算 | 向量与标量运算 | 区分线性代数的数乘与 GLM 逐分量运算，保留广播译注。 |
| H2 · 向量取反 | 向量取反 | 逐分量取反和负数数乘。 |
| H2 · 向量加减 | 向量加减 | 保留逐元素运算和两张图，补回减法的完整计算。 |
| H2 · 长度 | 长度 | 补回 $(4,2)$ 的勾股计算和约等号，归一化要求非零向量。 |
| H2 · 向量相乘 | 向量相乘 | 点乘、叉乘分别展开。 |
| H3 · 点乘 | 点乘 | 恢复非单位向量的夹角公式，注明非零条件和数值误差。 |
| H3 · 叉乘 | 叉乘 | 保留三维公式和图，明确平行或零输入时结果为零。 |
| H1 · 矩阵 | 矩阵 | 保留 $2\times3$ 示例和行列坐标。 |
| H2 · 矩阵的加减 | 矩阵的加减 | 恢复矩阵减标量和同维矩阵减法；前者按库的逐元素约定。 |
| H2 · 矩阵的数乘 | 矩阵的数乘 | 恢复逐元素乘 2 的中间步骤。 |
| H2 · 矩阵相乘 | 矩阵相乘 | 恢复 $2\times2$ 的中间步骤和 $3\times3$ 例，区别可乘条件和交换律。 |
| H1 · 矩阵与向量相乘 | 矩阵与向量相乘 | 保留列向量及 4×4 齐次矩阵用法。 |
| H2 · 单位矩阵 | 单位矩阵 | 保留矩阵与向量的恒等推导，明确 GLM 单位矩阵构造。 |
| H2 · 缩放 | 缩放 | 保留缩放矩阵与图片，纠正不均匀缩放可改变方向。 |
| H2 · 位移 | 位移 | 保留齐次位置与方向的区别和位移矩阵。 |
| H2 · 旋转 | 旋转 | 保留三轴矩阵、任意单位轴公式与四元数译注链接，区分欧拉角参数化奇异性和矩阵运算。 |
| H2 · 矩阵的组合 | 矩阵的组合 | 保留位移乘缩放及向量例，明确列向量右侧先作用。 |
| H1 · 实践 | 实践 | 保留从理论到 GLM 的过渡。 |
| H2 · GLM | GLM | 按 `T` 查看齐次点运算，按空格切换固定缩放旋转、右下角自转和默认组合。采用 GLM 1.0.1 显式构造、实际源码与完整上传过程。 |
| H2 · 拓展阅读 | 拓展阅读 | 保留线性代数课程与中文字幕链接。 |
| H2 · 练习 | 练习 | 保留交换变换顺序和画第二个缩放矩形两题，以及参考解答。 |

| 非标题教学案例 | 对应位置与源码/效果 | 状态 |
|---|---|---|
| 向量、矩阵与变换推导 | 对应各数学小节。 | 本轮恢复到底本的 30 个显示公式，保留逐步运算与图示。 |
| 平移一个齐次点 | GLM；`01_getting_started__05_transformations` 内按 `T`。 | 实际控制台输出 `(2, 1, 0)`。 |
| 固定旋转、缩放及上传 | GLM；`01_getting_started__05_transformations` 的固定缩放旋转案例。 | 查得 $R_z(90^\circ)S(0.5)$ 的分量，三帧画面相同。 |
| 旋转后位移与默认组合 | GLM；右下角自转与默认案例。 | 验证三帧间角度变化而平移列恒定，默认入口另有 0.75 倍缩放。 |

媒体：11 次上游引用。30 个显示公式在正文对应位置保留，另有行内公式。提示、译注和参考链接见各小节及文末盘点。

| 上游媒体所在小节 | 本地资源 | 状态 |
|---|---|---|
| 向量 | [vectors.png](../img/01/07/vectors.png) | 已核对本地引用与顺序 |
| 向量加减 | [vectors_addition.png](../img/01/07/vectors_addition.png) | 已核对本地引用与顺序 |
| 向量加减 | [vectors_subtraction.png](../img/01/07/vectors_subtraction.png) | 已核对本地引用与顺序 |
| 长度 | [vectors_triangle.png](../img/01/07/vectors_triangle.png) | 已核对本地引用与顺序 |
| 叉乘 | [vectors_crossproduct.png](../img/01/07/vectors_crossproduct.png) | 已核对本地引用与顺序 |
| 矩阵相乘 | [matrix_multiplication.png](../img/01/07/matrix_multiplication.png) | 已核对本地引用与顺序 |
| 缩放 | [vectors_scale.png](../img/01/07/vectors_scale.png) | 已核对本地引用与顺序 |
| 旋转 | [vectors_angle.png](../img/01/07/vectors_angle.png) | 已核对本地引用与顺序 |
| GLM | [glm.png](../img/01/07/glm.png) | 已核对本地引用与顺序 |
| GLM | [transformations.png](../img/01/07/transformations.png) | 已核对本地引用与顺序 |
| GLM | [transformations.mp4](../img/01/07/transformations.mp4) | 已核对本地引用与顺序 |

## 08 · 坐标系统

上游：[docs/01 Getting started/08 Coordinate Systems.md](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/01%20Getting%20started/08%20Coordinate%20Systems.md)；本地：[08_coordinate_systems.md](08_coordinate_systems.md)；底本 Git blob：`6f86c8284ab61d1059ed14a2e857c0d08cd2b377`；源码目标：`01_getting_started__06_coordinate_systems`。

| 上游小节（保留原层级） | 本地小节 | 状态与说明 |
|---|---|---|
| H1 · 坐标系统 | 坐标系统 | 明确顶点着色器输出齐次裁剪坐标。 |
| H2 · 概述 | 概述 | 按局部、世界、观察、裁剪和窗口展开，区分透视除法与视口变换。 |
| H2 · 局部空间 | 局部空间 | 保留模型原点示例。 |
| H2 · 世界空间 | 世界空间 | 保留模型矩阵将各物体放到不同位置的说明。 |
| H2 · 观察空间 | 观察空间 | 保留场景随摄像机逆变换移动的说明。 |
| H2 · 裁剪空间 | 裁剪空间 | 保留正射点越界、部分图元裁剪和透视除法。依据 OpenGL 3.3 Core §2.13、§2.19 确认裁剪、透视除法、视口变换的顺序，源码回调注释同步以 NDC 为视口变换起点。 |
| H3 · 正射投影 | 正射投影 | 保留视景体示意、六个投影参数与 800×600 数值案例。GLM 1.0.1 单独算例已验证。窗口案例使用透视投影。 |
| H3 · 透视投影 | 透视投影 | 保留三张图和近平面提示，以及实际投影矩阵摘录。 |
| H2 · 把它们都组合到一起 | 把它们都组合到一起 | 保留 $PVM$ 公式、视口说明；宽高比随帧缓冲而变。 |
| H1 · 进入3D | 进入 3D | 倾斜平面案例使用 EBO 绕 X 轴倾斜，保留右手说明、M/V/P 逐步构造和原结果图。 |
| H2 · 更加 3D | 更加 3D | 恢复单立方体三段式教学层级。关闭深度测试的单立方体提交 36 条记录，演示未比较深度的覆盖。 |
| H3 · Z缓冲 | Z 缓冲 | 开启深度测试的单立方体设置深度测试并逐帧清除深度缓冲，和上一模式共享旋转及几何。依据 OpenGL 3.3 Core §2.13.1、§4.1.5 区分窗口深度和深度缓冲写入。 |
| H3 · 更多的立方体！ | 更多的立方体！ | 默认入口按数组中的十个位置分别上传模型矩阵，复用 VAO/VBO。 |
| H2 · 练习 | 练习 | 保留 FOV/宽高比、观察位移和选择性旋转三题。 |

| 非标题教学案例 | 对应位置与源码/效果 | 状态 |
|---|---|---|
| 旋转平面、观察平移、透视 | 进入 3D；`01_getting_started__06_coordinate_systems` 的倾斜平面案例。 | 三帧各绘一次、六个索引，观察平移为 $(0,0,-3)$。 |
| 有无深度测试的单立方体 | 更加 3D、Z 缓冲；按空格依次比较关闭、开启深度测试。 | 每帧各绘一次、36 个顶点，矩阵相同、深度状态及像素不同，目视确认遮挡差异。 |
| 十立方体 | 更多的立方体；默认入口。 | 三帧各调用绘制十次，深度测试开启。 |

媒体：10 次上游引用，显示公式：2 处。保留 4 处原有提示及步骤中的参考源码和练习链接。

| 上游媒体所在小节 | 本地资源 | 状态 |
|---|---|---|
| 概述 | [coordinate_systems.png](../img/01/08/coordinate_systems.png) | 已核对本地引用与顺序 |
| 正射投影 | [orthographic_frustum.png](../img/01/08/orthographic_frustum.png) | 已核对本地引用与顺序 |
| 透视投影 | [perspective.png](../img/01/08/perspective.png) | 已核对本地引用与顺序 |
| 透视投影 | [perspective_frustum.png](../img/01/08/perspective_frustum.png) | 已核对本地引用与顺序 |
| 透视投影 | [perspective_orthographic.png](../img/01/08/perspective_orthographic.png) | 已核对本地引用与顺序 |
| 进入3D | [coordinate_systems_right_handed.png](../img/01/08/coordinate_systems_right_handed.png) | 已核对本地引用与顺序 |
| 进入3D | [coordinate_systems_result.png](../img/01/08/coordinate_systems_result.png) | 已核对本地引用与顺序 |
| 更加 3D | [coordinate_system_no_depth.mp4](../img/01/08/coordinate_system_no_depth.mp4) | 已核对本地引用与顺序 |
| Z缓冲 | [coordinate_system_depth.mp4](../img/01/08/coordinate_system_depth.mp4) | 已核对本地引用与顺序 |
| 更多的立方体！ | [coordinate_systems_multiple_objects.png](../img/01/08/coordinate_systems_multiple_objects.png) | 已核对本地引用与顺序 |

本仓库补充见[用一个三角形看懂齐次裁剪](08_coordinate_systems.md#用一个三角形看懂齐次裁剪)和[右裁剪平面示意图](../img/01/08/clip_space_triangle.png)。补充内容包括六平面公式、相同 $x_c$ 的越界对比、单顶点越界后保留四边形的算例，以及跨过 $w_c=0$ 时先裁剪的理由。示意图按文中的四分量坐标绘制。已核对裁剪交点、NDC 结果、图中文字、链接和锚点，并复查 10 次上游媒体引用的顺序和 9 处源码摘录。

## 09 · 摄像机

上游：[docs/01 Getting started/09 Camera.md](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/01%20Getting%20started/09%20Camera.md)；本地：[09_camera.md](09_camera.md)；底本 Git blob：`916702c01380dd950b141a6a28284c77c6f6bb32`；源码目标：`01_getting_started__07_camera`。

| 上游小节（保留原层级） | 本地小节 | 状态与说明 |
|---|---|---|
| H1 · 摄像机 | 摄像机 | 用观察矩阵模拟机位，沿用上一例的视角。 |
| H2 · 摄像机/观察空间 | 摄像机/观察空间 | 保留观察坐标系与三个轴示意。 |
| H3 · 1. 摄像机位置 | 1. 摄像机位置 | 保留初始 $(0,0,3)$ 和正 Z 朝向说明。 |
| H3 · 2. 摄像机方向 | 2. 摄像机方向 | 区分底本反向轴 $D$ 与本例 `camera_front`。 |
| H3 · 3. 右轴 | 3. 右轴 | 保持叉乘操作数的顺序与采用的轴约定一致。 |
| H3 · 4. 上轴 | 4. 上轴 | 区分世界参考上向量和正交化后的观察上轴。 |
| H2 · Look At | Look At | 保留基变换乘平移的公式和固定机位说明。保留窗口环绕案例及 XZ 圆周位置、朝原点的代码。 |
| H1 · 自由移动 | 自由移动 | 固定步幅案例演示每帧固定步幅和归一化右轴。 |
| H2 · 移动速度 | 移动速度 | 按时间移动的案例演示速度乘相邻读时差。首帧计时从资源加载完成之后开始。 |
| H1 · 视角移动 | 视角移动 | 由仅键盘进入默认键鼠模式。 |
| H2 · 欧拉角 | 欧拉角 | 保留俯仰、偏航、滚转示意及方向向量推导。 |
| H2 · 鼠标输入 | 鼠标输入 | 保留注册、虚拟光标、首次采样、灵敏度与俯仰钳制。 |
| H2 · 缩放 | 缩放 | 滚轮调整垂直 FOV，投影使用帧缓冲比例；保留完整回调与投影摘录。 |
| H1 · 摄像机类 | 摄像机类 | 默认入口使用 `07_camera/main.cpp` 内的 `Camera`，展示类定义、窗口用户指针与输入回调、观察矩阵与视野角访问、循环上传。保留底本相机类和调用程序链接。四元数译注见「缩放」末尾。 |
| H2 · 练习 | 练习 | 保留只能在 XZ 平面移动和手写 LookAt 两题及参考解答。 |

| 非标题教学案例 | 对应位置与源码/效果 | 状态 |
|---|---|---|
| 固定观察轴与环绕 | Look At；`01_getting_started__07_camera` 的环绕案例。 | 三个采样时刻机位在半径 10 的圆上，观察目标为原点，帧图有变化。 |
| 固定步幅和按帧间隔移动 | 自由移动、移动速度；空格切换键盘固定步幅和按时间移动。 | 模拟 W，固定模式每帧 0.05；时间间隔 0.7 秒时移动 1.75 单位。 |
| 欧拉角、鼠标及 FOV | 视角移动；默认启动。 | 回调注入检查首次输入无跳变，后续光标偏移改变观察矩阵，滚轮改变投影。 |
| 相机封装与练习 | 摄像机类、练习；`01_getting_started__07_camera` 默认入口。 | 按键与回调更新当前窗口关联的 `Camera`，矩阵由该对象生成。保留原教程参考程序和两道练习。 |

媒体：8 次上游引用，保留观察矩阵与三角函数推导及原有提示和资源链接。

| 上游媒体所在小节 | 本地资源 | 状态 |
|---|---|---|
| 摄像机/观察空间 | [camera_axes.png](../img/01/09/camera_axes.png) | 已核对本地引用与顺序 |
| Look At | [camera_circle.mp4](../img/01/09/camera_circle.mp4) | 已核对本地引用与顺序 |
| 移动速度 | [camera_smooth.mp4](../img/01/09/camera_smooth.mp4) | 已核对本地引用与顺序 |
| 欧拉角 | [camera_pitch_yaw_roll.png](../img/01/09/camera_pitch_yaw_roll.png) | 已核对本地引用与顺序 |
| 欧拉角 | [camera_triangle.png](../img/01/09/camera_triangle.png) | 已核对本地引用与顺序 |
| 欧拉角 | [camera_pitch.png](../img/01/09/camera_pitch.png) | 已核对本地引用与顺序 |
| 欧拉角 | [camera_yaw.png](../img/01/09/camera_yaw.png) | 已核对本地引用与顺序 |
| 缩放 | [camera_mouse.mp4](../img/01/09/camera_mouse.mp4) | 已核对本地引用与顺序 |

**历史验证（第 2 批）** MinGW GCC Debug 构建。使用临时隐藏窗口验证三个目标的全部启动入口：控制台位移案例、11 个渲染入口各 3 帧，以及非法参数退出。读取实际 uniform、深度测试状态和绘制数量，检查错误日志和帧图。输入对照使用模拟键盘状态和光标/滚轮回调。目视核对倾斜平面、深度开关、环绕机位的对照图。手动窗口交互、显示缩放、其他 preset 和 GPU 未在本批复验。第 3 批起改为下方记录的窗口交互。

**第 2 批历史复验** 恢复变换篇的职责说明，同步修正坐标系统篇的固定观察矩阵、默认深度缓冲和视口说明。重新构建后，11 个渲染入口各通过 3 帧，矩阵、绘制次数和深度状态断言通过，33 张帧图与修改前逐字节一致。用隐藏的 GLFW 窗口核对 `Camera` 用户指针转发、不同对象的状态隔离、首次鼠标采样、俯仰及 FOV 限制和横移距离。文档摘录、媒体和本地链接已复核。

**窗口交互与补充复验。** 隐藏窗口分别检查变换的空格循环与 `T` 输出、坐标系统的平面 EBO 和深度开启/关闭、相机的环绕、两种键盘步幅、光标与滚轮回调恢复。测量绘制数量、矩阵、状态和采样像素。着色器篇补回内嵌辅助函数与文件版类的职责，变换篇保留矩阵上传及复用顶点缓冲的解释，坐标系统篇保留齐次裁剪图解，摄像机篇补回固定逻辑步长累加与渲染插值。未复查其他工具链和显卡，也未逐篇复验全章教学深度。

本次审查还向 MinGW GCC Debug 构建生成的六个示例窗口发送 Windows 键盘消息，核对三角形、内嵌着色器、纹理、变换、坐标系统和摄像机的标题变化与 Esc 退出。重新读取固定提交的第 04–09 篇，核对小节、上游教学图片、练习去向及改动的源码摘录。文件着色器的拖放仍通过回调注入复验。

## 10 · 复习

上游：[docs/01 Getting started/10 Review.md](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/01%20Getting%20started/10%20Review.md)；本地：[10_review.md](10_review.md)；源码目标：`概念篇，无独立程序`。

| 上游小节（保留原层级） | 本地小节 | 状态与说明 |
|---|---|---|
| H1 · 复习 | 复习 | **已核验**。保留能力回顾、动手实验建议与光照章入口，订正变换与渲染顺序。 |
| H2 · 词汇表 | 词汇表 | **已核验**。保留 26 个词条及原有顺序，核准视口、NDC、VAO、uniform、纹理与坐标空间等定义。 |

| 非标题教学案例 | 对应位置与源码/效果 | 状态 |
|---|---|---|
| 入门回顾与 26 个术语 | 词汇表；概念篇。保留 26 个词条，逐项核对正文定义与本章各篇的用法。 | 已核验 |

媒体：0 次上游引用；公式：0 项；提示/译注：0 项；资源与练习链接：0 项。这些数量是盘点索引，不是验收结论。资源逐项去向见下表，其他教学条目见文末盘点。

## 第 1–4 批修订回顾

已纠正 OpenGL API/规范措辞、相机前后方向与叉乘约定、GLM 默认初始化说明，规范化变换与坐标系的单 H1；独立概念片段已明确标记，补回三角形 EBO、uniform 动画和平面透视的媒体引用。

前三批补齐着色器的动态 uniform 与文件读取、变换到摄像机的中间案例，以及 EBO 矩形与纹理的分步案例。第 4 批完成其余四篇的逐段复核，保留全部 8 张原教学图及顺序，并核准底本提示、窗口参考源码和 26 项词汇。

**正文对齐复核。** 《认识 OpenGL》恢复底本的 API、实现、版本与扩展讲解措辞；仍按规范纠正立即模式的版本历史及状态与图元的区别。《创建窗口》依次保留下载、构建、建立工程、链接、配置 GLAD 与附加资源，Conan 配置另置为仓库补充。《你好，窗口》恢复交换缓冲与轮询事件的基础循环、黑色窗口、输入、彩色清屏的讲解次序，完整实际循环放在「渲染」；初始化视口、当前上下文和 GLAD 适配保持已核验的写法。《复习》恢复导语之后紧接原顺序的 26 项词汇，仓库学习路线放在词汇表之后。没有再改动示例源码，本批窗口实测结果见前文。

## 非标题教学条目盘点

以下盘点记录原提示、练习要求及参考链接的对应位置。经订正的解释、公式和案例见各篇正文。

### 01 · OpenGL

提示与译注（已核对）：

- OpenGL：important。
- 核心模式与立即渲染模式：attention。
- 对象：note "译注"。
- 对象：attention。

参考资源与解答链接（已核对去向）：

- 附加资源：[opengl.org](https://www.opengl.org/)。
- 附加资源：[OpenGL registry](https://www.opengl.org/registry/)。

### 02 · 创建窗口

提示与译注（已核对）：

- 创建窗口：note "译注"，已恢复 GLEW 历史存档入口。
- 构建GLFW：Attention。
- Linux上的OpenGL库：Important。

参考资源与解答链接（已核对去向）：

- 附加资源：[GLFW: Window Guide](http://www.glfw.org/docs/latest/window_guide.html)。
- 附加资源：[Building applications](http://www.opengl-tutorial.org/miscellaneous/building-your-own-c-application/)。
- 附加资源：[GLFW with Code::Blocks](http://wiki.codeblocks.org/index.php?title=Using_GLFW_with_Code::Blocks)。
- 附加资源：[Running CMake](http://www.cmake.org/runningcmake/)。
- 附加资源：[Writing a build system under Linux](http://learnopengl.com/demo/autotools_tutorial.txt)。
- 附加资源：[Polytonic/Glitter](https://github.com/Polytonic/Glitter)。

### 03 · 你好，窗口

提示与译注（已核对）：

- 你好，窗口：Attention。
- 你好，窗口：Important。
- 视口：Important。
- 准备好你的引擎：Important。
- 渲染：Important。
- 参考源码：创建窗口与彩色清屏两个独立阶段的英文源码链接均已恢复。

### 04 · 你好，三角形

提示与译注（已核对正文位置）：

- 你好，三角形：note "译注"。
- 你好，三角形：Important。
- 你好，三角形：note "译注1"。
- 你好，三角形：Important。
- 你好，三角形：Important。
- 顶点输入：note "译注2"。
- 顶点输入：Important。
- 顶点着色器：Important。
- 编译着色器：Important。
- 片段着色器：Important。
- 着色器程序：Important。
- 链接顶点属性：Important。
- 顶点数组对象：Attention。
- 元素缓冲对象：Attention。
- 元素缓冲对象：Important。

原练习要求：

- 添加更多顶点到数据中，使用`glDrawArrays`，尝试绘制两个彼此相连的三角形：[参考解答](https://learnopengl.com/code_viewer_gh.php?code=src/1.getting_started/2.3.hello_triangle_exercise1/hello_triangle_exercise1.cpp)
- 创建相同的两个三角形，但对它们的数据使用不同的VAO和VBO：[参考解答](https://learnopengl.com/code_viewer_gh.php?code=src/1.getting_started/2.4.hello_triangle_exercise2/hello_triangle_exercise2.cpp)
- 创建两个着色器程序，第二个程序使用一个不同的片段着色器，输出黄色；再次绘制这两个三角形，让其中一个输出为黄色：[参考解答](https://learnopengl.com/code_viewer_gh.php?code=src/1.getting_started/2.5.hello_triangle_exercise3/hello_triangle_exercise3.cpp)

参考资源与解答链接（已核对正文位置）：

- 附加资源：[antongerdelan.net/hellotriangle](http://antongerdelan.net/opengl/hellotriangle.html)。
- 附加资源：[open.gl/drawing](https://open.gl/drawing)。
- 附加资源：[antongerdelan.net/vertexbuffers](http://antongerdelan.net/opengl/vertexbuffers.html)。
- 附加资源：[调试](https://learnopengl.com/#!In-Practice/Debugging)。
- 练习：[参考解答](https://learnopengl.com/code_viewer_gh.php?code=src/1.getting_started/2.3.hello_triangle_exercise1/hello_triangle_exercise1.cpp)。
- 练习：[参考解答](https://learnopengl.com/code_viewer_gh.php?code=src/1.getting_started/2.4.hello_triangle_exercise2/hello_triangle_exercise2.cpp)。
- 练习：[参考解答](https://learnopengl.com/code_viewer_gh.php?code=src/1.getting_started/2.5.hello_triangle_exercise3/hello_triangle_exercise3.cpp)。

### 05 · 着色器

四处提示分别位于以下正文位置：

- 输入与输出：Important。
- Uniform：Attention。
- Uniform：Important。
- 我们自己的着色器类：Important。

原练习要求：

- 修改顶点着色器让三角形上下颠倒：[参考解答](https://learnopengl.com/code_viewer.php?code=getting-started/shaders-exercise1)
- 使用uniform定义一个水平偏移量，在顶点着色器中使用这个偏移量把三角形移动到屏幕右侧：[参考解答](https://learnopengl.com/code_viewer.php?code=getting-started/shaders-exercise2)
- 使用`out`关键字把顶点位置输出到片段着色器，并将片段的颜色设置为与顶点位置相等（来看看连顶点位置值都在三角形中被插值的结果）。做完这些后，尝试回答下面的问题：为什么在三角形的左下角是黑的?：[参考解答](https://learnopengl.com/code_viewer.php?code=getting-started/shaders-exercise3)

参考资源与解答链接：

- Uniform：[动态颜色参考源码](https://learnopengl.com/code_viewer_gh.php?code=src/1.getting_started/3.1.shaders_uniform/shaders_uniform.cpp)。
- 更多属性！：[顶点颜色插值参考源码](https://learnopengl.com/code_viewer_gh.php?code=src/1.getting_started/3.2.shaders_interpolation/shaders_interpolation.cpp)。
- 从文件读取：[着色器类](https://learnopengl.com/code_viewer_gh.php?code=includes/learnopengl/shader_s.h)、[调用示例](https://learnopengl.com/code_viewer_gh.php?code=src/1.getting_started/3.3.shaders_class/shaders_class.cpp)。
- 练习：[参考解答](https://learnopengl.com/code_viewer.php?code=getting-started/shaders-exercise1)。
- 练习：[参考解答](https://learnopengl.com/code_viewer.php?code=getting-started/shaders-exercise2)。
- 练习：[参考解答](https://learnopengl.com/code_viewer.php?code=getting-started/shaders-exercise3)。

### 06 · 纹理

提示与译注（已核对正文位置）：

- 纹理：note "译注"。
- 纹理：Important。
- 纹理过滤：note "译注1"。
- 应用纹理：attention。
- 纹理单元：Important。

原练习要求：

- 修改片段着色器，**仅**让笑脸图案朝另一个方向看，[参考解答](https://learnopengl.com/code_viewer_gh.php?code=src/1.getting_started/4.3.textures_exercise1/textures_exercise1.cpp)
- 尝试用不同的纹理环绕方式，设定一个从`0.0f`到`2.0f`范围内的（而不是原来的`0.0f`到`1.0f`）纹理坐标。试试看能不能在箱子的角落放置4个笑脸：[参考解答](https://learnopengl.com/code_viewer_gh.php?code=src/1.getting_started/4.4.textures_exercise2/textures_exercise2.cpp)，[结果](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/01/06/textures_exercise2.png)。记得一定要试试其它的环绕方式。
- 尝试在矩形上只显示纹理图像的中间一部分，修改纹理坐标，达到能看见单个的像素的效果。尝试使用`GL_NEAREST`的纹理过滤方式让像素显示得更清晰：[参考解答](https://learnopengl.com/code_viewer_gh.php?code=src/1.getting_started/4.5.textures_exercise3/textures_exercise3.cpp)
- 使用一个uniform变量作为`mix`函数的第三个参数来改变两个纹理可见度，使用上和下键来改变箱子或笑脸的可见度：[参考解答](https://learnopengl.com/code_viewer_gh.php?code=src/1.getting_started/4.6.textures_exercise4/textures_exercise4.cpp)。

参考资源与解答链接（已核对正文位置）：

- 练习：[参考解答](https://learnopengl.com/code_viewer_gh.php?code=src/1.getting_started/4.3.textures_exercise1/textures_exercise1.cpp)。
- 练习：[参考解答](https://learnopengl.com/code_viewer_gh.php?code=src/1.getting_started/4.4.textures_exercise2/textures_exercise2.cpp)。
- 练习：[结果](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/01/06/textures_exercise2.png)。
- 练习：[参考解答](https://learnopengl.com/code_viewer_gh.php?code=src/1.getting_started/4.5.textures_exercise3/textures_exercise3.cpp)。
- 练习：[参考解答](https://learnopengl.com/code_viewer_gh.php?code=src/1.getting_started/4.6.textures_exercise4/textures_exercise4.cpp)。

### 07 · 变换

公式与推导（已核对对应位置）：向量（4 项）；向量与标量运算（1 项）；向量取反（1 项）；向量加减（2 项）；长度（8 项）；向量相乘（2 项）；点乘（9 项）；叉乘（1 项）；矩阵（1 项）；矩阵的加减（4 项）；矩阵的数乘（1 项）；矩阵相乘（3 项）；单位矩阵（2 项）；缩放（5 项）；位移（2 项）；旋转（8 项）；矩阵的组合（2 项）。

底本提示与译注（正文对应位置见上表）：

- 向量与标量运算：note "译注"。
- 点乘：Important。
- 矩阵的加减：note "译注"。
- 单位矩阵：Important。
- 位移：Important。
- 旋转：Important。
- 旋转：note "译注"。
- GLM：attention。
- GLM：Attention。

原练习要求：

- 使用应用在箱子上的最后一个变换，尝试将其改变为先旋转，后位移。看看发生了什么，试着想想为什么会发生这样的事情：[参考解答](https://learnopengl.com/code_viewer.php?code=getting-started/transformations-exercise1)
- 尝试再次调用`glDrawElements`画出第二个箱子，**只**使用变换将其摆放在不同的位置。让这个箱子被摆放在窗口的左上角，并且会不断的缩放（而不是旋转）。（`sin`函数在这里会很有用，不过注意使用`sin`函数时应用负值会导致物体被翻转）：[参考解答](https://learnopengl.com/code_viewer_gh.php?code=src/1.getting_started/5.2.transformations_exercise2/transformations_exercise2.cpp)

底本参考资源与解答链接：

- 拓展阅读：[线性代数的本质](https://www.youtube.com/playlist?list=PLZHQObOWTQDPD3MizzM2xVFitgF8hE_ab)。
- 拓展阅读：[中文字幕版本](http://space.bilibili.com/88461692#!/channel/detail?cid=9450)。
- 练习：[参考解答](https://learnopengl.com/code_viewer.php?code=getting-started/transformations-exercise1)。
- 练习：[参考解答](https://learnopengl.com/code_viewer_gh.php?code=src/1.getting_started/5.2.transformations_exercise2/transformations_exercise2.cpp)。

### 08 · 坐标系统

公式与推导（已核对对应位置）：透视投影（1 项）；把它们都组合到一起（1 项）。

底本提示与译注（正文对应位置见上表）：

- 裁剪空间：important。
- 透视投影：important。
- 把它们都组合到一起：important。
- 进入3D：important。

原练习要求：

- 对GLM的`projection`函数中的`FoV`和`aspect-ratio`参数进行实验。看能否搞懂它们是如何影响透视平截头体的。
- 将观察矩阵在各个方向上进行位移，来看看场景是如何改变的。注意把观察矩阵当成摄像机对象。
- 使用模型矩阵只让是3倍数的箱子旋转（以及第1个箱子），而让剩下的箱子保持静止。[参考解答](https://learnopengl.com/code_viewer.php?code=getting-started/coordinate_systems-exercise3)。

底本参考资源与解答链接：

- 练习：[参考解答](https://learnopengl.com/code_viewer.php?code=getting-started/coordinate_systems-exercise3)。

### 09 · 摄像机

公式与推导（已核对对应位置）：Look At（5 项）；欧拉角（3 项）。

底本提示与译注（正文对应位置见上表）：

- 1. 摄像机位置：important。
- 2. 摄像机方向：Attention。
- 自由移动：important。
- 缩放：Important。
- 摄像机类：Attention。

原练习要求：

- 看看你是否能够修改摄像机类，使得其能够变成一个**真正的**FPS摄像机（也就是说不能够随意飞行）；你只能够呆在xz平面上：[参考解答](https://learnopengl.com/code_viewer.php?code=getting-started/camera-exercise1)
- 试着创建你自己的LookAt函数，其中你需要手动创建一个我们在一开始讨论的观察矩阵。用你的函数实现来替换GLM的LookAt函数，看看它是否还能一样地工作：[参考解答](https://learnopengl.com/code_viewer.php?code=getting-started/camera-exercise2)

底本参考资源与解答链接：

- 练习：[参考解答](https://learnopengl.com/code_viewer.php?code=getting-started/camera-exercise1)。
- 练习：[参考解答](https://learnopengl.com/code_viewer.php?code=getting-started/camera-exercise2)。

### 10 · 复习
