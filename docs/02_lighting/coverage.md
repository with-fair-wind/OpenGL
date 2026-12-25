# 第 02 章上游覆盖与核验清单

## 当前进度

第 5、6 批已提交。7 篇教程有 37 项底本标题映射。6 个主示例共 22 页，另有《复习》一篇。见[窗口对照](README.md#窗口对照)与[逐节映射](#01--颜色)。

权威底本：`LearnOpenGL-CN/LearnOpenGL-CN`，分支 `new-theme`，固定提交 `331560886468e28f28326429334fc48470f9c27b`。逐篇源文件和小节对应关系见下方清单。

## 待验收项

- **[第 47 批全仓回归](../../README.md#第-47-批全仓回归与交付审查)**　6 个正式目标走完 22 页并回到首页。材质第 4 页的变色光源和投光物第 4 页的环绕光源在统一时钟后匹配，其余 20 页直接一致。67 段摘录逐字匹配。
- **[第 41 批光照章验收](#第-41-批光照章验收)**　已提交（[`657598b`](https://github.com/with-fair-wind/OpenGL/commit/657598bacbfd00cdf9d7f953a7900260d33c1d71)）。复查了 7 篇教程与 22 页画面。底本译义、教学深度和画面表现仍待人工确认。
- **[第 39 批全量回归](#第-39-批全量回归)**　已提交（[`a9cfe72`](https://github.com/with-fair-wind/OpenGL/commit/a9cfe72ea14194c4755561a9cce27f7dfb31c813)）。已核对本机两种配置的窗口和选定交互。画面语义和教程内容仍待人工验收。
- **[第 38 批源码与资源复审](#第-38-批源码与资源复审)**　已提交（[`aff1fe8`](https://github.com/with-fair-wind/OpenGL/commit/aff1fe8b04c2b28fd8c8d0ea967cd3cc9b7bf8ed)）。两套 MinGW GCC 配置均构建通过。[本批核对范围](../../README.md#第-38-批源码与资源核对范围)不含整章交互和画面验收。
- **[第 37 批内容复审](#第-37-批内容复审)**　已提交（[`7e6f07a`](https://github.com/with-fair-wind/OpenGL/commit/7e6f07a1496c9d0b53ca296eda92207ab21d902c)）。已核对底本结构、图序与源码摘录。正文、译注和案例适配仍待逐项人工验收。[构建核对](../../README.md#验证范围)覆盖 Debug 和 Release，本批未运行示例。
- **内容**　[第 20 批复审](#第-20-批内容复审)已提交（`6101fee`）。重点看法线矩阵、贴图开关及原练习与窗口对照的对应关系。
- **实现**　[第 21 批 Debug](#第-21-批统一回归)（`ecd3a21`）与[第 22 批 Release](#第-22-批-release-回归)均覆盖 6 个目标、22 页对照。第 41 批补测正式窗口客户区与八个单键的效果。未穷举组合键，未实测不同 DPI 间切换、其他工具链或显卡。

## 第 41 批光照章验收

以第 40 批 `87fa131` 为基准。核对本章固定版本的 7 份底本、37 项标题映射、17 个提示块及第 02–06 篇的 12 道原练习。38 处教学图片引用与底本的文件内容和顺序一致。修订后 67 段 C++ 和 GLSL 摘录均在各自的示例中逐字匹配，较第 37 批新增一段 `MaterialSample` 定义。

| 教程 | 本次核对与实测结果 |
| --- | --- |
| [01 颜色](01_colors.md) | 白光下的箱子在两页中保持不变。右侧箱子在纯绿光和深橄榄绿光下分别为 RGB（0，128，0）和（84，54，14），与逐分量乘法相符。 |
| [02 基础光照](02_basic_lighting.md) | 第 1 页右侧和第 2 页左侧逐像素一致。第 2 页右侧多出镜面高光。第 3 页保持镜面强度 0.5，指数从 8 增至 128 时亮斑更集中。补充幂运算示例，明确法线矩阵在顶点着色器中计算。 |
| [03 材质](03_materials.md) | 前两页左侧均为全强度白光，第 2、3 页右侧相同。第 4 页另取一帧，左侧保持不变，右侧光色变化。补充跨页比较时环境光强度的变化。 |
| [04 光照贴图](04_lighting_maps.md) | 第 1 页右侧与第 2 页左侧相同。第 2 页右侧与后三页左侧相同，后三页右侧分别出现木板高光、彩色钢边与背光面上的绿色字母。区分未声明镜面贴图与指定文件读取失败。 |
| [05 投光物](05_light_casters.md#平滑软化边缘) | 第 1 页右侧与第 2 页左侧是同一盏未衰减的点光源。第 2、4 页右侧开启衰减，第 4 页两侧灯位同步变化。第 3 页实测光锥范围见下文。 |
| [06 多光源](06_multiple_lights.md#合并结果) | 第 1 页右侧与第 2 页左侧相同，第 2 页右侧新增手电筒。第 3、4 页分别检查沙漠与工厂、恐怖场景与实验室的灯色、背景和木箱。 |
| [07 复习](07_review.md) | 核对词汇表和数据流，区分每个片段共用的材质采样与逐灯计算的光照分量。无独立程序。 |

**窗口与交互。** 在第 39 批的两个构建目录增量构建 `apps/02_lighting/all`，MinGW GCC Debug 和 Release 均启用警告即错误。两套配置各启动 6 个正式窗口，逐页按空格并返回首页，客户区从 640×320 改至 779×269、517×383，再回到 640×320。首页画面均恢复，最后恢复原尺寸 1000×500，按 Esc 退出，全部退出码为 0，标准错误为空。

每套配置采集 83 个状态，含 22 页、动态复采、回到首页、按键和尺寸变化。通过 Windows 消息分别测试《投光物》《多光源》首页的 W、A、S、D 和四个方向键。每次操作左右画面均改变，按 R 后均逐字节恢复。两套配置的 22 页中有 20 对逐字节一致，另两对是《材质》第 4 页与《投光物》第 4 页，采集时未同步动画时钟。

**手电筒。** 第 3 页单侧视口为 320×320，按像素中心计算半径。初始视角左右共有 9,491 个像素不同，距视口中心约 72.75–103.39 像素，均在内外锥投影半径 72.73–103.43 像素之间。向右转后差异仍在该范围内，按 R 恢复初始画面。正文新增的[初始视角](../img/02/05/local_spot_front.png)和[右转后](../img/02/05/local_spot_right.png)均取自本批 Release 正式窗口。

**多光源采样。** 按[中文底本的优化提示](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/02%20Lighting/06%20Multiple%20lights.md?plain=1#L173)，将两张材质贴图的采样移至片段着色器 `main`，三类光源函数接收同一份结果。保留每盏灯的方向与反射计算。两种配置的四页初始视角画面都与修改前 Release 逐字节一致。检查范围为源码和输出，未测 GPU 耗时。采样和反射函数参见 [GLSL 3.30 §8.7、§8.4](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)。

## 第 39 批全量回归

本章 6 个正式目标在 MinGW GCC Debug 和 Release 下均通过启动、缩放、恢复与 Esc 退出检查。每套配置记录 22 个状态，20 对客户区画面摘要一致。另有 2 对动态画面在临时副本中对齐时间后摘要一致。[构建、采集与对照方法](../../README.md#第-39-批回归方法与结果)

空格走完 22 页并回到各例第 1 页。两处动态差异是《材质》第 4 页的光色变化与《投光物》第 4 页的环绕光源。另在《投光物》和《多光源》的第 1 页按住 W 向前移动，画面均有变化，按 R 后摘要均恢复到移动前的值。

## 第 38 批源码与资源复审

6 个目标的 24 段内嵌着色器均编译通过。前 3 个目标不读磁盘贴图。后 3 个共用木箱漫反射和镜面贴图，`04_lighting_maps` 另读彩色镜面图与自发光图。

[运行目录中的四张图片](../../assets/textures/lighting/README.md)均能解码，与[教程图片](../img/02/04/)中各自的同名文件逐字节相同。前三张为 500 × 500，`matrix.jpg` 为 512 × 512。

## 第 37 批内容复审

本章 7 篇中文底本的 Git 对象与固定提交一致。按正文顺序核对 37 个标题及其层级，定位 17 个提示块。下表按引用次数统计与底本文件一致的图片（含普通链接）和逐字匹配本章示例文件的 C++、GLSL 代码块。各篇原有逐节映射和历史验证记录保留。

| 教程 | 底本标题 | 图片 | 源码摘录 | 复审要点与修订 |
| --- | ---: | ---: | ---: | --- |
| [01 颜色](01_colors.md) | 2 | 2 | 8 | 补齐箱子与灯共用 VBO 时两套 VAO 的配置顺序、两次绘制和各自的 uniform。 |
| [02 基础光照](02_basic_lighting.md) | 8 | 10 | 11 | 环境、漫反射与镜面分量，法线矩阵。四题包括观察空间计算和高洛德着色。 |
| [03 材质](03_materials.md) | 5 | 3 | 7 | 材质与光源的分量、反光度及两道调色题。 |
| [04 光照贴图](04_lighting_maps.md) | 5 | 12 | 10 | 漫反射与镜面采样。四题保留反转、彩色镜面和自发光贴图。 |
| [05 投光物](05_light_casters.md) | 10 | 9 | 15 | 定向光、点光源衰减、聚光内外锥与参数实验。 |
| [06 多光源](06_multiple_lights.md) | 5 | 2 | 15 | 分光源函数及累加。底本的场景配色题与本地扩展分列。 |
| [07 复习](07_review.md) | 2 | 0 | 0 | 光源、材质与 Phong 模型术语回指前六篇。 |
| **合计** | **37** | **38** | **66** | |

第 02–06 篇的底本练习分别为 4、2、4、1、1 题。《颜色》扩展原有的 VAO 配置摘录，另加一段绘制代码，故本章比第 20 批多一段摘录。新增的绘制片段取自[对应程序](../../apps/02_lighting/01_colors/main.cpp)。切换 VAO 与修改共享缓冲的区别见 [OpenGL 3.3 Core §2.8](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)。

## 第 22 批 Release 回归

[MinGW GCC Release](../../README.md#验证范围) 基于 `ecd3a21`。6 个正式目标均无参数启动，缩放再恢复，Esc 退出码均为 0，标准错误为空。用光照贴图示例验证了两块 96 DPI 屏幕间的窗口移动。以下画面和异常路径用临时副本核对，画面取自交换前的后缓冲。

6 个程序循环翻页及恢复尺寸后均回到初始画面。20 页与 Debug 逐字节一致。材质第 4 页的 RGB 光色和投光物第 4 页的光源位置随时间变化，分别再次取样确认动画。投光物和多光源的 W、右方向键使画面改变，R 后与移动前一致。

04–06 各模拟缺图、纹理上传和生成 mip 链失败，均报告路径并返回 1。后两种失败还确认已删除纹理并恢复解包对齐 8。

## 第 21 批统一回归

以 `6101fee` 和第 21 批修复为基准，使用 [Windows MinGW GCC Debug](../../README.md#验证范围) 与 GTX 1660。6 个目标均无参数启动，客户区从 1000×500 缩至 849×403 后恢复，Esc 退出码均为 0，标准错误为空。空格逐页检查 22 页的标题和画面，回到首页及恢复尺寸后的客户区 RGB 均与启动画面一致。

| 目标后缀 | 页数 | 窗口操作与画面 |
|---|---:|---|
| [`01_colors`](../../apps/02_lighting/01_colors/main.cpp) | 2 | 白光固定，右侧由绿光切到深橄榄绿，灯和物体一起变色。 |
| [`02_basic_lighting`](../../apps/02_lighting/02_basic_lighting/main.cpp) | 3 | 逐步叠加漫反射和镜面高光，再比较指数 8 与 128。 |
| [`03_materials`](../../apps/02_lighting/03_materials/main.cpp) | 4 | 环境光、漫反射、镜面系数和动态光色。第 4 页不同时间的画面有变化。 |
| [`04_lighting_maps`](../../apps/02_lighting/04_lighting_maps/main.cpp) | 5 | 常量与木箱贴图、镜面遮罩、反相、彩色高光和自发光。 |
| [`05_light_casters`](../../apps/02_lighting/05_light_casters/main.cpp) | 4 | 定向光、点光源衰减、聚光边缘与环绕光源。第 1 页验证移动、转向与复位。 |
| [`06_multiple_lights`](../../apps/02_lighting/06_multiple_lights/main.cpp) | 4 | 叠加点光源和手电筒，比较沙漠、工厂、恐怖场景和实验室。第 1 页验证移动、转向与复位。 |

- **相机**　05 和 06 各在第 1 页发送 W、右方向键和 R。移动、转向后画面分别变化，复位后两侧合成画面与操作前逐字节相同。
- **修复及复验**　修复前，04 的临时副本以无效层级调用 `glTexImage2D`，GLAD 调试回调打印 1281 后消费了错误，程序继续绘制。04–06 现在由回调保留首个错误供上传流程检查。每例分别模拟缺图、上传和 mip 链失败，均报告路径并返回 1。后两种检查还确认已删除失败纹理并恢复原解包对齐 8。

## 第 20 批内容复审

以[第 19 批](../../README.md#验证范围)提交 `f7ccb98` 为基准，按固定中文底本检查 7 篇的 37 项标题和媒体顺序。65 段源码摘录逐字匹配对应文件，38 处底本媒体引用的文件内容与固定版本一致。

| 教程 | 源码摘录 | 底本媒体引用 | 复审要点与修订 |
|---|---:|---:|---|
| [01 颜色](01_colors.md) | 7 | 2 | 补回立方体顶点和完整程序链接。白光、绿光与橄榄绿光对照之后的练习为本仓库补充。 |
| [02 基础光照](02_basic_lighting.md) | 11 | 10 | 补回顶点、法线矩阵、漫反射和镜面源码参考。修正求逆条件，区分光照模型与两种着色方式，保留四题。 |
| [03 材质](03_materials.md) | 7 | 3 | 恢复与上一节的衔接。核对材质、光源强度、动态光色和原有两题。 |
| [04 光照贴图](04_lighting_maps.md) | 10 | 12 | 补全两个贴图开关的上传语句，核对采样单元、反相、彩色镜面和自发光练习。 |
| [05 投光物](05_light_casters.md) | 15 | 9 | 核对衰减表与内外切光角，保留聚光边缘实验，恢复到《多光源》的链接。 |
| [06 多光源](06_multiple_lights.md) | 15 | 2 | 恢复定向光的回链。区分四种场景的原题与本仓库追加的三题。 |
| [07 复习](07_review.md) | 0 | 0 | 对照 20 个复习词条，标清有关冯氏光照与冯氏着色的误解。 |

《基础光照》至《投光物》把底本后续 H1 调为 H2，相应的练习恢复为 H3。矩阵求逆条件见 [GLSL 3.30 §8.5](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)。

第 20 批只做文档和源码静态复审。下列运行与画面记录来自此前各批。

## 分批验证记录

前 3 例共 9 页，后 3 例共 13 页。两批都在 Windows MinGW GCC Debug 下检查了翻页、重复按键、窗口尺寸变化和退出，后两例另测了相机操作。下文的逐节映射包括练习、图片和复习词条。

### 第 6 批 · 贴图、投光物、多光源与复习 · 已提交 `6a1b5a2`

**内容核对**　沿用页首中文站固定版本。保留第 04–07 篇的小节、原图、推导、提示和练习。补回木箱与镜面图的正文链接、顶点数据、十个箱子的位置和分步源码链接。原始练习保留在正文，程序对照与额外练习分别标注。第 07 篇核对全部 20 个词条，无单独目标。

| 教程与目标 | 对照页与实测截图，按空格依次切换 | 本地适配 |
| --- | --- | --- |
| [光照贴图](04_lighting_maps.md) · [04_lighting_maps](../../apps/02_lighting/04_lighting_maps/main.cpp) | [1 漫反射](../img/02/04/maps_diffuse.png) · [2 镜面](../img/02/04/lighting_maps.png) · [3 反转](../img/02/04/maps_invert.png) · [4 彩色](../img/02/04/maps_color.png) · [5 自发光](../img/02/04/maps_emission.png) | [四张运行时贴图](../../assets/textures/lighting/README.md)与教学图片同源。用三个单元绑定，灰度与彩色镜面共用单元 1，木板遮罩限制字母出现的位置。 |
| [投光物](05_light_casters.md) · [05_light_casters](../../apps/02_lighting/05_light_casters/main.cpp) | [1 定向光与点光源](../img/02/05/casters_directional.png) · [2 固定灯衰减](../img/02/05/light_casters.png) · [3 硬边与软边](../img/02/05/casters_spot.png) · [4 环绕灯衰减](../img/02/05/casters_orbit.png) | 本篇独立实现三个光源类型。第 3 页两侧同时移动前排箱子，让光锥边缘落在木板上。第 4 页保留原有运动。 |
| [多光源](06_multiple_lights.md) · [06_multiple_lights](../../apps/02_lighting/06_multiple_lights/main.cpp) | [1 加四盏点光源](../img/02/06/lights_points.png) · [2 加手电筒](../img/02/06/multiple_lights.png) · [3 沙漠与工厂](../img/02/06/lights_desert.png) · [4 恐怖场景与实验室](../img/02/06/lights_lab.png) | 保留聚光灯函数练习和实际实现。禁用的灯贡献为零。四套配色为本地近似，清屏色用裁剪测试分区设置。 |

**核校与差异**

- [Lighting maps](https://learnopengl.com/Lighting/Lighting-maps) 的注意块按 [GLSL 3.30 §4.1.7、§8.7](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf) 修正。采样器可以是函数输入参数。补回两个 VAO 的步长、采样、单元绑定和先用固定镜面系数观察木板高光的步骤。
- [Light casters](https://learnopengl.com/Lighting/Light-casters) 中保留经验距离 50 的选参过程。第 05 篇使用 32 行增强对照，第 06 篇使用 50 行。点积取片段指向灯的方向与反向锥轴。以 12.5° 和 17.5° 为内外半角，15° 处强度约为 0.54。角度先换算成弧度再求余弦，见 [GLSL 3.30 §8.1、§8.3、§8.5](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)。
- [Multiple lights](https://learnopengl.com/Lighting/Multiple-lights) 的函数定义置于调用前，结构体数组按成员查询，见 [GLSL 3.30 §4.3.5、§6.1](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)。分区清屏依据 [OpenGL 3.3 Core §4.1.2、§4.2.3](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)。
- [Review](https://learnopengl.com/Lighting/Review) 保留词条顺序。区分光照模型与着色位置、几何法线与单位法线、线性变换与逆转置，纠正距离增加时的衰减方向，补充第 05、06 篇手电筒对照。

**实现验证**　Windows MinGW GCC Debug 全项目构建通过。第 6 批三例共 13 页均实际运行并检查画面。逐例复验 1000×500、761×517 和 971×351 客户区，空格循环、重复事件不连跳和 Esc 正常退出。第 05、06 篇实测 W 前进、右方向键转向、R 复位，左右视角同步。第 05 篇另检查了环绕灯随时间变化。按键处理和帧缓冲尺寸见 [GLFW 3.4 输入](https://www.glfw.org/docs/3.4/input_guide.html#input_key)与[窗口文档](https://www.glfw.org/docs/3.4/window_guide.html#window_fbsize)。

本轮也复跑了第 5 批 9 页。全章 22 页，65 段 C++ 和 GLSL 与对应源文件逐字匹配，其中第 6 批 40 段。未在其他工具链、显卡、多屏 DPI 环境上复验，未逐个运行外部参考解答。

### 第 5 批 · 前三篇窗口对照 · 已提交 `5bdddef`

沿用页首 `new-theme` 固定版本。三篇均直接启动，按空格翻页，按 Esc 退出。每一页左右视口共用世界空间中的相机、光源位置和几何数据。下表的截图取自本仓库示例，中文底本原图和视频仍保留在对应小节。

| 教程与源码 | 页码与复现内容 | 实测截图 |
| --- | --- | --- |
| [颜色](01_colors.md) · [源码](../../apps/02_lighting/01_colors/main.cpp) | 第 1 页白光与绿光，第 2 页白光与深橄榄绿光。左侧不变，右侧灯和箱子一起变化。 | [绿光](../img/02/01/colors.png) · [橄榄绿光](../img/02/01/colors_olive.png) |
| [基础光照](02_basic_lighting.md) · [源码](../../apps/02_lighting/02_basic_lighting/main.cpp) | 第 1 页从环境光加上漫反射，第 2 页再加入镜面光照，第 3 页固定镜面强度 0.5 并改变指数。 | [漫反射](../img/02/02/basic_lighting.png) · [镜面光](../img/02/02/basic_specular.png) · [指数](../img/02/02/basic_shininess.png) |
| [材质](03_materials.md) · [源码](../../apps/02_lighting/03_materials/main.cpp) | 第 1 页只改环境光，第 2 页调整环境与漫反射强度，第 3 页只改材质镜面系数，第 4 页只改变右侧的环境光与漫反射光色。 | [环境光](../img/02/03/materials_ambient.png) · [光源强度](../img/02/03/materials.png) · [材质](../img/02/03/materials_specular.png) · [动态光色](../img/02/03/materials_animated.png) |

**核校与差异**

- [Colors](https://learnopengl.com/Lighting/Colors) 的光色与反射率逐分量相乘。深橄榄绿一例的蓝色分量为 $0.18\times0.31=0.0558$，表中保留精确乘积。绿色灯下的珊瑚红箱子仍有 0.5 的绿色分量。
- [Basic Lighting](https://learnopengl.com/Lighting/Basic-Lighting) 的镜面计算由本篇独立目标演示。使用世界坐标，入射方向为 `-light_dir`。在背光面不累加直接镜面项。高光指数的对照属于补充，原有四道练习均保留。[GLSL 3.30 §8.1、§8.5](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)
- [Materials](https://learnopengl.com/Lighting/Materials) 的三路正弦保留频率 2、0.7、1.3，输出映射到非负范围。动态页的漫反射为光色的 0.5 倍，环境光是漫反射的 0.2 倍。灯标记和镜面光保持白色，灯同步变色仍是原练习。结构体按成员查询并设置，见 [OpenGL 3.3 Core §2.11](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)。
- [GLFW 3.4 按键](https://www.glfw.org/docs/3.4/input_guide.html#input_key)只处理按下事件。[帧缓冲像素尺寸](https://www.glfw.org/docs/3.4/window_guide.html#window_fbsize)决定两侧正方形视口大小。

**验证范围**　Windows MinGW GCC Debug 下构建三个目标，实际运行并检查 9 页。首帧为 1000×500，验证空格循环、重复事件不跳页、761×517 和 971×351 两种客户区尺寸下的绘制及 Esc 正常退出。第 1 页右侧和第 2 页左侧的基础光照画面逐像素相同。材质第 4 页间隔约 0.82 秒采样，左侧不变、右侧变化。三篇共 25 段 C++ 与 GLSL 均按本篇源码逐字核对。本批未验证其它工具链、显卡或多屏 DPI 切换。

## 历史记录

`24e519b` 记录六章正文恢复。下方旧稿意见早于第 5、6 批，环境光和动态光色等运行案例的现状见分批验证记录。

### 六章正文修订 · `24e519b`

| 本地教程与固定版原段 | 恢复或复核的讲解 | 技术纠错、代码适配与补充 |
| --- | --- | --- |
| [颜色](01_colors.md) · [底本 L9](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/02%20Lighting/01%20Colors.md?plain=1#L9) | 由白光下的珊瑚红玩具到不同光色，再到单独绘制灯立方体 | 保留颜色乘法的教学模型，区分灯的可视化与实际光源参数。 |
| [基础光照](02_basic_lighting.md) · [底本 L19](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/02%20Lighting/02%20Basic%20Lighting.md?plain=1#L19) | 环境光、漫反射方向、法线与镜面高光的递进 | 说明法线变换与归一化的条件，第 5 批已把跨目标镜面片段替换为本篇源码。 |
| [材质](03_materials.md) · [底本 L88](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/02%20Lighting/03%20Materials.md?plain=1#L88) | 分别设置材质和光源各分量，改变光源颜色 | 高光指数表示集中程度。变化光色按原过程解释，第 5 批已加入动态演示。 |
| [光照贴图](04_lighting_maps.md) · [底本 L15](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/02%20Lighting/04%20Lighting%20maps.md?plain=1#L15) | 从单一材质到漫反射贴图和镜面光贴图 | 按实际采样器、贴图及绑定顺序解释各分量，保留彩色镜面与自发光练习，指数实验另列为补充。 |
| [投光物](05_light_casters.md) · [底本 L96](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/02%20Lighting/05%20Light%20casters.md?plain=1#L96) | 点光源衰减曲线、系数表、手电筒与软边缘 | 表中距离是经验影响范围。分母各项的相对贡献取决于系数，不能断言光在表列距离归零。 |
| [多光源](06_multiple_lights.md) · [底本 L146](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/02%20Lighting/06%20Multiple%20lights.md?plain=1#L146) | 按光源类型拆分函数，再合并多个光源的结果 | 对应仓库的函数定义位置、点光源数组和聚光灯。结构体组织方式本身不保证节省 uniform 资源。 |
| [复习](07_review.md) · [底本 L15](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/02%20Lighting/07%20Review.md?plain=1#L15) | 完成本章的回顾和光照术语 | 原开场后另列计算主线。法线矩阵、镜面项和衰减沿用前文的适用条件。 |

**历史验证范围**　以下数字对应第 5 批之前的六章正文修订。六章 45 篇的 455 个围栏块及 367 处媒体引用与修订前一致，本地链接和锚点可解析。按各章引用规则核对了 326 处源码摘录，另有 11 个独立概念或配置片段。本轮仅改文档，未重新构建或运行示例。

### 修订前复审记录 · 第 02 章

> **历史记录**　以下复审意见、本地行号和未改正文的篇数对应修订前的工作区。原段链接及依据保留供复查。正文处理结果见上表，当前范围见[待验收项](#待验收项)。

按来源栏和英文链接以外的正文比对，上一轮有 2 篇未改正文。其中《多光源》接近底本原有讲解，《复习》的开场与词条已经改写。各段的措辞和技术问题见下表。

《多光源》另更新过元数据中的英文链接。两篇排除来源与原文链接后，全文与 `606ca02` 一致。

| 段落 | 差异与原因 | 技术依据或待核校项 |
| --- | --- | --- |
| [多光源](06_multiple_lights.md)「定向光」「点光源」「合并结果」 · [中文底本 L63](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/02%20Lighting/06%20Multiple%20lights.md?plain=1#L63) | 光照函数、按光源累加与改变场景氛围保留。仓库把函数定义移至 `main` 之前，并已有聚光灯，属于实码适配。底本第 110 行关于单个大结构体与分类型结构体的取舍已保留在「点光源」提示中。能否节省存储和活动 uniform 资源还取决于实际使用的字段与实现。 | **已核对**　函数原型或定义须在调用前可见，原型无需放在文件最顶部。第 6 批复查确认正文已说明调用处必须能看到声明。[英文 Multiple lights](https://learnopengl.com/Lighting/Multiple-lights) · [GLSL 3.30 §4.3.5、§6.1](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf) |
| [复习](07_review.md)开头三段与「词汇表」 · [中文底本 L15](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/02%20Lighting/07%20Review.md?plain=1#L15) | 底本的祝贺、动手试灯和转入复杂几何三段被合并或改写为原理概述。20 个词条及顺序保留。法线矩阵、环境光和 Phong 模型／着色法的区分是技术修正。可恢复准确的开场、练习动机和过渡，以现有全景图作补充。 | `GLSL 结构体` 处“便于组织输入、输出”应限定着色阶段及类型，尤其 3.30 的顶点输入禁止结构体，其他阶段可用接口块等符合规则的声明。[英文 Lighting Review](https://learnopengl.com/Lighting/Review) · [GLSL 3.30 §4.3.4–4.3.7](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf) |
| [颜色](01_colors.md)首节反射玩具与 RGB 三元数 | 上一轮修正 RGB 色域和蓝色玩具反射的绝对表述合理。仍把物体未吸收的光都写成所感知的颜色，漏掉透射与观察方向，材质发光也不适用此例。限制到白光下的不透明玩具，以及线性 RGB 简化乘法。 | [英文 Colors](https://learnopengl.com/Lighting/Colors) · [PBRT 光谱与颜色](https://www.pbr-book.org/4ed/Radiometry,_Spectra,_and_Color/Color) |
| [基础光照](02_basic_lighting.md)环境光、[材质](03_materials.md)动态光色和[光照贴图](04_lighting_maps.md)镜面遮罩 | 环境光恢复从独立分量到合成的顺序。三路正弦频率和 0.5／0.2 权重与底本源码一致，映射到非负区间是另外的建议。轮胎／木材可能出现高光的修订成立，材质遮罩的黑色是该素材的选择。第 5、6 批已补齐相应的窗口案例。 | [英文 Basic Lighting](https://learnopengl.com/Lighting/Basic-Lighting) · [英文 Materials](https://learnopengl.com/Lighting/Materials) · [英文 Lighting maps](https://learnopengl.com/Lighting/Lighting-maps) · [PBRT 漫反射](https://www.pbr-book.org/4ed/Reflection_Models/Diffuse_Reflection) |
| [投光物](05_light_casters.md)「衰减」和「软化边缘」 | 解释由分母各项间的增长关系推出，强度整体是倒数，外锥参数是角度的余弦。**已核对**　表格首列为经验影响距离，进阶说明一次项与二次项在何处相等。 | [英文 Light casters](https://learnopengl.com/Lighting/Light-casters) · [PBRT 理想点光源](https://www.pbr-book.org/4ed/Light_Sources/Point_Lights) |

**版本说明**　正文恢复后，第 5、6 批补充了窗口对照和相应的代码摘录。

两批的运行范围、截图与未验证项见[分批验证记录](#分批验证记录)。

### 中文站正文复核

本轮逐篇用 `606ca0218cd7d3546b3946405aea346a2b3f0c8c` 对照仓库旧稿。7 篇正文的来源栏均指向各自的中文站页面，页面与发布仓库 `LearnOpenGL-CN/learnopengl-cn.github.io` 的 `master` 分支提交 `31958b28800aa5236c0283f82bffd52b9abead39` 对应。中文 Markdown 源文件路径仍见下方小节映射。[发布快照](https://github.com/LearnOpenGL-CN/learnopengl-cn.github.io/tree/31958b28800aa5236c0283f82bffd52b9abead39/02%20Lighting)

与旧稿相比，前序提交对本章正文的改动集中在光源参数和表述核校。本轮补回《基础光照》先显示环境光再加入漫反射的演示步骤，以及《材质》按帧计算 RGB、设置环境和漫反射分量的完整过程。保留两篇对应原图、视频和练习。动态光色与独立环境光案例已恢复正文讲解，第 5 批已补上对应运行模式。

《颜色》修正 RGB 表示范围和反射示例的适用条件。《光照贴图》保留木箱与钢边的对照，明确黑色遮罩是本案例的材质选择。《投光物》恢复衰减下两个子节的相对层级，修正分母各项、强度下降曲线和聚光锥角表述。

本节记录的是六章正文复核时的静态检查。后续窗口验证见第 5、6 批记录。

### 正文复核时的准确性修订

灯光着色器摘录保留原缩进与空行。镜面项直接引用基础光照目标，定向光与手电筒直接引用投光物目标。反光度指数控制高光集中程度。

来源版本在本清单中集中维护，验证使用临时检查，不增加仓库 QA 入口。

## 状态约定

- **已核验**：明确核对过该项内容与对应技术事实；不外推到整章。
- **待复核**：找到对应位置，但尚不能证明概念、推导与案例同等完整。
- **缺口**：确认缺少小节、案例、实现或原教学层级，必须补齐后重新验收。

本仓库新增的全景图、职责说明、进阶块与整体回顾均为补充，不替代底本条目。

## 01 · 颜色

上游：[docs/02 Lighting/01 Colors.md](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/02%20Lighting/01%20Colors.md)；本地：[01_colors.md](01_colors.md)；源码目标：`02_lighting__01_colors`。

| 上游小节（保留原层级） | 本地小节 | 状态与说明 |
|---|---|---|
| H1 · 颜色 | 颜色 | 三组 RGB 乘积和反射示意已核对。 |
| H1 · 创建一个光照场景 | 创建一个光照场景 | 两个 VAO 共享 VBO，箱子与灯使用独立程序。 |

| 非标题教学案例 | 对应位置与源码/效果 | 状态 |
|---|---|---|
| 光色与反射率相乘、灯体与受光物体 | `02_lighting__01_colors` 第 1、2 页 | 三组乘积和两种灯色切换已核验 |

媒体：2 次上游引用；公式：0 项；提示/译注：1 项；资源与练习链接：0 项。这些数量是盘点索引，不是验收结论。资源逐项去向见下表，其他教学条目见文末盘点。

| 上游媒体所在小节 | 本地资源 | 状态 |
|---|---|---|
| 颜色 | [light_reflection.png](../img/02/01/light_reflection.png) | 保留原资源及相对顺序 |
| 创建一个光照场景 | [colors_scene.png](../img/02/01/colors_scene.png) | 保留原资源及相对顺序 |

## 02 · 基础光照

上游：[docs/02 Lighting/02 Basic Lighting.md](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/02%20Lighting/02%20Basic%20Lighting.md)；本地：[02_basic_lighting.md](02_basic_lighting.md)；源码目标：`02_lighting__02_basic_lighting`。

| 上游小节（保留原层级） | 本地小节 | 状态与说明 |
|---|---|---|
| H1 · 基础光照 | 基础光照 | 保留三分量示意及讲解顺序。 |
| H1 · 环境光照 | 环境光照 | 第 1 页左侧单独显示环境光。 |
| H1 · 漫反射光照 | 漫反射光照 | 第 1 页右侧加入漫反射。 |
| H2 · 法向量 | 法向量 | 逐顶点位置与法线交错，灯只读取位置。 |
| H2 · 计算漫反射光照 | 计算漫反射光照 | 世界空间方向、点乘与负值截断已核对。 |
| H2 · 最后一件事 | 最后一件事：法线矩阵 | 保留法线变换图及逆转置推导。 |
| H1 · 镜面光照 | 镜面光照 | 第 2 页加入镜面光，第 3 页比较高光范围。 |
| H2 · 练习 | 练习（H3） | 四项原练习和结果图保留，另有法线可视化补充。 |

| 非标题教学案例 | 对应位置与源码/效果 | 状态 |
|---|---|---|
| 环境、漫反射、法线矩阵、镜面反射及四项原练习 | `02_lighting__02_basic_lighting` 第 1–3 页 | 分步画面及摘录已核验。法线矩阵按公式和源码核对，未另设非均匀缩放模式。 |

媒体：9 次上游引用；公式：2 项；提示/译注：6 项；资源与练习链接：4 项。这些数量是盘点索引，不是验收结论。资源逐项去向见下表，其他教学条目见文末盘点。

| 上游媒体所在小节 | 本地资源 | 状态 |
|---|---|---|
| 基础光照 | [basic_lighting_phong.png](../img/02/02/basic_lighting_phong.png) | 保留原资源及相对顺序 |
| 环境光照 | [ambient_lighting.png](../img/02/02/ambient_lighting.png) | 保留原资源及相对顺序 |
| 漫反射光照 | [diffuse_light.png](../img/02/02/diffuse_light.png) | 保留原资源及相对顺序 |
| 计算漫反射光照 | [basic_lighting_diffuse.png](../img/02/02/basic_lighting_diffuse.png) | 保留原资源及相对顺序 |
| 最后一件事 | [basic_lighting_normal_transformation.png](../img/02/02/basic_lighting_normal_transformation.png) | 保留原资源及相对顺序 |
| 镜面光照 | [basic_lighting_specular_theory.png](../img/02/02/basic_lighting_specular_theory.png) | 保留原资源及相对顺序 |
| 镜面光照 | [basic_lighting_specular_shininess.png](../img/02/02/basic_lighting_specular_shininess.png) | 保留原资源及相对顺序 |
| 镜面光照 | [basic_lighting_specular.png](../img/02/02/basic_lighting_specular.png) | 保留原资源及相对顺序 |
| 镜面光照 | [basic_lighting_gouruad.png](../img/02/02/basic_lighting_gouruad.png) | 保留原资源及相对顺序 |

## 03 · 材质

上游：[docs/02 Lighting/03 Materials.md](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/02%20Lighting/03%20Materials.md)；本地：[03_materials.md](03_materials.md)；源码目标：`02_lighting__03_materials`。

| 上游小节（保留原层级） | 本地小节 | 状态与说明 |
|---|---|---|
| H1 · 材质 | 材质 | 材质四项与参数示意保留。 |
| H1 · 设置材质 | 设置材质 | 第 1 页左侧显示初始全强度光照。 |
| H2 · 光的属性 | 光的属性 | 第 1、2 页对照强度，第 3 页隔离材质变化。 |
| H2 · 不同的光源颜色 | 不同的光源颜色 | 第 4 页按帧更新光色并保留原视频。 |
| H2 · 练习 | 练习（H3） | 灯色同步、青色塑料及参考解答均保留。 |

| 非标题教学案例 | 对应位置与源码/效果 | 状态 |
|---|---|---|
| 材质、光源参数、变化光色与原练习 | `02_lighting__03_materials` 第 1–4 页 | 分量、材质和动态变化已核验，原练习保留 |

媒体：4 次上游引用；公式：0 项；提示/译注：0 项；资源与练习链接：2 项。这些数量是盘点索引，不是验收结论。资源逐项去向见下表，其他教学条目见文末盘点。

| 上游媒体所在小节 | 本地资源 | 状态 |
|---|---|---|
| 材质 | [materials_real_world.png](../img/02/03/materials_real_world.png) | 保留原资源及相对顺序 |
| 设置材质 | [materials_with_material.png](../img/02/03/materials_with_material.png) | 保留原资源及相对顺序 |
| 光的属性 | [materials_light.png](../img/02/03/materials_light.png) | 保留原资源及相对顺序 |
| 不同的光源颜色 | [materials.mp4](../img/02/03/materials.mp4) | 保留原资源及相对顺序 |

## 04 · 光照贴图

上游：[docs/02 Lighting/04 Lighting maps.md](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/02%20Lighting/04%20Lighting%20maps.md)；本地：[04_lighting_maps.md](04_lighting_maps.md)；源码目标：`02_lighting__04_lighting_maps`。

| 上游小节（保留原层级） | 本地小节 | 状态与说明 |
|---|---|---|
| H1 · 光照贴图 | 光照贴图 | 从汽车的多种材质过渡到木箱。 |
| H1 · 漫反射贴图 | 漫反射贴图 | 第 1 页，顶点布局、两个 VAO、采样器及绑定。 |
| H1 · 镜面光贴图 | 镜面贴图 | 第 2 页，区分木板、钢边和镜面遮罩。 |
| H2 · 采样镜面光贴图 | 采样镜面贴图 | 第 2 页右侧，单元 1 采样与逐片段高光。 |
| H2 · 练习 | 练习（H3） | 保留四题、配图和解答链接，第 3–5 页演示后三题。 |

| 非标题教学案例 | 对应位置与源码/效果 | 状态 |
|---|---|---|
| 漫反射、镜面贴图、彩色镜面与自发光练习 | 04_lighting_maps 第 1–5 页，原练习和图片均保留。 | 已核对正文与窗口 |

媒体：4 次上游引用；公式：0 项；提示/译注：4 项；资源与练习链接：8 项。这些数量是盘点索引，不是验收结论。资源逐项去向见下表，其他教学条目见文末盘点。

| 上游媒体所在小节 | 本地资源 | 状态 |
|---|---|---|
| 漫反射贴图 | [container2.png](../img/02/04/container2.png) | 已核对本地引用、图文位置与顺序 |
| 漫反射贴图 | [materials_diffuse_map.png](../img/02/04/materials_diffuse_map.png) | 已核对本地引用、图文位置与顺序 |
| 镜面光贴图 | [container2_specular.png](../img/02/04/container2_specular.png) | 已核对本地引用、图文位置与顺序 |
| 采样镜面光贴图 | [materials_specular_map.png](../img/02/04/materials_specular_map.png) | 已核对本地引用、图文位置与顺序 |

## 05 · 投光物

上游：[docs/02 Lighting/05 Light casters.md](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/02%20Lighting/05%20Light%20casters.md)；本地：[05_light_casters.md](05_light_casters.md)；源码目标：`02_lighting__05_light_casters`。

| 上游小节（保留原层级） | 本地小节 | 状态与说明 |
|---|---|---|
| H1 · 投光物 | 投光物 | 第 1–4 页共用视角，逐种比较。 |
| H1 · 平行光 | 定向光 | 第 1 页左侧，光线方向取反及齐次分量提示。 |
| H1 · 点光源 | 点光源 | 第 1 页右侧，距离尚不影响强度。 |
| H2 · 衰减 | 衰减 | 第 2、4 页，倒数公式、曲线、系数表及计算过程。 |
| H3 · 选择正确的值 | 衰减 → 选择正确的值 | 已恢复相对层级，保留参数表。 |
| H3 · 实现衰减 | 衰减 → 实现衰减 | 已恢复相对层级，并就地订正衰减解释。 |
| H1 · 聚光 | 聚光灯 | 第 3 页，对照光源方向与反向锥轴。 |
| H2 · 手电筒 | 手电筒 | 第 3 页左侧，摄像机位置、朝向及硬边判断。 |
| H2 · 平滑/软化边缘 | 平滑/软化边缘 | 第 3 页右侧，内外锥插值、六行算例与截断。 |
| H2 · 练习 | 练习（H3） | 保留向量反向与比较符实验，另列衰减练习。 |

| 非标题教学案例 | 对应位置与源码/效果 | 状态 |
|---|---|---|
| 平行光、点光源、衰减表、手电筒与软边缘 | 05_light_casters 第 1–4 页，原光锥图、曲线和表格按原顺序保留。 | 已核对正文与窗口 |

媒体：9 次上游引用；公式：30 项；提示/译注：3 项；资源与练习链接：0 项。这些数量是盘点索引，不是验收结论。资源逐项去向见下表，其他教学条目见文末盘点。

| 上游媒体所在小节 | 本地资源 | 状态 |
|---|---|---|
| 平行光 | [light_casters_directional.png](../img/02/05/light_casters_directional.png) | 已核对本地引用、图文位置与顺序 |
| 平行光 | [light_casters_directional_light.png](../img/02/05/light_casters_directional_light.png) | 已核对本地引用、图文位置与顺序 |
| 点光源 | [light_casters_point.png](../img/02/05/light_casters_point.png) | 已核对本地引用、图文位置与顺序 |
| 衰减 | [attenuation.png](../img/02/05/attenuation.png) | 已核对本地引用、图文位置与顺序 |
| 实现衰减 | [light_casters_point_light.png](../img/02/05/light_casters_point_light.png) | 已核对本地引用、图文位置与顺序 |
| 聚光 | [light_casters_spotlight_angles.png](../img/02/05/light_casters_spotlight_angles.png) | 已核对本地引用、图文位置与顺序 |
| 手电筒 | [light_casters_cos.png](../img/02/05/light_casters_cos.png) | 已核对本地引用、图文位置与顺序 |
| 手电筒 | [light_casters_spotlight_hard.png](../img/02/05/light_casters_spotlight_hard.png) | 已核对本地引用、图文位置与顺序 |
| 平滑/软化边缘 | [light_casters_spotlight.png](../img/02/05/light_casters_spotlight.png) | 已核对本地引用、图文位置与顺序 |

## 06 · 多光源

上游：[docs/02 Lighting/06 Multiple lights.md](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/02%20Lighting/06%20Multiple%20lights.md)；本地：[06_multiple_lights.md](06_multiple_lights.md)；源码目标：`02_lighting__06_multiple_lights`。

| 上游小节（保留原层级） | 本地小节 | 状态与说明 |
|---|---|---|
| H1 · 多光源 | 多光源 | 逐个光源计算贡献，累加到同一片段。 |
| H2 · 定向光 | 定向光 | 第 1 页左侧，结构体、变量声明与函数定义。 |
| H2 · 点光源 | 点光源 | 第 1 页右侧，四个结构体元素及逐灯衰减。 |
| H2 · 合并结果 | 合并结果 | 第 2 页，主函数统一读取两张贴图，逐灯计算并累加，另有手电筒与 uniform 数组设置。 |
| H2 · 练习 | 练习 | 第 3、4 页，保留氛围练习及解答入口。 |

| 非标题教学案例 | 对应位置与源码/效果 | 状态 |
|---|---|---|
| 光源函数组合、数组、四点光源、氛围练习 | 06_multiple_lights 第 1–4 页，六个光源贡献与四套配色。 | 已核对正文与窗口 |

媒体：2 次上游引用；公式：0 项；提示/译注：3 项；资源与练习链接：1 项。这些数量是盘点索引，不是验收结论。资源逐项去向见下表，其他教学条目见文末盘点。

| 上游媒体所在小节 | 本地资源 | 状态 |
|---|---|---|
| 合并结果 | [multiple_lights_combined.png](../img/02/06/multiple_lights_combined.png) | 已核对本地引用、图文位置与顺序 |
| 合并结果 | [multiple_lights_atmospheres.png](../img/02/06/multiple_lights_atmospheres.png) | 已核对本地引用、图文位置与顺序 |

## 07 · 复习

上游：[docs/02 Lighting/07 Review.md](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/02%20Lighting/07%20Review.md)；本地：[07_review.md](07_review.md)；源码目标：`复习篇，无独立程序`。

| 上游小节（保留原层级） | 本地小节 | 状态与说明 |
|---|---|---|
| H1 · 复习 | 复习 | **已核验**：本轮补齐；全部 20 个词条保留，附术语修正与规范说明。 |
| H2 · 词汇表 | 词汇表 | **已核验**：本轮补齐；全部 20 个词条保留，附术语修正与规范说明。 |

| 非标题教学案例 | 对应位置与源码/效果 | 状态 |
|---|---|---|
| 光照回顾及全部 20 个术语 | 词汇表；`复习篇，无独立程序`。本轮补齐整篇，保留原作者/译者/校对信息并核对英文与 GLSL 规范；无独立程序。 | 已核验 |

媒体：0 次上游引用；公式：0 项；提示/译注：0 项；资源与练习链接：0 项。这些数量是盘点索引，不是验收结论。资源逐项去向见下表，其他教学条目见文末盘点。

## 第 5、6 批修订回顾

已补齐原先遗漏的第 07 篇《复习》及全部 20 个术语，修正六个示例的计数，补回环境光效果图，并恢复多光源→复习→Assimp 的阅读链。

独立环境光和动态光色见第 5 批。第 6 批补上投光物的定向光、手电筒以及多光源场景配色，保留可在窗口内观察的对照。

后续内容与实现的验收范围见[待验收项](#待验收项)。

## 非标题教学条目盘点

以下保留底本的原练习与参考链接。提示摘要仅用于定位，技术修订见各篇正文。

### 01 · 颜色

提示与译注（已核对正文位置）：

- 颜色：important。

### 02 · 基础光照

公式与推导（已核对点乘与单位向量的关系）：漫反射光照（2 项）。

提示与译注（已核对正文位置）：

- 漫反射光照：Important。
- 法向量：Important。
- 计算漫反射光照：Important。
- 最后一件事：Attention。
- 镜面光照：Important。
- 镜面光照：Important。

原练习要求：

- 目前，我们的光源是静止的，你可以尝试使用`sin`或`cos`函数让光源在场景中来回移动。观察光照随时间的改变能让你更容易理解风氏光照模型。[参考解答](https://learnopengl.com/code_viewer.php?code=lighting/basic_lighting-exercise1)。
- 尝试使用不同的环境光、漫反射和镜面强度，观察它们怎么是影响光照效果的。同样，尝试实验一下镜面光照的反光度因子。尝试理解为什么某一个值能够有着特定视觉输出。
- 在观察空间（而不是世界空间）中计算风氏光照：[参考解答](https://learnopengl.com/code_viewer.php?code=lighting/basic_lighting-exercise2)。
- 尝试实现一个Gouraud着色（而不是风氏着色）。如果你做对了话，立方体的光照应该会[看起来有些奇怪](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/02/02/basic_lighting_exercise3.png)，尝试推理为什么它会看起来这么奇怪：[参考解答](https://learnopengl.com/code_viewer.php?code=lighting/basic_lighting-exercise3)。

底本参考资源与解答链接（已核对正文引用，未逐个运行外部解答）：

- 练习：[参考解答](https://learnopengl.com/code_viewer.php?code=lighting/basic_lighting-exercise1)。
- 练习：[参考解答](https://learnopengl.com/code_viewer.php?code=lighting/basic_lighting-exercise2)。
- 练习：[看起来有些奇怪](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/02/02/basic_lighting_exercise3.png)。
- 练习：[参考解答](https://learnopengl.com/code_viewer.php?code=lighting/basic_lighting-exercise3)。

### 03 · 材质

原练习要求：

- 你能做到这件事吗，改变光照颜色导致改变光源立方体的颜色？
- 你能像教程一开始那样，通过定义相应的材质来模拟现实世界的物体吗？注意[材质表格](http://devernay.free.fr/cours/opengl/materials.html)中的环境光值与漫反射值不一样，它们没有考虑光照的强度。要想正确地设置它们的值，你需要将所有的光照强度都设置为`vec3(1.0)`，这样才能得到一致的输出：[参考解答](https://learnopengl.com/code_viewer_gh.php?code=src/2.lighting/3.2.materials_exercise1/materials_exercise1.cpp)：青色塑料(Cyan Plastic)容器。

底本参考资源与解答链接（已核对正文引用，未逐个运行外部解答）：

- 练习：[材质表格](http://devernay.free.fr/cours/opengl/materials.html)。
- 练习：[参考解答](https://learnopengl.com/code_viewer_gh.php?code=src/2.lighting/3.2.materials_exercise1/materials_exercise1.cpp)。

### 04 · 光照贴图

提示与译注（已核对正文位置）：

- 漫反射贴图：Attention。
- 漫反射贴图：Important。
- 镜面光贴图：important。
- 采样镜面光贴图：important。

原练习要求：

- 调整光源的环境光、漫反射和镜面光向量，看看它们如何影响箱子的视觉输出。
- 尝试在片段着色器中反转镜面光贴图的颜色值，让木头显示镜面高光而钢制边缘不反光（由于钢制边缘中有一些裂缝，边缘仍会显示一些镜面高光，虽然强度会小很多）：[参考解答](https://learnopengl.com/code_viewer.php?code=lighting/lighting_maps-exercise2)
- 使用漫反射贴图创建一个彩色而不是黑白的镜面光贴图，看看结果看起来并不是那么真实了。如果你不会生成的话，可以使用这张[彩色的镜面光贴图](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/02/04/lighting_maps_specular_color.png)：[最终效果](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/02/04/lighting_maps_exercise3.png)
- 添加一个叫做**放射光贴图**(Emission Map)的东西，它是一个储存了每个片段的发光值(Emission Value)的贴图。发光值是一个包含（假设）光源的物体发光(Emit)时可能显现的颜色，这样的话物体就能够忽略光照条件进行发光(Glow)。游戏中某个物体在发光的时候，你通常看到的就是放射光贴图（比如 [机器人的眼](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/02/04/shaders_enemy.jpg)，或是[箱子上的灯带](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/02/04/emissive.png)）。将[这个](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/02/04/matrix.jpg)纹理（作者为 creativesam）作为放射光贴图添加到箱子上，产生这些字母都在发光的效果：[参考解答](https://learnopengl.com/code_viewer_gh.php?code=src/2.lighting/4.4.lighting_maps_exercise4/lighting_maps_exercise4.cpp)，[最终效果](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/02/04/lighting_maps_exercise4.png)

参考资源与解答链接（已核对正文引用）：

- 练习：[参考解答](https://learnopengl.com/code_viewer.php?code=lighting/lighting_maps-exercise2)。
- 练习：[彩色的镜面光贴图](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/02/04/lighting_maps_specular_color.png)。
- 练习：[最终效果](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/02/04/lighting_maps_exercise3.png)。
- 练习：[机器人的眼](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/02/04/shaders_enemy.jpg)。
- 练习：[箱子上的灯带](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/02/04/emissive.png)。
- 练习：[这个](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/02/04/matrix.jpg)。
- 练习：[参考解答](https://learnopengl.com/code_viewer_gh.php?code=src/2.lighting/4.4.lighting_maps_exercise4/lighting_maps_exercise4.cpp)。
- 练习：[最终效果](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/02/04/lighting_maps_exercise4.png)。

### 05 · 投光物

公式与推导（已按正文复算）：衰减（5 项）；选择正确的值（3 项）；聚光（5 项）；手电筒（2 项）；平滑/软化边缘（15 项）。

提示与译注（已核对正文位置）：

- 平行光：Important。
- 实现衰减：Important。
- 手电筒：Important。

原练习要求：

- 尝试实验一下上面的所有光照类型和它们的片段着色器。试着对一些向量进行取反，并使用 < 来代替 >。试着解释不同视觉效果产生的原因。

### 06 · 多光源

提示与译注（已核对正文位置）：

- 定向光：Important。
- 点光源：Important。
- 合并结果：Important。

原练习要求：

- 你能通过调节光照属性变量，（大概地）重现最后一张图片上不同的氛围吗？[参考解答](https://learnopengl.com/code_viewer.php?code=lighting/multiple_lights-exercise2)

参考资源与解答链接（已核对正文引用）：

- 练习：[参考解答](https://learnopengl.com/code_viewer.php?code=lighting/multiple_lights-exercise2)。

### 07 · 复习
