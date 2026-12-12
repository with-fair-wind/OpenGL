# 第 06 章覆盖与验证记录

## 六章正文修订 · 待人工审核

本地第 06 章对应中文底本第 07 章。四篇相互引用的物理量、积分与采样描述一并核对。原理依据与 API 依据分列在下方复审记录中。

| 本地教程与固定版原段 | 恢复或复核的讲解 | 技术纠错、代码适配与补充 |
| --- | --- | --- |
| [理论](01_theory.md) · [底本 L74](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/07%20PBR/01%20Theory.md?plain=1#L74) | 从立体角、强度、辐亮度到反射方程 | 辐射强度用通量对立体角的导数，有限区间之比是平均强度。区分辐照度和辐亮度。 |
| [光照](02_lighting.md) · [底本 L81](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/07%20PBR/02%20Lighting.md?plain=1#L81) | 逐光源直接光照和线性空间输出 | 每盏灯分别计算 BRDF 与投影余弦再累加。平方反比源于几何扩散。 |
| [漫反射辐照度](03_diffuse_irradiance.md) · [底本 L314](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/07%20PBR/03%20IBL/01%20Diffuse%20irradiance.md?plain=1#L314) | HDR 环境、立方体贴图与漫反射卷积 | 角度等步长不等于立体角均匀。解释正弦权重与存储的辐照度除以 π，避免运行时重复归一化。 |
| [镜面反射 IBL](04_specular_ibl.md) · [底本 L106](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/07%20PBR/03%20IBL/02%20Specular%20IBL.md?plain=1#L106) | 从漫反射采样回顾到重要性采样和镜面环境查询 | 区分预过滤时的方向近似和运行时反射方向 R，统一与前篇的采样描述。 |

**验证范围**　六章 45 篇的 455 个围栏块及 367 处媒体引用与修订前一致，本地链接和锚点可解析。按各章引用规则核对了 326 处源码摘录，另有 11 个独立概念或配置片段。本轮仅改文档，未重新构建或运行示例。

## 修订前复审记录 · 第 06 章

> **历史记录**　以下复审意见、本地行号和未改正文的篇数对应修订前的工作区。原段链接及依据保留供复查。正文处理结果见上表，既有实现缺口仍按各节清单跟踪。

上一轮仅改《漫反射辐照度》正文，3 篇只改来源。3 篇保留较多准确原句与图示。既有修订正确区分了不同辐射度量、镜面菲涅尔权重与分割求和近似，但有相邻旧句与公式冲突。下列项目留待统一。

对照 `606ca02`，《理论》除来源外未变。《光照》和《镜面反射 IBL》在「本仓库示例」之前的正文也未变。辐射度量和采样依据物理定义、积分公式与实际着色器核对，OpenGL 规范用于核对纹理格式、采样和颜色转换等接口行为。

| 篇与段落 | 差异、原因与待处理项 | 英文原文与参考依据 |
| --- | --- | --- |
| [理论](01_theory.md)「反射率方程」的辐射强度段、「BRDF」「法线分布函数」 · [中文底本 L106](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/07%20PBR/01%20Theory.md?plain=1#L106) | 已改正把吸收等同于漫反射、用普通函数表示理想镜面、将 NDF 当百分比等问题。**待修**　第 127 行仍说“辐射通量除以立体角”，应区分第 117 行给出的方向强度 $I=\mathrm{d}\Phi/\mathrm{d}\omega$ 和有限立体角内的平均强度 $\Delta\Phi/\Delta\omega$。前段“旧译‘辐亮度’容易与其他物理量混淆”也与同段把 Radiance 译作“辐亮度”冲突，应点明原译混用的是哪些量。 | [英文 PBR Theory](https://learnopengl.com/PBR/Theory) · [PBRT 辐射度量](https://www.pbr-book.org/4ed/Radiometry,_Spectra,_and_Color/Radiometry) · [PBRT 微表面理论](https://www.pbr-book.org/4ed/Reflection_Models/Roughness_Using_Microfacet_Theory) |
| [光照](02_lighting.md)导语的点光源定义、「直接光照」「线性空间和 HDR 渲染」 · [中文底本 L83](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/07%20PBR/02%20Lighting.md?plain=1#L83) | 点光源开头新增 δ 分布和 I/d² 解释、去掉重复的菲涅尔系数，有依据。**待修**　第 115 行仍写“计算各自的辐亮度然后求和，接着根据 BRDF 和入射角缩放”，与其前文、公式和 shader 不一致。BRDF 与余弦应对每盏灯分别评估，再累加。第 140 行不应把平方反比归因于线性空间计算。它来自点光源功率在球面上的几何扩散。 | [英文 PBR Lighting](https://learnopengl.com/PBR/Lighting) · [PBRT 点光源](https://www.pbr-book.org/4ed/Light_Sources/Point_Lights) · [OpenGL 3.3 Core §3.8.17](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) |
| [镜面反射 IBL](04_specular_ibl.md)导语、预过滤环境、低差异点与 BRDF LUT · [中文底本 L28](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/07%20PBR/03%20IBL/02%20Specular%20IBL.md?plain=1#L28) | 论述围绕 R 预过滤，按 N·V 和粗糙度采样 LUT、正确的 PDF 权重、零至四级独立分配都应保留。**待修**　第 48 行仍说用片段法线采样镜面预计算图，第 87 行与运行时源码均用反射方向 R。`N=R=V` 只用于预过滤近似。第 135 行把前篇等步长的 $(\theta,\phi)$ 网格写成方向均匀。越接近极点，相同角度间隔对应的立体角越小。 | [英文 Specular IBL](https://learnopengl.com/PBR/IBL/Specular-IBL) · [Epic Games 分割求和](https://cdn2.unrealengine.com/Resources/files/2013SiggraphPresentationsNotes-26915738.pdf) · [PBRT 多维采样](https://www.pbr-book.org/4ed/Sampling_Algorithms/Sampling_Multidimensional_Functions) |
| 已改正文的[漫反射辐照度](03_diffuse_irradiance.md) HDR 读入与卷积 · [中文底本 L362](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/07%20PBR/03%20IBL/01%20Diffuse%20irradiance.md?plain=1#L362) | `stbi_loadf` 请求三通道、`GL_FLOAT` 描述上传数据、`GL_RGB16F` 选择 GPU 内部格式的修订有源码与规范依据。**待修**　第 410 行沿用半球均匀采样后取平均的说法。[卷积着色器](../../apps/06_pbr/03_diffuse_irradiance/main.cpp) 使用 128 × 64 个等角度间隔的中点，按 $\cos\theta\sin\theta\,\Delta\theta\,\Delta\phi/\pi$ 加权求和，得到 $E/\pi$。两篇 IBL 应统一解释。 | [英文 Diffuse irradiance](https://learnopengl.com/PBR/IBL/Diffuse-irradiance) · [stb_image 浮点加载](https://github.com/nothings/stb/blob/master/stb_image.h) · [OpenGL 3.3 Core §3.8.3](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) · [PBRT 多维采样](https://www.pbr-book.org/4ed/Sampling_Algorithms/Sampling_Multidimensional_Functions) |

## 中文站正文复核

本轮逐篇用 `606ca0218cd7d3546b3946405aea346a2b3f0c8c` 对照仓库旧稿。4 篇正文的来源栏均指向各自的中文站页面，页面与发布仓库 `LearnOpenGL-CN/learnopengl-cn.github.io` 的 `master` 分支提交 `31958b28800aa5236c0283f82bffd52b9abead39` 对应。中文 Markdown 源文件路径仍见下方小节映射。[发布快照](https://github.com/LearnOpenGL-CN/learnopengl-cn.github.io/tree/31958b28800aa5236c0283f82bffd52b9abead39/07%20PBR)

旧稿至当前的差异主要在既有目标的交互和运行说明。《漫反射辐照度》就地订正 HDR 解码与上传段落，说明 `stbi_loadf` 显式请求三个浮点通道，`GL_FLOAT` 是上传类型，`GL_RGB16F` 是纹理存储格式。理论和后两篇继续沿用原有辐射度量、E/π 卷积和 BRDF 系数订正。

保留原有源码摘录、图示与示例操作。本轮做静态验收，构建与视觉记录来自此前批次。

## 窗口交互复验

3 个目标直接启动，按空格由模式 0 循环切换。MinGW GCC Debug 构建通过，临时隐藏窗口使用按下、保持和释放状态，运行 23 个案例并检查渲染输出与 OpenGL 错误。以下有限帧和截图记录来自此前版本。本轮未逐帧目视复查所有画面，也未覆盖其他工具链与显卡。

## 2026-10-23 错误报告回归

本轮修复 GLAD 调试回调消费错误后的退出码漏报，并在帧末及 `run()` 返回后重新合并错误标记；保留非调试生成器的 `glGetError` 检查。MinGW GCC Debug / GTX 1660 重新构建通过，23 个模式各运行 3 帧，退出、日志与 PPM 完整检查通过；另有 12 项对照及真实 GL 错误注入全部通过。这些是本地验证记录，不新增仓库 QA 入口。本轮未重新目视验收全部输出，未重复旧专项数值检查，也不扩大原内容验收范围。

底本：[LearnOpenGL-CN/LearnOpenGL-CN](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN)，分支 new-theme，固定提交 `331560886468e28f28326429334fc48470f9c27b`。上游 `docs/07 PBR/` 在本仓库按英文主线学习顺序编号为 `06_pbr`；4 篇与原有篇内教学顺序保持一致。

## 内容与实现验收

- 内容：38 项各级标题逐项映射；公式推导、正文案例、提示、译注、全部附加阅读及 43 次原图引用按原顺序保留。原文没有独立练习小节，正文案例没有降格为练习。纠错位置见各对应正文与下方非标题清单。
- 实现：3 个独立 C++23/OpenGL 3.3 目标、23 个模式。主案例包括五贴图球、六面捕获、显式漫反射求积、GGX 预过滤、LUT、导入模型和双环境。概念篇不虚构窗口目标。
- 适配：用本仓库自制六部件模型替代上游展示的第三方模型，保留 Assimp 节点变换/UV/多材质加载；第二环境是自制解析 HDR，第一环境与五套材质按固定英文仓库提交原样复制。
- 引用：实际 C++/GLSL 片段与标注 main.cpp 逐字一致；数值求积概念伪代码独立标明。GFM、锚点、图链、全景图、回顾和下一节链另行检查。

## 实测与边界

- MinGW GCC Debug configure/build 通过；GTX 1660 23/23 模式各运行 3 帧并保存末帧，未出现 stderr 或 OpenGL 错误。全部模式组成总览图检查；材质、模型、双环境、卷积层级、LUT 及错误对照均有实际输出。
- 恒定环境 C=(0.25,0.5,1)：六面 E/π 读回与 C 的最大差为 0（半精度存储后，本次采样设置），包含所有朝向；此结果不代表任意 HDR 环境积分均精确。
- 两套环境：所有环境 mip、六面 E/π、五层预过滤数据和 LUT 读回均有限且非负；HDR 环境最大值 16.125，证明未被钳在 1。LUT 值在检查范围 [0,1.1] 内。
- LUT：六个跨 N·V/粗糙度的像素与相同 1024 点 GGX 估计的双精度 CPU 参考比较，最大绝对误差小于 0.000484。检查系数数值，不以颜色截图代替数学对应。
- 失败路径隔离副本：缺必需 uniform、缺 HDR、无有效深度存储的 FBO 均返回非零且打印具体诊断；常规程序不增加测试专用运行选项。
- GLAD 调试包装：新增保存错误标记的 post 回调，使用原始 glGetError 指针避免递归。隔离程序故意调用 glEnable(0xFFFFFFFF)，打印 glEnable/1280 并返回 1，确认错误即使被查询消费也不会漏报退出失败。
- 命令行：三个目标分别拒绝 --frames 0、--mode -1、未指定 --frames 的 --capture，共 9 次预期非零退出。
- 过滤对照：当前环境下模式 8/11 与 0/10 的 RGB 字节平均绝对差分别约 0.163 与 0.026，最大差为 5 与 3。路径存在可测差异，但这组环境的伪像较轻，不据此声称所有环境都有显著接缝或亮点。
- 尺寸变化隔离副本：漫反射与镜面示例在第一帧后改为 640×360，第三帧截图均为该尺寸且无错误；从临时目录运行仍可解析仓库资源。
- 未验证：其他 preset/显卡实际运行、完整键鼠与最小化/高 DPI 交互、色彩管理、GPU 性能、局部探针与视差校正、缓存序列化、多重散射能量补偿。离线工具与探针内容按上游作为后续讨论保留，不声称已经实现。

## 逐小节映射

### 01_theory

上游路径：`docs/07 PBR/01 Theory.md`。本地：[理论](01_theory.md)。

| 上游标题及级别 | 本地标题 | 案例/源码与模式 | 图片/公式 | 状态 |
| --- | --- | --- | --- | --- |
| # 理论 | [理论](01_theory.md#理论)（H1） | 概念；源码 02_lighting；下方非标题核验与正文摘录 | 按原图文顺序，公式就近修订 | 已落实 |
| ## 微平面模型 | [微平面模型](01_theory.md#微平面模型)（H2） | 概念；源码 02_lighting；下方非标题核验与正文摘录 | 按原图文顺序，公式就近修订 | 已落实 |
| ## 能量守恒 | [能量守恒](01_theory.md#能量守恒)（H2） | 概念；源码 02_lighting；下方非标题核验与正文摘录 | 按原图文顺序，公式就近修订 | 已落实 |
| ## 反射率方程 | [反射率方程](01_theory.md#反射率方程)（H2） | 概念；源码 02_lighting；下方非标题核验与正文摘录 | 按原图文顺序，公式就近修订 | 已落实 |
| ## BRDF | [BRDF](01_theory.md#brdf)（H2） | 概念；源码 02_lighting；下方非标题核验与正文摘录 | 按原图文顺序，公式就近修订 | 已落实 |
| ### 法线分布函数 | [法线分布函数](01_theory.md#法线分布函数)（H3） | 概念；源码 02_lighting；下方非标题核验与正文摘录 | 按原图文顺序，公式就近修订 | 已落实 |
| ### 几何函数 | [几何函数](01_theory.md#几何函数)（H3） | 概念；源码 02_lighting；下方非标题核验与正文摘录 | 按原图文顺序，公式就近修订 | 已落实 |
| ### 菲涅尔方程 | [菲涅尔方程](01_theory.md#菲涅尔方程)（H3） | 概念；源码 02_lighting；下方非标题核验与正文摘录 | 按原图文顺序，公式就近修订 | 已落实 |
| ### Cook-Torrance反射率方程 | [Cook-Torrance反射率方程](01_theory.md#cook-torrance反射率方程)（H3） | 概念；源码 02_lighting；下方非标题核验与正文摘录 | 按原图文顺序，公式就近修订 | 已落实 |
| ## 编写PBR材质 | [编写PBR材质](01_theory.md#编写pbr材质)（H2） | 概念；源码 02_lighting；下方非标题核验与正文摘录 | 按原图文顺序，公式就近修订 | 已落实 |
| ## 延伸阅读 | [延伸阅读](01_theory.md#延伸阅读)（H2） | 概念；源码 02_lighting；下方非标题核验与正文摘录 | 按原图文顺序，公式就近修订 | 已落实 |

非标题核验：

- PBR 方案与三个建模原则的适用范围；Disney/Epic 文献归属修订。
- 微面元统计与半程法线，宽高光/窄高光和能量关系。
- 界面反射、进入介质、吸收/散射与次表面散射；不透明金属漫反射近似。
- 通量 W、强度 W/sr、立体角 sr、辐亮度 W/(m²·sr)、辐照度 W/m²；投影余弦只出现一次。
- 反射积分、半球域、黎曼和的立体角权重与数值误差；概念伪代码不冒称可运行源码。
- Lambert c/π、GGX D、Smith G、Schlick F；镜面项已含 F，不再重复乘。
- 全部十种材质 F0 行保留，线性与 sRGB 表示分开，显示编码值按 sRGB 重算。
- 金属度二元/混合提示、五类纹理、表面参数跨环境一致与跨引擎约定边界；全部六条延伸阅读。

本仓库补充：开篇职责边界、全景图、常见误解、进阶块、实际源码/模式表、实测图和整体回顾；补充不替代任何原有内容。

### 02_lighting

上游路径：`docs/07 PBR/02 Lighting.md`。本地：[光照](02_lighting.md)。

| 上游标题及级别 | 本地标题 | 案例/源码与模式 | 图片/公式 | 状态 |
| --- | --- | --- | --- | --- |
| # 光照 | [光照](02_lighting.md#光照)（H1） | 02_lighting：0–4；下方非标题核验与正文摘录 | 按原图文顺序，公式就近修订 | 已落实 |
| # 一个PBR表面模型 | [一个PBR表面模型](02_lighting.md#一个pbr表面模型)（H2） | 02_lighting：0–4；下方非标题核验与正文摘录 | 按原图文顺序，公式就近修订 | 已落实 |
| ## 直接光照 | [直接光照](02_lighting.md#直接光照)（H3） | 02_lighting：0–4；下方非标题核验与正文摘录 | 按原图文顺序，公式就近修订 | 已落实 |
| ## 线性空间和HDR渲染 | [线性空间和HDR渲染](02_lighting.md#线性空间和hdr渲染)（H3） | 02_lighting：0–4；下方非标题核验与正文摘录 | 按原图文顺序，公式就近修订 | 已落实 |
| ## 完整的直接光照PBR着色器 | [完整的直接光照PBR着色器](02_lighting.md#完整的直接光照pbr着色器)（H3） | 02_lighting：0–4；下方非标题核验与正文摘录 | 按原图文顺序，公式就近修订 | 已落实 |
| # 带贴图的PBR | [带贴图的 PBR](02_lighting.md#带贴图的-pbr)（H2） | 02_lighting：0–4；下方非标题核验与正文摘录 | 按原图文顺序，公式就近修订 | 已落实 |

非标题核验：

- 点源 δ 分布与有限灯光和；辐射通量与源强度区别，1/d² 接收贡献与一次 N·L。
- 点/定向/聚光源的不同方向与衰减；体积有限光源提示及经验衰减的取舍。
- 四点光源、完整 GGX/Smith/Schlick shader、金属度和粗糙度两端覆盖的 7×7 球阵列。
- 零除、退化半程向量与感知粗糙度下限；常量环境项及关闭对照。
- 线性 HDR → Reinhard → 近似显示编码，所有光合成后只执行一次。
- 五张实际锈铁图、导数 TBN、sRGB 反照率与线性 AO/金属度/粗糙度/法线；保留上游 demo 与材质来源链接。

本仓库补充：开篇职责边界、全景图、常见误解、进阶块、实际源码/模式表、实测图和整体回顾；补充不替代任何原有内容。

### 03_diffuse_irradiance

上游路径：`docs/07 PBR/03 IBL/01 Diffuse irradiance.md`。本地：[漫反射辐照度](03_diffuse_irradiance.md)。

| 上游标题及级别 | 本地标题 | 案例/源码与模式 | 图片/公式 | 状态 |
| --- | --- | --- | --- | --- |
| # 漫反射辐照度 | [漫反射辐照度](03_diffuse_irradiance.md#漫反射辐照度)（H1） | 03_diffuse_irradiance：0–4；下方非标题核验与正文摘录 | 按原图文顺序，公式就近修订 | 已落实 |
| ## PBR 和 HDR | [PBR 和 HDR](03_diffuse_irradiance.md#pbr-和-hdr)（H2） | 03_diffuse_irradiance：0–4；下方非标题核验与正文摘录 | 按原图文顺序，公式就近修订 | 已落实 |
| ### 辐射度的 HDR 文件格式 | [Radiance HDR 文件格式](03_diffuse_irradiance.md#radiance-hdr-文件格式)（H3） | 03_diffuse_irradiance：0–4；下方非标题核验与正文摘录 | 按原图文顺序，公式就近修订 | 已落实 |
| ### HDR 和 stb_image.h | [HDR 和 stb_image.h](03_diffuse_irradiance.md#hdr-和-stb_imageh)（H3） | 03_diffuse_irradiance：0–4；下方非标题核验与正文摘录 | 按原图文顺序，公式就近修订 | 已落实 |
| ### 从等距柱状投影到立方体贴图 | [从等距柱状投影到立方体贴图](03_diffuse_irradiance.md#从等距柱状投影到立方体贴图)（H3） | 03_diffuse_irradiance：0–4；下方非标题核验与正文摘录 | 按原图文顺序，公式就近修订 | 已落实 |
| ## 立方体贴图的卷积 | [立方体贴图的卷积](03_diffuse_irradiance.md#立方体贴图的卷积)（H2） | 03_diffuse_irradiance：0–4；下方非标题核验与正文摘录 | 按原图文顺序，公式就近修订 | 已落实 |
| ## PBR 和间接辐照度光照 | [PBR 和间接辐照度光照](03_diffuse_irradiance.md#pbr-和间接辐照度光照)（H2） | 03_diffuse_irradiance：0–4；下方非标题核验与正文摘录 | 按原图文顺序，公式就近修订 | 已落实 |
| ## 进阶阅读 | [进阶阅读](03_diffuse_irradiance.md#进阶阅读)（H2） | 03_diffuse_irradiance：0–4；下方非标题核验与正文摘录 | 按原图文顺序，公式就近修订 | 已落实 |

非标题核验：

- 环境每方向的辐亮度、半球积分与预计算的两项要求；kD 外提是近似。
- 探针位置限制原提示保留；环境 cubemap 与 E/π 图的职责区别。
- HDR 动态范围、RGBE 共用指数非 alpha、二维等距柱状全景并非六面文件。
- stbi_loadf 浮点 RAII、局部翻转与恢复、RGB16F、六个 90° captureViews、FBO 逐面检查。
- 天空盒去平移、xyww、LEQUAL 与深度写入恢复；环境显示统一色调映射。
- 球面 φ/θ、cosθ 与 sinθ 的不同来源；显式中点黎曼和步长、32² 图与 E/π 归一化。
- 极点切线基保护；间接粗糙度 Fresnel、(1−metallic)、金属还缺镜面 IBL 的阶段结果；全部两条进阶阅读。

本仓库补充：开篇职责边界、全景图、常见误解、进阶块、实际源码/模式表、实测图和整体回顾；补充不替代任何原有内容。

### 04_specular_ibl

上游路径：`docs/07 PBR/03 IBL/02 Specular IBL.md`。本地：[镜面反射 IBL](04_specular_ibl.md)。

| 上游标题及级别 | 本地标题 | 案例/源码与模式 | 图片/公式 | 状态 |
| --- | --- | --- | --- | --- |
| # 镜面反射 IBL | [镜面反射 IBL](04_specular_ibl.md#镜面反射-ibl)（H1） | 04_specular_ibl：0–12；下方非标题核验与正文摘录 | 按原图文顺序，公式就近修订 | 已落实 |
| ## 预滤波HDR环境贴图 | [预滤波HDR环境贴图](04_specular_ibl.md#预滤波hdr环境贴图)（H2） | 04_specular_ibl：0–12；下方非标题核验与正文摘录 | 按原图文顺序，公式就近修订 | 已落实 |
| ### 蒙特卡洛积分和重要性采样 | [蒙特卡洛积分和重要性采样](04_specular_ibl.md#蒙特卡洛积分和重要性采样)（H3） | 04_specular_ibl：0–12；下方非标题核验与正文摘录 | 按原图文顺序，公式就近修订 | 已落实 |
| ### 低差异序列 | [低差异序列](04_specular_ibl.md#低差异序列)（H3） | 04_specular_ibl：0–12；下方非标题核验与正文摘录 | 按原图文顺序，公式就近修订 | 已落实 |
| ### GGX 重要性采样 | [GGX 重要性采样](04_specular_ibl.md#ggx-重要性采样)（H3） | 04_specular_ibl：0–12；下方非标题核验与正文摘录 | 按原图文顺序，公式就近修订 | 已落实 |
| ### 捕获预过滤 mipmap 级别 | [捕获预过滤 mipmap 级别](04_specular_ibl.md#捕获预过滤-mipmap-级别)（H3） | 04_specular_ibl：0–12；下方非标题核验与正文摘录 | 按原图文顺序，公式就近修订 | 已落实 |
| ## 预过滤卷积的伪像 | [预过滤卷积的伪像](04_specular_ibl.md#预过滤卷积的伪像)（H2） | 04_specular_ibl：0–12；下方非标题核验与正文摘录 | 按原图文顺序，公式就近修订 | 已落实 |
| ### 高粗糙度的立方体贴图接缝 | [高粗糙度的立方体贴图接缝](04_specular_ibl.md#高粗糙度的立方体贴图接缝)（H3） | 04_specular_ibl：0–12；下方非标题核验与正文摘录 | 按原图文顺序，公式就近修订 | 已落实 |
| ### 预过滤卷积的亮点 | [预过滤卷积的亮点](04_specular_ibl.md#预过滤卷积的亮点)（H3） | 04_specular_ibl：0–12；下方非标题核验与正文摘录 | 按原图文顺序，公式就近修订 | 已落实 |
| ## 预计算 BRDF | [预计算 BRDF](04_specular_ibl.md#预计算-brdf)（H2） | 04_specular_ibl：0–12；下方非标题核验与正文摘录 | 按原图文顺序，公式就近修订 | 已落实 |
| ## 完成 IBL 反射 | [完成 IBL 反射](04_specular_ibl.md#完成-ibl-反射)（H2） | 04_specular_ibl：0–12；下方非标题核验与正文摘录 | 按原图文顺序，公式就近修订 | 已落实 |
| ### 下一步是？ | [下一步是？](04_specular_ibl.md#下一步是)（H3） | 04_specular_ibl：0–12；下方非标题核验与正文摘录 | 按原图文顺序，公式就近修订 | 已落实 |
| ## 进阶阅读 | [进阶阅读](04_specular_ibl.md#进阶阅读)（H2） | 04_specular_ibl：0–12；下方非标题核验与正文摘录 | 按原图文顺序，公式就近修订 | 已落实 |

非标题核验：

- 镜面积分依赖 N/V/L，分割求和为加权平均×LUT 的近似；N=V=R 与掠角局限。
- 五个实际粗糙度 mip、源环境普通 mip 与输出 GGX 预过滤 mip 的不同用途。
- 身高抽样类比、大数定律前提、pdf 是密度、重要性采样与无偏性修订。
- 确定性的 Hammersley/Van der Corput、位反转、旧语言算术版及其精度与循环限制。
- GGX 采样的是 h，反射获得 l；p_l=D(N·H)/(4V·H)，过滤 LOD 的立体角估计。
- 六面逐层 FBO 尺寸与附件、三线性过滤、跨面无缝过滤、源 mip 过滤抑制亮点。
- BRDF 中乘 F/F、Schlick 代入、临时变量 q、分拆两项、提出 F0，最终核 g=f_s/F 与 A/B；推导步骤全部保留。
- 512² RG16F LUT 横轴 N·V、纵轴 r，IBL 几何 k=r²/2；与直接光重映射分开。
- 运行时 R、r*4、F0*A+B；区别上游用环境 F 替代 F0 的经验版本；不重复乘菲涅尔。
- 球阵列、五类真实贴图球、Assimp 六部件五材质模型、另一张 HDR 环境，均有实际模式与截图。
- 缓存/磁盘格式、DDS、cmftStudio、IBLBaker、局部探针和视差校正作为原文后续讨论保留；全部六条进阶阅读。

本仓库补充：开篇职责边界、全景图、常见误解、进阶块、实际源码/模式表、实测图和整体回顾；补充不替代任何原有内容。
