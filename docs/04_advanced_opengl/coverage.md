# 第 04 章上游覆盖与验证记录

## 当前进度

第 8–10 批已提交。11 篇教程有 74 项底本标题映射。11 个主示例共 48 页。见[窗口对照](README.md#窗口对照)与[逐小节对应](#逐小节对应)。

中文底本：[LearnOpenGL-CN/LearnOpenGL-CN](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN)，分支 `new-theme`，固定提交 `331560886468e28f28326429334fc48470f9c27b`。同一篇的多个 H1 按本地单 H1 结构调整，逐节映射保留原始层级及对应位置。

## 待验收项

- **[第 47 批全仓回归](../../README.md#第-47-批全仓回归与交付审查)**　11 个正式目标走完 48 页并回到首页。47 页直接一致，几何着色器第 6 页的模型爆破在统一时钟后匹配。124 段摘录逐字匹配。
- **[第 43 批高级 OpenGL 章验收](#第-43-批高级-opengl-章验收)**　已提交（[`2f08d44`](https://github.com/with-fair-wind/OpenGL/commit/2f08d44d8b546ce9fe96d300bb327cd28c41b268)）。已核对 11 篇的标题映射、图序、源码摘录和 48 页窗口画面。补齐后视镜练习图，复测三处模型导入。整章的讲解深度、译义和可观察效果仍待人工确认。
- **[第 39 批全量回归](#第-39-批全量回归)**　已提交（[`a9cfe72`](https://github.com/with-fair-wind/OpenGL/commit/a9cfe72ea14194c4755561a9cce27f7dfb31c813)）。已核对本机两种配置的窗口和选定交互。画面语义和教程内容仍待人工验收。
- **[第 38 批源码与资源复审](#第-38-批源码与资源复审)**　已提交（[`aff1fe8`](https://github.com/with-fair-wind/OpenGL/commit/aff1fe8b04c2b28fd8c8d0ea967cd3cc9b7bf8ed)）。两套 MinGW GCC 配置均构建通过。[本批核对范围](../../README.md#第-38-批源码与资源核对范围)不含整章交互和画面验收。
- **[第 37 批内容复审](#第-37-批内容复审)**　已提交（[`7e6f07a`](https://github.com/with-fair-wind/OpenGL/commit/7e6f07a1496c9d0b53ca296eda92207ab21d902c)）。已核对底本结构、图序与源码摘录。正文、译注和案例适配仍待逐项人工验收。[构建核对](../../README.md#验证范围)覆盖 Debug 和 Release，本批未运行示例。
- **内容**　[第 20 批复审](#第-20-批内容复审)已提交（`6101fee`）。重点看多级标题、天空盒译注和多采样解析。动态环境捕获仍是概念说明。
- **实现**　[第 21 批 Debug](#第-21-批统一回归)（`ecd3a21`）与[第 22 批 Release](#第-22-批-release-回归)均覆盖 11 个目标、48 页对照。Release 最终桌面显示效果待人工确认。十万实例只验证绘制，未做性能基准。

## 第 43 批高级 OpenGL 章验收

**内容与资源**　对照固定提交复核 11 份中文源文件。74 个标题及层级按原顺序匹配[逐小节对应](#逐小节对应)，另定位 17 个提示块。底本 73 处仓库图片引用对应 67 个文件，按顺序和 Git blob 核对。[后视镜练习](05_framebuffers.md#练习)另有 1 张站外图，现可离线查看。11 篇的 124 段 C++ 和 GLSL 摘录均逐字匹配各自的 `main.cpp`。本批重点修订帧缓冲练习、模型法线与图元处理、共享矩阵和实例数的讲解。

**正式窗口**　在 Windows、Intel Iris Xe 上沿用第 39 批两个启用警告即错误的 MinGW GCC 构建目录。执行 `cmake --build build/review39/debug --target apps/04_advanced_opengl/all --parallel 6` 和对应的 `release` 命令。两套配置各运行 11 个正式程序，按空格走完 48 页并回到首页，含交互和尺寸变化各采集 139 个客户区状态。每个窗口从 1000 × 500 调到 640 × 320，另测 779 × 269、517 × 383，再回到 640 × 320 比对首页，恢复初始尺寸后按 Esc，退出码均为 0。

在 640 × 320 下逐页查看 Release 客户区截图，并比对两套配置的像素。47 页静态画面完全一致。《几何着色器》第 6 页左侧也一致，右侧随时间变化。三处修改涉及的 15 页静态画面与修改前 Release 逐像素一致。第 01–06 例在首页、第 08–11 例在末页测试移动（《立方体贴图》按 D，其余按 W）和滚轮缩放。每次按 R 均恢复该页初始画面。

| 示例 | 页数 | 观察结果 |
| --- | ---: | --- |
| [深度测试](01_depth_testing.md) | 4 | 前两页观察地面遮住箱体的范围。第 3 页左侧近白、右侧近黑，第 4 页分离表面后条纹消失。 |
| [模板测试](02_stencil_testing.md) | 3 | 首页移动时左边的空心矩形固定，右边的场景改变。双箱重叠时，逐个描边能看见前箱与后箱的分界。 |
| [混合](03_blending.md) | 3 | 丢弃后草叶周围的白底消失。另两页在红蓝窗重叠处分别检查深度写入和排序的影响。 |
| [面剔除](04_face_culling.md) | 3 | 改变正面定义后看到箱内壁。第 2 页按朝向着色，第 3 页开启背面剔除后能从箱内看到另一个箱子。 |
| [帧缓冲](05_framebuffers.md) | 7 | 首页两侧相同，线框页右边可见屏幕四边形的对角线。依次检查反相、两种灰度、锐化、模糊和边缘。 |
| [立方体贴图](06_cubemaps.md) | 4 | 第 1 页横移时比较远山位置，第 2 页改变天空盒绘制顺序后两侧一致。箱子和舞台各可观察反射、折射。 |
| [高级数据](07_advanced_data.md) | 2 | 两种布局的三角形一致。在第 2 页按 C，两侧同步换色，切回第 1 页颜色保持，再按 C 恢复。 |
| [高级 GLSL](08_advanced_glsl.md) | 5 | 依次检查点大小、窗口坐标分色、正反面纹理和深度覆盖。共享 UBO 页按 W 只有右侧变化，滚轮改变两侧投影。 |
| [几何着色器](09_geometry_shader.md) | 7 | 四点依次传递、变成线和三种房子。第 6 页两次采集间仅右侧木箱碎片移动，第 7 页可见黄色法线。 |
| [实例化](10_instancing.md) | 5 | 前两页两侧各自相同，第 3 页按编号缩放。第 4 页普通与实例绘制的 320 × 320 画面有 8 个像素不同，单通道最大差 1。第 5 页右侧十万实例的岩石带更密。 |
| [抗锯齿](11_anti_aliasing.md) | 5 | 窗口和离屏纹理均报告 4 个样本。第 3 页硬件解析和着色器平均的结果相同。第 4 页检查灰度，第 5 页观察放大边缘，另测两种非等比例尺寸并恢复。 |

**模型导入与异常**　《立方体贴图》《几何着色器》《实例化》都在三角化后按图元分组，跳过点和线，在复制顶点前检查法线。节点失败会逐层返回，整份模型没有三角形时会报告路径。以下测试在两种配置的临时副本中进行，仓库资源保持原样。

- 只改资源根目录，分别替换 `stage.obj`、`crate.obj`、`rock.obj`、`planet.obj`。每套配置的 4 个纯点和 4 个纯线输入均报告 `No triangle faces in model` 和路径，退出码为 1。分别给原模型追加点和线后，4 组输入的所有静态页及爆破页左侧均与正式窗口一致。
- 另编译关闭自动生成法线的副本。三例遇到缺法线的三角形时均给出网格名和文件路径，退出码为 1。木箱自带法线，在这份副本中将爆破时间固定为 0.75 秒，原模型和混合模型的第 6 页在两种配置下四幅画面完全一致。

**验收边界**　本批未测鼠标转向、跨 DPI 移动、其他显卡和工具链，也未测十万实例的帧率。后视镜、自选核、反射贴图仍为原有练习，动态环境捕获保留概念说明。标题、资源和摘录检查不代替逐段人工审阅。

## 第 39 批全量回归

本章 11 个正式目标在 MinGW GCC Debug 和 Release 下均通过启动、缩放、恢复与 Esc 退出检查。每套配置记录 48 个状态，47 对客户区画面摘要一致。另有 1 对动态画面在临时副本中对齐时间后摘要一致。[构建、采集与对照方法](../../README.md#第-39-批回归方法与结果)

空格走完 48 页并回到各例第 1 页。仅几何着色器第 6 页的模型爆破出现动态差异。《帧缓冲》和《几何着色器》各自第 2 页右侧的线条较细，稀疏采样只得到背景色，复测整个右半区分别得到 2 种和 5 种像素值。

另测深度示例 W 移动与 R 复位。高级数据第 1 页按 C 换色后切到第 2 页，换色结果保持一致，再按 C 恢复初始摘要。抗锯齿程序在两套配置下都报告窗口和离屏纹理各 4 个样本。

## 第 38 批源码与资源复审

11 个目标的 44 段内嵌着色器编译通过。按资源路径和材质引用去重共 20 个文件。混合示例的草和窗户与教程图片一致，天空盒的 6 张 JPEG 均为 2048 × 2048，内容与[来源表](../../assets/chapter04_resources.md)记录的 Git 对象一致。几何着色器读取箱子模型，立方体贴图示例读取舞台模型。

[实例化](../../apps/04_advanced_opengl/10_instancing/main.cpp)使用 Assimp 导入行星和岩石，颜色由着色器计算。删除了未调用的 stb_image 实现、释放器和该目标的 `stb::stb` 依赖。独立导入得到 1 024 和 120 个三角形。修改后用临时副本隐藏窗口，在第一次交换缓冲后请求退出。首帧绘制成功，退出码为 0。未覆盖其余页面。

## 第 37 批内容复审

本章 11 篇中文底本的 Git 对象与固定提交一致。按正文顺序核对 74 个标题及其层级，定位 17 个提示块。下表按引用次数统计与底本文件一致的图片（含普通链接）和逐字匹配本章示例文件的 C++、GLSL 代码块。各篇原有逐节映射和历史验证记录保留。

| 教程 | 底本标题 | 图片 | 源码摘录 | 复审要点与修订 |
| --- | ---: | ---: | ---: | --- |
| [01 深度测试](01_depth_testing.md) | 6 | 7 | 8 | 深度比较、提前测试、非线性深度可视化和深度冲突。 |
| [02 模板测试](02_stencil_testing.md) | 3 | 3 | 10 | 模板比较、写掩码和两物体轮廓的绘制顺序。 |
| [03 混合](03_blending.md) | 5 | 12 | 11 | 区分丢弃透明片段与按距离排序混合。 |
| [04 面剔除](04_face_culling.md) | 4 | 3 | 2 | 顺逆时针和正面定义。原题还要求重排顶点。 |
| [05 帧缓冲](05_framebuffers.md) | 12 | 7 | 13 | 补两个 FBO 间复制颜色的步骤。反相、灰度、锐化、模糊、边缘检测均属正文，后视镜与自选核是两题。 |
| [06 立方体贴图](06_cubemaps.md) | 11 | 10 | 14 | 六面加载、天空盒优化、反射和折射。保留动态捕获说明与反射贴图题的材质字段、纹理单元提示。 |
| [07 高级数据](07_advanced_data.md) | 3 | 0 | 7 | 分段填充、重新组织顶点数据及缓冲间复制。 |
| [08 高级 GLSL](08_advanced_glsl.md) | 14 | 5 | 15 | 内建变量、接口块、std140 布局和四个程序共享矩阵。 |
| [09 几何着色器](09_geometry_shader.md) | 5 | 11 | 17 | 从点生成房子，再对模型做爆破和法线可视化。 |
| [10 实例化](10_instancing.md) | 3 | 5 | 16 | 从实例编号到逐实例矩阵属性，保留小行星带案例。 |
| [11 抗锯齿](11_anti_aliasing.md) | 8 | 10 | 10 | 补窗口多重采样的存储量算例。区分格式请求、实际样本数、解析和逐样本读取。 |
| **合计** | **74** | **73** | **123** | |

另有后视镜效果图 1 处为站外链接。底本「后期处理」下跳级的「反相」「灰度」按直接子节核对。「模糊」「边缘检测」仍在「核效果」下。颜色复制示例按 [OpenGL 3.3 Core §4.3](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) 限定为等尺寸、同格式、单采样的不同附件。

## 第 22 批 Release 回归

[MinGW GCC Release](../../README.md#验证范围) 基于 `ecd3a21`。11 个正式目标均无参数启动，缩放再恢复，Esc 退出码均为 0，标准错误为空。用帧缓冲示例验证了两块 96 DPI 屏幕间的窗口移动。以下画面和异常路径用临时副本核对，画面取自交换前的后缓冲。

11 个程序循环翻页及恢复尺寸后均回到初始画面。47 页与 Debug 逐字节一致。几何着色器第 6 页的爆破位移随时间改变，已再次取样确认。10 个三维示例分别验证了移动、滚轮、鼠标转向与 R 复位。高级数据按 C 同步换色。

05 和 11 分别在检查时绑定无附件的帧缓冲，均报告不完整并返回 1。正常运行 11 时窗口和离屏纹理均为 4 样本。临时副本请求窗口 0 样本，收到降级提示，离屏纹理仍为 4 样本。

## 第 21 批统一回归

以 `6101fee` 和第 21 批修复为基准，使用 [Windows MinGW GCC Debug](../../README.md#验证范围) 与 GTX 1660。11 个目标均无参数启动，客户区从 1000×500 缩至 849×403 后恢复，Esc 退出码均为 0，标准错误为空。空格逐页检查 48 页的标题和画面，回到首页及恢复尺寸后的客户区 RGB 均与启动画面一致。

| 目标后缀 | 页数 | 窗口操作与画面 |
|---|---:|---|
| [`01_depth_testing`](../../apps/04_advanced_opengl/01_depth_testing/main.cpp) | 4 | 深度比较、深度写入、线性化与共面冲突。 |
| [`02_stencil_testing`](../../apps/04_advanced_opengl/02_stencil_testing/main.cpp) | 3 | 模板遮罩、双箱轮廓及轮廓分组。 |
| [`03_blending`](../../apps/04_advanced_opengl/03_blending/main.cpp) | 3 | 草叶丢弃、玻璃深度写入与远近排序。 |
| [`04_face_culling`](../../apps/04_advanced_opengl/04_face_culling/main.cpp) | 3 | 切换正面定义、剔除方向和箱内视角。 |
| [`05_framebuffers`](../../apps/04_advanced_opengl/05_framebuffers/main.cpp) | 7 | 直接绘制与纹理输出、线框、反相、灰度、锐化、模糊和边缘。 |
| [`06_cubemaps`](../../apps/04_advanced_opengl/06_cubemaps/main.cpp) | 4 | 比较平移、天空盒绘制顺序及箱体和模型的反射与折射。 |
| [`07_advanced_data`](../../apps/04_advanced_opengl/07_advanced_data/main.cpp) | 2 | 两种映射方式下左右颜色相同。按 C 同步换色，再按恢复。 |
| [`08_advanced_glsl`](../../apps/04_advanced_opengl/08_advanced_glsl/main.cpp) | 5 | 点大小、窗口坐标、正反面、片段深度和四程序共享矩阵。 |
| [`09_geometry_shader`](../../apps/04_advanced_opengl/09_geometry_shader/main.cpp) | 7 | 点、线、房子、模型爆破和法线。第 7 页用静态模型核对复位。 |
| [`10_instancing`](../../apps/04_advanced_opengl/10_instancing/main.cpp) | 5 | 前两页两侧输出相同，后续按实例编号缩放并查看一千和十万块岩石。 |
| [`11_anti_aliasing`](../../apps/04_advanced_opengl/11_anti_aliasing/main.cpp) | 5 | 窗口与离屏多采样、两种解析、灰度和局部放大。窗口与多采样纹理均报告 4 个样本。 |

- **相机与等效画面**　除 07 外，每例选一个三维场景发送 W、滚轮、鼠标移动及 R。画面随输入变化，复位后与操作前一致。09 使用第 7 页验证复位，避免第 6 页爆破相位影响比较。05 第 1 页、06 第 2 页、07 两页、09 第 1 页以及 10 前两页左右 RGB 相同，符合这些页演示等效路径的目的。
- **离屏与降级**　临时副本将 05 的首个颜色附件从 500×500 缩到 403×403 后恢复，读回尺寸与预期一致。11 改为请求 0 个窗口样本，标题显示 `Window MSAA unavailable`，切至第 2 页仍能使用 4 样本纹理。05 和 11 分别以无效宽度分配颜色附件，均报告帧缓冲不完整并返回 1。

## 第 20 批内容复审

以[第 19 批](../../README.md#验证范围)提交 `f7ccb98` 为基准，按固定中文底本检查 11 篇的 74 项标题和媒体顺序。123 段源码摘录逐字匹配对应文件，73 处底本媒体引用的文件内容与固定版本一致。

| 教程 | 源码摘录 | 底本媒体引用 | 复审要点与修订 |
|---|---:|---:|---|
| [01 深度测试](01_depth_testing.md) | 8 | 7 | 核对比较函数、深度写入、深度可视化及共面冲突。 |
| [02 模板测试](02_stencil_testing.md) | 10 | 3 | 核对模板比较、写掩码、描边两遍绘制与状态恢复。 |
| [03 混合](03_blending.md) | 11 | 12 | 核对草叶丢弃、透明混合、深度写入和玻璃绘制顺序。 |
| [04 面剔除](04_face_culling.md) | 2 | 3 | 区分修改正面判定和重排顶点。顺时针重排仍是原练习。 |
| [05 帧缓冲](05_framebuffers.md) | 13 | 7 | 核对附件、反相、灰度与卷积，修复双核公式分隔。保留后视镜和自选核练习。 |
| [06 立方体贴图](06_cubemaps.md) | 14 | 10 | 补回并修正天空盒距离译注。核对反射、折射与反射贴图练习的三条提示。 |
| [07 高级数据](07_advanced_data.md) | 7 | 0 | 核对数据分段、映射、复制与顶点属性偏移。 |
| [08 高级 GLSL](08_advanced_glsl.md) | 15 | 5 | 核对内建变量、接口块和四程序共享矩阵。用源码中的 `uniform_buffer` 说明更新目标。 |
| [09 几何着色器](09_geometry_shader.md) | 17 | 11 | 核对点到房子、模型爆破和法线可视化的输入输出及图元结束位置。 |
| [10 实例化](10_instancing.md) | 16 | 5 | 修复开头粘连，恢复模型加载回链。核对实例编号、属性除数与小行星矩阵占用的属性位置。 |
| [11 抗锯齿](11_anti_aliasing.md) | 10 | 10 | 补回两类附件与读写目标的说明。核对默认窗口、离屏解析、灰度及逐样本读取。 |

《帧缓冲》和《立方体贴图》的练习随父标题调整为 H3。《帧缓冲》底本从 H1「后期处理」直接跳到 H3「反相」「灰度」，本地把这两节列为「后期处理」的直接子节，模糊和边缘检测仍归入「核效果」。

第 20 批只做文档和源码静态复审。下列运行与画面记录来自此前各批。

## 分批验证记录

第 01–04、05–07、08–11 例分别为 13、13、22 页。已在 MinGW GCC Debug / GTX 1660 上分批运行，专项检查包括卷积读回、模型绘制、实例化和 MSAA。表中的复核结论仅覆盖对应条目。

### 第 10 批 · 08–11 窗口对照与正文复核 · 已提交 `e6a50b5`

沿用 [LearnOpenGL CN 中文底本](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/tree/331560886468e28f28326429334fc48470f9c27b/docs/04%20Advanced%20OpenGL)，分支 `new-theme`，提交 `331560886468e28f28326429334fc48470f9c27b`。源文件与 30 项标题见[逐小节对应](#逐小节对应)。操作见[窗口对照](README.md#窗口对照)，页码从 1 开始，取代本批四篇的历史模式编号。

| 英文核校 | 讲解与案例 | 保留差异的原因 |
| --- | --- | --- |
| [高级 GLSL](https://learnopengl.com/Advanced-OpenGL/Advanced-GLSL) | 内建变量、接口块、Uniform 块、布局与绑定、四程序共享矩阵。保留 800 像素分屏和 Lights 绑定点 2 的例子。 | 点大小限制在正值范围内，按右视口原点求中线。正背面分别保留并采样两张纹理。ExampleBlock 尾部补齐到 160 字节，实际 Matrices 块为 128 字节，每个视口分别更新。保守深度只讲语义与版本。 |
| [几何着色器](https://learnopengl.com/Advanced-OpenGL/Geometry-Shader) | 从点生成线，插入传递阶段，再到三种房子、模型爆破与法线。保留两次绿点图、接口块与独立数组两种写法的说明。 | 用放大的彩色点便于逐点核对。每次发射均重写输出。用带纹理木箱替代背包，投影前计算面法线。法线可视化改用模型顶点法线，两端分别投影。 |
| [实例化](https://learnopengl.com/Advanced-OpenGL/Instancing) | 普通循环、uniform 数组、实例属性、编号缩放、小行星变换、逐网格实例化与十万实例。 | 用编号区分颜色，批量上传偏移。旋转使用弧度，四列属性各设除数。自制模型每千个实例绕一周，固定种子便于比较。保留原图参数，按实际网格数计算调用数。 |
| [抗锯齿](https://learnopengl.com/Advanced-OpenGL/Anti-Aliasing) | SSAA、覆盖图组、译者阅读、窗口 MSAA、两种离屏附件、解析与灰度、逐样本读取。 | 区分覆盖、着色和测试频率。窗口提示与实际样本数分开。单采样对照使用独立附件。用局部纹理坐标定位样本，补充等权平均与五倍局部放大。 |

依据见 [OpenGL 3.3 Core](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) 的顶点数组、Uniform 块、多重采样与帧缓冲操作，[GLSL 3.30](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf) 的接口、内建变量、几何发射与纹理读取，[保守深度扩展](https://registry.khronos.org/OpenGL/extensions/ARB/ARB_conservative_depth.txt) 和 [GLFW 3.4 窗口提示](https://www.glfw.org/docs/3.4/window_guide.html#window_hints_fb)。

- **内容与资源**　58 段摘录（15、17、16、10）逐字匹配各自的 `main.cpp`。底本图示按顺序检查 31 次引用（5、11、5、10，计入重复图），文件与图片清单的 Git blob 哈希一致。保留各级标题、译注、链接和附加资源。另列 [22 张窗口截图](../img/04/README.md#本仓库实测图)。
- **实现**　Windows、MinGW GCC Debug、GTX 1660。四个目标构建通过。逐页检查 5 + 7 + 5 + 5 页，空格按下及重复事件、循环回首页、首页缩放到 761 × 517 和 971 × 351、Esc 退出。各例末页逐键验证 WASD、滚轮及 R 复位，复位后与原画面一致。四例退出码均为 0，标准错误为空。09 第 6 页间隔约 0.52 秒复采，左侧不变，右侧变化。11 两种缩放尺寸下都翻遍离屏页，回到首页画面一致。
- **像素复核**　初始客户区 1000 × 500，逐像素比较左右各 500 × 500 的 RGB。09 第 1 页、10 第 1、2 页完全一致。10 第 4 页有 28 个像素不同，单通道最大差 4 个 8 位色阶。11 窗口实测、离屏请求及纹理目标实测均为 4 样本，第 3 页两种解析有 61 个像素不同，单通道最大差 1 个色阶。两组结果保留实测差异，未断言逐位相同或具体成因。
- **边界**　未测真实鼠标转向、窗口无 MSAA 的提示分支、附件分配失败、其他平台或显卡。十万实例仅验证绘制，未测帧率。

### 第 9 批 · 05–07 窗口对照与正文复核 · 已提交 `8119fe5`

沿用 [LearnOpenGL CN 中文底本](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/tree/331560886468e28f28326429334fc48470f9c27b/docs/04%20Advanced%20OpenGL)，分支 `new-theme`，提交 `331560886468e28f28326429334fc48470f9c27b`。源文件与 26 项标题见[逐小节对应](#逐小节对应)。操作见[窗口对照](README.md#窗口对照)，页码从 1 开始，取代本批三篇的历史模式编号。

| 英文核校 | 讲解与案例 | 保留差异的原因 |
| --- | --- | --- |
| [帧缓冲](https://learnopengl.com/Advanced-OpenGL/Framebuffers) | 按读写目标、完整性、两种附件、两遍绘制、反相、两种灰度和三个核的顺序展开。保留屏幕边缘译注、后视镜及自选核练习。 | 允许仅深度目标，区分绑定与附加。3.3 核心用组合深度模板纹理或 RBO，补充读回和窗口交换边界。沿用程序格纹，颜色纹理按单视口大小分配。核按实际纹素间距取样，说明权重和与负响应。 |
| [立方体贴图](https://learnopengl.com/Advanced-OpenGL/Cubemaps) | 六面顺序、纹理参数、加载、去平移、先画与后画、反射、折射、动态环境原理和反射贴图练习。 | 按轴向和实际文件说明正负 Z。区分裁剪、NDC 与窗口深度，后画用 `GL_LEQUAL`，不推断固定性能收益。保留背包教学图，实际导入 stage.obj。恢复折射率表，明确入射方向、相对折射率与单界面近似。练习资源按纳米装与环境光贴图字段说明。 |
| [高级数据](https://learnopengl.com/Advanced-OpenGL/Advanced-Data) | 预留、分段上传、映射和解除映射、交错与分块、两种绑定方式复制。 | 字节范围用半开区间。原文位置、法线、UV 三块的步骤保留，程序用位置与颜色说明相同步长规则。暂存缓冲留出 36 字节，范围映射与整体映射采用不同指针起点。两种复制源均可在窗口切换。 |

核校依据包括 [OpenGL 3.3 Core](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) §2.9、§3.8.10、§4.1.5、§4.4，[GLSL 3.30](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf) 的几何及纹理函数、[独立模板纹理扩展](https://registry.khronos.org/OpenGL/extensions/ARB/ARB_texture_stencil8.txt)和 [GLFW 3.4 输入说明](https://www.glfw.org/docs/3.4/input_guide.html)。

- **内容与资源**　34 段源码（13、14、7）逐字匹配对应 `main.cpp`。17 个本地底本图像文件（7、10、0）按引用顺序和图片清单的 Git blob 哈希复核。后视镜练习的外部效果图与解答链接保留。三篇标题、提示、练习、进阶、回顾、下一节及本地链接和锚点已核对。
- **窗口与画面**　Windows、MinGW GCC Debug、GTX 1660。三个目标共 13 页，验证空格翻页、忽略重复事件、回到首页、窗口标题、缩放至 761 × 517 和 971 × 351、Esc 退出。05、06 末页逐键检查 W/A/S/D、滚轮与 R 复位。05 在两种缩放尺寸下重走全部页并确认返回首页画面一致。07 在两种映射下切换颜色。三个程序退出码为 0，标准错误为空。见[双视口截图](../img/04/README.md#本仓库实测图)。
- **像素复核**　初始视角下，直接渲染与回贴、天空盒先画与后画、交错与分块均得到相同的左右像素。07 换色后左右仍一致。用截图原色逐像素验证反相和两种灰度。锐化、模糊与边缘检测各取含边界的 101 × 101 个位置，按边缘延拓独立计算，三个通道的最大绝对误差分别为 0、0.5、0 个 8 位色阶。
- **边界**　未测鼠标转向、其他工具链和显卡、异常注入、性能及本批之外示例。动态捕获为原文概念，后视镜、自选滤镜和反射贴图保留为练习。

### 第 8 批 · 01–04 窗口对照与正文复核 · 已提交 `fccad7f`

沿用 [LearnOpenGL CN 固定底本](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/tree/331560886468e28f28326429334fc48470f9c27b/docs/04%20Advanced%20OpenGL)（`new-theme`，`331560886468e28f28326429334fc48470f9c27b`）。[逐小节对应](#逐小节对应)列出文件路径和 18 项标题，前四例按[窗口页码](README.md#窗口对照)查找。以下记录优先于历史模式编号与旧稿行号。

| 英文核校 | 保留的教学步骤 | 技术修订与仓库补充 |
| --- | --- | --- |
| [深度测试](https://learnopengl.com/Advanced-OpenGL/Depth-testing) | 由箱子遮挡引出比较与只读，推导投影深度并反算，再复现共面冲突和三种处理办法。 | 区分比较与写入。先让橙箱写深度，只改变蓝箱写掩码。区分观察空间轴向距离除以远裁剪距离与严格归一化。第 4 页对照共面和抬高，切出时恢复普通视角。 |
| [模板测试](https://learnopengl.com/Advanced-OpenGL/Stencil-testing) | 空心矩形、比较和写入掩码、三种测试结果、八种操作、双箱描边与重叠物体。 | 写掩码为零会保留旧值。用剪裁测试限制清除范围，比较合并描边与逐个清模板的结果，说明绘制顺序的限制。 |
| [混合](https://learnopengl.com/Advanced-OpenGL/Blending) | 草叶阈值、边缘译注、混合因子与方程、半透明窗户、按距离逆序遍历和排序局限。 | 草叶原图含中间 alpha。分开计算 RGB 和 alpha，交换部分玻璃的红蓝通道便于辨层。分别改变深度写入和排序，稳定排序保留等距对象。 |
| [面剔除](https://learnopengl.com/Advanced-OpenGL/Face-culling) | 环绕顺序、正面定义、剔除目标、反向顶点练习和解答链接。 | 按窗口坐标判断朝向。保留相同三角形时 `gl_FrontFacing` 仍可能不同。补充箱内观察，保留反向顶点为练习，不承诺固定性能收益。 |

依据包括 [OpenGL 3.3 Core](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) §3.6.1、§4.1.2、§4.1.4–5、§4.1.7、§4.2.2–3，[GLSL 3.30](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf) §6.4.4、§7.2，以及 GLFW 3.4 的[输入](https://www.glfw.org/docs/3.4/input_guide.html)和[窗口](https://www.glfw.org/docs/3.4/window_guide.html)说明。

- **内容与引用**　按原顺序核对四篇教学图和行内资源，保留提示、练习及附加链接。31 段 C++ / GLSL 摘录（8、10、11、2）与对应 `main.cpp` 连续文本逐字匹配。已检查本地链接、锚点及[实测截图](../img/04/README.md#本仓库实测图)。
- **运行与画面**　Windows、MinGW GCC Debug、GTX 1660。四个目标构建通过，逐页查看 13 张双视口截图。验证空格翻页、重复按键事件、回到首页、标题、两种窗口尺寸（761 × 517、971 × 351）及 Esc 正常退出。每例末页分别验证 W 移动和滚轮缩放，按 R 后画面恢复。退出码均为 0，标准错误为空。
- **边界**　本批未复跑 05–11，未逐键测试 A/S/D 或实测鼠标转向，未覆盖其他工具链、显卡与性能基准。

## 历史记录

第 8 批前的 48 个模式按旧版程序记录。当前 48 页是左右同时显示的对照页，使用下方逐小节表的页码。旧版模式编号不能直接当作当前页码。

### 六章正文修订 · `24e519b`

此前仅改来源的 9 篇也已修订。保留原图与窗口模式的区别，尤其是点大小与正背面案例。旧稿本身已有改写，以下列出本次恢复的主要段落及仍与底本有别的处理。

| 本地教程与固定版原段 | 恢复或复核的讲解 | 技术纠错、代码适配与补充 |
| --- | --- | --- |
| [深度测试](01_depth_testing.md) · [底本 L85](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/04%20Advanced%20OpenGL/01%20Depth%20testing.md?plain=1#L85) | 从深度比较、线性映射和透视分布到深度显示与冲突 | 用正的观察深度推导，区分除以远平面和严格归一化。写掩码、提前测试与模式选择另作说明。 |
| [模板测试](02_stencil_testing.md) · [底本 L17](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/04%20Advanced%20OpenGL/02%20Stencil%20testing.md?plain=1#L17) | 对照空心矩形图理解 0 和 1，再展开比较、写入与轮廓 | 区分比较掩码、写掩码和测试结果。矩形中央与外部都不通过等于 1 的测试。 |
| [混合](03_blending.md) · [底本 L9](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/04%20Advanced%20OpenGL/03%20Blending.md?plain=1#L9) | 透明度、草叶丢弃、玻璃混合与绘制顺序 | 区分透明纹素、深度写入和混合因子，补充预乘约定及排序局限。 |
| [面剔除](04_face_culling.md) · [底本 L9](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/04%20Advanced%20OpenGL/04%20Face%20culling.md?plain=1#L9) | 从立方体可见面数到环绕顺序、剔除与练习 | 说明剔除工作的范围以及保留相同几何面时正背面分类仍可能不同。 |
| [帧缓冲](05_framebuffers.md) · [底本 L151](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/04%20Advanced%20OpenGL/05%20Framebuffers.md?plain=1#L151) | 创建、检查和绑定帧缓冲，三步绘制、后期处理和邻域取样 | 区分颜色附件与纯深度目标。仓库按实际纹理尺寸计算一个纹素的偏移，保留锐化、模糊、边缘检测及后视镜与自定义核两题。 |
| [立方体贴图](06_cubemaps.md) · [底本 L256](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/04%20Advanced%20OpenGL/06%20Cubemaps.md?plain=1#L256) | 立方体贴图方向、天空盒顺序、镜面与水中手臂的例子、动态环境 | 以实际轴向和资源为准，统一入射方向和法线空间。动态捕获为原理说明，当前模型演示用静态环境。反射贴图练习按材质字段、遮罩来源与纹理单元分别提示。 |
| [高级数据](07_advanced_data.md) · [底本 L9](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/04%20Advanced%20OpenGL/07%20Advanced%20Data.md?plain=1#L9) | 从缓冲用途到分段写入、映射、解除映射与复制 | 说明非零偏移、指针有效期、映射失败及返回值检查，保留两种映射方式。 |
| [高级 GLSL](08_advanced_glsl.md) · [底本 L23](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/04%20Advanced%20OpenGL/08%20Advanced%20GLSL.md?plain=1#L23) | 裁剪 z 改变点大小、左右分屏、正背面、接口块与共享矩阵 | 区分裁剪 z 和观察距离。实际点大小取自 `gl_VertexID`，正背面用颜色对照。块布局、绑定点与块大小按规范解释。 |
| [几何着色器](09_geometry_shader.md) · [底本 L184](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/04%20Advanced%20OpenGL/09%20Geometry%20Shader.md?plain=1#L184) | 从点偏移到条带、绿色房子、彩色屋顶，再到爆破和法线 | 每次发射前重新写输出。模型、模式顺序和截图时刻按实际目标标注。 |
| [实例化](10_instancing.md) · [底本 L197](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/04%20Advanced%20OpenGL/10%20Instancing.md?plain=1#L197) | 从重复绘制到实例化数组和小行星带 | 保留同一网格与不同世界变换的关系，矩阵属性和实例步进按实际布局说明。 |
| [抗锯齿](11_anti_aliasing.md) · [底本 L23](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/04%20Advanced%20OpenGL/11%20Anti%20Aliasing.md?plain=1#L23) | 放大立方体边缘、像素覆盖、窗口及离屏多重采样 | 区分子样本测试、着色频率和解析。自定义读取按整数纹素坐标与样本索引说明。 |

**验证范围**　六章 45 篇的 455 个围栏块及 367 处媒体引用与修订前一致，本地链接和锚点可解析。按各章引用规则核对了 326 处源码摘录，另有 11 个独立概念或配置片段。本轮仅改文档，未重新构建或运行示例。

### 修订前复审记录 · 第 04 章

> **历史记录**　以下复审意见、本地行号和未改正文的篇数对应修订前的工作区。原段链接及依据保留供复查。正文处理结果见上表，当前范围见[待验收项](#待验收项)。

修订前除《高级数据》和《实例化》外，9 篇只更新来源。9 篇的各级教学主题有对应位置，但固定中文底本与当时的正文有大范围旧改写。下表定位原段落中仍有实质差异的部分，按技术纠错、仓库示例适配或文字待恢复说明。既有代码与效果覆盖记录继续有效，当时尚未验收正文措辞。

对照 `606ca02`，其中 8 篇在「本仓库示例」之前的内容未变。《深度测试》第 126 行改为在窗口内切换模式。正文措辞差异在旧稿中已经存在。

| 篇与段落 | 差异、原因与待处理项 | 英文原文与规范核对 |
| --- | --- | --- |
| [深度测试](01_depth_testing.md)开头、「深度值精度」「防止深度冲突」 · [中文底本 L192](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/04%20Advanced%20OpenGL/01%20Depth%20testing.md?plain=1#L192) | 底本从前章有遮挡的箱子起笔，现为深度定义和职责概览。保留开启、只读、`GL_ALWAYS`、深度可视化及箱底共面案例。窗口深度和观察距离的区分、线性反算与精度是必要纠错。第 134–146 行已有抬高箱子的实际对照，可恢复开头回接上节箱子的观察引导。第 124 行「启动模式 4」宜与第 126 行“从默认画面按四次空格”统一。 | [英文 Depth testing](https://learnopengl.com/Advanced-OpenGL/Depth-testing) · [OpenGL 3.3 Core §2.13、§4.1.5、§4.2.3](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) |
| [模板测试](02_stencil_testing.md)导语、「模板函数」「物体轮廓」 · [中文底本 L66](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/04%20Advanced%20OpenGL/02%20Stencil%20testing.md?plain=1#L66) | 导语、比较／写入掩码和绘制步骤均重写，示例改为先标记两个物体再画合并轮廓。早测实现与规范逻辑顺序、写掩码和清除的技术区分保留。底本 `GL_EQUAL, 1, 0xFF` 的独立判定示例被通用表和合并轮廓取代，应在第 46 行所在表后恢复具体比较，并说明模板测试通过后仍可能因深度测试而不写颜色。 | [英文 Stencil testing](https://learnopengl.com/Advanced-OpenGL/Stencil-testing) · [OpenGL 3.3 Core §4.1.4、§4.2.2–4.2.3](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) |
| [混合](03_blending.md)开头、「丢弃片段」「渲染半透明纹理」「不要打乱顺序」 · [中文底本 L50](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/04%20Advanced%20OpenGL/03%20Blending.md?plain=1#L50) | 开头已改写，草和玻璃分成带 `discard` 的二值覆盖与混合路径。底本先摆草、观察矩形，再按 alpha 切除。本地有对应模式但把摆放五株草和换玻璃的过程缩写了。红绿合成算例、边缘采样、排序与深度写入有可追溯依据。用可保留相同距离条目的序列排序是适配。 | [英文 Blending](https://learnopengl.com/Advanced-OpenGL/Blending) · [OpenGL 3.3 Core §3.8.11、§4.1.5、§4.1.7](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) |
| [面剔除](04_face_culling.md)导语、「环绕顺序」「面剔除」 · [中文底本 L9](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/04%20Advanced%20OpenGL/04%20Face%20culling.md?plain=1#L9) | 看立方体最多三个外面的想象练习被压成陈述。避免硬承诺性能提高 50% 及纠正按窗口坐标绕序判定正反面有依据。准确的观察引导可还原。仓库保留顺逆时针对照及底本的顶点重排练习。 | [英文 Face culling](https://learnopengl.com/Advanced-OpenGL/Face-culling) · [OpenGL 3.3 Core §3.6.1、§3.6.3](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) |
| [帧缓冲](05_framebuffers.md)导语、「创建一个帧缓冲」「渲染到纹理」「核效果」 · [中文底本 L112](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/04%20Advanced%20OpenGL/05%20Framebuffers.md?plain=1#L112) | 把“颜色、深度与模板一起构成帧缓冲”的导语改为 FBO 组织附件，避免把对象当作存储。纠正独立模板纹理的版本限制和卷积权重须和为 1 的绝对表述。底本从默认帧缓冲切到离屏及在无需直接采样时选择渲染缓冲的动机多被压到定义与提示，宜恢复分步叙述。两遍绘制及反相、灰度、锐化、模糊、边缘检测仍有对应。 | [英文 Framebuffers](https://learnopengl.com/Advanced-OpenGL/Framebuffers) · [OpenGL 3.3 Core §4.4](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) · [ARB_texture_stencil8](https://registry.khronos.org/OpenGL/extensions/ARB/ARB_texture_stencil8.txt) |
| [立方体贴图](06_cubemaps.md)创建与加载、天空盒基础路径和优化、反射与折射 · [中文底本 L233](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/04%20Advanced%20OpenGL/06%20Cubemaps.md?plain=1#L233) | 六面正负轴取代含混的前后译名，保留从先画天空盒到最后绘制并用 `xyww` 的过程。源模型换为仓库 OBJ，介质比率和仅一次折射属于明确适配。开头由普通二维纹理引入方向采样的铺垫与先画、后画两种方法的开销叙述仍较底本简短。 | [英文 Cubemaps](https://learnopengl.com/Advanced-OpenGL/Cubemaps) · [OpenGL 3.3 Core §3.8.10–3.8.12、§3.8.14](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) · [GLSL 3.30 §8.4](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf) |
| [高级 GLSL](08_advanced_glsl.md)内建变量、接口块、UBO 布局及四程序示例 · [中文底本 L23](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/04%20Advanced%20OpenGL/08%20Advanced%20GLSL.md?plain=1#L23) | 点大小由 `gl_VertexID` 驱动，替代原裁剪 z 示例。底本用 z 改大小的原过程在文字中仅概述，应说明裁剪 z 如何影响显示，再与适合物理透视的距离度量区分。块匹配、成员偏移和实际块大小查询属于必要修正。保留四种程序共用 projection、view 的目标。 | [英文 Advanced GLSL](https://learnopengl.com/Advanced-OpenGL/Advanced-GLSL) · [GLSL 3.30 §4.3.7、§7](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf) · [OpenGL 3.3 Core §2.11.4](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) |
| [几何着色器](09_geometry_shader.md)导语、房屋和爆破／法线 · [中文底本 L184](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/04%20Advanced%20OpenGL/09%20Geometry%20Shader.md?plain=1#L184) | 原导语及条带解释改写，三个主案例均存在。发射后输出值未定义，因此每次发射前重新赋颜色及其他输出有明确依据。爆破模型与固定截图时刻是项目适配。第 107、113 行已有四个房角与屋顶的生成顺序。可恢复由输入点引出偏移的叙述，保留实际的模式顺序。 | [英文 Geometry Shader](https://learnopengl.com/Advanced-OpenGL/Geometry-Shader) · [GLSL 3.30 §8.10](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf) · [OpenGL 3.3 Core §2.12](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) |
| [抗锯齿](11_anti_aliasing.md)开头阶梯图、多重采样与解析 · [中文底本 L23](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/04%20Advanced%20OpenGL/11%20Anti%20Aliasing.md?plain=1#L23) | 原阶梯图、像素中心与多子样本推导、窗口 MSAA、离屏及自定义解析都能定位。正文已有大量旧改写，最明显的是从放大立方体观察边缘到像素覆盖的铺垫。更正默认 MULTISAMPLE、区别每片段着色与逐样本测试，以及按整数坐标读 `sampler2DMS` 有依据。 | [英文 Anti Aliasing](https://learnopengl.com/Advanced-OpenGL/Anti-Aliasing) · [OpenGL 3.3 Core §3.3.1、§3.6.5、§3.8.6、§4.1.3、§4.3.2](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) · [GLSL 3.30 §8.7](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf) |
| 已改正文的[高级数据](07_advanced_data.md)和[实例化](10_instancing.md) | 恢复预留字节、分次上传和一片草地的动机合理。保留非零偏移范围映射、失败路径、实例偏移和小行星带。映射从指定区间起点返回、失败先重建缓冲和减少 CPU 提交的表述成立。把旧句的总线开销改成依赖实际瓶颈应保留。 | [英文 Advanced Data](https://learnopengl.com/Advanced-OpenGL/Advanced-Data) · [英文 Instancing](https://learnopengl.com/Advanced-OpenGL/Instancing) · [OpenGL 3.3 Core §2.8–2.9](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) |

### 中文站正文复核

本轮逐篇用 `606ca0218cd7d3546b3946405aea346a2b3f0c8c` 对照仓库旧稿。11 篇正文的来源栏均指向各自的中文站页面，页面与发布仓库 `LearnOpenGL-CN/learnopengl-cn.github.io` 的 `master` 分支提交 `31958b28800aa5236c0283f82bffd52b9abead39` 对应。中文 Markdown 源文件路径仍见下方小节映射。[发布快照](https://github.com/LearnOpenGL-CN/learnopengl-cn.github.io/tree/31958b28800aa5236c0283f82bffd52b9abead39/04%20Advanced%20OpenGL)

历次差异主要在窗口模式与实际源码的对应描述。《高级数据》保留非零偏移、失败路径和两种映射的实现，恢复从预留存储、分段填充到分批布局的讲解。《实例化》恢复草地中逐个提交的场景，再引出一次调用与实例数据。共享几何的开销解释以实际驱动提交路径为准。其余篇保留已有的案例顺序与技术修订。

保留原有源码摘录、图示与示例操作。本轮做静态验收，构建与视觉记录来自此前批次。

### 第 8 批前的窗口交互复验

11 个目标直接启动，多模式示例按空格由模式 0 循环切换。MinGW GCC Debug 构建通过，临时隐藏窗口使用按下、保持和释放状态，运行 48 个案例并检查渲染输出与 OpenGL 错误。当时的模板测试为固定场景。高级数据分别映射缓冲末尾的颜色块与整个缓冲，读回画面一致，实际窗口中的空格切换及 Esc 退出通过。另验证切换时映射失败会报告错误并退出。以下有限帧和截图记录来自此前版本。本轮未逐帧目视复查所有画面，也未覆盖其他工具链与显卡。

### 2026-10-23 错误报告回归

本轮修复 GLAD 调试回调消费错误后的退出码漏报，并在帧末及 `run()` 返回后重新合并错误标记；保留非调试生成器的 `glGetError` 检查。MinGW GCC Debug / GTX 1660 重新构建通过，48 个模式各运行 3 帧，退出、日志与 PPM 完整检查通过；另有 44 项对照及真实 GL 错误注入全部通过。这些是本地验证记录，不新增仓库 QA 入口。本轮未重新目视验收全部输出，未重复旧专项数值检查，也不扩大原内容验收范围。

### 早期整章验收范围

- 内容：逐节核对概念、公式/推导、参数与状态含义、案例过程、注意事项、原有练习和资源；下面列出全部标题映射，并另列非标题条目。
- 实现：11 个独立目标、48 个窗口案例。MinGW GCC Debug configure/build 通过，NVIDIA GeForce GTX 1660 上各模式运行 3 帧、保存 PPM、转换 PNG 并检查合成图；运行时包含 shader/链接、资源加载、FBO 和 GL 错误检查。
- 格式：C++/GLSL 代码块均与各篇指定 `main.cpp` 连续文本逐字匹配；本地文件/图片/锚点、GFM、全景图、回顾和下一节链另外校验。
- 未验证范围：其他 preset/显卡的实际运行、完整键鼠/缩放交互、性能基准；不以本次功能检查声称任何固定 FPS 或跨平台性能收益。
- 原有练习仍标为练习：反向环绕顶点、后视镜、反射遮罩和自选滤镜。动态环境捕获和保守深度等原文概念按原深度解释；动态捕获不冒称已实现，4.2 功能不冒充 3.3 核心功能。

### 2026-10-22 复核问题修正

以下记录针对本次复核发现的五项问题，不用有限帧成功替代上游内容核验。

| 问题 | 修正与验证 |
| --- | --- |
| 十万实例栈溢出 | `10_instancing` 改用堆上的 vector；上传长度按元素数乘矩阵大小计算。隔离源码副本只将 amount 从 1000 改为 100000，模式 3 运行 3 帧成功，无 stderr。 |
| 必需 uniform 缺失仍返回成功 | 09/10/11 的相关查询移至初始化并检查，渲染时使用缓存。分别将 time_seconds、use_instances、sample_count 的 CPU 查询名称改错，三个隔离副本均报告缺失并返回非零。 |
| 共面深度冲突案例缺失 | 01 增加模式 4/5、箱内预置视角、相同投影下的共面/分离几何及实测截图；恢复原案例的复现步骤。 |
| 独立物体轮廓提示遗漏 | 02 恢复逐物体清模板与深度处理的原提示，并补充选中标记、模糊轮廓、后视镜和阴影体积的应用说明；这些扩展不冒称已运行实现。 |
| 混合图文数值不一致 | 03 改为与原图一致的绿色 alpha=0.6 覆盖红色，逐项写出贡献及结果 (0.4,0.6,0)。 |

修正后 11 个目标、48 个模式均在 MinGW GCC Debug / GTX 1660 上运行 3 帧并保存末帧；新增共面/分离截图另行目视核对。故障注入和十万实例检查只修改隔离副本，仓库默认实例数仍为 1000，不据此声称十万实例的性能基准。

## 逐小节对应

11 个示例都从第 1 页开始。下表使用当前页码，历史记录保留当时的模式编号。可观察行为见各篇示例表。「已核对」和「已分批复核」只说明对应批次查过本项，整章待验收项见页首。


### 01 深度测试

底本文件：`docs/04 Advanced OpenGL/01 Depth testing.md`。默认深度、8 种比较、投影深度推导与逆变换、三类深度冲突处理；修正定点/浮点和坐标空间术语。

| 上游标题（原级别） | 本地对应 | 源码、页码与内容项 | 图示/公式 | 状态 |
| --- | --- | --- | --- | --- |
| # 深度测试 | [深度测试](01_depth_testing.md#深度测试)（H1） | `01_depth_testing` 第 1–4 页，比较、写入、可视化与冲突 | `depth_testing_func_always.png`、`depth_testing_func_less.png`、`depth_linear_graph.png`、`depth_non_linear_graph.png`、`depth_testing_visible_depth.png`、`depth_testing_visible_linear.png`、`depth_testing_z_fighting.png`、`01_depth_testing.png` | 已核对，窗口已复验 |
| ## 深度测试函数 | [深度测试函数](01_depth_testing.md#深度测试函数)（H2） | `01_depth_testing` 第 1、2 页，比较函数与蓝箱写掩码，其余比较见表 | `depth_testing_func_always.png`、`depth_testing_func_less.png`、`01_depth_testing.png`、`depth_write.png` | 已核对，窗口已复验 |
| ## 深度值精度 | [深度值精度](01_depth_testing.md#深度值精度)（H2） | `01_depth_testing` 第 3 页，透视投影推导 | `depth_linear_graph.png`、`depth_non_linear_graph.png`、线性映射与倒数关系 | 已核对，窗口已复验 |
| ## 深度缓冲的可视化 | [深度缓冲的可视化](01_depth_testing.md#深度缓冲的可视化)（H2） | `01_depth_testing` 第 3 页，窗口深度与轴向距离 | `depth_testing_visible_depth.png`、`depth_testing_visible_linear.png`、深度逆变换、`depth_linear.png` | 已核对，窗口已复验 |
| ## 深度冲突 | [深度冲突](01_depth_testing.md#深度冲突)（H2） | `01_depth_testing` 第 4 页左侧，共面箱底与地板 | `depth_testing_z_fighting.png`、`depth_conflict.png`、`depth_pair.png` | 已核对，窗口已复验 |
| ### 防止深度冲突 | [防止深度冲突](01_depth_testing.md#防止深度冲突)（H3） | `01_depth_testing` 第 4 页右侧，抬高箱子，另讲近裁剪面与深度格式 | `depth_separated.png`、几何高度源码、`depth_pair.png` | 已核对，窗口已复验 |

图片/公式：`depth_testing_func_always.png`、`depth_testing_func_less.png`、`depth_linear_graph.png`、`depth_non_linear_graph.png`、`depth_testing_visible_depth.png`、`depth_testing_visible_linear.png`、`depth_testing_z_fighting.png`

非标题内容项：默认深度、8 种比较、投影深度推导与逆变换、三类深度冲突处理；修正定点/浮点和坐标空间术语。 实际摘录与截图见正文；练习保留为原练习，正文主案例未降为练习。


### 02 模板测试

底本文件：`docs/04 Advanced OpenGL/02 Stencil testing.md`。比较/写掩码、8 种模板操作、双物体轮廓 8 步与状态恢复；零写掩码保留值而非写零。

| 上游标题（原级别） | 本地对应 | 源码、页码与内容项 | 图示/公式 | 状态 |
| --- | --- | --- | --- | --- |
| # 模板测试 | [模板测试](02_stencil_testing.md#模板测试)（H1） | `02_stencil_testing` 第 1–3 页，模板写入、读取与轮廓 | `stencil_buffer.png`、`stencil_object_outlining.png`、`stencil_scene_outlined.png`、`02_stencil_testing.png`、`stencil_mask.png` | 已核对，窗口已复验 |
| ## 模板函数 | [模板函数](02_stencil_testing.md#模板函数)（H2） | `02_stencil_testing` 第 1 页，比较、掩码与操作表 | (ref & mask) 与 (stencil & mask) 的比较 | 已核对，窗口已复验 |
| # 物体轮廓 | [物体轮廓](02_stencil_testing.md#物体轮廓)（H2） | `02_stencil_testing` 第 2、3 页，双箱八步与逐物体清模板 | `stencil_object_outlining.png`、`stencil_scene_outlined.png`、`02_stencil_testing.png`、`stencil_groups.png` | 已核对，窗口已复验 |

图片/公式：`stencil_buffer.png`、`stencil_object_outlining.png`、`stencil_scene_outlined.png`

非标题内容项：比较/写掩码、8 种模板操作、双物体轮廓 8 步与状态恢复；零写掩码保留值而非写零。 实际摘录与截图见正文；练习保留为原练习，正文主案例未降为练习。


### 03 混合

底本文件：`docs/04 Advanced OpenGL/03 Blending.md`。RGBA 草/玻璃加载、discard、混合因子/方程、排序限制；保留边缘采样译注，使用稳定排序防止等距离丢对象。

| 上游标题（原级别） | 本地对应 | 源码、页码与内容项 | 图示/公式 | 状态 |
| --- | --- | --- | --- | --- |
| # 混合 | [混合](03_blending.md#混合)（H1） | `03_blending` 第 1–3 页，草叶与半透明玻璃 | `blending_transparency.png`、`blending_transparent_window.png`、`grass.png`、`blending_no_discard.png`、`blending_discard.png`、`blending_equation.png`、`blending_equation_mixed.png`、`blending_incorrect_order.png`、`blending_sorted.png`、`03_blending.png` | 已核对，窗口已复验 |
| ## 丢弃片段 | [丢弃片段](03_blending.md#丢弃片段)（H2） | `03_blending` 第 1 页，RGBA 加载、边缘采样与丢弃 | `grass.png`、`blending_no_discard.png`、`blending_discard.png`、`grass_discard.png` | 已核对，窗口已复验 |
| ## 混合 | [混合](03_blending.md#混合-1)（H2） | `03_blending` 第 2、3 页，因子与方程表 | `blending_equation.png`、`blending_equation_mixed.png`、RGB 与 alpha 分量的混合公式 | 已核对，窗口已复验 |
| ## 渲染半透明纹理 | [渲染半透明纹理](03_blending.md#渲染半透明纹理)（H2） | `03_blending` 第 2 页，未排序时比较深度写入 | `blending_incorrect_order.png`、`glass_depth.png` | 已核对，窗口已复验 |
| ## 不要打乱顺序 | [不要打乱顺序](03_blending.md#不要打乱顺序)（H2） | `03_blending` 第 3 页，深度只读，比较原顺序与稳定排序 | `blending_sorted.png`、`03_blending.png`、距离平方 | 已核对，窗口已复验 |

图片/公式：`blending_transparency.png`、`blending_transparent_window.png`、`grass.png`、`blending_no_discard.png`、`blending_discard.png`、`blending_equation.png`、`blending_equation_mixed.png`、`blending_incorrect_order.png`、`blending_sorted.png`

非标题内容项：RGBA 草/玻璃加载、discard、混合因子/方程、排序限制；保留边缘采样译注，使用稳定排序防止等距离丢对象。 实际摘录与截图见正文；练习保留为原练习，正文主案例未降为练习。


### 04 面剔除

底本文件：`docs/04 Advanced OpenGL/04 Face culling.md`。环绕数据、三种剔除目标、CW/CCW 与原反向顶点练习；删除无条件 50% 性能保证。

| 上游标题（原级别） | 本地对应 | 源码、页码与内容项 | 图示/公式 | 状态 |
| --- | --- | --- | --- | --- |
| # 面剔除 | [面剔除](04_face_culling.md#面剔除)（H1） | `04_face_culling` 第 1–3 页，环绕与剔除 | `faceculling_windingorder.png`、`faceculling_frontback.png`、`faceculling_reverse.png`、`04_face_culling.png` | 已核对，窗口已复验 |
| ## 环绕顺序 | [环绕顺序](04_face_culling.md#环绕顺序)（H2） | `04_face_culling` 第 1 页，窗口空间定向 | `faceculling_windingorder.png`、`faceculling_frontback.png`、`04_face_culling.png` | 已核对，窗口已复验 |
| ## 面剔除 | [面剔除](04_face_culling.md#面剔除-1)（H2） | `04_face_culling` 第 1–3 页，三种剔除目标、正反面着色与箱内视角 | `faceculling_reverse.png`、`face_classification.png`、`face_inside.png` | 已核对，窗口已复验 |
| ## 练习 | [练习](04_face_culling.md#练习)（H2） | `04_face_culling`：原顶点反向练习，未冒称已实现 | 见正文 API/状态表、代码或概念步骤；本节无独立图 | 已保留原练习 |

图片/公式：`faceculling_windingorder.png`、`faceculling_frontback.png`、`faceculling_reverse.png`

非标题内容项：环绕数据、三种剔除目标、CW/CCW 与原反向顶点练习；删除无条件 50% 性能保证。 实际摘录与截图见正文；练习保留为原练习，正文主案例未降为练习。


### 05 帧缓冲

底本文件：`docs/04 Advanced OpenGL/05 Framebuffers.md`。FBO/RBO/纹理完整链路、两种灰度、三个卷积案例、边界译注、两项练习；修正 RBO 不可读及核权重和表述。

| 上游标题（原级别） | 本地对应 | 源码、页码与内容项 | 图示/公式 | 状态 |
| --- | --- | --- | --- | --- |
| # 帧缓冲 | [帧缓冲](05_framebuffers.md#帧缓冲)（H1） | `05_framebuffers` 第 1–7 页，离屏渲染和后处理 | `framebuffers_screen_texture.png`、`framebuffers_inverse.png`、`framebuffers_grayscale.png`、`framebuffers_sharpen.png`、`framebuffers_blur.png`、`framebuffers_edge_detection.png`、`05_framebuffers.png` | 已核对，窗口已复验 |
| ## 创建一个帧缓冲 | [创建一个帧缓冲](05_framebuffers.md#创建一个帧缓冲)（H2） | `05_framebuffers` 第 1–7 页，绑定、分配与完整性检查 | 见正文 API/状态表、代码或概念步骤；本节无独立图 | 已核对，窗口已复验 |
| ### 纹理附件 | [纹理附件](05_framebuffers.md#纹理附件)（H3） | `05_framebuffers` 第 1–7 页，颜色纹理。第 1、2 页另用组合深度模板纹理 | 见正文 API/状态表、代码或概念步骤；本节无独立图 | 已核对，窗口已复验 |
| ### 渲染缓冲对象附件 | [渲染缓冲对象附件](05_framebuffers.md#渲染缓冲对象附件)（H3） | `05_framebuffers` 第 3–7 页，组合深度模板 RBO | 见正文 API/状态表、代码或概念步骤；本节无独立图 | 已核对，窗口已复验 |
| ## 渲染到纹理 | [渲染到纹理](05_framebuffers.md#渲染到纹理)（H2） | `05_framebuffers` 第 1、2 页，直接绘制与离屏回贴、线框 | `framebuffers_screen_texture.png`、`container.jpg`、`05_framebuffers.png`、`frame_wire.png` | 已核对，窗口已复验 |
| # 后期处理 | [后期处理](05_framebuffers.md#后期处理)（H2） | `05_framebuffers` 第 3–7 页，屏幕着色器 | `framebuffers_inverse.png`、`framebuffers_grayscale.png`、`framebuffers_sharpen.png`、`framebuffers_blur.png`、`framebuffers_edge_detection.png` | 已核对，窗口已复验 |
| ### 反相 | [反相](05_framebuffers.md#反相)（H3） | `05_framebuffers` 第 3 页，原色与反相 | `framebuffers_inverse.png`、1−RGB、`frame_invert.png` | 已核对，窗口已复验 |
| ### 灰度 | [灰度](05_framebuffers.md#灰度)（H3） | `05_framebuffers` 第 4 页，平均与加权灰度 | `framebuffers_grayscale.png`、等权平均与亮度权重、`frame_gray.png` | 已核对，窗口已复验 |
| ## 核效果 | [核效果](05_framebuffers.md#核效果)（H3） | `05_framebuffers` 第 5 页，邻域与锐化 | `framebuffers_sharpen.png`、两组 3×3 矩阵、`frame_sharpen.png` | 已核对，窗口已复验 |
| ### 模糊 | [模糊](05_framebuffers.md#模糊)（H4） | `05_framebuffers` 第 6 页，归一化模糊核 | `framebuffers_blur.png`、权重和 16、`frame_blur.png` | 已核对，窗口已复验 |
| ### 边缘检测 | [边缘检测](05_framebuffers.md#边缘检测)（H4） | `05_framebuffers` 第 7 页，拉普拉斯核与边缘译注 | `framebuffers_edge_detection.png`、中心 −8、`frame_edges.png` | 已核对，窗口已复验 |
| ## 练习 | [练习](05_framebuffers.md#练习)（H3） | `05_framebuffers`：原后视镜/自选核练习 | [`framebuffers_mirror.png`](../img/04/05/framebuffers_mirror.png) | 第 43 批补齐练习图，保留两道原题 |

图片/公式：`container.jpg`、`framebuffers_screen_texture.png`、`framebuffers_inverse.png`、`framebuffers_grayscale.png`、`framebuffers_sharpen.png`、`framebuffers_blur.png`、`framebuffers_edge_detection.png`

非标题内容项：FBO/RBO/纹理完整链路、两种灰度、三个卷积案例、边界译注、两项练习；修正 RBO 不可读及核权重和表述。 实际摘录与截图见正文；练习保留为原练习，正文主案例未降为练习。


### 06 立方体贴图

底本文件：`docs/04 Advanced OpenGL/06 Cubemaps.md`。六面加载/尺寸顺序、天空盒基础与后画优化、模型反射折射、动态捕获概念、原反射贴图练习三项提示。

| 上游标题（原级别） | 本地对应 | 源码、页码与内容项 | 图示/公式 | 状态 |
| --- | --- | --- | --- | --- |
| # 立方体贴图 | [立方体贴图](06_cubemaps.md#立方体贴图)（H1） | `06_cubemaps` 第 1–4 页，方向采样 | `cubemaps_sampling.png`、`cubemaps_morrowind.jpg`、`cubemaps_skybox.png`、`cubemaps_skybox_result.png`、`cubemaps_reflection_theory.png`、`cubemaps_reflection.png`、`cubemaps_reflection_backpack.png`、`cubemaps_refraction_theory.png`、`cubemaps_refraction_backpack.png`、`06_cubemaps.png` | 已核对，窗口已复验 |
| ## 创建立方体贴图 | [创建立方体贴图](06_cubemaps.md#创建立方体贴图)（H2） | `06_cubemaps` 第 1–4 页，六个目标及面顺序 | 见正文 API/状态表、代码或概念步骤；本节无独立图 | 已核对，窗口已复验 |
| # 天空盒 | [天空盒](06_cubemaps.md#天空盒)（H2） | `06_cubemaps` 第 1–4 页，场景背景 | `cubemaps_morrowind.jpg`、`cubemaps_skybox.png`、`cubemaps_skybox_result.png` | 已核对，窗口已复验 |
| ## 加载天空盒 | [加载天空盒](06_cubemaps.md#加载天空盒)（H3） | `06_cubemaps` 第 1–4 页，六张照片解码与上传 | 见正文 API/状态表、代码或概念步骤；本节无独立图 | 已核对，窗口已复验 |
| ## 显示天空盒 | [显示天空盒](06_cubemaps.md#显示天空盒)（H3） | `06_cubemaps` 第 1 页，完整观察矩阵与仅旋转 | `cubemaps_skybox_result.png`、`06_cubemaps.png` | 已核对，窗口已复验 |
| ## 优化 | [优化](06_cubemaps.md#优化)（H3） | `06_cubemaps` 第 2 页，先画与后画 | z/w = 1、`sky_order.png` | 已核对，窗口已复验 |
| # 环境映射 | [环境映射](06_cubemaps.md#环境映射)（H2） | `06_cubemaps` 第 3、4 页，箱子与导入模型 | `cubemaps_reflection_theory.png`、`cubemaps_reflection.png`、`cubemaps_reflection_backpack.png`、`cubemaps_refraction_theory.png`、`cubemaps_refraction_backpack.png` | 已核对，窗口已复验 |
| ## 反射 | [反射](06_cubemaps.md#反射)（H3） | `06_cubemaps` 第 3、4 页左侧，入射方向与法线 | `cubemaps_reflection_theory.png`、`cubemaps_reflection.png`、`cubemaps_reflection_backpack.png`、反射向量公式、`cube_glass.png` | 已核对，窗口已复验 |
| ## 折射 | [折射](06_cubemaps.md#折射)（H3） | `06_cubemaps` 第 3、4 页右侧，单界面折射 | `cubemaps_refraction_theory.png`、`cubemaps_refraction_backpack.png`、斯涅尔定律与折射率表、`model_glass.png` | 已核对，窗口已复验 |
| ## 动态环境贴图 | [动态环境贴图](06_cubemaps.md#动态环境贴图)（H3） | `06_cubemaps`：六遍捕获流程，原文概念 | 见正文 API/状态表、代码或概念步骤；本节无独立图 | 已覆盖（概念） |
| ## 练习 | [练习](06_cubemaps.md#练习)（H3） | `06_cubemaps`：原反射图练习；三项提示 | `cubemaps_reflection_map.png`、纳米装压缩包 | 已保留原练习 |

图片/公式：`cubemaps_sampling.png`、`cubemaps_morrowind.jpg`、`cubemaps_skybox.png`、`cubemaps_skybox_result.png`、`cubemaps_reflection_theory.png`、`cubemaps_reflection.png`、`cubemaps_reflection_backpack.png`、`cubemaps_refraction_theory.png`、`cubemaps_refraction_backpack.png`、`cubemaps_reflection_map.png`

非标题内容项：六面加载/尺寸顺序、天空盒基础与后画优化、模型反射折射、动态捕获概念、原反射贴图练习三项提示。 实际摘录与截图见正文；练习保留为原练习，正文主案例未降为练习。


### 07 高级数据

底本文件：`docs/04 Advanced OpenGL/07 Advanced Data.md`。分配/子区、完整与范围映射、分块位置/颜色与推广到法线/UV、双绑定复制；偏移范围用半开区间。

| 上游标题（原级别） | 本地对应 | 源码、页码与内容项 | 图示/公式 | 状态 |
| --- | --- | --- | --- | --- |
| # 高级数据 | [高级数据](07_advanced_data.md#高级数据)（H1） | `07_advanced_data` 第 1、2 页，预留、子区更新与映射 | `07_advanced_data.png`、偏移半开区间 | 已核对，窗口已复验 |
| ## 分批顶点属性 | [分批顶点属性](07_advanced_data.md#分批顶点属性)（H2） | `07_advanced_data` 第 1、2 页，交错与分块，法线和 UV 推广 | `07_advanced_data.png` | 已核对，窗口已复验 |
| ## 复制缓冲 | [复制缓冲](07_advanced_data.md#复制缓冲)（H2） | `07_advanced_data` 第 1、2 页，两种复制源绑定，C 换色 | `data_colors.png` | 已核对，窗口已复验 |

图片/公式：上游无图片；本仓库新增数据流全景图。

非标题内容项：分配与子区更新、完整与范围映射、分块位置和颜色并推广到法线及 UV、双绑定复制。偏移范围用半开区间。按 OpenGL 3.3 Core §2.9 明确 `glUnmapBuffer` 返回 `GL_FALSE` 时数据内容未定义，本例先报告错误再退出。实际摘录与截图见正文。原篇没有单独的练习。


### 08 高级 GLSL

底本文件：`docs/04 Advanced OpenGL/08 Advanced GLSL.md`。全部内建变量、保守深度版本边界、接口块、std140 规则和原偏移例、绑定点/Base/Range、四程序共享；总块尾对齐修正为160字节。

| 上游标题（原级别） | 本地对应 | 源码 / 页码与内容项 | 图示/公式 | 状态 |
| --- | --- | --- | --- | --- |
| # 高级GLSL | [高级 GLSL](08_advanced_glsl.md#高级-glsl)（H1） | `08_advanced_glsl` 第 1–5 页 · 内建变量到 UBO | `advanced_glsl_pointsize.png`、`advanced_glsl_fragcoord.png`、`advanced_glsl_frontfacing.png`、`advanced_glsl_binding_points.png`、`advanced_glsl_uniform_buffer_objects.png` | 已分批复核 |
| # GLSL的内建变量 | [GLSL 的内建变量](08_advanced_glsl.md#glsl-的内建变量)（H2） | `08_advanced_glsl` 第 1–4 页 · 顶点与片段输入输出 | `advanced_glsl_pointsize.png`、`advanced_glsl_fragcoord.png`、`advanced_glsl_frontfacing.png` | 已分批复核 |
| ## 顶点着色器变量 | [顶点着色器变量](08_advanced_glsl.md#顶点着色器变量)（H3） | `08_advanced_glsl` 第 1 页 · 位置、大小和编号 | `advanced_glsl_pointsize.png` | 已分批复核 |
| ### gl_PointSize | [gl_PointSize](08_advanced_glsl.md#gl_pointsize)（H4） | `08_advanced_glsl` 第 1 页左侧 · 裁剪空间 z | `advanced_glsl_pointsize.png` | 已分批复核 |
| ### gl_VertexID | [gl_VertexID](08_advanced_glsl.md#gl_vertexid)（H4） | `08_advanced_glsl` 第 1 页右侧 · 顶点编号 | 见正文 API/状态表、代码或概念步骤；本节无独立图 | 已分批复核 |
| ## 片段着色器变量 | [片段着色器变量](08_advanced_glsl.md#片段着色器变量)（H3） | `08_advanced_glsl` 第 2–4 页 · 坐标、朝向与深度 | `advanced_glsl_fragcoord.png`、`advanced_glsl_frontfacing.png` | 已分批复核 |
| ### gl_FragCoord | [gl_FragCoord](08_advanced_glsl.md#gl_fragcoord)（H4） | `08_advanced_glsl` 第 2 页 · 右视口中线 | `advanced_glsl_fragcoord.png` | 已分批复核 |
| ### gl_FrontFacing | [gl_FrontFacing](08_advanced_glsl.md#gl_frontfacing)（H4） | `08_advanced_glsl` 第 3 页 · 正背面两张纹理 | `advanced_glsl_frontfacing.png` | 已分批复核 |
| ### gl_FragDepth | [gl_FragDepth](08_advanced_glsl.md#gl_fragdepth)（H4） | `08_advanced_glsl` 第 4 页 · 原深度与 0.5，保守深度为概念 | 见正文 API/状态表、代码或概念步骤；本节无独立图 | 已分批复核 |
| # 接口块 | [接口块](08_advanced_glsl.md#接口块)（H2） | `08_advanced_glsl` 第 1–5 页 · VertexData | 见正文 API/状态表、代码或概念步骤；本节无独立图 | 已分批复核 |
| # Uniform缓冲对象 | [Uniform 缓冲对象](08_advanced_glsl.md#uniform-缓冲对象)（H2） | `08_advanced_glsl` 第 5 页 · 四程序共享 Matrices | `advanced_glsl_binding_points.png`、`advanced_glsl_uniform_buffer_objects.png` | 已分批复核 |
| ## Uniform块布局 | [Uniform 块布局](08_advanced_glsl.md#uniform-块布局)（H3） | `08_advanced_glsl` 第 5 页 · std140，另算 ExampleBlock | std140 偏移表 | 已分批复核 |
| ## 使用Uniform缓冲 | [使用 Uniform 缓冲](08_advanced_glsl.md#使用-uniform-缓冲)（H3） | `08_advanced_glsl` 第 5 页 · 绑定点 0，Range 为说明 | `advanced_glsl_binding_points.png` | 已分批复核 |
| ## 一个简单的例子 | [一个简单的例子](08_advanced_glsl.md#一个简单的例子)（H3） | `08_advanced_glsl` 第 5 页 · 每侧四个立方体 | `advanced_glsl_uniform_buffer_objects.png` | 已分批复核 |

图片/公式：`advanced_glsl_pointsize.png`、`advanced_glsl_fragcoord.png`、`advanced_glsl_frontfacing.png`、`advanced_glsl_binding_points.png`、`advanced_glsl_uniform_buffer_objects.png`

非标题内容项：全部内建变量、保守深度版本边界、接口块、std140 规则和原偏移例、绑定点/Base/Range、四程序共享；总块尾对齐修正为160字节。 实际摘录与截图见正文；练习保留为原练习，正文主案例未降为练习。


### 09 几何着色器

底本文件：`docs/04 Advanced OpenGL/09 Geometry Shader.md`。点/线、绿色→彩色→雪顶房子、真实模型爆破、普通模型+法线叠加；逐次重写输出、投影前求法线，无性能保证。

| 上游标题（原级别） | 本地对应 | 源码 / 页码与内容项 | 图示/公式 | 状态 |
| --- | --- | --- | --- | --- |
| # 几何着色器 | [几何着色器](09_geometry_shader.md#几何着色器)（H1） | `09_geometry_shader` 第 1–7 页 · 输入与输出拓扑 | `geometry_shader_line_strip.png`、`geometry_shader_lines.png`、`geometry_shader_points.png`、`geometry_shader_points.png`、`geometry_shader_triangle_strip.png`、`geometry_shader_house.png`、`geometry_shader_houses.png`、`geometry_shader_houses_colored.png`、`geometry_shader_houses_snow.png`、`geometry_shader_explosion_backpack.png`、`geometry_shader_normals_backpack.png` | 已分批复核 |
| ## 使用几何着色器 | [使用几何着色器](09_geometry_shader.md#使用几何着色器)（H2） | `09_geometry_shader` 第 1–2 页 · 直绘、传递、线段 | `geometry_shader_points.png`、`geometry_shader_points.png` | 已分批复核 |
| ## 造几个房子 | [造几个房子](09_geometry_shader.md#造几个房子)（H2） | `09_geometry_shader` 第 3–5 页 · 绿色、彩色、雪顶 | `geometry_shader_triangle_strip.png`、`geometry_shader_house.png`、`geometry_shader_houses.png`、`geometry_shader_houses_colored.png`、`geometry_shader_houses_snow.png` | 已分批复核 |
| # 爆破物体 | [爆破物体](09_geometry_shader.md#爆破物体)（H2） | `09_geometry_shader` 第 6 页 · 观察空间面法线位移 | `geometry_shader_explosion_backpack.png`，叉乘与正弦位移 | 已分批复核 |
| # 法向量可视化 | [法向量可视化](09_geometry_shader.md#法向量可视化)（H2） | `09_geometry_shader` 第 7 页 · 两遍绘制与三条线 | `geometry_shader_normals_backpack.png`，法线端点 | 已分批复核 |

图片/公式：`geometry_shader_line_strip.png`、`geometry_shader_lines.png`、`geometry_shader_points.png`、`geometry_shader_triangle_strip.png`、`geometry_shader_house.png`、`geometry_shader_houses.png`、`geometry_shader_houses_colored.png`、`geometry_shader_houses_snow.png`、`geometry_shader_explosion_backpack.png`、`geometry_shader_normals_backpack.png`

非标题内容项：点/线、绿色→彩色→雪顶房子、真实模型爆破、普通模型+法线叠加；逐次重写输出、投影前求法线，无性能保证。 实际摘录与截图见正文；练习保留为原练习，正文主案例未降为练习。


### 10 实例化

底本文件：`docs/04 Advanced OpenGL/10 Instancing.md`。uniform 数组→实例数组→ID 尺寸渐变、普通与矩阵实例化小行星、四列位置3–6、每mesh配置与索引绘制；弧度和绘制次数修正。

| 上游标题（原级别） | 本地对应 | 源码 / 页码与内容项 | 图示/公式 | 状态 |
| --- | --- | --- | --- | --- |
| # 实例化 | [实例化](10_instancing.md#实例化)（H1） | `10_instancing` 第 1 页 · 逐次提交与偏移数组 | `instancing_quads.png`、`instancing_quads.png`、`instancing_quads_arrays.png`、`instancing_asteroids.png`、`instancing_asteroids_quantity.png` | 已分批复核 |
| ## 实例化数组 | [实例化数组](10_instancing.md#实例化数组)（H2） | `10_instancing` 第 2–3 页 · 属性除数与编号缩放 | `instancing_quads.png`、`instancing_quads_arrays.png` | 已分批复核 |
| # 小行星带 | [小行星带](10_instancing.md#小行星带)（H2） | `10_instancing` 第 4–5 页 · 千块岩石两种提交与十万实例 | `instancing_asteroids.png`、`instancing_asteroids_quantity.png`，环形分布与调用数 | 已分批复核 |

图片/公式：`instancing_quads.png`、`instancing_quads_arrays.png`、`instancing_asteroids.png`、`instancing_asteroids_quantity.png`

非标题内容项：uniform 数组→实例数组→ID 尺寸渐变、普通与矩阵实例化小行星、四列位置3–6、每mesh配置与索引绘制；弧度和绘制次数修正。 实际摘录与截图见正文；练习保留为原练习，正文主案例未降为练习。


### 11 抗锯齿

底本文件：`docs/04 Advanced OpenGL/11 Anti Aliasing.md`。SSAA/MSAA 原理、覆盖图组、默认窗口/两种离屏附件/blit后处理/逐样本读取；修正采样数、着色次数和 sampler2DMS 坐标语义。

| 上游标题（原级别） | 本地对应 | 源码 / 页码与内容项 | 图示/公式 | 状态 |
| --- | --- | --- | --- | --- |
| # 抗锯齿 | [抗锯齿](11_anti_aliasing.md#抗锯齿)（H1） | `11_anti_aliasing` 第 1–5 页 · 走样与抗锯齿 | `anti_aliasing_aliasing.png`、`anti_aliasing_zoomed.png`、`anti_aliasing_rasterization.png`、`anti_aliasing_rasterization_filled.png`、`anti_aliasing_sample_points.png`、`anti_aliasing_rasterization_samples.png`、`anti_aliasing_rasterization_samples_filled.png`、`anti_aliasing_multisampled.png`、`anti_aliasing_multisampled.png`、`anti_aliasing_post_processing_grayscale.png` | 已分批复核 |
| ## 多重采样 | [多重采样](11_anti_aliasing.md#多重采样)（H2） | `11_anti_aliasing` 第 1、5 页 · 覆盖示意与局部放大 | `anti_aliasing_rasterization.png`、`anti_aliasing_rasterization_filled.png`、`anti_aliasing_sample_points.png`、`anti_aliasing_rasterization_samples.png`、`anti_aliasing_rasterization_samples_filled.png` | 已分批复核 |
| ## OpenGL中的MSAA | [OpenGL 中的 MSAA](11_anti_aliasing.md#opengl-中的-msaa)（H2） | `11_anti_aliasing` 第 1 页 · 窗口提示与实际样本数 | `anti_aliasing_multisampled.png` | 已分批复核 |
| ## 离屏MSAA | [离屏 MSAA](11_anti_aliasing.md#离屏-msaa)（H2） | `11_anti_aliasing` 第 2–5 页 · 两类多重采样附件 | `anti_aliasing_multisampled.png`、`anti_aliasing_post_processing_grayscale.png` | 已分批复核 |
| ### 多重采样纹理附件 | [多重采样纹理附件](11_anti_aliasing.md#多重采样纹理附件)（H3） | `11_anti_aliasing` 第 3 页右侧 · RGB8 纹理与深度模板 RBO | 见正文 API/状态表、代码或概念步骤；本节无独立图 | 已分批复核 |
| ### 多重采样渲染缓冲对象 | [多重采样渲染缓冲对象](11_anti_aliasing.md#多重采样渲染缓冲对象)（H3） | `11_anti_aliasing` 第 2 页右侧、第 3 页左侧、第 4 页两侧、第 5 页右侧 · RBO | 见正文 API/状态表、代码或概念步骤；本节无独立图 | 已分批复核 |
| ### 渲染到多重采样帧缓冲 | [渲染到多重采样帧缓冲](11_anti_aliasing.md#渲染到多重采样帧缓冲)（H3） | `11_anti_aliasing` 第 2–5 页 · 解析、灰度、局部放大 | `anti_aliasing_multisampled.png`、`anti_aliasing_post_processing_grayscale.png` | 已分批复核 |
| ## 自定义抗锯齿算法 | [自定义抗锯齿算法](11_anti_aliasing.md#自定义抗锯齿算法)（H2） | `11_anti_aliasing` 第 3 页右侧 · sampler2DMS 逐样本平均 | 见正文 API/状态表、代码或概念步骤；本节无独立图 | 已分批复核 |

图片/公式：`anti_aliasing_aliasing.png`、`anti_aliasing_zoomed.png`、`anti_aliasing_rasterization.png`、`anti_aliasing_rasterization_filled.png`、`anti_aliasing_sample_points.png`、`anti_aliasing_rasterization_samples.png`、`anti_aliasing_rasterization_samples_filled.png`、`anti_aliasing_multisampled.png`、`anti_aliasing_post_processing_grayscale.png`

非标题内容项：SSAA/MSAA 原理、覆盖图组、默认窗口/两种离屏附件/blit后处理/逐样本读取；修正采样数、着色次数和 sampler2DMS 坐标语义。 实际摘录与截图见正文；练习保留为原练习，正文主案例未降为练习。


## 资源与新增补充

- 上游标题映射共 74 项，11 篇全部对应；中文仓库的 67 个图像文件和练习引用的 1 张站外原图均已本地复制，文件与 blob 来源见[图片记录](../img/04/README.md)。
- 原有作者/译者/校对署名保留在每篇元数据；源码与附加资源链接集中列出并在相关正文保留用途。
- 本仓库补充：每篇核心句、职责边界、全景图、常见误解、1 个进阶块、翻页表、实测图和整体回顾。补充项没有替代上游条目。
- 本清单只记录第 04 章。其他章节的验收范围见各章覆盖清单。
