# 第 03 章上游覆盖与核验清单

## 当前进度

第 7 批已提交。3 篇教程有 14 项底本标题映射。3 个主示例分别提供 2、3、2 页，合计 7 页。见[窗口对照](README.md#窗口对照)与[逐节映射](#01--assimp)。

内容按 [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/) 的三篇教程核对，版本固定为 `LearnOpenGL-CN/LearnOpenGL-CN` 的 `new-theme` 分支、提交 `331560886468e28f28326429334fc48470f9c27b`。中文站对应的 `master` 发布版本见 [发布快照](https://github.com/LearnOpenGL-CN/learnopengl-cn.github.io/tree/31958b28800aa5236c0283f82bffd52b9abead39/03%20Model%20Loading)。

## 待验收项

- **[第 47 批全仓回归](../../README.md#第-47-批全仓回归与交付审查)**　3 个正式目标走完 7 页并回到首页。Assimp 第 2 页、网格第 3 页与模型第 2 页涉及旋转或移动光源，统一时钟后匹配。另 4 页直接一致。38 段摘录逐字匹配。
- **[第 42 批模型加载章验收](#第-42-批模型加载章验收)**　已提交（[`9ae8edf`](https://github.com/with-fair-wind/OpenGL/commit/9ae8edf13eecf0473d9621b52d87d0717d13cc75)）。核对三篇教程、七页画面和材质实验。自制背包与原例的教学对应、译义和画面效果仍待人工确认。本批没有运行原版吉他背包。
- **[第 39 批全量回归](#第-39-批全量回归)**　已提交（[`a9cfe72`](https://github.com/with-fair-wind/OpenGL/commit/a9cfe72ea14194c4755561a9cce27f7dfb31c813)）。已核对本机两种配置的窗口和选定交互。画面语义和教程内容仍待人工验收。
- **[第 38 批源码与资源复审](#第-38-批源码与资源复审)**　已提交（[`aff1fe8`](https://github.com/with-fair-wind/OpenGL/commit/aff1fe8b04c2b28fd8c8d0ea967cd3cc9b7bf8ed)）。两套 MinGW GCC 配置均构建通过。[本批核对范围](../../README.md#第-38-批源码与资源核对范围)不含整章交互和画面验收。
- **[第 37 批内容复审](#第-37-批内容复审)**　已提交（[`7e6f07a`](https://github.com/with-fair-wind/OpenGL/commit/7e6f07a1496c9d0b53ca296eda92207ab21d902c)）。已核对底本结构、图序与源码摘录。正文、译注和案例适配仍待逐项人工验收。[构建核对](../../README.md#验证范围)覆盖 Debug 和 Release，本批未运行示例。
- **内容**　[第 20 批复审](#第-20-批内容复审)已提交（`6101fee`）。重点看自制模型与底本案例的对应、纹理缓存和补充练习。
- **实现**　[第 21 批 Debug](#第-21-批统一回归)（`ecd3a21`）与[第 22 批 Release](#第-22-批-release-回归)均覆盖 3 个目标、7 页对照。第 42 批已补测两个配置的正式窗口客户区。未测试跨 DPI 切换、其他工具链或显卡。内嵌贴图、骨骼动画、跨模型缓存不在这三个示例的范围内。

## 第 42 批模型加载章验收

以第 41 批 `657598b` 为基准。复查固定中文底本的 3 份文件、14 项标题映射与 8 个提示块，3 处教学图片内容和顺序与底本一致。38 段 C++ 与 GLSL 摘录逐字匹配各自的 `main.cpp`，其中新增两段说明三角形索引和场景下标的关系。固定中文底本没有独立练习小节。英文版的双点光源练习已补入《模型》，并与本地练习分列。

**正式窗口。** 在第 39 批的两个构建目录增量构建 `apps/03_model_loading/all`，MinGW GCC Debug 和 Release 均启用警告即错误。每套配置采集 22 个状态，包含 7 页对照、3 次动态复采、3 次翻回首页和各窗口的 3 次尺寸变化。客户区从 640×320 变为 779×269、517×383，再回到 640×320，首页画面均逐字节恢复。最终恢复 1000×500，按 Esc 后三个程序均以 0 退出，标准错误为空。

| 示例 | 逐页观察与对照 |
| --- | --- |
| [Assimp](01_assimp.md#运行本仓库示例) | 24 个顶点，12 个三角形。第 1 页左侧三个可见面分别偏蓝、红、绿，右侧为 UV 渐变。第 2 页两侧同步旋转。 |
| [Mesh](02_mesh.md#渲染) | 24 个顶点、36 个索引。前两页左侧画面一致，右侧分别按 u 分三段选择漫反射、按 v 分两段选择镜面贴图。第 3 页旋转中比较两张与五张贴图。 |
| [Model](03_model.md#和箱子模型告别) | 第 1 页比较自制背包原色与冷暖双光源。第 2 页复采时，左侧舞台不变，右侧光照和灯标记变化。 |

两套配置的 4 个静态页也与修改前 Release 逐字节一致。其余 3 页在正式窗口中采样时刻不同。另用正式构建的目标文件重新链接临时副本，将 `glfwGetTime` 固定为 1.25 秒，两种配置全部 7 页的客户区画面逐字节一致。

**临时用例。** 以下每套配置各 15 项。资源和可执行文件均在独立目录，额外采样器用例仅在临时源码中增加材质槽。仓库原始模型和贴图未改动。

| 范围 | 项数 | 结果 |
| --- | ---: | --- |
| 纯点、纯线与混合图元 | 5 | 修改前 `01_assimp` 的纯点和纯线 OBJ 只显示清屏色。修订后两者及 `03_model` 的纯线舞台均报 `No triangle faces in model` 和文件路径，返回 1。线段放在箱子之前或之后时，均保留箱子，首页与正式程序一致。 |
| 文件读取 | 4 | 移走木箱或舞台 OBJ、损坏手写网格的 `checker.ppm`、让舞台箱子引用不存在的图像，均报告路径并返回 1。损坏的图片另报无效纹理对应的 `material.texture_diffuse3`。 |
| 采样器容量 | 2 | `02_mesh` 和 `03_model` 提供超出着色器容量的漫反射贴图时，均定位到 `material.texture_diffuse4` 缺少活动采样器，返回 1。 |
| 缓存与材质用途 | 3 | 翻盖改用已有的 `tan.ppm`，仍为 6 次上传、52 次命中。改用内容相同的新文件后，画面相同，统计变为 7 次上传、51 次命中。翻盖改用 `pine.ppm` 同时作漫反射和镜面贴图时，仍为 6 次上传、52 次命中，左侧原色不变，右侧高光改变。 |
| 纯色回退 | 1 | 舞台保持 3 次文件上传、3 张回退纹理。改变八面体的 `Kd`，左侧仅八面体的 2,286 个像素从 RGB（140，179，242）变为（255，51，51）。见[练习对照](03_model.md#练习)，两图分别取自 [Release 正式窗口](../img/03/03/local_stage_blue.png)和[资源副本](../img/03/03/local_stage_red.png)。 |

## 第 39 批全量回归

本章 3 个正式目标在 MinGW GCC Debug 和 Release 下均通过启动、缩放、恢复与 Esc 退出检查。每套配置记录 7 个状态，4 对客户区画面摘要一致。另有 3 对动态画面在临时副本中对齐时间后摘要一致。[构建、采集与对照方法](../../README.md#第-39-批回归方法与结果)

三例分别走完 2、3、2 页并回到第 1 页。动态差异分别对应 Assimp 第 2 页旋转模型、网格第 3 页旋转和模型第 2 页绕行光源。正式程序从构建目录外启动，模型和材质均能加载，标准错误为空。本批未改动资源来触发回退路径。

## 第 38 批源码与资源复审

3 个目标的 10 段内嵌着色器编译通过。按源文件与材质引用去重，涉及 3 个 OBJ、3 个 MTL 和 16 张图像。检查了 `mtllib`、`usemtl` 与 `newmtl` 的对应关系及各贴图路径。手写网格的五张贴图也在核对范围内。

临时程序用 Assimp 三角化并检查索引范围，木箱为 1 个网格、12 个三角形，舞台为 3 个网格、22 个三角形，背包为 29 个网格、3 132 个三角形。舞台材质未声明的贴图沿用示例的回退逻辑，本批没有重新测量缓存命中次数。

## 第 37 批内容复审

本章 3 篇中文底本的 Git 对象与固定提交一致。按正文顺序核对 14 个标题及其层级，定位 8 个提示块。下表按引用次数统计与底本文件一致的图片（含普通链接）和逐字匹配本章示例文件的 C++、GLSL 代码块。各篇原有逐节映射和历史验证记录保留。

| 教程 | 底本标题 | 图片 | 源码摘录 | 复审要点与修订 |
| --- | ---: | ---: | ---: | --- |
| [01 Assimp](01_assimp.md) | 3 | 1 | 3 | 场景、节点、网格和材质的关系，构建与引入库的步骤。 |
| [02 网格](02_mesh.md) | 3 | 0 | 15 | 顶点结构、索引缓冲与材质纹理编号。手写网格先于文件导入。 |
| [03 模型（Model）](03_model.md) | 8 | 2 | 18 | 补包身与翻盖两次查找的过程。练习对比复用已有路径和内容相同的新路径。 |
| **合计** | **14** | **3** | **36** | |

按[背包 OBJ](../../assets/models/trail_pack/trail_pack.obj) 的 29 处材质使用和 [MTL](../../assets/models/trail_pack/trail_pack.mtl) 的两类贴图逐项推算，58 次引用对应 6 个规范化路径。翻盖改用皮革已有的 `tan.ppm` 后仍是 6 个路径、52 次命中。仅翻盖改用新路径则是 7 个路径、51 次命中。这是资源清单推算，本批未运行修改过的模型。

## 第 22 批 Release 回归

[MinGW GCC Release](../../README.md#验证范围) 基于 `ecd3a21`。3 个正式目标均无参数启动，缩放再恢复，Esc 退出码均为 0，标准错误为空。用Model示例验证了两块 96 DPI 屏幕间的窗口移动。以下画面和异常路径用临时副本核对，画面取自交换前的后缓冲。

3 个程序循环翻页及恢复尺寸后均回到初始画面。4 页与 Debug 逐字节一致。Assimp 第 2 页、Mesh 第 3 页和 Model 第 2 页分别复测了旋转、运动中的贴图和环绕光源。背包仍为 29 个网格、6 次上传、52 次缓存命中，舞台为 3 个网格、3 次上传、3 张回退纹理。

01 缺 OBJ、02 和 03 缺图、上传或生成 mip 链失败均返回 1。后两类失败已确认删除纹理并恢复解包对齐 8。03 的第 4 张漫反射贴图无对应采样器、回退色纹理上传失败也均返回 1。

## 第 21 批统一回归

以 `6101fee` 和第 21 批修复为基准，使用 [Windows MinGW GCC Debug](../../README.md#验证范围) 与 GTX 1660。3 个目标均无参数启动，客户区从 1000×500 缩至 849×403 后恢复，Esc 退出码均为 0，标准错误为空。空格逐页检查 7 页的标题和画面，回到首页及恢复尺寸后的客户区 RGB 均与启动画面一致。

| 目标后缀 | 页数 | 窗口操作与画面 |
|---|---:|---|
| [`01_assimp`](../../apps/03_model_loading/01_assimp/main.cpp) | 2 | 导入木箱，控制台报告 24 个顶点、12 个面。比较法线与 UV，第二页模型旋转。 |
| [`02_mesh`](../../apps/03_model_loading/02_mesh/main.cpp) | 3 | 24 个顶点、36 个索引，3 张漫反射和 2 张镜面贴图。两侧的采样器编号和绑定对象一致。 |
| [`03_model`](../../apps/03_model_loading/03_model/main.cpp) | 2 | 背包的 29 个网格共上传 6 张图、命中缓存 52 次。舞台有 3 个网格、3 次上传和 3 张回退纹理。 |

- **节点与采样器**　临时副本给舞台根节点设置 X 缩放 2，三个子节点分别设置局部 X 位移 3，三个网格的累积 X 位移均为 6。读取 02 的五个采样器和 03 背包网格的采样器，确认 uniform 值与纹理单元编号、各单元绑定的纹理名称与网格记录分别一致。
- **失败与回退**　01 找不到 OBJ 时报告导入错误。02 和 03 修复 GLAD 调试回调消费上传错误的问题。两例分别模拟缺图、上传和 mip 链失败，均返回 1。后两项验证了删除失败纹理和恢复解包对齐 8。03 额外验证了第 4 张漫反射贴图超出采样器容量和 1×1 回退纹理上传失败，均报告错误并返回 1。材质没有贴图槽时仍可用回退颜色正常绘制。

## 第 20 批内容复审

以[第 19 批](../../README.md#验证范围)提交 `f7ccb98` 为基准，按固定中文底本检查 3 篇的 14 项标题和媒体顺序。36 段源码摘录逐字匹配对应文件，3 处底本媒体引用的文件内容与固定版本一致。

| 教程 | 源码摘录 | 底本媒体引用 | 复审要点与修订 |
|---|---:|---:|---|
| [01 Assimp](01_assimp.md) | 3 | 1 | 核对 OBJ 导入、后处理标志、场景树和法线显示。修正后续两篇的封装顺序。 |
| [02 网格](02_mesh.md) | 15 | 0 | 核对顶点布局、索引上传、材质贴图编号与绘制。改变属性布局和光源采样属于追加练习。 |
| [03 模型（Model）](03_model.md) | 18 | 2 | 核对节点累积变换、相对路径、模型内缓存和无图回退。旋转练习指明 `draw_model` 的 `world` 参数。 |

三篇练习均标明为本仓库补充。底本背包的下载说明保留，实际演示使用仓库内的背包与舞台。

第 20 批只做文档和源码静态复审。下列运行与画面记录来自此前各批。

## 分批验证记录

`468b95a` 覆盖 Assimp、Mesh 和 Model。已检查三例的翻页与缩放，并记录背包贴图复用、舞台回退和缺图清理结果。具体数值见[第 7 批验证记录](#第-7-批验证记录)。

## 历史记录

保留此前 `606ca0218cd7d3546b3946405aea346a2b3f0c8c` 旧稿对照结论，本章在 `606ca02` 至 `117f79e` 之间没有正文改动。第 7 批运行数据针对自制背包与舞台。

下表按底本顺序记录 14 个标题、8 处提示及非标题案例。原图共 3 张，三篇均无独立公式或练习小节。本地的练习、全景图、进阶说明、运行截图和回顾均为补充。源码摘录按各篇对应目标的 `main.cpp` 核验。

## 01 · Assimp

上游：[docs/03 Model Loading/01 Assimp.md](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/03%20Model%20Loading/01%20Assimp.md)；本地：[01_assimp.md](01_assimp.md)；源码目标：`03_model_loading__01_assimp`。

| 底本 → 本地 | 内容与差异原因 | 代码、图示与核验 |
| --- | --- | --- |
| H1 Assimp → Assimp | 保留箱子、建模工具、UV 映射、OBJ 和 Collada 的例子。导出哪些属性取决于模型与选项，OBJ 可经 MTL 引用材质。 | [01_assimp](../../apps/03_model_loading/01_assimp/main.cpp) 导入 `crate.obj`，检查 24 个顶点、12 个三角形与材质索引 1。 |
| H2 模型加载库 → 模型加载库 | 按[结构图](../img/03/01/assimp_structure.png)讲场景、节点、网格、面与材质，保留网格拆分提示。网格以索引关联材质，节点保存局部变换。 | `print_scene_stats`、`upload_mesh`、`render_node`。按场景网格上传一次，以父级乘局部变换递归绘制。 |
| H2 构建Assimp → 构建与引入 Assimp | 保留手工配置、DirectX 缺失诊断、S1023、架构、Debug/Release、导入库、DLL 与头文件部署。区分历史工具和当前库，避免照搬卸载运行库的旧建议。 | 仓库使用 Conan 2 和 Assimp 5.4.3。旧版手工构建仅核对文档，未在旧环境安装。 |

补充的后处理、变换和可视化对应第 1 页[静止](../img/03/01/assimp.png)、第 2 页[旋转](../img/03/01/assimp_rotation.png)。两个视口都从应用传入的整体变换开始遍历。左侧用逆转置变换法线，右侧显示 UV。保留查看 OBJ、翻转 UV 和错误路径三项练习。没有三角形的网格在 GPU 资源数组中保留空槽，递归绘制时跳过。

核校依据包括[英文 Assimp](https://learnopengl.com/Model-Loading/Assimp)、[场景与节点](https://github.com/assimp/assimp/blob/v5.4.3/include/assimp/scene.h)、[网格和材质索引](https://github.com/assimp/assimp/blob/v5.4.3/include/assimp/mesh.h)、[构建说明](https://github.com/assimp/assimp/blob/v5.4.3/Build.md)、[工具开关](https://github.com/assimp/assimp/blob/v5.4.3/CMakeLists.txt)和[微软的 SDK 说明](https://learn.microsoft.com/en-us/windows/desktop/directx-sdk--august-2009-)。

## 02 · 网格

上游：[docs/03 Model Loading/02 Mesh.md](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/03%20Model%20Loading/02%20Mesh.md)；本地：[02_mesh.md](02_mesh.md)；源码目标：`03_model_loading__02_mesh`。

| 底本 → 本地 | 内容与差异原因 | 代码、图示与核验 |
| --- | --- | --- |
| H1 网格 → 网格、顶点与纹理结构体 | 保留顶点、纹理、网格、构造与绘制关系。用结构体和独立函数实现。顶点和索引上传后无需保留 CPU 副本。 | [02_mesh](../../apps/03_model_loading/02_mesh/main.cpp) 的 `Vertex`、`Texture`、`Mesh`。网格持有几何缓冲，纹理由调用方释放。 |
| H2 初始化 → 初始化 | 保留布局示意、连续上传、步长、成员偏移和增添属性的步骤。说明结构体填充与标准布局约束。 | `make_mesh` 中用 `sizeof`、`offsetof` 与类型断言，当前布局示例为 32 字节，偏移 0、12、24。24 条完整顶点、36 个索引，底面共用端点的 UV 一致。 |
| H2 渲染 → 渲染 | 保留三张漫反射和两张镜面贴图、两类独立编号、名称拼接、纹理单元与绘制。保留可选方案及自增顺序两处提示。原例从 1 后置递增，本例从 0 前置递增。 | `prepare_material` 查询并检查五个位置，`draw_mesh` 先启用程序再写入 0–4。三页实测为[漫反射](../img/03/02/mesh.png)、[镜面](../img/03/02/mesh_specular.png)、[组合旋转](../img/03/02/mesh_layers.png)。 |

左侧始终只取每类第一张图，右侧按 UV 分区。两侧绑定同一列表。补充练习沿用顶点扩展、光源不采样、同类多图的目标，最后一项改为扩展第四张漫反射贴图。保留[原例 Mesh 源码](https://learnopengl.com/code_viewer_gh.php?code=includes/learnopengl/mesh.h)。

核校依据包括[英文 Mesh](https://learnopengl.com/Model-Loading/Mesh)、[C++ 成员偏移](https://eel.is/c++draft/support.types.layout)、[OpenGL 3.3 Core §2.8、§2.11.2、§2.11.4–5、§3.8.1](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)和 [GLSL 3.30 §4.1.7](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)。

## 03 · 模型

上游：[docs/03 Model Loading/03 Model.md](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/03%20Model%20Loading/03%20Model.md)；本地：[03_model.md](03_model.md)；源码目标：`03_model_loading__03_model`。

| 底本 → 本地 | 内容与差异原因 | 代码、图示与核验 |
| --- | --- | --- |
| H1 模型 → 模型（Model）、加载流程全景 | 保留房子比喻、vector 译注、构造加载与循环绘制。显式检查加载结果，模型统一持有文件纹理和回退纹理。 | [03_model](../../apps/03_model_loading/03_model/main.cpp) 的 `Model`、`draw_model`。 |
| H2 导入3D模型到OpenGL → 导入 3D 模型到 OpenGL、递归节点树 | 头文件、导入器、后处理选项、错误与目录、递归退出条件和汽车父子关系提示。子节点递归调用 `process_node`。本例额外保存累积变换，导入结束后不引用场景内存。 | `load_model`、`process_node`。翻转图像一次，保留原 UV。静态节点引用各自创建几何缓冲。 |
| H3 从Assimp到网格 → 从 Assimp 到网格 | 三个 vector，逐顶点转换位置、法线与第一组 UV，保留 `mVertices` 名称提示。 | `process_mesh` 检查法线和 UV 指针，缺 UV 时为零。 |
| H3 索引 → 索引 | 遍历面及其局部顶点索引。三角化不转换点和线，本例过滤非三角形。 | `mFaces` → `indices` → EBO → `glDrawElements`。 |
| H3 材质 → 材质 | 检查无符号材质索引上界，逐类型枚举所有槽位。保留相对路径与绝对路径提示。路径由应用拼接，槽位信息写入 `Texture`。 | `load_material_textures`、`make_mesh`、`prepare_material`。未声明贴图时用纯色回退，已声明但读取失败时报告路径并终止导入。 |
| H1 重大优化 → 重大优化：纹理去重 | 保留花岗岩复用、保存路径、查找、命中跳过、未命中上传与 Debug 性能提示。用模型内的路径表取代逐个比较。 | `textures_loaded` 只缓存纹理 ID，槽位另存用途。`destroy_model` 统一释放。保留[原例 Model 源码](https://learnopengl.com/code_viewer_gh.php?code=includes/learnopengl/model.h)。 |
| H1 和箱子模型告别 → 和箱子模型告别 | 保留作者、[教程版背包](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/data/backpack.zip)、相对路径提示、图像方向、[漫反射原图](../img/03/03/model_diffuse.png)、[程序源码](https://learnopengl.com/code_viewer_gh.php?code=src/3.model_loading/1.model_loading/model_loading.cpp)、[双光源原图](../img/03/03/model_lighting.png)。 | 第 1 页用[自制背包](../../assets/models/trail_pack/README.md)复现两步[光照对照](../img/03/03/trail_pack.png)。第 2 页保留[舞台](../img/03/03/model.png)，比较三种材质和环绕光源。 |
| H2 延伸阅读 → 和箱子模型告别下的 H3 延伸阅读 | 保留 Matthew Early 的 [Blender 与 OBJ 视频](https://www.youtube.com/watch?v=4DQquG_o-Ac)。 | 另列英文版双点光源练习。本地另有节点变换、整体旋转、纯色回退和缓存复用练习。 |

核校依据包括[英文 Model](https://learnopengl.com/Model-Loading/Model)、[Assimp 5.4.3 后处理](https://github.com/assimp/assimp/blob/v5.4.3/include/assimp/postprocess.h)、[材质槽位接口](https://github.com/assimp/assimp/blob/v5.4.3/include/assimp/material.h)及 [OpenGL 3.3 Core §3.8.11、§3.8.14](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)。

## 第 7 批验证记录

以下为 `468b95a` 对应的实现验证与适用范围。

- **内容**　三篇保留原图顺序、来源与译校署名，36 段 C++ / GLSL 摘录逐字匹配对应源码（3、15、18）。本地链接、锚点、图片与章节导航已检查。7 张窗口截图采自本批 Windows 实际运行。
- **构建与窗口**　Windows、MinGW GCC Debug。`clang-format --dry-run --Werror` 与 `cmake --build --preset mingw-gcc-debug` 通过。三个目标无参数启动，7 页逐页检查左右对照、动画、空格翻页、长按不连跳、回到首页、窗口缩放和 Esc 正常退出。初始客户区 1000 × 500，另测 761 × 517 与 971 × 351。
- **模型**　背包 29 个网格、58 次贴图引用、6 次文件上传、52 次命中、0 次回退。舞台 3 个网格、3 次文件上传、0 次命中、3 次回退。背包 OBJ 的 3132 个三角形检查了绕序与法线方向、UV 非退化。
- **额外验证**　临时隐藏窗口构造含三张漫反射和两张镜面贴图的 Assimp 材质，检查同图跨类型复用、五个采样器的单元值、超出容量报错、父级缩放与子级平移顺序。对缺少 `box_diffuse.ppm` 的临时舞台副本检查失败清理、重新加载、纹理释放和 OpenGL 错误状态。没有增加仓库 QA 入口。
- **边界**　仅验证上述工具链和资源，未运行原版吉他背包、老版 SDK 与其他构建预设。模型示例支持外部二维漫反射和镜面贴图、第一组 UV，着色器容量分别为 3 和 2。没有实现内嵌图片解码、通用材质混合、骨骼动画或跨模型缓存。
