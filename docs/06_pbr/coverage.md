# 第 06 章覆盖与验证记录

## 当前进度

第 16–18 批已提交。4 篇教程有 38 项底本标题映射。《理论》无独立程序，另外 3 个主示例分别提供 5、5、12 页，合计 22 页。见[章节索引](README.md)与[逐小节映射](#逐小节映射)。

底本：[LearnOpenGL-CN/LearnOpenGL-CN](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN)，分支 `new-theme`，固定提交 `331560886468e28f28326429334fc48470f9c27b`。上游 `docs/07 PBR/` 在本仓库按英文主线学习顺序编号为 `06_pbr`；4 篇与原有篇内教学顺序保持一致。

## 待验收项

- **内容**　[第 20 批复审](#第-20-批内容复审)待人工审核。重点看直接光和 IBL 的参数区别、辐照度归一化及第 9 页的经验调整。
- **实现**　在同一版本回归 22 页，复查 HDR 加载、环境捕获、预过滤、BRDF 查找表、模型材质和失败处理。离线缓存与局部反射探针属于后续讨论。

## 第 20 批内容复审

以[第 19 批](../../README.md#验证范围)提交 `f7ccb98` 为基准，按固定中文底本检查 4 篇的 38 项标题和媒体顺序。82 段源码摘录逐字匹配对应文件，43 处底本媒体引用的文件内容与固定版本一致。

| 教程 | 源码摘录 | 底本媒体引用 | 复审要点与修订 |
|---|---:|---:|---|
| [01 理论](01_theory.md) | 6 | 15 | 明确半程向量的方向和归一化条件。六段均出自下一篇直接光照示例。 |
| [02 光照](02_lighting.md) | 21 | 4 | 核对四点光源、距离衰减、GGX 参数、分母下限与五张材质贴图。 |
| [03 漫反射辐照度](03_diffuse_irradiance.md) | 24 | 10 | 标清重复除以 π 的误解，核对 HDR 六面转换、角度积分和 E/π 存储约定。 |
| [04 镜面反射 IBL](04_specular_ibl.md) | 31 | 14 | 核对预过滤选级和 BRDF 查找表。第 9 页区分粗糙度修正的 F 与分割求和推导中的 F₀。 |

《理论》引用 `02_lighting/main.cpp`，其余三篇按各自目标核对。预过滤贴图和查找表的参数应结合第 04 篇的推导阅读。

本批只做文档和源码静态复审。下列运行与画面记录来自此前各批。

## 分批验证记录

三例已在 MinGW GCC Debug / GTX 1660 上分批实测。下文分别记录直接光照、漫反射 IBL 和镜面 IBL 的画面与数值检查。旧模式与新页面之间的对应关系保留在各批的「案例去向」中。

### 第 18 批 · 04 镜面反射 IBL · 已提交 `cd3b9c3`

[LearnOpenGL CN](https://learnopengl-cn.github.io/07%20PBR/03%20IBL/02%20Specular%20IBL/) 对应 [`docs/07 PBR/03 IBL/02 Specular IBL.md`](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/07%20PBR/03%20IBL/02%20Specular%20IBL.md)，分支 `new-theme`，固定提交 `331560886468e28f28326429334fc48470f9c27b`。本批复核[第 04 篇的 13 项](#04_specular_ibl)，原文没有独立练习。第 16–18 批合计覆盖本章四篇，三个程序分别为 5、5、12 页。以下旧记录中的模式编号对应各自当时的版本。

#### 第 04 篇正文对照

| 底本行号 | 保留的讲解与案例 | 仍有差异的地方和依据 |
| --- | --- | --- |
| L9–73 | 反射方程、单独取镜面项、与辐照度类比、分割求和、掠角示意、白环境积分 | Cook-Torrance 镜面项已含 F。环境加权平均与 BRDF 响应相乘，属于近似。预过滤设 N=V=R，掠射时会丢失拉长的波瓣。积分消去 L，查表横轴是 N·V。 |
| L75–104 | 创建立方体贴图、三线性过滤、五级分辨率、镜面波瓣 | 用 `make_float_cube` 分配六面五级并限制最大级别，保留生成普通 mip 再覆盖的说明。采样微表面法线后再求入射方向。 |
| L106–142 | 公民身高、100 人抽样、概率密度图、低差异图、重要性采样 | 连续分布比较等宽区间。按实际密度加权可保持无偏，收敛速度另论。用近似号保留有限样本估计，区分确定性拟蒙特卡洛与随机抽样。 |
| L144–201 | Hammersley、Dammertz 链接、van der Corput 译注、位反转和无位运算提示 | 区分 GLSL 3.30 和 GLSL ES 1.00。算术版保留固定 32 次循环及精度边界，实际桌面着色器用位运算版。 |
| L203–340 | GGX 采样、切线基、完整预过滤着色器、逐级六面捕获与天空盒 | 明确 α=r²。零粗糙度直读源图。先设粗糙度再调整视口、深度附件和目标层。保留 LOD 1.2 的插值演示。 |
| L342–394 | 接缝、亮点、增加样本、按 PDF 选取源 mip、生成普通 mip | 以实际源图尺寸计算平均纹素立体角。第 4 页放大线性绝对差，仅表示差异大小。第 5 页以相同输出粗糙度观察实际差别。 |
| L396–582 | 乘 F/F、代入 Schlick、令 q 为五次幂、拆项、提出 F₀、几何函数、RG16F 与 NDC 译注 | 两个积分都用不含 F 的核，避免 F 为零时做除法。解释 `g_visible` 和总样本数，IBL 用 r²/2。限制 V·H 在 [0,1]，避免浮点舍入使 `pow` 底数为负。 |
| L584–655 | 反射向量、LOD、组合漫反射与镜面项、球阵列、贴图材质、模型和不同环境 | 第 9 页左侧复现英文最终代码用 F 替换 F₀ 的经验调整，右侧沿用查找表推导。真实运行使用仓库五套材质、六部件雕塑和两张 HDR。材质缩小使用普通 mip，不参与环境 GGX 卷积。 |
| L657–677 | 启动预计算、离线缓存与 DDS、工具、室内外探针与视差校正、六条进阶阅读 | 缓存是否重算取决于输入与算法变化。探针按着色点选取，保留为后续讨论。未实现离线缓存或局部探针。 |

核校依据包括[英文原文及组合代码](https://learnopengl.com/PBR/IBL/Specular-IBL)、[微表面反射](https://pbr-book.org/4ed/Reflection_Models/Roughness_Using_Microfacet_Theory)、[重要性采样](https://pbr-book.org/4ed/Monte_Carlo_Integration/Improving_Efficiency)、[OpenGL 3.3 Core 的纹理过滤与帧缓冲规则](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)、[GLSL 3.30 的位运算、内建函数和纹理查询](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)和 [GLFW 3.4 键盘事件](https://www.glfw.org/docs/3.4/input_guide.html#input_key)。

#### 第 04 篇实现与验证

- **原案例去向**　[窗口操作](04_specular_ibl.md#本仓库示例)与[实测图](../img/06/README.md#本仓库实测图)按页列出。旧模式 0 在第 7 页右，1、2 在第 7、8 页左，3、12 在第 11 页左右，4 在第 12 页左，5 在第 10 页右，6 在第 1 页左，7 在第 2 页左，8 在第 2、3 页右，9 在第 6 页左，10 在第 5 页左，11 在第 3 页左。第 4 页差值、第 6 页右侧、第 9 页权重对照和第 12 页右侧为补充。
- **正文与资源**　核对全部 13 个标题、正文顺序、译注和案例。14 处原图引用按序保留，13 个原文件的 Git blob 与图片记录一致，BRDF 图在原理与生成结果两处出现。31 段 C++ 和 GLSL 摘录逐字匹配 [main.cpp](../../apps/06_pbr/04_specular_ibl/main.cpp)。12 张本地截图另列，旧版五张单模式截图在图片记录存档。
- **构建与窗口**　Windows、MinGW GCC Debug、GTX 1660。`cmake --build --preset mingw-gcc-debug` 通过。直接启动 `06_pbr__04_specular_ibl`，报告六个网格。1000×500 客户区逐页查看和截取左右画面，验证空格单次翻页、重复按键、回绕以及第 12 页 WASD、滚轮和 R 恢复。761×517 和 971×351 各循环翻页并抽查首两页与回绕。Esc 退出码 0，标准错误为空。
- **画面对照**　第 2、3 页的右图逐字节相同，第 5、7、8、9 页的右图也相同。默认视角下第 3、5、9 页两侧 8 位 RGB 单通道最大绝对差分别为 5、3、30。第 5 页的差别很小，另用第 4 页定位，未把差值当作误差真值。
- **预过滤数值**　临时探针读回阁楼、摄影棚、只读源图第 0 级的阁楼以及常量环境的五级六面。边长依次为 128、64、32、16、8，所有分量有限且非负。常量输入 (0.25, 1, 4) 最大绝对误差 0.001954 以内。
- **查找表数值**　读回 512×512 RG16F 两通道，均有限且非负。横纵纹素索引各取 16、96、256、400、506，按纹素中心和 1024 个 Hammersley 点在 CPU 上独立用双精度重算，25 点两通道最大绝对差约 0.000487。该检查比较同一积分估计的两种实现，不衡量分割求和近似相对真实场景的误差。
- **边界**　未量化鼠标转向、动态闪烁或高 DPI，未复测最小化、其他显卡和工具链，未注入资源及 FBO 故障。窗口验证、读回探针和对照计算均为临时检查，不增加仓库 QA 入口。

### 第 17 批 · 03 漫反射辐照度 · 已提交 `fa7000e`

[LearnOpenGL CN](https://learnopengl-cn.github.io/07%20PBR/03%20IBL/01%20Diffuse%20irradiance/) 对应 [`docs/07 PBR/03 IBL/01 Diffuse irradiance.md`](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/07%20PBR/03%20IBL/01%20Diffuse%20irradiance.md)，分支 `new-theme`，固定提交 `331560886468e28f28326429334fc48470f9c27b`。本批只复核[第 03 篇的 8 项](#03_diffuse_irradiance)，原文没有独立练习。窗口目标为 [`06_pbr__03_diffuse_irradiance`](../../apps/06_pbr/03_diffuse_irradiance/main.cpp)。

#### 第 03 篇正文对照

| 底本行号 | 保留的段落和案例 | 修订理由与本地对应 |
| --- | --- | --- |
| L9–79 | 两项要求、方向查询、反射积分拆分、半球图、探针提示、Wave 引擎示意图 | 原环境给出方向辐亮度，卷积图按法线查询。积分可拆是因为线性，镜面项已有 F。把漫反射权重移出积分需先近似。 |
| L81–130 | 灯泡与太阳、LDR 天空盒、Radiance、sIBL 图、stb_image 加载 | 流明与线性 RGB 分列。RGBE 用共享指数，文件是等距柱状二维图。极区每纹素立体角更小。保留浮点解码、上下翻转、纹理上传与资源释放。 |
| L132–312 | 经纬映射、立方体示意、FBO、六面存储与捕获、天空盒、转换源码链接 | 补充两极的经度约定、首尾接缝和六个视图方向。用实际附件检查和天空盒深度状态替换代码。第 1 页看原图和立方体，第 4 页左侧看直接光下的背景。 |
| L314–467 | 半球采样、球坐标、黎曼和、切线基、创建 32² 贴图、调整深度附件与视口、复用捕获流程 | 采用 128×64 个角度中点，区分投影余弦与立体角正弦。明确步长乘积除以 π 等于 π 除以样本数。第 2 页只切换背景。常量与方向渐变检查为补充。 |
| L469–518 | 法线采样、普通与粗糙度修正的菲涅尔近似、Lagarde 链接、最终环境项 | `kd_ambient` 是漫反射权重。第 3 页固定粗糙度 1、金属度 0，只观察环境项。直接光仍使用半程向量和第 16 批的 GGX 计算。 |
| L519–532 | 7×7 球阵列、金属缺少镜面环境光、完整示例、下一节与两条进阶阅读 | 第 4、5 页分别加入漫反射 IBL、点光源。03 使用单个环境，实际切换两套环境在 04。 |

技术核校对照 [LearnOpenGL 英文原文](https://learnopengl.com/PBR/IBL/Diffuse-irradiance)、[PBRT 辐射度量](https://www.pbr-book.org/4ed/Radiometry,_Spectra,_and_Color/Radiometry)、[Radiance 文件格式](https://radsite.lbl.gov/radiance/refer/Notes/picture_format.html)及 [stb_image](https://github.com/nothings/stb/blob/master/stb_image.h)。六面与采样方向见 [OpenGL 3.3 Core 表 3.17](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)，两参数 `atan` 的定义域和 `textureLod` 见 [GLSL 3.30](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)。按键事件见 [GLFW 3.4](https://www.glfw.org/docs/3.4/input_guide.html#input_key)。

#### 第 03 篇实现与验证

- **原案例去向**　原模式 4 对应第 1 页左侧，0 和 2 对应第 2 页左右，1 和 3 分别在第 4、5 页左侧。两页右侧都是完整组合。预览立方体与单球菲涅尔对照为新增内容。见[窗口操作](03_diffuse_irradiance.md#本仓库示例)和[五张实测图](../img/06/README.md#本仓库实测图)。
- **内容**　按序核对 8 个标题、10 处原图与 2 条进阶阅读。Radiance 沿用文件格式专名。原图的 Git blob SHA-1 匹配来源清单。24 段 C++/GLSL 包含注释和缩进，逐字匹配目标源码。检查本次修改的 Markdown 本地链接、锚点和图片。
- **窗口**　Windows、MinGW GCC Debug、GTX 1660。构建和 clang-format 检查通过。1000×500 下查看五页，验证空格按下、重复、回绕，第 5 页 WASD、滚轮和 R 复位。761×517 和 971×351 下重走五页。Esc 退出码 0，正常运行标准错误为空。第 4、5 页右侧逐字节一致。与第 2 页左侧跨视口比较时，750,000 个 RGB 通道值中 13 个相差 1，其余一致。
- **GPU 浮点读回**　用临时隐藏窗口在同一实现中读取六面第 0 级，逐纹素检查环境图（512²/面）和卷积图（32²/面）。真实 HDR 的两张图均为有限非负值，最大分量分别约 14.5547 和 0.637207。恒定 RGB (0.25, 1, 4) 两次读回均与输入一致。另以 1024×512 RGBE 编码单位方向的线性函数 $L_i(\omega)=1+0.5\omega$，按六面坐标独立计算期望值。环境图与原函数、卷积图与 $1+n/3$ 的最大绝对误差分别约 0.004087、0.000881，包含 RGBE 量化、过滤、求积与半精度存储误差。
- **边界**　临时探针传入不存在的 HDR 路径，确认打印路径且预计算返回空结果。未独立注入 FBO 错误，未量化鼠标转向，未复测最小化、高 DPI、其他显卡、工具链或第 04 篇。临时验证不增加仓库 QA 入口。

### 第 16 批 · 01–02 理论与直接光照 · 已提交 `e61b36f`

沿用 [LearnOpenGL CN 中文底本](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/tree/331560886468e28f28326429334fc48470f9c27b/docs/07%20PBR)，分支 `new-theme`，提交 `331560886468e28f28326429334fc48470f9c27b`。源文件与逐项映射见 [01 的 11 项](#01_theory)和 [02 的 6 项](#02_lighting)。保留原小节、图序、译注、提示和六条延伸阅读，两篇均无独立练习。以下行号取自该版中文 Markdown。第 03、04 篇未在本批复验，下方早期记录中的 23 个模式和旧截图仅对应当时版本。

#### 正文对照与差异

| 底本段落 | 保留的讲解与必要修订 |
| --- | --- |
| [理论](01_theory.md) L9–47 | 保留译注、三项原则、Disney/Epic 工作流、前置阅读和微平面图示。将三点限定在本章模型内，去掉首创时间判断，恢复半程向量与高级光照的联系。 |
| L49–72 | 保留反射、折射、粒子吸收转热、散射、皮肤等案例。区分同一束光分成两份与能量不能重复分配，说明局部近似和金属漫反射假设。 |
| L74–158 | 日光光谱、球面投影、点积、半球与 100 步积分依次展开。纠正通量、强度、辐亮度和辐照度，等立体角小块取 2π/100。积分代码标为概念伪代码。 |
| L159–290 | 镜子用 δ 分布解释。保留朗伯分母、点积提示和 35% 的例子，用投影面积积分解释比例。区分感知粗糙度、GGX 参数和几何项重映射。 |
| L291–384 | 恢复桌面观察、掠射角译注与链接。区分电介质和导体，保留十种材料、金属度提示和最终反射积分，避免重复乘 F。 |
| L385–末尾 | 保留五种贴图、砖缝例子和材质复用。基础颜色随金属度有不同含义，按实际通道约定解释 AO。 |
| [光照](02_lighting.md) L10–48 | 仍以 RGB 总通量（23.47, 21.31, 20.79）为例，均匀点源强度为通量除以 4π。保留无衰减假设、有限光源提示、定向光和聚光灯，再从积分过渡到求和。 |
| L49–215 | [02_lighting](../../apps/06_pbr/02_lighting/main.cpp) 先设四灯，再逐灯计算 BRDF、距离和投影余弦。保留经验衰减提示。补入世界空间顶点着色器、光源上传、退化向量处理和常量环境项对照。 |
| L216–315 | 修正 HDR 到 LDR 的方向，完整保留片段着色器和球阵列。用 6 个间隔覆盖 7 行、7 列，最左列粗糙度限制为 0.05。单球两页分别隔离金属度和粗糙度。 |
| L316–末尾 | 保留纹理示例、下载链接和缺少 AO 时的白图提示。实际五图齐备，只有反照率按 sRGB 解码。退化 UV 分支之前采样法线，避免在非一致控制流中依赖隐式导数。 |

核校采用英文 [Theory](https://learnopengl.com/PBR/Theory) 与 [Lighting](https://learnopengl.com/PBR/Lighting)。物理量、点源和分布分别对照 PBRT 的[辐射度量](https://www.pbr-book.org/4ed/Radiometry,_Spectra,_and_Color/Radiometry)、[点光源](https://www.pbr-book.org/4ed/Light_Sources/Point_Lights)和[微表面理论](https://www.pbr-book.org/4ed/Reflection_Models/Roughness_Using_Microfacet_Theory)。纹理格式与显示转换见 [OpenGL 3.3 Core](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)，采样、隐式导数与 `pow` 的定义域见 [GLSL 3.30](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)，按下与重复事件见 [GLFW 3.4](https://www.glfw.org/docs/3.4/input_guide.html#input_key)。

#### 实现与验证

- **案例去向**　原模式 0 对应第 1、2 页右侧，2 对应第 1 页左侧，3 对应第 2 页左侧，4 和 1 对应第 5 页左右。第 3、4 页为新增单球对照。[操作与页码](02_lighting.md#本仓库示例)和[五张实测图](../img/06/README.md#本仓库实测图)分列。理论篇没有独立程序。
- **静态核对**　按序匹配 11 + 6 个标题与 15 + 4 次教学图引用，图片 Git blob SHA-1 与来源清单一致。6 + 21 段 C++/GLSL 连同注释和缩进逐字匹配源码。另查本次修改的 Markdown 本地链接、锚点及图链。
- **数值核对**　CPU 双精度对照 GGX 原解析式与重排式，粗糙度 0.05–1 步长 0.01，法线与半程向量点积 0–1 步长 0.001。96,096 组均有限，最大相对差小于 8×10⁻¹²。粗糙度 0.05、点积 1 时，旧分母下限将峰值压到 62.5，修正后约 50,929.58。逐行复算十种 F0 的分段 sRGB 编码和十六进制值。未测 GPU 浮点中间值。
- **构建与窗口**　Windows、MinGW GCC Debug、GTX 1660。`06_pbr__02_lighting` 构建、全量增量构建及 clang-format 检查通过。1000×500 下逐页查看输出，左右均有差异。第 1、2 页右侧 RGB 逐字节相同，第 2 页右侧无通道比左侧更暗。测试空格单击、重复按键与回绕，第 5 页 WASD、滚轮及 R 恢复，761×517 与 971×351 下重走五页。Esc 退出码 0，标准错误为空。
- **边界**　未量化鼠标转向，未复验最小化、高 DPI、故障注入、其他 GPU 或工具链。截图仅反映本机显示结果，未作性能或显示器色彩校准测试。

## 历史记录

第 16 批前的 23 个模式及旧命令行测试只反映当时版本。当前操作按 22 页左右对照执行。本地第 06 章对应中文底本第 07 章。

### 六章正文修订 · `24e519b`

本地第 06 章对应中文底本第 07 章。四篇相互引用的物理量、积分与采样描述一并核对。原理依据与 API 依据分列在下方复审记录中。

| 本地教程与固定版原段 | 恢复或复核的讲解 | 技术纠错、代码适配与补充 |
| --- | --- | --- |
| [理论](01_theory.md) · [底本 L74](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/07%20PBR/01%20Theory.md?plain=1#L74) | 从立体角、强度、辐亮度到反射方程 | 辐射强度用通量对立体角的导数，有限区间之比是平均强度。区分辐照度和辐亮度。 |
| [光照](02_lighting.md) · [底本 L81](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/07%20PBR/02%20Lighting.md?plain=1#L81) | 逐光源直接光照和线性空间输出 | 每盏灯分别计算 BRDF 与投影余弦再累加。平方反比源于几何扩散。 |
| [漫反射辐照度](03_diffuse_irradiance.md) · [底本 L314](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/07%20PBR/03%20IBL/01%20Diffuse%20irradiance.md?plain=1#L314) | HDR 环境、立方体贴图与漫反射卷积 | 角度等步长不等于立体角均匀。解释正弦权重与存储的辐照度除以 π，避免运行时重复归一化。 |
| [镜面反射 IBL](04_specular_ibl.md) · [底本 L106](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/07%20PBR/03%20IBL/02%20Specular%20IBL.md?plain=1#L106) | 从漫反射采样回顾到重要性采样和镜面环境查询 | 区分预过滤时的方向近似和运行时反射方向 R，统一与前篇的采样描述。 |

**验证范围**　六章 45 篇的 455 个围栏块及 367 处媒体引用与修订前一致，本地链接和锚点可解析。按各章引用规则核对了 326 处源码摘录，另有 11 个独立概念或配置片段。本轮仅改文档，未重新构建或运行示例。

### 修订前复审记录 · 第 06 章

> **历史记录**　以下复审意见、本地行号和未改正文的篇数对应修订前的工作区。原段链接及依据保留供复查。正文处理结果见上表，当前范围见[待验收项](#待验收项)。

上一轮仅改《漫反射辐照度》正文，3 篇只改来源。3 篇保留较多准确原句与图示。既有修订正确区分了不同辐射度量、镜面菲涅尔权重与分割求和近似，但有相邻旧句与公式冲突。下列项目留待统一。

对照 `606ca02`，《理论》除来源外未变。《光照》和《镜面反射 IBL》在「本仓库示例」之前的正文也未变。辐射度量和采样依据物理定义、积分公式与实际着色器核对，OpenGL 规范用于核对纹理格式、采样和颜色转换等接口行为。

| 篇与段落 | 差异、原因与待处理项 | 英文原文与参考依据 |
| --- | --- | --- |
| [理论](01_theory.md)「反射率方程」的辐射强度段、「BRDF」「法线分布函数」 · [中文底本 L106](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/07%20PBR/01%20Theory.md?plain=1#L106) | 已改正把吸收等同于漫反射、用普通函数表示理想镜面、将 NDF 当百分比等问题。**待修**　第 127 行仍说“辐射通量除以立体角”，应区分第 117 行给出的方向强度 $I=\mathrm{d}\Phi/\mathrm{d}\omega$ 和有限立体角内的平均强度 $\Delta\Phi/\Delta\omega$。前段“旧译‘辐亮度’容易与其他物理量混淆”也与同段把 Radiance 译作“辐亮度”冲突，应点明原译混用的是哪些量。 | [英文 PBR Theory](https://learnopengl.com/PBR/Theory) · [PBRT 辐射度量](https://www.pbr-book.org/4ed/Radiometry,_Spectra,_and_Color/Radiometry) · [PBRT 微表面理论](https://www.pbr-book.org/4ed/Reflection_Models/Roughness_Using_Microfacet_Theory) |
| [光照](02_lighting.md)导语的点光源定义、「直接光照」「线性空间和 HDR 渲染」 · [中文底本 L83](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/07%20PBR/02%20Lighting.md?plain=1#L83) | 点光源开头新增 δ 分布和 I/d² 解释、去掉重复的菲涅尔系数，有依据。**待修**　第 115 行仍写“计算各自的辐亮度然后求和，接着根据 BRDF 和入射角缩放”，与其前文、公式和 shader 不一致。BRDF 与余弦应对每盏灯分别评估，再累加。第 140 行不应把平方反比归因于线性空间计算。它来自点光源功率在球面上的几何扩散。 | [英文 PBR Lighting](https://learnopengl.com/PBR/Lighting) · [PBRT 点光源](https://www.pbr-book.org/4ed/Light_Sources/Point_Lights) · [OpenGL 3.3 Core §3.8.17](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) |
| [镜面反射 IBL](04_specular_ibl.md)导语、预过滤环境、低差异点与 BRDF LUT · [中文底本 L28](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/07%20PBR/03%20IBL/02%20Specular%20IBL.md?plain=1#L28) | 论述围绕 R 预过滤，按 N·V 和粗糙度采样 LUT、正确的 PDF 权重、零至四级独立分配都应保留。**待修**　第 48 行仍说用片段法线采样镜面预计算图，第 87 行与运行时源码均用反射方向 R。`N=R=V` 只用于预过滤近似。第 135 行把前篇等步长的 $(\theta,\phi)$ 网格写成方向均匀。越接近极点，相同角度间隔对应的立体角越小。 | [英文 Specular IBL](https://learnopengl.com/PBR/IBL/Specular-IBL) · [Epic Games 分割求和](https://cdn2.unrealengine.com/Resources/files/2013SiggraphPresentationsNotes-26915738.pdf) · [PBRT 多维采样](https://www.pbr-book.org/4ed/Sampling_Algorithms/Sampling_Multidimensional_Functions) |
| 已改正文的[漫反射辐照度](03_diffuse_irradiance.md) HDR 读入与卷积 · [中文底本 L362](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/07%20PBR/03%20IBL/01%20Diffuse%20irradiance.md?plain=1#L362) | `stbi_loadf` 请求三通道、`GL_FLOAT` 描述上传数据、`GL_RGB16F` 选择 GPU 内部格式的修订有源码与规范依据。**待修**　第 410 行沿用半球均匀采样后取平均的说法。[卷积着色器](../../apps/06_pbr/03_diffuse_irradiance/main.cpp) 使用 128 × 64 个等角度间隔的中点，按 $\cos\theta\sin\theta\,\Delta\theta\,\Delta\phi/\pi$ 加权求和，得到 $E/\pi$。两篇 IBL 应统一解释。 | [英文 Diffuse irradiance](https://learnopengl.com/PBR/IBL/Diffuse-irradiance) · [stb_image 浮点加载](https://github.com/nothings/stb/blob/master/stb_image.h) · [OpenGL 3.3 Core §3.8.3](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) · [PBRT 多维采样](https://www.pbr-book.org/4ed/Sampling_Algorithms/Sampling_Multidimensional_Functions) |

### 中文站正文复核

本轮逐篇用 `606ca0218cd7d3546b3946405aea346a2b3f0c8c` 对照仓库旧稿。4 篇正文的来源栏均指向各自的中文站页面，页面与发布仓库 `LearnOpenGL-CN/learnopengl-cn.github.io` 的 `master` 分支提交 `31958b28800aa5236c0283f82bffd52b9abead39` 对应。中文 Markdown 源文件路径仍见下方小节映射。[发布快照](https://github.com/LearnOpenGL-CN/learnopengl-cn.github.io/tree/31958b28800aa5236c0283f82bffd52b9abead39/07%20PBR)

旧稿至当前的差异主要在既有目标的交互和运行说明。《漫反射辐照度》就地订正 HDR 解码与上传段落，说明 `stbi_loadf` 显式请求三个浮点通道，`GL_FLOAT` 是上传类型，`GL_RGB16F` 是纹理存储格式。理论和后两篇继续沿用原有辐射度量、E/π 卷积和 BRDF 系数订正。

保留原有源码摘录、图示与示例操作。本轮做静态验收，构建与视觉记录来自此前批次。

### 窗口交互复验 · 历史记录

3 个目标直接启动，按空格由模式 0 循环切换。MinGW GCC Debug 构建通过，临时隐藏窗口使用按下、保持和释放状态，运行 23 个案例并检查渲染输出与 OpenGL 错误。以下有限帧和截图记录来自此前版本。本轮未逐帧目视复查所有画面，也未覆盖其他工具链与显卡。

### 2026-10-23 错误报告回归

本轮修复 GLAD 调试回调消费错误后的退出码漏报，并在帧末及 `run()` 返回后重新合并错误标记；保留非调试生成器的 `glGetError` 检查。MinGW GCC Debug / GTX 1660 重新构建通过，23 个模式各运行 3 帧，退出、日志与 PPM 完整检查通过；另有 12 项对照及真实 GL 错误注入全部通过。这些是本地验证记录，不新增仓库 QA 入口。本轮未重新目视验收全部输出，未重复旧专项数值检查，也不扩大原内容验收范围。

### 内容与实现验收 · 历史记录

- 内容：38 项各级标题逐项映射；公式推导、正文案例、提示、译注、全部附加阅读及 43 次原图引用按原顺序保留。原文没有独立练习小节，正文案例没有降格为练习。纠错位置见各对应正文与下方非标题清单。
- 实现：3 个独立 C++23/OpenGL 3.3 目标、23 个模式。主案例包括五贴图球、六面捕获、显式漫反射求积、GGX 预过滤、LUT、导入模型和双环境。概念篇不虚构窗口目标。
- 适配：用本仓库自制六部件模型替代上游展示的第三方模型，保留 Assimp 节点变换/UV/多材质加载；第二环境是自制解析 HDR，第一环境与五套材质按固定英文仓库提交原样复制。
- 引用：实际 C++/GLSL 片段与标注 main.cpp 逐字一致；数值求积概念伪代码独立标明。GFM、锚点、图链、全景图、回顾和下一节链另行检查。

### 实测与边界 · 历史记录

- MinGW GCC Debug configure/build 通过；GTX 1660 23/23 模式各运行 3 帧并保存末帧，未出现 stderr 或 OpenGL 错误。全部模式组成总览图检查；材质、模型、双环境、卷积层级、LUT 及错误对照均有实际输出。
- 恒定环境 C=(0.25,0.5,1)：六面 E/π 读回与 C 的最大差为 0（半精度存储后，本次采样设置），包含所有朝向；此结果不代表任意 HDR 环境积分均精确。
- 两套环境：所有环境 mip、六面 E/π、五层预过滤数据和 LUT 读回均有限且非负；HDR 环境最大值 16.125，证明未被钳在 1。LUT 值在检查范围 [0,1.1] 内。
- LUT：六个跨 N·V/粗糙度的像素与相同 1024 点 GGX 估计的双精度 CPU 参考比较，最大绝对误差小于 0.000484。检查系数数值，不以颜色截图代替数学对应。
- 失败路径隔离副本：缺必需 uniform、缺 HDR、无有效深度存储的 FBO 均返回非零且打印具体诊断；常规程序不增加测试专用运行选项。
- GLAD 调试包装：新增保存错误标记的 post 回调，使用原始 glGetError 指针避免递归。隔离程序故意调用 glEnable(0xFFFFFFFF)，打印 glEnable/1280 并返回 1，确认错误即使被查询消费也不会漏报退出失败。
- 旧版命令行：三个目标分别拒绝 --frames 0、--mode -1、未指定 --frames 的 --capture，共 9 次预期非零退出。
- 过滤对照：当前环境下模式 8/11 与 0/10 的 RGB 字节平均绝对差分别约 0.163 与 0.026，最大差为 5 与 3。路径存在可测差异，但这组环境的伪像较轻，不据此声称所有环境都有显著接缝或亮点。
- 尺寸变化隔离副本：漫反射与镜面示例在第一帧后改为 640×360，第三帧截图均为该尺寸且无错误；从临时目录运行仍可解析仓库资源。
- 未验证：其他 preset/显卡实际运行、完整键鼠与最小化/高 DPI 交互、色彩管理、GPU 性能、局部探针与视差校正、缓存序列化、多重散射能量补偿。离线工具与探针内容按上游作为后续讨论保留，不声称已经实现。

## 逐小节映射

表中的「已复核」指对应批次核对过该项。理论篇引用后续示例，另三篇记录当前左右对照的页码。

### 01_theory

上游路径：`docs/07 PBR/01 Theory.md`。本地：[理论](01_theory.md)。

| 上游标题及级别 | 本地标题 | 案例/源码与页码 | 图片/公式 | 状态 |
| --- | --- | --- | --- | --- |
| # 理论 | [理论](01_theory.md#理论)（H1） | 三项原则与金属度工作流 | 材质场景效果图 | 已复核 |
| ## 微平面模型 | [微平面模型](01_theory.md#微平面模型)（H2） | 02 第 4 页，半程向量与粗糙度 | 微平面、反射光线、高光分布，h | 已复核 |
| ## 能量守恒 | [能量守恒](01_theory.md#能量守恒)（H2） | 02 第 3 页，漫反射份额 | 粒子相互作用，kd | 已复核 |
| ## 反射率方程 | [反射率方程](01_theory.md#反射率方程)（H2） | 02 逐灯求和，半球求积伪代码 | 光谱、立体角、强度、辐亮度、半球与反射积分 | 已复核 |
| ## BRDF | [BRDF](01_theory.md#brdf)（H2） | 理想镜面、朗伯与微表面模型 | c/π、DFG 与余弦 | 已复核 |
| ### 法线分布函数 | [法线分布函数](01_theory.md#法线分布函数)（H3） | 02 的 distribution_ggx | 再次使用高光图，投影归一化与 GGX | 已复核 |
| ### 几何函数 | [几何函数](01_theory.md#几何函数)（H3） | 02 的 geometry_smith | 自遮蔽图与几何项图，两种 k | 已复核 |
| ### 菲涅尔方程 | [菲涅尔方程](01_theory.md#菲涅尔方程)（H3） | 02 第 3 页，fresnel_schlick 与 f0 | 球面掠射图、十行 F0 表、Schlick 公式 | 已复核 |
| ### Cook-Torrance反射率方程 | [Cook-Torrance反射率方程](01_theory.md#cook-torrance反射率方程)（H3） | 02 的 outgoing | 代入 D、F、G 的完整反射积分 | 已复核 |
| ## 编写PBR材质 | [编写PBR材质](01_theory.md#编写pbr材质)（H2） | 02 第 5 页，五种材质参数 | 贴图组及合成效果 | 已复核 |
| ## 延伸阅读 | [延伸阅读](01_theory.md#延伸阅读)（H2） | 六条阅读链接 | 无新增图或公式 | 已复核 |

非标题核验：

- PBR 方案与三个建模原则的适用范围；Disney/Epic 文献归属修订。
- 微面元统计与半程法线，宽高光/窄高光和能量关系。
- 界面反射、进入介质、吸收/散射与次表面散射；不透明金属漫反射近似。
- 通量 W、强度 W/sr、立体角 sr、辐亮度 W/(m²·sr)、辐照度 W/m²；投影余弦只出现一次。
- 反射积分、半球域、黎曼和的立体角权重与数值误差；概念伪代码不冒称可运行源码。
- Lambert c/π、GGX D、Smith G、Schlick F；镜面项已含 F，不再重复乘。
- 全部十种材质 F0 行保留，线性与 sRGB 表示分开，显示编码值按 sRGB 重算。
- 金属度二元/混合提示、五类纹理、表面参数跨环境一致与跨引擎约定边界；全部六条延伸阅读。

本仓库补充包括职责边界、全景图、常见误解、分布与概率、GGX 峰值、单次散射边界和整体回顾。源码取自 02，窗口页码与实测图见[光照](02_lighting.md)。

### 02_lighting

上游路径：`docs/07 PBR/02 Lighting.md`。本地：[光照](02_lighting.md)。

| 上游标题及级别 | 本地标题 | 案例/源码与页码 | 图片/公式 | 状态 |
| --- | --- | --- | --- | --- |
| # 光照 | [光照](02_lighting.md#光照)（H1） | 02 所有页，点源与半球求和 | 点源方向图、反射积分、I/d² | 已复核 |
| # 一个PBR表面模型 | [一个PBR表面模型](02_lighting.md#一个pbr表面模型)（H2） | 02 顶点与片段接口 | 世界空间位置和法线变换 | 已复核 |
| ## 直接光照 | [直接光照](02_lighting.md#直接光照)（H3） | 第 2 页，四灯循环与环境项 | DFG、一次投影余弦 | 已复核 |
| ## 线性空间和HDR渲染 | [线性空间和HDR渲染](02_lighting.md#线性空间和hdr渲染)（H3） | 第 1 页，直接写出与显示变换 | 线性与 HDR 对照图、Reinhard | 已复核 |
| ## 完整的直接光照PBR着色器 | [完整的直接光照PBR着色器](02_lighting.md#完整的直接光照pbr着色器)（H3） | 第 1–4 页，完整片段着色器与球阵列 | 参数球阵列图、两组单球实测 | 已复核 |
| # 带贴图的PBR | [带贴图的 PBR](02_lighting.md#带贴图的-pbr)（H2） | 第 5 页，五图采样和导数 TBN | 锈铁材质图与实测 | 已复核 |

非标题核验：

- 点源 δ 分布与有限灯光和；辐射通量与源强度区别，1/d² 接收贡献与一次 N·L。
- 点/定向/聚光源的不同方向与衰减；体积有限光源提示及经验衰减的取舍。
- 四点光源、完整 GGX/Smith/Schlick shader、金属度和粗糙度两端覆盖的 7×7 球阵列。
- 零除、退化半程向量与感知粗糙度下限；常量环境项及关闭对照。
- 线性 HDR → Reinhard → 近似显示编码，所有光合成后只执行一次。
- 五张实际锈铁图、导数 TBN、sRGB 反照率与线性 AO/金属度/粗糙度/法线；保留上游 demo 与材质来源链接。

本仓库补充包括职责边界、全景图、常见误解、点光源奇点、颜色与数据的区分、五页操作表、实测图和整体回顾。

### 03_diffuse_irradiance

上游路径：`docs/07 PBR/03 IBL/01 Diffuse irradiance.md`。本地：[漫反射辐照度](03_diffuse_irradiance.md)。

| 上游标题及级别 | 本地标题 | 案例/源码与页码 | 图片/公式 | 状态 |
| --- | --- | --- | --- | --- |
| # 漫反射辐照度 | [漫反射辐照度](03_diffuse_irradiance.md#漫反射辐照度)（H1） | 两项要求、积分拆分、探针提示 | 反射积分、半球与 Wave 引擎对照图 | 已复核 |
| ## PBR 和 HDR | [PBR 和 HDR](03_diffuse_irradiance.md#pbr-和-hdr)（H2） | 第 1 页，光照动态范围 | 灯泡与太阳、LDR 的限制 | 已复核 |
| ### 辐射度的 HDR 文件格式 | [Radiance HDR 文件格式](03_diffuse_irradiance.md#radiance-hdr-文件格式)（H3） | 第 1 页左侧，全景的存储方式 | RGBE 和 HDR 全景图 | 已复核 |
| ### HDR 和 stb_image.h | [HDR 和 stb_image.h](03_diffuse_irradiance.md#hdr-和-stb_imageh)（H3） | load_hdr、hdr_deleter | 浮点解码与 RGB16F | 已复核 |
| ### 从等距柱状投影到立方体贴图 | [从等距柱状投影到立方体贴图](03_diffuse_irradiance.md#从等距柱状投影到立方体贴图)（H3） | 第 1 页和第 4 页左侧，capture_cube、draw_sky | 立方体和天空盒图、经纬换算 | 已复核 |
| ## 立方体贴图的卷积 | [立方体贴图的卷积](03_diffuse_irradiance.md#立方体贴图的卷积)（H2） | 第 2 页，bake_diffuse 与卷积着色器 | 法线半球、球坐标、卷积背景图、中点求积 | 已复核 |
| ## PBR 和间接辐照度光照 | [PBR 和间接辐照度光照](03_diffuse_irradiance.md#pbr-和间接辐照度光照)（H2） | 第 3–5 页，draw_scene 与环境权重 | 菲涅尔对照与最终球阵列图 | 已复核 |
| ## 进阶阅读 | [进阶阅读](03_diffuse_irradiance.md#进阶阅读)（H2） | 两条进阶阅读 | 无新增图或公式 | 已复核 |

非标题核验：

- 环境每方向的辐亮度、半球积分与预计算的两项要求；kD 外提是近似。
- 探针位置限制原提示保留；环境 cubemap 与 E/π 图的职责区别。
- HDR 动态范围、RGBE 共用指数非 alpha、二维等距柱状全景并非六面文件。
- stbi_loadf 浮点 RAII、局部翻转与恢复、RGB16F、六个 90° captureViews、FBO 逐面检查。
- 天空盒去平移、xyww、LEQUAL 与深度写入恢复；环境显示统一色调映射。
- 球面 φ/θ、cosθ 与 sinθ 的不同来源；显式中点黎曼和步长、32² 图与 E/π 归一化。
- 极点切线基保护；间接粗糙度 Fresnel、(1−metallic)、金属还缺镜面 IBL 的阶段结果；全部两条进阶阅读。

本仓库补充包括职责边界、全景图、常见误解、经纬坐标示例、恒定和方向渐变环境校验、窗口操作表、五张实测图及整体回顾。

### 04_specular_ibl

上游路径：`docs/07 PBR/03 IBL/02 Specular IBL.md`。本地：[镜面反射 IBL](04_specular_ibl.md)。

| 上游标题及级别 | 本地标题 | 案例/源码与页码 | 图片/公式 | 状态 |
| --- | --- | --- | --- | --- |
| # 镜面反射 IBL | [镜面反射 IBL](04_specular_ibl.md#镜面反射-ibl)（H1） | 第 1、6、7 页 | 五级图、掠角图、LUT，分割求和 | 已复核 |
| ## 预滤波HDR环境贴图 | [预滤波HDR环境贴图](04_specular_ibl.md#预滤波hdr环境贴图)（H2） | `make_float_cube`，第 1–2 页 | 128² 起的五级与镜面波瓣图 | 已复核 |
| ### 蒙特卡洛积分和重要性采样 | [蒙特卡洛积分和重要性采样](04_specular_ibl.md#蒙特卡洛积分和重要性采样)（H3） | 预过滤和 LUT 的采样点 | 身高密度、低差异图与估计式 | 已复核 |
| ### 低差异序列 | [低差异序列](04_specular_ibl.md#低差异序列)（H3） | `hammersley` 与算术备选 | 二进制 101 翻转示例 | 已复核 |
| ### GGX 重要性采样 | [GGX 重要性采样](04_specular_ibl.md#ggx-重要性采样)（H3） | `importance_sample_ggx`，第 1–5 页 | 半程向量与反射方向 | 已复核 |
| ### 捕获预过滤 mipmap 级别 | [捕获预过滤 mipmap 级别](04_specular_ibl.md#捕获预过滤-mipmap-级别)（H3） | `bake_specular` 和 `capture_cube`，第 1–2 页 | 预过滤天空盒图与 LOD 1.2 | 已复核 |
| ## 预过滤卷积的伪像 | [预过滤卷积的伪像](04_specular_ibl.md#预过滤卷积的伪像)（H2） | 第 3–5 页 | 接缝、亮点分开观察 | 已复核 |
| ### 高粗糙度的立方体贴图接缝 | [高粗糙度的立方体贴图接缝](04_specular_ibl.md#高粗糙度的立方体贴图接缝)（H3） | 第 3 页 | 接缝图，跨面过滤开关 | 已复核 |
| ### 预过滤卷积的亮点 | [预过滤卷积的亮点](04_specular_ibl.md#预过滤卷积的亮点)（H3） | 第 4、5 页 | 亮点图、立体角比与 LOD | 已复核 |
| ## 预计算 BRDF | [预计算 BRDF](04_specular_ibl.md#预计算-brdf)（H2） | `integrate_brdf` 和 `bake_lut`，第 6 页 | 分步积分式、LUT 图和白环境响应 | 已复核 |
| ## 完成 IBL 反射 | [完成 IBL 反射](04_specular_ibl.md#完成-ibl-反射)（H2） | 第 7–12 页 | 球阵列、材质、模型、不同环境四图 | 已复核 |
| ### 下一步是？ | [下一步是？](04_specular_ibl.md#下一步是)（H3） | 离线缓存与反射探针讨论 | 室内外过渡实例，无独立程序 | 已复核 |
| ## 进阶阅读 | [进阶阅读](04_specular_ibl.md#进阶阅读)（H2） | 六条延伸阅读 | 原有资源与说明 | 已复核 |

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
- 球阵列、五类真实贴图球、Assimp 六部件五材质模型、另一张 HDR 环境，均有实际对照页与截图。
- 缓存/磁盘格式、DDS、cmftStudio、IBLBaker、局部探针和视差校正作为原文后续讨论保留；全部六条进阶阅读。

本仓库补充：开篇职责边界、全景图、常见误解、进阶块、实际源码/页码表、实测图和整体回顾；补充不替代任何原有内容。
