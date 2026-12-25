# 第 05 章覆盖与验证记录

## 当前进度

第 11–15 批已提交。10 篇教程有 68 项底本标题映射。10 个主示例共 63 页。见[窗口对照](README.md#窗口对照)与[逐小节映射](#逐小节映射)。

中文底本：[LearnOpenGL-CN/LearnOpenGL-CN](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN)，分支 `new-theme`，固定提交 `331560886468e28f28326429334fc48470f9c27b`。全部 10 篇逐小节对应；上游阴影子目录在本地展开为 03/04 两篇，顺序保持不变。

## 待验收项

- **[第 47 批全仓回归](../../README.md#第-47-批全仓回归与交付审查)**　10 个正式目标走完 63 页并回到首页。两套配置的 63 对画面逐像素一致。117 段摘录逐字匹配。模型 UV、材质缺图和光照参数的专项检查见第 44 批记录。
- **[第 44 批高级光照章验收](#第-44-批高级光照章验收)**　已提交（[`23b61a0`](https://github.com/with-fair-wind/OpenGL/commit/23b61a0eaa12e03ee63ed76c8e6003fe44757ce9)）。复核 10 篇的标题映射、图序、代码摘录和 63 页画面。补测混合图元、退化 UV 和缺失材质。教学深度、译义和画面效果仍待人工确认。
- **[第 39 批全量回归](#第-39-批全量回归)**　已提交（[`a9cfe72`](https://github.com/with-fair-wind/OpenGL/commit/a9cfe72ea14194c4755561a9cce27f7dfb31c813)）。已核对本机两种配置的窗口和选定交互。画面语义和教程内容仍待人工验收。
- **[第 38 批源码与资源复审](#第-38-批源码与资源复审)**　已提交（[`aff1fe8`](https://github.com/with-fair-wind/OpenGL/commit/aff1fe8b04c2b28fd8c8d0ea967cd3cc9b7bf8ed)）。两套 MinGW GCC 配置均构建通过。[本批核对范围](../../README.md#第-38-批源码与资源核对范围)不含整章交互和画面验收。
- **[第 37 批内容复审](#第-37-批内容复审)**　已提交（[`7e6f07a`](https://github.com/with-fair-wind/OpenGL/commit/7e6f07a1496c9d0b53ca296eda92207ab21d902c)）。已核对底本结构、图序与源码摘录。正文、译注和案例适配仍待逐项人工验收。[构建核对](../../README.md#验证范围)覆盖 Debug 和 Release，本批未运行示例。
- **内容**　[第 20 批复审](#第-20-批内容复审)已提交（`6101fee`）。重点看颜色空间、两类阴影、切线推导和多遍采样。自动曝光、位置重建、分块光照与时间滤波保留为扩展。
- **实现**　[第 21 批 Debug](#第-21-批统一回归)（`ecd3a21`）与[第 22 批 Release](#第-22-批-release-回归)均覆盖 10 个目标、63 页对照。Release 最终桌面显示效果待人工确认。未覆盖所有分辨率、显卡和输入组合。

## 第 44 批高级光照章验收

**教程与资源**　核对固定提交的 10 份中文源文件，68 个标题及其层级按原顺序匹配[逐小节映射](#逐小节映射)，另定位 21 个提示块。按引用顺序和 Git blob 核对了 94 个文件对应的 96 处教学图片。另两处站外砖墙贴图与[示例资源](../img/05/README.md#砖墙贴图)逐字节相同，正文现可离线查看。核对了[资源表](../../assets/chapter05_resources.md)中 9 张贴图的 Git blob。117 段 C++ 和 GLSL 摘录逐字匹配对应示例。

**构建与画面**　Windows、Intel Iris Xe，沿用第 39 批启用警告即错误的 MinGW GCC 构建目录，执行 `cmake --build build/review39/debug --target apps/05_advanced_lighting/all --parallel 6` 和对应的 `release` 命令。每套配置用 10 个正式窗口采集 197 个客户区状态。窗口从 1000 × 500 调到 640 × 320，空格走完各页后回到首页，分别测试 W 移动、滚轮缩放和 R 复位。调整到 779 × 269、517 × 383，再回到 640 × 320，首页与操作前一致。恢复原尺寸后按 Esc，退出码均为 0，标准错误为空。

逐页查看 Release 截图。两套配置的 63 页初始画面逐像素一致，05、09、10 三例的 20 页还与修改前的 Release 截图一致。下表比较同页左右两个 320 × 320 视口，通道差按 8 位颜色值计算。

| 示例 | 页数 | 本机观测 |
| --- | ---: | --- |
| [高级光照](01_advanced_lighting.md) | 4 | 第 2 页左侧地板上有弧形高光边界。后两页左侧指数保持 8，右侧从 32 降至 16 后亮斑变宽。 |
| [Gamma 校正](02_gamma_correction.md) | 6 | 第 2 页漏解码的一侧偏亮，第 5 页重复编码的一侧偏亮。末页只改变距离衰减，近处地板亮度不同。 |
| [阴影映射](03_shadow_mapping.md) | 11 | 核对深度图、偏移、面剔除和 PCF。第 6、7 页分别显示纹理越界和远平面外的错误阴影，第 10 页线性化后能分辨箱体深度。 |
| [点光源阴影](04_point_shadows.md) | 6 | 比较径向深度、采样方向和半径。第 6 页逐面绘制与分层绘制的阴影位置相同，15 个像素不同，单通道最大差 1。 |
| [法线贴图](05_normal_mapping.md) | 5 | 第 2–4 页分别按 G 切换地面、L 移动光源、T 旋转墙面。L 和 T 再按一次后画面停止变化，R 恢复所在页。第 4 页初始视角下两种光照空间的画面完全一致。 |
| [视差贴图](06_parallax_mapping.md) | 6 | 比较纹理边缘、砖缝和玩具箱突起的阶梯。首页按 Q 或 E 分别降低或增加深度尺度，R 恢复 0.1。 |
| [HDR](07_hdr.md) | 5 | 比较通道截断、两条色调映射曲线及曝光。首页 Q/E 改变曝光，第 2 页按 P 仅左侧改变，再按 P 或 R 可恢复。 |
| [泛光](08_bloom.md) | 5 | 第 2 页亮区保留了绿灯下方的地板。第 3 页比较两个方向的模糊，第 4 页查看扩散范围。首页 Q/E 改变曝光，R 复位。 |
| [延迟着色法](09_deferred_shading.md) | 8 | 核对 G 缓冲、灯标记和光体积。第 5 页复制深度后有 150 个像素改变。第 8 页铺屏半径测试与逐球累加有 22386 个像素不同，单通道最大差 1。 |
| [SSAO](10_ssao.md) | 7 | 首页按 K 切到 16 个样本，仅右侧改变，再按 K 或 R 恢复。第 3 页右侧、第 4 页右侧、第 5 页左侧显示的未模糊遮蔽图逐像素相同。 |

**隔离模型测试**　用临时副本指向单独的资源目录。修改前的 Release 副本接受了 UV 全重合或共线的法线贴图模型，三个程序都拒绝夹杂点线的有效模型，延迟着色和 SSAO 退出时没有诊断。修复后在两套配置上分别复测。

- 三例分别给原 OBJ 追加点、线，既测试另建对象，也测试追加到原对象。两种输入各 20 页与正式窗口一致。仅含点、仅含线或三角形缺少 UV 时，均报告原因、模型路径并以 1 退出。
- [法线贴图第 5 页](05_normal_mapping.md#复杂物体)检查每个三角形的 UV 行列式。坐标重合、压成一条水平线、互异但共线均被拒绝。只改末面时报告 `relief_box, face 11`，面编号从 0 开始。镜像 U 和将两轴缩至万分之一均能启动并正常退出。
- 分别移除 `relief_box.mtl` 中的 `map_Kd`、`map_Bump` 或 `map_Ks`，错误信息能指出材质名和缺少的贴图用途。保留条目但指向缺失文件时报告图片路径。四种情况都以 1 退出。

**边界**　本批未评估近共线 UV 的数值稳定性，未复测鼠标转向、跨 DPI 移动、其他工具链和显卡，未测 GPU 性能。自动曝光、位置重建、分块光照和时间滤波仍是扩展说明。上述结果不代替逐段人工审阅。

## 第 39 批全量回归

本章 10 个正式目标在 MinGW GCC Debug 和 Release 下均通过启动、缩放、恢复与 Esc 退出检查。每套配置记录 63 个状态，63 对客户区画面摘要一致。[构建、采集与对照方法](../../README.md#第-39-批回归方法与结果)

空格走完 63 页并回到各例第 1 页。另在《法线贴图》第 2 页测试 L 移动光源、G 切到地面、T 旋转和 R 复位。视差与泛光在第 1 页按 E 调参数后以 R 恢复。HDR 第 2 页用 P 来回切换直通，SSAO 第 1 页按 K 将 64 个样本切到 16 个再切回。上述操作均观察到画面变化，复位或切回后的摘要与原状态一致。

## 第 38 批源码与资源复审

10 个目标的 43 段内嵌着色器编译通过。共涉及 2 个 OBJ、2 个 MTL 和 12 张图像。木材、两组砖墙及玩具箱的 9 张图像与[来源表](../../assets/chapter05_resources.md)记录的 Git 对象一致。另核对共用的镜面贴图和箱子材质的两张 PPM。

法线贴图示例的 `relief_box.mtl` 从模型目录向上两级找到颜色图、镜面遮罩和切线空间法线图。三个文件均能解码。延迟着色与 SSAO 使用的木箱以及法线贴图使用的箱子各有 12 个三角形。

## 第 37 批内容复审

本章 10 篇中文底本的 Git 对象与固定提交一致。按正文顺序核对 68 个标题及其层级，定位 21 个提示块。下表按引用次数统计与底本文件一致的图片（含普通链接）和逐字匹配本章示例文件的 C++、GLSL 代码块。各篇原有逐节映射和历史验证记录保留。

| 教程 | 底本标题 | 图片 | 源码摘录 | 复审要点与修订 |
| --- | ---: | ---: | ---: | --- |
| [01 高级光照](01_advanced_lighting.md) | 2 | 5 | 5 | 反射向量与半程向量、镜面高光截断和指数调整。 |
| [02 Gamma 校正](02_gamma_correction.md) | 5 | 5 | 9 | 显示变换、纹理解码、衰减和重复校正的区别。 |
| [03 阴影映射](03_shadow_mapping.md) | 13 | 17 | 12 | 光源空间、深度图、偏移、过采样、PCF 与投影选择。 |
| [04 点光源阴影](04_point_shadows.md) | 8 | 5 | 14 | 六个方向、分层绘制、径向深度与立体贴图采样。 |
| [05 法线贴图](05_normal_mapping.md) | 8 | 13 | 14 | 两条边与两组 UV 差先按分量展开，再求逆得到切线基。合并排版的等式仍有对应推导。 |
| [06 视差贴图](06_parallax_mapping.md) | 5 | 14 | 11 | 从单次偏移到分层搜索和交点插值。 |
| [07 HDR](07_hdr.md) | 5 | 5 | 9 | 浮点颜色附件、色调映射与曝光控制。 |
| [08 泛光](08_bloom.md) | 5 | 11 | 11 | 亮度提取、多渲染目标、交替模糊和合成顺序。 |
| [09 延迟着色法](09_deferred_shading.md) | 9 | 8 | 13 | 补逐灯检查次数、阈值消分母、二次方程及正根回代。区分距离判断与球体绘制。 |
| [10 SSAO](10_ssao.md) | 8 | 13 | 17 | 半球样本、噪声旋转、范围检查、模糊和环境光分量。 |
| **合计** | **68** | **96** | **115** | |

另有砖墙颜色图和法线图 2 处站外链接。《延迟着色法》取最亮通道为 1，解得半径约 5.09013。用四舍五入后的 5.09 回代得到 0.0195322，与阈值 0.01953125 相近。逐灯检查次数是算例，未计时。

## 第 22 批 Release 回归

[MinGW GCC Release](../../README.md#验证范围) 基于 `ecd3a21`。10 个正式目标均无参数启动，缩放再恢复，Esc 退出码均为 0，标准错误为空。用延迟着色示例验证了两块 96 DPI 屏幕间的窗口移动。以下画面和异常路径用临时副本核对，画面取自交换前的后缓冲。

63 页与 Debug 逐字节一致。10 个程序循环翻页及恢复尺寸后均回到初始画面。每例选一页验证 W、滚轮、鼠标移动与 R 复位。05 的 G、T、L，06–08 的 Q/E，07 的 P 和 10 的 K 均引起相应画面变化。Q/E 按持续时间调节，复测时检查变化方向和复位值。

03 缺木纹、10 缺模型均报告路径并返回 1。两例在检查时绑定无附件的帧缓冲，均报告不完整并返回 1。

## 第 21 批统一回归

以 `6101fee` 和第 21 批修复为基准，使用 [Windows MinGW GCC Debug](../../README.md#验证范围) 与 GTX 1660。10 个目标均无参数启动，客户区从 1000×500 缩至 849×403 后恢复，Esc 退出码均为 0，标准错误为空。空格逐页检查 63 页的标题和画面，回到首页及恢复尺寸后的客户区 RGB 均与启动画面一致。

| 目标后缀 | 页数 | 窗口操作与画面 |
|---|---:|---|
| [`01_advanced_lighting`](../../apps/05_advanced_lighting/01_advanced_lighting/main.cpp) | 4 | 四组 Phong 与 Blinn-Phong 指数对照，观察高光范围和边界。 |
| [`02_gamma_correction`](../../apps/05_advanced_lighting/02_gamma_correction/main.cpp) | 6 | 比较解码、编码、重复编码和光照衰减。 |
| [`03_shadow_mapping`](../../apps/05_advanced_lighting/03_shadow_mapping/main.cpp) | 11 | 深度图、偏移、正面剔除、边界与远平面、PCF、深度线性化和投影。 |
| [`04_point_shadows`](../../apps/05_advanced_lighting/04_point_shadows/main.cpp) | 6 | 径向深度、硬阴影、64 次与 20 方向采样、六遍和分层绘制。 |
| [`05_normal_mapping`](../../apps/05_advanced_lighting/05_normal_mapping/main.cpp) | 5 | 第 2 页依次用 G、T、L 切换地面、旋转和移动光源，R 恢复。第 5 页显示导入模型。 |
| [`06_parallax_mapping`](../../apps/05_advanced_lighting/06_parallax_mapping/main.cpp) | 6 | 第 2 页用 Q/E 调整深度尺度，比较偏移限制、越界处理、分层与交点插值。 |
| [`07_hdr`](../../apps/05_advanced_lighting/07_hdr/main.cpp) | 5 | 第 2 页 P 切换直通，第 3 页 Q/E 调曝光，比较两种映射曲线。 |
| [`08_bloom`](../../apps/05_advanced_lighting/08_bloom/main.cpp) | 5 | 亮区提取、分离模糊与合成。第 1 页 Q/E 改变曝光。 |
| [`09_deferred_shading`](../../apps/05_advanced_lighting/09_deferred_shading/main.cpp) | 8 | G 缓冲各通道、灯标记与深度复制、半径测试和球形光体积。 |
| [`10_ssao`](../../apps/05_advanced_lighting/10_ssao/main.cpp) | 7 | 第 3 页 K 从 64 切到 16 个样本，比较噪声、范围权重、模糊、半径和强度。 |

- **相机与状态**　每例选一页验证 W、滚轮、鼠标移动和 R。复位后与操作前画面一致。05–08、10 的专用键还分别检查了切换前后画面，R 恢复了所在页的初始画面。
- **附件与失败**　临时副本读回 07–10 各离屏目标第一个颜色附件的尺寸，均随窗口从 500×500 调整到 403×403 再恢复。四例分别以无效宽度分配附件，均报错并返回 1。03 还验证了缺少木纹、深度帧缓冲无附件，10 验证了模型缺失和空帧缓冲，均未继续正常绘制。

## 第 20 批内容复审

以[第 19 批](../../README.md#验证范围)提交 `f7ccb98` 为基准，按固定中文底本检查 10 篇的 68 项标题和媒体顺序。115 段源码摘录逐字匹配对应文件，96 处底本媒体引用的文件内容与固定版本一致。

| 教程 | 源码摘录 | 底本媒体引用 | 复审要点与修订 |
|---|---:|---:|---|
| [01 高级光照](01_advanced_lighting.md) | 5 | 5 | 核对反射向量、半程向量和高光指数的左右对照。 |
| [02 Gamma 校正](02_gamma_correction.md) | 9 | 5 | 核对颜色纹理解码、线性光照、输出编码和衰减对照。 |
| [03 阴影映射](03_shadow_mapping.md) | 12 | 17 | 恢复面剔除和深度线性化的回链。核对偏移、边界、远平面与 PCF。 |
| [04 点光源阴影](04_point_shadows.md) | 14 | 5 | 核对六面投影、径向深度、64 次采样和 20 方向对照。 |
| [05 法线贴图](05_normal_mapping.md) | 14 | 13 | 核对 UV 差分、切线基、空间转换与导入模型的法线材质。 |
| [06 视差贴图](06_parallax_mapping.md) | 11 | 14 | 核对深度尺度、坐标越界、分层步进及交点插值。 |
| [07 HDR](07_hdr.md) | 9 | 5 | 核对浮点附件、Reinhard、曝光和直通调试。 |
| [08 泛光](08_bloom.md) | 11 | 11 | 明确首遍模糊读取亮区附件，核对交替读写与最终合成顺序。 |
| [09 延迟着色法](09_deferred_shading.md) | 13 | 8 | 改用仓库内的泛光、混合、抗锯齿和衰减链接。区分阈值举例和代码实际采用的 5/256。 |
| [10 SSAO](10_ssao.md) | 17 | 13 | 核对观察空间位置、半球样本、噪声旋转、范围权重和模糊。 |

核对了按键切换和对照页的源码分支。延迟着色的阈值、泛光首遍的读取来源和 SSAO 的样本数均按现有实现说明。

第 20 批只做文档和源码静态复审。下列运行与画面记录来自此前各批。

## 分批验证记录

按批次依次为 10、17、11、10、15 页。已在 MinGW GCC Debug / GTX 1660 上分批运行，检查内容包括阴影的两种绘制路径、法线空间转换、曝光、光体积与 SSAO 采样数切换。

### 第 15 批 · 09–10 窗口对照与正文复核 · 已提交 `f06981d`

沿用 [LearnOpenGL CN 中文底本](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/tree/331560886468e28f28326429334fc48470f9c27b/docs/05%20Advanced%20Lighting)，分支 `new-theme`，提交 `331560886468e28f28326429334fc48470f9c27b`。源文件及小节见 [09 的 9 项](#09_deferred_shading)和 [10 的 8 项](#10_ssao)。两篇均无独立练习。按[窗口对照](README.md#窗口对照)操作。下文旧记录中的模式编号仅适用于当时版本。

#### 底本及技术差异

两篇保留开篇译注、案例顺序、插图、公式推导、源码链接与附加阅读。行号指固定版中文源文件。正文中的仓库对照图另见[图片记录](../img/05/README.md)。两例共用各自的一次几何处理结果，切换页面无需命令行参数。

| 底本段落 | 对应内容与必要修订 | 核校依据 |
| --- | --- | --- |
| 延迟着色法 9–33 | 保留正向过绘、1874 灯和两遍流程。单层 G 缓冲只留下最近的不透明表面，几何阶段仍有带宽开销。避免把延迟渲染的速度或 MSAA 限制说成绝对结论。 | [英文 Deferred Shading](https://learnopengl.com/Advanced-Lighting/Deferred-Shading)及 [OpenGL 3.3 Core 第 3、4 章](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) |
| 35–156 | 保留六项输入、伪代码、MRT 和世界空间提醒。位置和法线用 RGBA16F，位置 A 标记有效性，RGBA8 是无符号归一化定点。用 Assimp 木箱阵列和两张材质贴图替代原模型。位置显示取绝对值，不能借图判断正负。 | [OpenGL 3.3 Core §3.8、§4.2、§4.4](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) |
| 158–286 | 保留按像素读取和 32 灯光照，拆开展示光源标记与遮挡。几何目标与光照目标深度同为 D24S8，复制用 NEAREST，再绘制标记。透明物体仍需额外处理。 | [英文 Deferred Shading](https://learnopengl.com/Advanced-Lighting/Deferred-Shading)及 [OpenGL 3.3 Core §4.3](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) |
| 288–388 | 保留衰减方程、5/256 提示、最亮分量及移项求根。半径由系数和强度决定，低贡献累积后可能看出截断。保留全屏半径分支，不假定 GPU 必然执行全部分支。 | [英文光体积推导](https://learnopengl.com/Advanced-Lighting/Deferred-Shading) |
| 390–415 | 第 7 页另用半径 2.5 的示意球区分投影与三维距离。第 8 页按实际 32 灯逐球加法混合。球网格外扩 2%，在片段中按原半径剔除。保留相机入球、模板、分块光照及法线和视差接入说明，未做性能推断。 | [OpenGL 3.3 Core 第 3、4 章](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) |
| SSAO 9–43 | 环境项近似间接光，周围几何体阻挡入射方向。保留球核、条带与噪声、平面偏灰和法向半球。比较可见表面与假想样本点的深度。 | [英文 SSAO](https://learnopengl.com/Advanced-Lighting/SSAO) |
| 45–118 | 保留窗口深度反解、重建位置提示。几何阶段直接存观察空间位置及正线性深度，远平面为 100。比较读 Z，诊断读 A。 | [OpenGL 3.3 Core 第 2、3 章](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) |
| 120–206 | 均匀方向与径向加权分开解释。固定种子生成 64 项，K 键可按步长 4 取 16 项。4×4 噪声平铺，固定方向与随机旋转并排观察。 | [英文 SSAO](https://learnopengl.com/Advanced-Lighting/SSAO) |
| 208–370 | 保留 TBN 正交化、投影、透视除法和范围曲线。本例默认半径 0.75，第 6 页还原 1.0。引入 0.025 偏移并跳过无效样本，以选定采样数归一化。范围权重随深度差平滑衰减，半径外仍可能有贡献。 | [GLSL 3.30 §8](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)及 [英文 SSAO](https://learnopengl.com/Advanced-Lighting/SSAO) |
| 372–500 | 两个 R16F 目标，二维纹理尺寸返回 ivec2。每轴偏移为 −2 至 1。木箱和墙角替代纳米装，保留淡蓝点光、原始与模糊结果、强度调节和四组着色器链接。 | [GLSL 3.30 §8](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf) |

#### 第 15 批验证

- 文档按 9 + 8 项标题及上表段落复核。13 + 17 段 C++/GLSL 逐字匹配两例源码，8 + 13 处原图引用顺序及 Git blob 哈希一致，16 张本仓库截图与本次客户区采集结果一致。核对改动文档的本地链接、锚点、旧链接保留与 Markdown 格式。
- Windows、MinGW GCC Debug、NVIDIA GeForce GTX 1660。重建两目标，运行 `cmake --build --preset mingw-gcc-debug`、`clang-format --dry-run --Werror` 和 `git diff --check`。无新增依赖或 QA 入口。
- 按 [GLFW 3.4 键盘输入](https://www.glfw.org/docs/3.4/input_guide.html#input_key)区分单次按下与重复。实测 8 + 7 页、短按与重复事件、回绕、R 复位、末页 WASD 和滚轮。在 761×517、971×351 再次翻页并回到首页。SSAO 第 3、7 页切换 16 个样本后用 R 恢复 64。Esc 退出码均为 0，标准错误为空。
- 复位后在 1000×500 客户区比对 RGB。延迟着色第 1 页右与第 4 页左、第 4 页右与第 5 页右及第 6 页左、第 6 页右与第 8 页左分别逐像素一致。复制深度改变了 372 个像素。第 7 页球内标记是投影覆盖的子集。第 8 页两侧有 7814 个像素存在差异，8 位通道最大差 1，未把浮点混合与一次求和视为逐位等价。
- SSAO 第 3、4 页右与第 5 页左逐像素一致。第 4 页加权后有 21705 个像素变亮。第 1 页右与第 7 页左相同，打开遮蔽和改用可见度平方都没有使任何通道变亮。这些数值仅对应本机截图。
- 本批未复跑前八例，63 页为第 11–15 批累计。未验证其他显卡、工具链、高 DPI、最小化、鼠标转向精度、极端裁剪、故障注入或性能。透明混合、多采样延迟渲染、模板光体积、分块光照、深度重建位置和时间滤波保留为讨论或扩展。

### 第 14 批 · 07–08 窗口对照与正文复核 · 已提交 `57319fe`

沿用 [LearnOpenGL CN 中文底本](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/tree/331560886468e28f28326429334fc48470f9c27b/docs/05%20Advanced%20Lighting)，分支 `new-theme`，提交 `331560886468e28f28326429334fc48470f9c27b`。源文件及小节见 [07 的 5 项](#07_hdr)和 [08 的 5 项](#08_bloom)。两篇均无独立练习。按[窗口对照](README.md#窗口对照)操作。下文旧记录中的模式编号仅适用于当时版本。

#### 正文与示例的对应关系

下面的行号对应固定中文底本。两篇均保留开篇译注、讲解顺序、图示和附加阅读。代码位置以各篇链接的独立 `main.cpp` 为准。实测对照图与原图分列，见[图片记录](../img/05/README.md)。

| 底本段落 | 保留内容和必要差异 | 依据 |
| --- | --- | --- |
| HDR 9–33 | 摄影、人眼适应、太阳与闪光灯的例子。把 [0,1] 限定到本例的无符号归一化输出，10.0 为相对强度，避免把所有显示设备都当作 SDR。 | [英文 HDR](https://learnopengl.com/Advanced-Lighting/HDR) |
| HDR 35–95 | 保留四种内部格式、位宽、两步渲染、四灯隧道和直通。区分内部格式和上传类型。保留仓库弱光参数，新增同帧 RGBA8 对照。第 2 页按 P 可以复现无 Gamma 编码的直通输出。 | [OpenGL 3.3 Core §3.8、§4.2、§4.4](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) |
| HDR 97–162 | 色调映射有损。用数值解释 Reinhard 轻压暗部、强压亮部的非线性关系。指数映射的曝光初值 1 来自应用。保留木纹、日夜交替、自动曝光概念和源码链接。 | [英文 HDR](https://learnopengl.com/Advanced-Lighting/HDR)及 [GLSL 3.30 §4、§8](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf) |
| 泛光 9–47 | 保留光晕类比、HDR 与泛光的区别和四步图。区分原灯光参数与本例，绿灯移近地板，让反射光也能进入亮区。 | [英文 Bloom](https://learnopengl.com/Advanced-Lighting/Bloom) |
| 泛光 49–119 | 输出位置索引对应 `glDrawBuffers` 列表。两个颜色附件在同一遍场景绘制中写入。光源和表面均以线性亮度严格大于 1 为条件，补充蓝灯算例。 | [OpenGL 3.3 Core §4.2、§4.4](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) |
| 泛光 121–227 | 区分均值和第 04 章的加权核。保留 32×32 例、可分离推导及交替帧缓冲。`textureSize` 返回整数向量，五项权重对应九个采样点。首遍读亮区，避免反馈。第 2、3 页分别做 0、2 遍，其余做 10 遍。 | [GLSL 3.30 §8](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)和 [OpenGL 3.3 Core §4.4](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) |
| 泛光 231–274 | 先在线性空间合成再映射。两倍曝光用于观察整幅画面，未改阈值。多尺度和双线性采样优化保留为扩展阅读。 | [英文 Bloom](https://learnopengl.com/Advanced-Lighting/Bloom) |

#### 第 14 批验证

- 文档核对了 10 个标题和对应正文。HDR 9 段、泛光 11 段 C++/GLSL 摘录逐字匹配。两篇原图分别 5、11 张，按原顺序核对 Git blob 哈希。新增或更新的 11 张对照图逐一匹配本次窗口截图。改动文档的本地链接、锚点、原有链接保留和 GFM 格式检查通过。
- Windows、MinGW GCC Debug、NVIDIA GeForce GTX 1660。两目标构建、`cmake --build --preset mingw-gcc-debug` 和 `clang-format --dry-run --Werror` 通过。未改变依赖与 preset。
- 两窗口各 5 页，按[GLFW 3.4 键盘输入](https://www.glfw.org/docs/3.4/input_guide.html#input_key)区分单次操作与按住调节。实测空格翻页、重复事件、末页回绕、R 复位、末页 Q/E 到 0.05 和 10、WASD 和滚轮。调整至 761×517 和 971×351 后再次翻页并回到首页。Esc 退出码均为 0，标准错误为空。
- 在 1000×500 客户区复位后对比两侧 RGB。HDR 第 1 页右、第 3 页右、第 4 页右与第 5 页左逐像素一致。第 2 页切换 P 只改变左侧。低、基准、高曝光逐通道非递减。泛光第 1、2 页左侧相同，第 2 页右与第 4 页左相同，第 1 页右与第 5 页左相同。亮区、水平一遍、再垂直一遍和五轮模糊的非黑像素依次为 2356、3186、4559、13286。这些数值只描述当前截图。
- 未复测其余示例的运行效果、其他工具链或显卡、高 DPI、最小化、鼠标转向精度、故障注入或性能。普通窗口的画面核对不覆盖物理 HDR 显示链路。

### 第 13 批 · 05–06 窗口对照与正文复核 · 已提交 `ae4fae3`

沿用 [LearnOpenGL CN 中文底本](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/tree/331560886468e28f28326429334fc48470f9c27b/docs/05%20Advanced%20Lighting)，分支 `new-theme`，提交 `331560886468e28f28326429334fc48470f9c27b`。源文件及小节见 [05 的 8 项](#05_normal_mapping)和 [06 的 5 项](#06_parallax_mapping)。两篇均无独立练习。按[窗口对照](README.md#窗口对照)操作。下文旧记录中的模式编号仅适用于当时版本。

| 英文核校与底本段落 | 保留的讲解与案例 | 差异与原因 |
| --- | --- | --- |
| [法线贴图](https://learnopengl.com/Advanced-Lighting/Normal-Mapping) L9–83 | 旧译提示、平面砖墙、镜面遮罩的局限、逐片段法线、蓝色与绿色、SOIL 译注、移动光源、地面错例和立方体六面。 | 区分法线图与一般凹凸映射、图像行序与绿色通道符号。仅平坦参考法线沿切线空间 +Z。第 1 页用 L 启停光源，第 2 页保留斜墙并用 G 重现 +Y 地面。 |
| 同篇 L84–202 | 摄像机类比、边与 UV 关系、分量和矩阵推导、伴随矩阵与行列式、译注、两个三角形的手算和结果图。 | 以实际顶点顺序取边和 UV 差，求解后再归一化。限定非退化 UV，共面不保证两组 UV 导数相同。 |
| 同篇 L203–349 | 属性与 TBN、叉积提示、法线变换到世界空间、反向变换光照向量、将位置变换移到顶点阶段、旋转和源码链接。 | 切线用模型矩阵线性部分，法线用逆转置。右手基用 N × T，考虑副切线手性。只有正交归一基才用转置代逆。第 2–4 页按 T 启停绕斜轴的旋转。 |
| 同篇 L350–419 | Assimp 后处理、逐顶点读取、材质、镜像 UV、复杂模型和高低模图、正交化与附加资源。 | 第 5 页使用仓库箱子，保留原模型教学图。先查 NORMALS，仅按本例 MTL 的约定接受 HEIGHT。法线贴图不能改变轮廓。 |
| [视差贴图](https://learnopengl.com/Advanced-Lighting/Parallax-Mapping) L9–46 | 旧译提示、1000 顶点假设、两个三角形的效果、A/B 和 P、陡坡偏差、切线空间。 | 区分几何位移和 UV 偏移。顶点数量是示意，不给出固定性能阈值。 |
| 同篇 L47–182 | 砖墙三张贴图、反色深度、观察向量、基本偏移、限制版本、边缘修正、源码及失败图。 | 以片段指向观察者的向量计算偏移，从原 UV 减去它。背面丢弃，分母下限 0.05。第 3 页仅改变是否丢弃最终越界 UV。Q/E 按帧间隔调节，R 恢复 0.1。 |
| 同篇 L183–264 | 等深度分层、两次数字比较、10 层与按视角选层、玩具箱三图、阶梯及 Relief 对比。 | 中英文的大小关系均有误。深度向内增大，0.4 < 0.73 时继续，0.6 > 0.37 时停止。层数向上取整至 8–32，步进有界。单级纹理用 `textureLod` 显式选择第 0 级，避免在非一致控制流中依赖隐式导数。 |
| 同篇 L265–307 | 前后两层差值、线性插值、效果图、原程序、适用表面和附加资源。 | 进入下一层前保存前一层差值，省去反向重采样。处理起点命中、零尺度和近零分母。第 5、6 页两侧分别用陡峭视差和 POM，砖墙与玩具箱均可对照。 |

依据见 [OpenGL 3.3 Core 的顶点属性与纹理采样](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)、[GLSL 3.30 §5、§8 的矩阵运算、几何与纹理函数](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)、[Assimp 5.4.3 后处理](https://github.com/assimp/assimp/blob/v5.4.3/include/assimp/postprocess.h)、[材质类型](https://github.com/assimp/assimp/blob/v5.4.3/include/assimp/material.h)及 [GLFW 3.4 按键事件](https://www.glfw.org/docs/3.4/input_guide.html#input_key)。向量、逆矩阵和交点判断另按文中公式与数值代入核对。

- **内容与资源**　14 + 11 段 C++ / GLSL 逐字匹配对应 `main.cpp`。13 + 14 张底本教学图按原顺序保留，Git blob 哈希与图片清单一致。另列 [12 张实测图](../img/05/README.md#本仓库截图)，含 05 第 2 页地面。核对 GFM、标题层级、原链接、下一节和本地锚点。
- **构建与运行**　Windows、MinGW GCC Debug、GTX 1660，默认 preset 重建两个目标。分别翻完 5、6 页，验证空格短按、忽略重复、回首页，末页逐键测试 WASD、滚轮与 R。客户区改为 761 × 517 和 971 × 351 后分别走完全部页并回到首页，Esc 退出码均为 0，标准错误为空。
- **操作**　05 第 1 页移动、暂停光源并复位，第 2–4 页逐页核验墙面与地面切换、旋转和暂停。06 第 6 页持续按 Q、E 到达 0 和 0.25，R 后恢复默认值与初始画面。
- **画面**　复位后采集 1000 × 500 客户区，两侧各 500 × 500。05 第 4 页两种光照空间在斜墙上有 216 个像素不同，单通道最大相差 1 个色阶，地面完全一致。06 第 1 页右侧与第 3 页右侧基本偏移结果一致，第 3 页左右有 3738 个像素不同。第 6 页深度尺度为零时两侧最大相差 1 个色阶。实测画面只验证本机窗口输出。
- **边界**　未测其他显卡、其他工具链、高 DPI、最小化、鼠标转角精度、退化模型、故障注入或 GPU 性能。本批未重新运行其他目标。

### 第 12 批 · 03–04 窗口对照与正文复核 · 已提交 `409eb0e`

沿用 [LearnOpenGL CN 中文底本](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/tree/331560886468e28f28326429334fc48470f9c27b/docs/05%20Advanced%20Lighting/03%20Shadows)，分支 `new-theme`，提交 `331560886468e28f28326429334fc48470f9c27b`。源文件与各级标题见 [03 的 13 项](#03_shadow_mapping)和 [04 的 8 项](#04_point_shadows)。两篇均无独立练习。窗口按[页码](README.md#窗口对照)操作，旧模式编号仅供查阅历史记录。

| 英文核校与底本段落 | 保留的案例与步骤 | 本地差异及原因 |
| --- | --- | --- |
| [阴影映射](https://learnopengl.com/Advanced-Lighting/Shadows/Shadow-Mapping) L9–42 | 悬空物体、射线首次相交、光源与相机视角、红绿两点比较、两次绘制。 | 平行光使用虚拟观察点。区分裁剪坐标和映射后的深度，图中的 0.9 和 0.4 已经可以直接比较。 |
| 同篇 L43–204 | 分配深度纹理、连接附件、两遍视口和矩阵、空片段程序、四边形与源码链接。 | 纯深度 FBO 可完整，明确禁用颜色读写并检查状态。内部格式为 24 位，上传类型与存储分开解释。窗口只清一次，各侧另清自己的深度目标。调试程序在两种投影处完整列出。 |
| 同篇 L205–360 | 两套变换、除 w、映射、读取深度、直接光与环境项、激活程序并绑定纹理。 | 保留顶点阶段传递光源坐标的思路，本例在片段阶段变换插值后的世界位置。范围映射不钳制。直接项乘一减遮挡因子，避免反照率重复相乘。 |
| 同篇 L361–475 | 条纹与偏移示意、角度公式、悬浮译注、剔除、重复环绕、边界和远平面。 | 保留原参数的解释，点积为负时 0.05 并非上限。第 5 页固定偏移，只剔除箱子正面。常规正交远平面由 6 改为 15，第 6 页缩小 XY 范围，第 7 页单独恢复远平面 6，隔离两类伪阴影。 |
| 同篇 L476–558 | 放大边缘、九次比较、两种投影、灰度恢复、源码和资源。 | `textureSize` 返回整数向量。平均比较结果。透视深度恢复的是沿视轴的深度。第 11 页同步调整光照方向，单视域未实现聚光锥衰减。 |
| [点光源阴影](https://learnopengl.com/Advanced-Lighting/Shadows/Point-Shadows) L9–141 | 译注、全向示意、逐面提交、分层附件、六组矩阵与上方向。 | “万向”统一为“全向”。明确 2D 图也可用于单个透视视域。六个面按带符号轴命名，观察目标是位置加方向。 |
| 同篇 L142–379 | 三个着色阶段、房间与箱子、方向取样、还原距离、比较、硬阴影及程序链接。 | 每次 `EmitVertex` 后输出值未定义，逐顶点重写 `gl_Layer`。区分投影裁剪和径向距离。房间法线向内，比较偏移按世界单位计算。 |
| 同篇 L380–483 | 灰度排错、三维网格、20 个向量、固定与视距半径、两种提交方式和资源。 | 加入同尺度的当前片段距离。每轴 4 次才是 64 次。20 个偏移非等长，未必垂直于主射线。逐面与分层共用距离编码和过滤参数，不能由提交次数推断性能。 |

依据见 [OpenGL 3.3 Core 的几何着色、纹理与帧缓冲章节](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)、[GLSL 3.30 §7–8 的内建变量、几何与纹理函数](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)及 [GLFW 3.4 的按键事件](https://www.glfw.org/docs/3.4/input_guide.html#input_key)。

- **内容与资源**　12 + 14 段 C++ / GLSL 逐字匹配各自 `main.cpp`。17 + 5 张教学图的引用顺序和 Git blob 哈希与固定底本及图片记录对应。保留原链接与两张早期远平面截图，另列 [17 张窗口对照图](../img/05/README.md#本仓库截图)。核对标题、GFM、锚点与下一节。
- **构建**　Windows、MinGW GCC Debug、GTX 1660。恢复 Conan 缓存路径后，按[构建指南](../build.md)执行 `conan install` 和 `cmake --preset mingw-gcc-debug`，再执行 `cmake --build --preset mingw-gcc-debug --clean-first --parallel 4`，全仓 44 个目标从源码重建通过。依赖版本和校验设置未改动。
- **窗口**　使用默认 preset 重建的 03、04 分别跑完 11、6 页。逐页按 R 复位，17 张客户区截图均与先前独立构建时保存的教程图片逐字节一致。验证空格短按、忽略重复事件、循环回首页，末页逐键检查 WASD、滚轮和 R 复位。客户区改为 761 × 517、971 × 351 后各翻完一轮，Esc 退出码均为 0，标准错误为空。
- **像素复核**　初始客户区 1000 × 500，复位后采集。03 第 3 页地板条纹、第 6 页重复投影、第 7 页远平面外暗区分别在右侧消除或减轻。第 9 页右侧与第 10 页左侧的透视原始深度图一致。04 第 6 页同一帧共用相机，左右 500 × 500 视口有 379 个像素不同，单通道最大相差 4 个色阶。在临时副本中仅让左侧也走分层路径，重新复位后整张窗口 PNG 与原图字节一致。此次同视口替换未发现可见差异，未直接比较深度纹理。
- **边界**　未测鼠标转角、最小化、高 DPI、其他显卡与工具链、性能或故障注入。没有重跑其余示例，历史记录不作本批验收依据。

### 第 11 批 · 01–02 窗口对照与正文复核 · 已提交 `f0b3367`

沿用 [LearnOpenGL CN 中文底本](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/tree/331560886468e28f28326429334fc48470f9c27b/docs/05%20Advanced%20Lighting)，分支 `new-theme`，提交 `331560886468e28f28326429334fc48470f9c27b`。源文件与 7 个各级标题见[逐小节映射](#逐小节映射)。前两例用[窗口对照](README.md#窗口对照)的页码，历史记录中的模式编号仅适用于当时版本。

| 英文核校与底本段落 | 讲解与案例 | 保留差异的原因 |
| --- | --- | --- |
| [高级光照](https://learnopengl.com/Advanced-Lighting/Advanced-Lighting) L10–38 | 从地板上的截断边界区分两组夹角，再引入半程向量、示意图和归一化公式。 | 统一冯氏光照、高光指数等术语。限定单面直接光照、同侧半球和非零方向，反射函数使用指向表面的入射方向。 |
| 同篇 L40–88 | 保留截断点乘、指数 0.5 的同参数对照、8 与 32 的比较图、8 与 16 的着色器案例。 | 英文原文的 0.5 是指数。区分强度系数和指数，2–4 倍为经验值。第 1 页保留原有 1 与 4。原示例 B 键切换改为同窗并排，前两页单独画地板，后两页保留三个箱子。 |
| [Gamma 校正](https://learnopengl.com/Advanced-Lighting/Gamma-Correction) L9–51 | 旧译提示、CRT 响应、两排灰阶与译注、暗红色翻倍、暗部比较、逆变换及游戏亮度设置。 | 区分物理亮度与感知。用 0.5、0.218、0.73 说明幂函数近似，2.2 不能代替 sRGB 分段公式。 |
| 同篇 L53–118 | 两种输出方法、多帧缓冲与末次后处理、纹理过亮、手动解码、两种 sRGB 格式和 alpha。 | 默认窗口能力只可请求。使用明确的 sRGB 附件，复制时关闭转换。第 2 页遗漏输入解码与第 5 页重复输出编码分开演示，注明过滤顺序和参数贴图的区别。 |
| 同篇 L121–154 | 两个衰减公式、对照图、幂响应推导、经验方程提示、原示例与四项附加资源。 | 平方反比限定理想点光源。四盏灯移至箱体前上方，避免正面全黑。第 1 页固定衰减看整体流程，第 6 页固定颜色处理看距离。 |

依据见 [GLSL 3.30 的几何函数和幂运算](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)、[OpenGL 3.3 Core §3.8.17、§4.1、§4.3.2、§4.4](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)、[sRGB 转换公式](https://www.w3.org/TR/css-color-4/#color-conversion-code) 和 [GLFW 3.4 按键事件](https://www.glfw.org/docs/3.4/input_guide.html#input_key)。

- **内容与资源**　两篇共 14 段 C++ / GLSL（5、9）逐字匹配对应 `main.cpp`。固定底本的 10 张图各按原顺序引用，Git blob 哈希与图片清单一致。另列 [10 张实测图](../img/05/README.md#本仓库截图)。标题、原有链接、附加资源、本地锚点、下一节和 GFM 结构分别核对。
- **运行**　Windows、MinGW GCC Debug、GTX 1660。两例分别运行 4、6 页。验证空格短按、重复事件、循环回首页，末页逐键检查 WASD、滚轮和 R，缩放至 761 × 517、971 × 351 后分别走完全部页面并回到首页，Esc 退出码均为 0，标准错误为空。最初复位截图出现视角偏移，鼠标首次事件改为只记录基准，复验时在采集前复位视角。
- **像素复核**　初始客户区 1000 × 500，逐通道比较两侧 500 × 500 的 RGB。01 第 3、4 页左侧完全一致。02 第 1、2、3、6 页右侧与第 4 页左侧一致，第 4 页右侧与第 5 页左侧一致。由第 1 页左图预测第 2 页左图的幂编码，由第 4 页左图分别预测同页右图的分段编码和第 5 页右图的重复编码。按输入的 8 位值上下各半个色阶计算预测范围，三组每通道最大超出量均为 1 个色阶。
- **边界**　截图验证窗口像素，未测显示器实际亮度、系统色彩管理、鼠标转角精度、最小化、高 DPI、其他显卡与工具链。未重跑本批之外的示例及故障注入。

## 历史记录

旧版 63 个模式及其启动参数、截帧和非法参数测试只反映第 11 批前的实现。当前 63 页在窗口内切换，历史命令不再适用。

### 六章正文修订 · `24e519b`

此前仅改来源的 8 篇也已修订。保留中文站关于部分旧译尚未完全重写的提示。两篇阴影教程分别对照中文目录下的两个源文件。

| 本地教程与固定版原段 | 恢复或复核的讲解 | 技术纠错、代码适配与补充 |
| --- | --- | --- |
| [高级光照](01_advanced_lighting.md) · [底本 L12](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/05%20Advanced%20Lighting/01%20Advanced%20Lighting.md?plain=1#L12) | 从冯氏高光截断到半程向量 | 区分两种夹角和指数，避免把两套参数当成恒等换算。 |
| [Gamma 校正](02_gamma_correction.md) · [底本 L13](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/05%20Advanced%20Lighting/02%20Gamma%20Correction.md?plain=1#L13) | CRT、两排灰阶、显示响应与衰减 | 分开讨论物理亮度、感知与编码，区分近似幂函数与 sRGB 分段传递函数。 |
| [阴影映射](03_shadow_mapping.md) · [底本 L19](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/05%20Advanced%20Lighting/03%20Shadows/01%20Shadow%20Mapping.md?plain=1#L19) | 蓝黑线遮挡图、光源视角、P 与 C 的深度比较、偏移和越界采样 | 对光源坐标手动做透视除法。区分平行光的虚拟观察点、纹理越界与远平面外的片段。 |
| [点光源阴影](04_point_shadows.md) · [底本 L30](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/05%20Advanced%20Lighting/03%20Shadows/02%20Point%20Shadows.md?plain=1#L30) | 从单个视域过渡到六面深度、点光源阴影与 PCF | 比较同一尺度下的径向距离，区分一次提交与六个面的实际工作量。 |
| [法线贴图](05_normal_mapping.md) · [底本 L31](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/05%20Advanced%20Lighting/04%20Normal%20Mapping.md?plain=1#L31) | RGB 存法线、砖墙旋转、切线基推导、手工求解与模型加载 | 说明 UV 退化、手性、正交基转置的条件和图片方向。补回推导后的译注。 |
| [视差贴图](06_parallax_mapping.md) · [底本 L31](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/05%20Advanced%20Lighting/05%20Parallax%20Mapping.md?plain=1#L31) | 从 A 估计 B、缩放向量、切线空间、逐层求交和插值 | 区分高度与深度约定，纠正穿过表面前后的比较方向，解释视差和法线图为何配合使用。 |
| [HDR](07_hdr.md) · [底本 L13](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/05%20Advanced%20Lighting/06%20HDR.md?plain=1#L13) | 对照摄影曝光、浮点帧缓冲和色调映射 | 区分保留高亮、曝光映射与输出编码，按窗口操作说明效果。 |
| [泛光](08_bloom.md) · [底本 L49](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/05%20Advanced%20Lighting/07%20Bloom.md?plain=1#L49) | 白纸与光源、提取亮色、两次一维模糊和合成 | 区分多渲染目标与交替读写。第一次模糊从亮色附件取样。 |
| [延迟着色法](09_deferred_shading.md) · [底本 L35](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/05%20Advanced%20Lighting/08%20Deferred%20Shading.md?plain=1#L35) | 列出光照所需数据、几何与光照两遍、深度复制和光体积 | 区分逐片段数据与共享参数，注明 32 盏灯的本地场景和半径阈值，避免绝对化的分支性能结论。 |
| [SSAO](10_ssao.md) · [底本 L45](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/05%20Advanced%20Lighting/09%20SSAO.md?plain=1#L45) | 墙角明暗、所需数据、法向半球、随机旋转和遮蔽模糊 | 区分遮蔽和最终着色输入，统一观察空间深度符号，补充正交基和边界条件。 |

**验证范围**　六章 45 篇的 455 个围栏块及 367 处媒体引用与修订前一致，本地链接和锚点可解析。按各章引用规则核对了 326 处源码摘录，另有 11 个独立概念或配置片段。本轮仅改文档，未重新构建或运行示例。

### 修订前复审记录 · 第 05 章

> **历史记录**　以下复审意见、本地行号和未改正文的篇数对应修订前的工作区。原段链接及依据保留供复查。正文处理结果见上表，当前范围见[待验收项](#待验收项)。

上一轮有 8 篇只更新来源。8 篇的标题树及主要案例有对应，但正文承袭此前重写稿，仍有以下准确叙述可恢复。两种阴影的专项差异、原译者提示的处理和既有资源见下方原记录。

对照 `606ca02`，上述 8 篇在「本仓库示例」之前的内容均未变。下表区分已保留的教学步骤和可恢复的叙述。

| 篇与段落 | 差异、原因与待处理项 | 英文原文与规范核对 |
| --- | --- | --- |
| [Gamma 校正](02_gamma_correction.md) CRT 导语、「Gamma 校正」「sRGB 纹理」「衰减」 · [中文底本 L43](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/05%20Advanced%20Lighting/02%20Gamma%20Correction.md?plain=1#L43) | 保留三张原始对照图、两种输出编码、纹理与衰减案例。旧译的显示器一概响应 2.2、感知亮度等修订合理。原先看灰阶、比较两种亮度、再引出校正的连续叙述被拆成物理量和职责说明，仍可就近恢复准确的观察句。经验衰减要保留原用途及条件。 | [英文 Gamma Correction](https://learnopengl.com/Advanced-Lighting/Gamma-Correction) · [OpenGL 3.3 Core §3.8.17、§4.1.7–4.1.8](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) |
| [阴影映射](03_shadow_mapping.md)导语、渲染阴影三步和偏移／过采样／PCF · [中文底本 L365](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/05%20Advanced%20Lighting/03%20Shadows/01%20Shadow%20Mapping.md?plain=1#L365) | 阴影帮助判断物体漂浮高度的原图引导被凝成导语。深度贴图、光源空间变换、投影深度和比较顺序有对应。越界映射、远裁剪和 PCF 先比较后平均是有依据的修正。原文逐图观察从失真到偏移再到悬浮的连接段可以补回，模式号留作项目操作。 | [英文 Shadow Mapping](https://learnopengl.com/Advanced-Lighting/Shadows/Shadow-Mapping) · [OpenGL 3.3 Core §2.13、§3.8.11、§3.8.16、§4.4](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) |
| [点光源阴影](04_point_shadows.md)六面与分层、深度着色器及 PCF · [中文底本 L30](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/05%20Advanced%20Lighting/03%20Shadows/02%20Point%20Shadows.md?plain=1#L30) | 万向改“全向”是术语修订。正文以两条实际路径替代旧代码，保留六个视图、径向深度、PCF 的逐步变化。每次 `EmitVertex` 前重新赋所有输出有依据。原教程由单二维阴影图的局限引到点光源房间的叙述较短，六面与分层权衡可保留原思路并继续用实码解释。 | [英文 Point Shadows](https://learnopengl.com/Advanced-Lighting/Shadows/Point-Shadows) · [OpenGL 3.3 Core §2.12、§4.4.2、§4.4.7](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) · [GLSL 3.30 §8.10](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf) |
| [法线贴图](05_normal_mapping.md)开场砖面、切线空间、复杂物体 · [中文底本 L84](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/05%20Advanced%20Lighting/04%20Normal%20Mapping.md?plain=1#L84) | 原砖面明暗、把 RGB 恢复为有符号法线分量的步骤存在，更正了“法线总朝 +Z”与“转置总等于求逆”。复杂物体更换为 Assimp 导入的仓库箱子。第 48、54 行已有旋转平面、观察错误高光、引入切线基的顺序。可恢复原文提问，保留 UV 退化与镜像修正。 | [英文 Normal Mapping](https://learnopengl.com/Advanced-Lighting/Normal-Mapping) · [GLSL 3.30 §8.4–8.5](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf) · [Assimp 5.4.3 postprocess.h](https://github.com/assimp/assimp/blob/v5.4.3/include/assimp/postprocess.h) |
| [视差贴图](06_parallax_mapping.md)开头思想实验、单次偏移、陡峭／遮蔽 · [中文底本 L47](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/05%20Advanced%20Lighting/05%20Parallax%20Mapping.md?plain=1#L47) | 与真实位移的区别、深度高度取值、按层找到首次穿越并在两层内插都有对应。使用仓库切线空间和方向分量保护是实现适配。第 26–30 行的 A、B 交点和高度骤变的局限保留了原图推理顺序，措辞有改写。 | [英文 Parallax Mapping](https://learnopengl.com/Advanced-Lighting/Parallax-Mapping) · [GLSL 3.30 §8.7](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf) |
| [泛光](08_bloom.md)导语、「提取亮色」「高斯模糊」「把两个纹理混合」 · [中文底本 L51](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/05%20Advanced%20Lighting/07%20Bloom.md?plain=1#L51) | 亮区提取、MRT、交换读写目标和线性合成后再色调映射保留。第一遍以亮区纹理为输入、最后读取真正末遍结果且五个权重实际九次采样的修订成立。第 46 行省去了先画两遍、再引出 MRT 的比较。应说明一次渲染中由片段着色器写出多个颜色值。“一次几何阶段”容易与几何着色器混淆。 | [英文 Bloom](https://learnopengl.com/Advanced-Lighting/Bloom) · [OpenGL 3.3 Core §3.9.2、§4.2.1、§4.4.3](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) |
| [延迟着色](09_deferred_shading.md)导语、G 缓冲、正向叠加、光体积 · [中文底本 L237](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/05%20Advanced%20Lighting/08%20Deferred%20Shading.md?plain=1#L237) | 仍以原多灯图为引，仓库用 32 盏灯、场景深度复制和球形光体积对照。原段用一盏灯影响范围引出二次方程，现已改为显式阈值推导。将 5/256 当教学阈值、限制对 GPU 分支性能的绝对判断有依据。第 160 行已解释小立方体为何会错误地显示在前面，并用模式 5 演示。底本的观察提问可恢复，深度复制步骤已保留。 | [英文 Deferred Shading](https://learnopengl.com/Advanced-Lighting/Deferred-Shading) · [OpenGL 3.3 Core §4.3.2、§4.4](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) |
| [SSAO](10_ssao.md)导语、法向半球、噪声、范围检查与模糊 · [中文底本 L120](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/05%20Advanced%20Lighting/09%20SSAO.md?plain=1#L120) | 保留原图与法向半球、随机旋转的问题顺序。仓库用固定种子、均匀方向及有意偏向中心的径向核，替代底本逐轴采样。只乘环境项与保持观察空间一致成立。第 18、26、128 行已按球核使平墙变暗、半球核、噪声纹理的顺序说明。与底本的差异集中在观察引导被缩短和采样分布改为仓库实现。 | [英文 SSAO](https://learnopengl.com/Advanced-Lighting/SSAO) · [John Chapman SSAO](https://john-chapman-graphics.blogspot.com/2013/01/ssao-tutorial.html) · [GLSL 3.30 §8.4–8.5、§8.7](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf) |
| 已改正文的[高级光照](01_advanced_lighting.md)和[HDR](07_hdr.md) | Blinn 1977 年的方法、半程方向的标准化及同侧半球条件有依据。HDR 恢复摄影曝光例。归一化定点缓冲与浮点附件的范围不同，传统显示前色调映射和输出编码是两步。保留原图和实际隧道模式。 | [Blinn 论文](https://www.microsoft.com/en-us/research/publication/models-of-light-reflection-for-computer-synthesized-pictures/) · [英文 Advanced Lighting](https://learnopengl.com/Advanced-Lighting/Advanced-Lighting) · [英文 HDR](https://learnopengl.com/Advanced-Lighting/HDR) · [OpenGL 3.3 Core §4.1.8、§4.4](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) |

### 中文站正文复核

本轮逐篇用 `606ca0218cd7d3546b3946405aea346a2b3f0c8c` 对照仓库旧稿。10 篇正文的来源栏均指向各自的中文站页面，页面与发布仓库 `LearnOpenGL-CN/learnopengl-cn.github.io` 的 `master` 分支提交 `31958b28800aa5236c0283f82bffd52b9abead39` 对应。中文 Markdown 源文件路径仍见下方小节映射。[发布快照](https://github.com/LearnOpenGL-CN/learnopengl-cn.github.io/tree/31958b28800aa5236c0283f82bffd52b9abead39/05%20Advanced%20Lighting)

历次差异主要在窗口与构建说明。本轮《高级光照》补回从冯氏高光问题引出半程向量的过程。《HDR》补回同一场景的两档摄影曝光对照，再引出线性光照保留和色调映射。其余篇沿用已经核校的 sRGB、阴影、视差和延迟光照说明。中文站部分篇章的旧译者提示与技术修订见原覆盖条目。

保留原有源码摘录、图示与示例操作。本轮做静态验收，构建与视觉记录来自此前批次。

### 窗口交互复验（第 11 批前）

10 个目标直接启动，按空格由模式 0 循环切换。MinGW GCC Debug 构建通过，临时隐藏窗口使用按下、保持和释放状态，运行 63 个案例并检查渲染输出与 OpenGL 错误。以下有限帧和截图记录来自此前版本。本轮未逐帧目视复查所有画面，也未覆盖其他工具链与显卡。

### 2026-10-23 错误报告回归

本轮修复 GLAD 调试回调消费错误后的退出码漏报，并在帧末及 `run()` 返回后重新合并错误标记；保留非调试生成器的 `glGetError` 检查。MinGW GCC Debug / GTX 1660 重新构建通过，63 个模式各运行 3 帧，退出、日志与 PPM 完整检查通过；另有 40 项对照及真实 GL 错误注入全部通过。这些是本地验证记录，不新增仓库 QA 入口。本轮未重新目视验收全部输出，未重复旧专项数值检查，也不扩大原内容验收范围。

### 验收范围（第 11 批前）

- 内容：保留各级标题的相对层级、正文案例、推导、公式、提示及附加资源；代码适配不反过来限制正文范围。非标题项目另行列出，只有标题映射不代表内容验收。
- 实现：10 个独立 C++23/OpenGL 3.3 目标，63 个模式，MinGW GCC Debug 配置/构建通过；GTX 1660 每模式运行 3 帧并保存末帧，shader/链接、必需 uniform、资源、FBO 和帧内 GL 错误均纳入失败处理。
- 资源：94 个不同上游教学图片文件，正文共 96 次引用；9 个实际材质图片均按固定提交校验 Git blob SHA。教程另保存本仓库截图，来源与上游图分开。
- 一致性：所有 C++/GLSL 摘录逐字匹配各篇标注 main.cpp；本地链接、锚点、图片、GFM、全景图、回顾与下一节链单独检查。
- 已验证的等价路径：点阴影分层与六遍图像一致；固定平面法线的世界/切线光照图像一致；半径全屏与球体累加存在小量浮点/球体离散差异，未据此声称完全逐像素一致。
- 未验证：其他 preset/显卡的实际运行、完整键鼠与最小化/高 DPI/缩放交互、GPU 性能基准、跨显示设备色彩管理。自动曝光、时间滤波、级联阴影和 tile-based 等上游扩展不冒称已实现。

### 数值与失败路径旁证（历史记录）

以下使用相同源码的隔离副本插入诊断或故障，正式示例不增加测试专用运行参数：

| 检查 | 条件与结果 |
| --- | --- |
| 必需 uniform | 将 SSAO 初始化查询名称 radius 改为 missing_radius：打印缺失名称，退出码 1，未继续绘制。 |
| 窗口尺寸变化 | Gamma 硬件编码、泛光、SSAO 三个隔离程序在第一帧后调用 GLFW 改为 640×360；第三帧截图均为 640×360，无 stderr 或 GL 错误。 |
| HDR 浮点范围 | 第一次隧道绘制后，以 GL_RGBA/GL_FLOAT 从 HDR 附件读回；全部数值有限，最大值约 18.3594，确认中间存储未钳在 1。 |
| AO 范围 | 模糊前以 GL_RED/GL_FLOAT 读回 R16F；全部值有限且位于 [0,1]，当前场景约为 0.395752–1。 |
| 旧版命令行失败 | 每个程序分别拒绝 --frames 0、--mode -1、缺少 --frames 的 --capture，共 30 次预期非零退出检查。 |
| 范围错误可观察性 | 阴影模式 4/10 使用同一正交范围与视角；图像差异确认遗漏远平面检查会产生伪阴影，不只存在两个编号。 |

这些是本机集成检查，不是性能基准，也不取代其他分辨率、显示系统与完整交互验证。隔离程序从其临时工作目录运行，资源仍由编译期资源根解析。

## 逐小节映射

以下使用当前窗口页码。「已分批复核」指第 11–15 批中对应篇目的核对范围。运行结果及未验证项见各批记录。

### 01_advanced_lighting

底本路径：`docs/05 Advanced Lighting/01 Advanced Lighting.md`。实际源码：[main.cpp](../../apps/05_advanced_lighting/01_advanced_lighting/main.cpp)。完整对照表见[本仓库示例](01_advanced_lighting.md#本仓库示例)。

| 上游标题及级别 | 本地小节 | 案例/源码与页码 | 图片/公式/提示 | 状态 |
| --- | --- | --- | --- | --- |
| # 高级光照 | [高级光照](01_advanced_lighting.md#高级光照)（H1） | `01_advanced_lighting` 第 1–4 页 · 地板和木箱 | 高光边界、两个夹角示意图 | 已分批复核 |
| ## Blinn-Phong | [Blinn-Phong](01_advanced_lighting.md#blinn-phong)（H2） | `01_advanced_lighting` 第 1–4 页 · 左 Phong、右 Blinn-Phong | 半程向量图、公式与两组比较图 | 已分批复核 |

非标题核验：Phong 低指数截断和 N·L/R·V 区别；半程向量的定义与零向量/同半球前提；两组比较图；指数 2–4 倍是经验起点；原 B 键适配为左右对照与空格翻页。

本仓库补充：开篇职责边界、全景图、常见误解、进阶块、源码/对照表和整体回顾；它们不替代任何上游小节。

### 02_gamma_correction

底本路径：`docs/05 Advanced Lighting/02 Gamma Correction.md`。实际源码：[main.cpp](../../apps/05_advanced_lighting/02_gamma_correction/main.cpp)。完整对照表见[本仓库示例](02_gamma_correction.md#本仓库示例)。

| 上游标题及级别 | 本地小节 | 案例/源码与页码 | 图片/公式/提示 | 状态 |
| --- | --- | --- | --- | --- |
| # Gamma校正 | [Gamma 校正](02_gamma_correction.md#gamma-校正)（H1） | `02_gamma_correction` 第 1 页 · 未校正与校正 | 灰阶、响应曲线、场景比较及译注 | 已分批复核 |
| ## Gamma校正 | [Gamma 校正](02_gamma_correction.md#gamma-校正-1)（H2） | `02_gamma_correction` 第 4–5 页 · 输出编码与重复编码 | 暗红色逆变换、分段公式与提示 | 已分批复核 |
| ### sRGB纹理 | [sRGB 纹理](02_gamma_correction.md#srgb-纹理)（H3） | `02_gamma_correction` 第 2–3 页 · 遗漏解码、手动与硬件解码 | 过亮纹理图，内外格式与 alpha | 已分批复核 |
| ## 衰减 | [衰减](02_gamma_correction.md#衰减)（H2） | `02_gamma_correction` 第 6 页 · 一次反比与平方反比 | 衰减图与幂响应推导、经验公式提示 | 已分批复核 |
| ## 附加资源 | [附加资源](02_gamma_correction.md#附加资源)（H2） | `02_gamma_correction` 阅读 | 原文四项链接及用途 | 已分批复核 |

非标题核验：CRT 幂响应与感知/物理量区别；0.5/0.218/0.73 数值推导；sRGB 分段公式与 2.2 近似区别；硬件/手动输出路径和只编码一次；默认窗口能力不保证，改用明确 sRGB 附件；输入颜色解码、alpha 保持不变、参数贴图线性；两种衰减及经验方程。

本仓库补充：开篇职责边界、全景图、常见误解、进阶块、源码/对照表和整体回顾；它们不替代任何上游小节。

### 03_shadow_mapping

底本路径：`docs/05 Advanced Lighting/03 Shadows/01 Shadow Mapping.md`。实际源码：[main.cpp](../../apps/05_advanced_lighting/03_shadow_mapping/main.cpp)。完整对照表见[本仓库示例](03_shadow_mapping.md#本仓库示例)。

| 上游标题及级别 | 本地小节 | 案例/源码与页码 | 图片/公式/提示 | 状态 |
| --- | --- | --- | --- | --- |
| # 阴影映射 | [阴影映射](03_shadow_mapping.md#阴影映射)（H1） | `03_shadow_mapping` 第 1 页 | 有无阴影、悬空箱子、全向与级联扩展 | 已分批复核 |
| ## 阴影映射 | [阴影映射](03_shadow_mapping.md#阴影映射-1)（H2） | `03_shadow_mapping` 第 2 页 | 射线、坐标图、T = PV、P 与 C 的 0.9 / 0.4 | 已分批复核 |
| ## 深度贴图 | [深度贴图](03_shadow_mapping.md#深度贴图)（H2） | `03_shadow_mapping` 第 2 页 | 1024²、纯深度 FBO、附件与视口 | 已分批复核 |
| ### 光源空间的变换 | [光源空间的变换](03_shadow_mapping.md#光源空间的变换)（H3） | `03_shadow_mapping` 第 6、7、9–11 页 | 正交范围与透视视野、虚拟位置、观察矩阵 | 已分批复核 |
| ### 渲染至深度贴图 | [渲染至深度贴图](03_shadow_mapping.md#渲染至深度贴图)（H3） | `03_shadow_mapping` 第 2 页左侧 | 空片段程序、最近深度图、四边形 | 已分批复核 |
| ## 渲染阴影 | [渲染阴影](03_shadow_mapping.md#渲染阴影)（H2） | `03_shadow_mapping` 第 2 页右侧、第 3 页左侧 | 阴影图、除 w、映射到 [0,1]、直接光 | 已分批复核 |
| ## 改进阴影映射 | [改进阴影映射](03_shadow_mapping.md#改进阴影映射)（H2） | `03_shadow_mapping` 第 3–7 页 | 区分偏移和覆盖范围 | 已分批复核 |
| ### 阴影失真 | [阴影失真](03_shadow_mapping.md#阴影失真)（H3） | `03_shadow_mapping` 第 3 页 | 条纹、阶梯示意、偏移示意、修正结果与点积 | 已分批复核 |
| ### 阴影悬浮 | [阴影悬浮](03_shadow_mapping.md#阴影悬浮)（H3） | `03_shadow_mapping` 第 4、5 页 | 悬浮图、Peter Pan 译注、正面剔除图与单面例外 | 已分批复核 |
| ### 过采样 | [过采样](03_shadow_mapping.md#过采样)（H3） | `03_shadow_mapping` 第 6、7 页 | 视锥外、边界钳制、远平面修正三张图 | 已分批复核 |
| ## PCF | [PCF](03_shadow_mapping.md#pcf)（H2） | `03_shadow_mapping` 第 8 页 | 锯齿放大图、3×3 比较取平均、过滤结果 | 已分批复核 |
| ### 正交投影 vs 透视投影 | [正交投影 vs 透视投影](03_shadow_mapping.md#正交投影-vs-透视投影)（H3） | `03_shadow_mapping` 第 9–11 页 | 投影示意、轴向深度恢复公式与两种阴影 | 已分批复核 |
| ## 附加资源 | [附加资源](03_shadow_mapping.md#附加资源)（H2） | `03_shadow_mapping` 第 1–11 页 | 正文参考、三份分步源码及五项附加资源 | 已分批复核 |

非标题核验：光源虚拟位置与方向；两遍一致模型矩阵和视口；纯深度 FBO 读写设置/完整性；正交/透视矩阵；显式除 W 与 XY/Z 映射、域外坐标仍域外；只衰减直接光；自遮挡/角度偏移/过大偏移/闭合体正面剔除；单面地板例外；Peter Pan 译注；重复环绕、边界值1、远平面检查三个阶段；3×3比较后平均；ivec2 类型纠正与透视诊断线性化。

本仓库补充：开篇职责边界、全景图、常见误解、进阶块、源码/对照表和整体回顾；它们不替代任何上游小节。

### 04_point_shadows

底本路径：`docs/05 Advanced Lighting/03 Shadows/02 Point Shadows.md`。实际源码：[main.cpp](../../apps/05_advanced_lighting/04_point_shadows/main.cpp)。完整对照表见[本仓库示例](04_point_shadows.md#本仓库示例)。

| 上游标题及级别 | 本地小节 | 案例/源码与页码 | 图片/公式/提示 | 状态 |
| --- | --- | --- | --- | --- |
| # 点光源阴影 | [点光源阴影](04_point_shadows.md#点光源阴影)（H1） | `04_point_shadows` 第 1 页 | 旧译提示、全向示意图、有限范围 | 已分批复核 |
| ## 生成深度立方体贴图 | [生成深度立方体贴图](04_point_shadows.md#生成深度立方体贴图)（H2） | `04_point_shadows` 第 6 页 | 六次逐面绑定与整级附件、两遍渲染 | 已分批复核 |
| ### 光空间的变换 | [光空间的变换](04_point_shadows.md#光空间的变换)（H3） | `04_point_shadows` 第 6 页 | 六组观察方向和 up、90°、宽高比 1 | 已分批复核 |
| ### 深度着色器 | [深度着色器](04_point_shadows.md#深度着色器)（H3） | `04_point_shadows` 第 6 页 | 三阶段、逐顶点赋值、径向距离除以 far | 已分批复核 |
| ## 万向阴影贴图 | [全向阴影贴图](04_point_shadows.md#全向阴影贴图)（H2） | `04_point_shadows` 第 1 页 | 房间反向法线、方向取样、乘 far、硬阴影图 | 已分批复核 |
| ### 显示立方体贴图深度缓冲 | [显示立方体贴图深度缓冲](04_point_shadows.md#显示立方体贴图深度缓冲)（H3） | `04_point_shadows` 第 2 页 | 深度灰度图、最近距离与当前距离 | 已分批复核 |
| ## PCF | [PCF](04_point_shadows.md#pcf)（H2） | `04_point_shadows` 第 3–6 页 | 两张过滤图、4³ 和 20 方向、半径公式、性能提示 | 已分批复核 |
| ## 附加资源 | [附加资源](04_point_shadows.md#附加资源)（H2） | `04_point_shadows` 第 1–6 页 | 示例与着色器链接、三项附加资源 | 已分批复核 |

非标题核验：六遍与分层附件都实际运行；六个90°视域和各面 up；gl_Layer 与其他输出每次 EmitVertex 前赋值；单个三角形输入/18顶点输出；径向距离写 gl_FragDepth、乘 far 恢复；房间内部反向法线；方向采样不要求归一化；64次与20方向过滤/视距半径；性能必须测量的原提示。

本仓库补充：开篇职责边界、全景图、常见误解、进阶块、源码/对照表和整体回顾；它们不替代任何上游小节。

### 05_normal_mapping

底本路径：`docs/05 Advanced Lighting/04 Normal Mapping.md`。实际源码：[main.cpp](../../apps/05_advanced_lighting/05_normal_mapping/main.cpp)。完整对照表见[本仓库示例](05_normal_mapping.md#本仓库示例)。

| 上游标题及级别 | 本地小节 | 案例/源码与页码 | 图片/公式/提示 | 状态 |
| --- | --- | --- | --- | --- |
| # 法线贴图 | [法线贴图](05_normal_mapping.md#法线贴图)（H1） | `05_normal_mapping` 第 1 页 | 平面、微表面与对照图，几何法线和光照方向 | 已分批复核 |
| ## 法线贴图 | [法线贴图](05_normal_mapping.md#法线贴图-1)（H2） | `05_normal_mapping` 第 1–2 页 | RGB 编解码、蓝色、图像行序译注、移动光源、地面错误与法线方向 | 第 44 批核对并本地化两张砖墙贴图 |
| ## 切线空间 | [切线空间](05_normal_mapping.md#切线空间)（H2） | `05_normal_mapping` 第 2 页 | 局部基与边示意图，两条边、分量展开、矩阵求逆和译注 | 已分批复核 |
| ### 手工计算切线和副切线 | [手工计算切线和副切线](05_normal_mapping.md#手工计算切线和副切线)（H3） | `05_normal_mapping` 第 1–4 页 | 两组三角形逐个求解，单位 T、B、N 示意 | 已分批复核 |
| ### 切线空间法线贴图 | [切线空间法线贴图](05_normal_mapping.md#切线空间法线贴图)（H3） | `05_normal_mapping` 第 2–4 页 | 五项属性、手性提示、两种变换、旋转后的效果图 | 已分批复核 |
| ### 复杂物体 | [复杂物体](05_normal_mapping.md#复杂物体)（H3） | `05_normal_mapping` 第 5 页 | Assimp 切线与材质、模型对照和高低模对比 | 第 44 批补测逐面 UV 行列式、镜像布局和材质缺图 |
| ## 最后一件事 | [最后一件事](05_normal_mapping.md#最后一件事)（H2） | `05_normal_mapping` 第 2–5 页 | 共享顶点、Gram-Schmidt 正交化与副切线重建 | 已分批复核 |
| ## 附加资源 | [附加资源](05_normal_mapping.md#附加资源)（H2） | `05_normal_mapping` 第 1–5 页 | 原贴图与源码链接、四项附加资源 | 已分批复核 |

非标题核验：几何法线与逐片段法线、轮廓限制；RGB 编解码、蓝色含义与线性格式；图像翻转和绿色符号的区别；旋转平面的错误对照；两边/UV差方程、矩阵逆与行列式推导；双三角形手算；两种光照空间；正交逆=转置的前提；T 与 N 的不同变换；叉积顺序/手性；Assimp 切线与材质读取、OBJ HEIGHT 限定语义；复杂模型案例；Gram-Schmidt 与烘焙基约定。

本仓库补充：开篇职责边界、全景图、常见误解、进阶块、源码/对照表和整体回顾；它们不替代任何上游小节。

### 06_parallax_mapping

底本路径：`docs/05 Advanced Lighting/05 Parallax Mapping.md`。实际源码：[main.cpp](../../apps/05_advanced_lighting/06_parallax_mapping/main.cpp)。完整对照表见[本仓库示例](06_parallax_mapping.md#本仓库示例)。

| 上游标题及级别 | 本地小节 | 案例/源码与页码 | 图片/公式/提示 | 状态 |
| --- | --- | --- | --- | --- |
| # 视差贴图 | [视差贴图](06_parallax_mapping.md#视差贴图)（H1） | `06_parallax_mapping` 第 1 页 | 高度图、两三角形效果、A/B 交点、缩放与单次估计偏差图 | 已分批复核 |
| ## 视差贴图 | [视差贴图](06_parallax_mapping.md#视差贴图-1)（H2） | `06_parallax_mapping` 第 1–3 页 | 深度反相、基本公式、限制偏移、越界修正和陡坡失真 | 已分批复核 |
| ## 陡峭视差映射 | [陡峭视差映射](06_parallax_mapping.md#陡峭视差映射)（H2） | `06_parallax_mapping` 第 4–6 页 | 逐层比较图、玩具箱、层数随视角变化、阶梯图和细化方法 | 已分批复核 |
| ## 视差遮蔽映射 | [视差遮蔽映射](06_parallax_mapping.md#视差遮蔽映射)（H2） | `06_parallax_mapping` 第 5–6 页 | 穿越前后两层的插值示意、权重推导与结果图 | 已分批复核 |
| ## 附加资源 | [附加资源](06_parallax_mapping.md#附加资源)（H2） | `06_parallax_mapping` 第 1–6 页 | 原示例与着色器链接、两项附加资源 | 已分批复核 |

非标题核验：几何位移和 UV 视差区别；A/B交点、单次高度估计、错误 P 图、切线空间；高度/深度只反相一次；基本偏移、Z除法和偏移限制；统一UV采样三张图；越界 discard 的平面适用范围；逐层搜索和0.4/0.73、0.6/0.37比较符号；视角自适应层数、玩具箱三图；阶梯伪影、relief扩展、POM两层权重；轮廓/自阴影未自动实现。

本仓库补充：开篇职责边界、全景图、常见误解、进阶块、源码/对照表和整体回顾；它们不替代任何上游小节。

### 07_hdr

底本路径：`docs/05 Advanced Lighting/06 HDR.md`。实际源码：[main.cpp](../../apps/05_advanced_lighting/07_hdr/main.cpp)。完整对照表见[本仓库示例](07_hdr.md#本仓库示例)。

| 上游标题及级别 | 本地小节 | 案例/源码与页码 | 图片/公式/提示 | 状态 |
| --- | --- | --- | --- | --- |
| # HDR | [HDR](07_hdr.md#hdr)（H1） | `07_hdr` 第 1 页 | 截断与摄影曝光图、译注、人眼适应、LDR 和相对光强 | 已分批复核 |
| ## 浮点帧缓冲 | [浮点帧缓冲](07_hdr.md#浮点帧缓冲)（H2） | `07_hdr` 第 1–2 页 | 浮点格式、四光源隧道、直通图与 P 键对照 | 已分批复核 |
| ## 色调映射 | [色调映射](07_hdr.md#色调映射)（H2） | `07_hdr` 第 2–5 页 | Reinhard 与指数公式、木纹对照和三档曝光图 | 已分批复核 |
| ### HDR拓展 | [HDR 扩展](07_hdr.md#hdr-扩展)（H3） | `07_hdr` 第 4–5 页 | 手动曝光，自动曝光和人眼适应仅作概念扩展 | 已分批复核 |
| ## 附加资源 | [附加资源](07_hdr.md#附加资源)（H2） | `07_hdr` 第 1–5 页 | 原案例、顶点和片段着色器链接，两项附加资源 | 已分批复核 |

非标题核验：定点截断与降低灯光的区别；摄影曝光/人眼适应类比；SDR输出路径不代表所有显示器；浮点内部格式与上传类型；16/32位分量容量与有限范围；隧道/四光源/远端强光；直通截断、Reinhard与曝光公式及三组曝光；色调映射是有损；自动曝光只作原文扩展。

本仓库补充：开篇职责边界、全景图、常见误解、进阶块、源码/对照表和整体回顾；它们不替代任何上游小节。

### 08_bloom

底本路径：`docs/05 Advanced Lighting/07 Bloom.md`。实际源码：[main.cpp](../../apps/05_advanced_lighting/08_bloom/main.cpp)。完整对照表见[本仓库示例](08_bloom.md#本仓库示例)。

| 上游标题及级别 | 本地小节 | 案例/源码与页码 | 图片/公式/提示 | 状态 |
| --- | --- | --- | --- | --- |
| # 泛光 | [泛光](08_bloom.md#泛光)（H1） | `08_bloom` 第 1 页 | 白纸译注、Epic Games 对照图、四步图和流程总图 | 已分批复核 |
| ## 提取亮色 | [提取亮色](08_bloom.md#提取亮色)（H2） | `08_bloom` 第 2 页 | 双附件图、输出位置、亮度点积、发光物体与地板 | 已分批复核 |
| ## 高斯模糊 | [高斯模糊](08_bloom.md#高斯模糊)（H2） | `08_bloom` 第 3–4 页 | 钟形曲线、两步图、模糊结果图、九次采样与交替读写 | 已分批复核 |
| ## 把两个纹理混合 | [把两个纹理混合](08_bloom.md#把两个纹理混合)（H2） | `08_bloom` 第 1、5 页 | 合成图、相加次序、曝光对照和模糊改进方向 | 已分批复核 |
| ## 附加资源 | [附加资源](08_bloom.md#附加资源)（H2） | `08_bloom` 第 1–5 页 | 原示例和三项附加阅读 | 已分批复核 |

非标题核验：HDR和泛光独立；原场景→提取→模糊→合成四步图片；MRT location/附件/glDrawBuffers 对应；亮区清零、线性亮度阈值、发光标记同样提取；高斯和均值区别；可分离 K²→2K；中心+双侧四次共9采样；ping-pong首源、最后目标及十遍=五组；禁止读写反馈；先合成再映射；原有优化阅读保留为扩展。

本仓库补充：开篇职责边界、全景图、常见误解、进阶块、源码/对照表和整体回顾；它们不替代任何上游小节。

### 09_deferred_shading

底本路径：`docs/05 Advanced Lighting/08 Deferred Shading.md`。实际源码：[main.cpp](../../apps/05_advanced_lighting/09_deferred_shading/main.cpp)。完整对照表见[本仓库示例](09_deferred_shading.md#本仓库示例)。

| 上游标题及级别 | 本地小节 | 案例/源码与页码 | 图片/公式/提示 | 状态 |
| --- | --- | --- | --- | --- |
| # 延迟着色法 | [延迟着色法](09_deferred_shading.md#延迟着色法)（H1） | `09_deferred_shading` 第 1 页 | 1874 灯示意、G 缓冲与流程图、过绘和显存开销 | 已分批复核 |
| ## G缓冲 | [G 缓冲](09_deferred_shading.md#g-缓冲)（H2） | `09_deferred_shading` 第 2–3 页 | 六项输入、两遍伪代码、三张附件与深度、坐标空间提示和模型示意 | 已分批复核 |
| ## 延迟光照处理阶段 | [延迟光照处理阶段](09_deferred_shading.md#延迟光照处理阶段)（H2） | `09_deferred_shading` 第 1、4 页 | 三纹理、32 灯和 Blinn-Phong、单层混合限制 | 已分批复核 |
| ## 结合延迟渲染与正向渲染 | [结合延迟渲染与正向渲染](09_deferred_shading.md#结合延迟渲染与正向渲染)（H2） | `09_deferred_shading` 第 4–5 页 | 正向标记、不复制与复制几何深度两图、D24S8 约束 | 已分批复核 |
| ## 更多的光源 | [更多的光源](09_deferred_shading.md#更多的光源)（H2） | `09_deferred_shading` 第 6–8 页 | 衰减与影响范围 | 已分批复核 |
| ### 计算一个光源的体积或半径 | [计算一个光源的体积或半径](09_deferred_shading.md#计算一个光源的体积或半径)（H3） | `09_deferred_shading` 第 6 页 | 非零阈值提示、移项和二次方程正根、按距离跳过 | 已分批复核 |
| ### 真正使用光体积 | [真正使用光体积](09_deferred_shading.md#真正使用光体积)（H3） | `09_deferred_shading` 第 7–8 页 | 球体示意、投影与球内表面、逐灯相加、相机入球与扩展 | 已分批复核 |
| ## 延迟渲染 vs 正向渲染 | [延迟渲染 vs 正向渲染](09_deferred_shading.md#延迟渲染-vs-正向渲染)（H2） | `09_deferred_shading` 第 1–8 页 | 过绘与带宽、透明和 MSAA、法线贴图与视差贴图接入 | 已分批复核 |
| ## 附加资源 | [附加资源](09_deferred_shading.md#附加资源)（H2） | `09_deferred_shading` 第 1–8 页 | 三组演示源码、着色器和两项阅读 | 已分批复核 |

非标题核验：正向过绘成本与提前测试限定；1874灯为上游图片、当前32灯；G缓冲所需数据/空间/格式/材质打包/有效性；一个导入模型绘制九次与诊断图；全屏照明输入来源；不复制/复制深度两种正向标记路径；同D24S8目标保证兼容；衰减阈值非零、移项和求根步骤；5/256为教学阈值；半径分支不是必然无效；实际球体/背面/加法/相机入球策略；复杂度纠正；deferred lighting与tile-based扩展；MSAA与透明限制的非绝对化解释；法线/视差接入几何遍的步骤。

本仓库补充：开篇职责边界、全景图、常见误解、进阶块、源码/对照表和整体回顾；它们不替代任何上游小节。

### 10_ssao

底本路径：`docs/05 Advanced Lighting/09 SSAO.md`。实际源码：[main.cpp](../../apps/05_advanced_lighting/10_ssao/main.cpp)。完整对照表见[本仓库示例](10_ssao.md#本仓库示例)。

| 上游标题及级别 | 本地小节 | 案例/源码与页码 | 图片/公式/提示 | 状态 |
| --- | --- | --- | --- | --- |
| # SSAO | [SSAO](10_ssao.md#ssao)（H1） | `10_ssao` 第 1 页 | 褶皱、球核、条带与噪声、灰墙、半球示意 | 已分批复核 |
| ## 样本缓冲 | [样本缓冲](10_ssao.md#样本缓冲)（H2） | `10_ssao` 第 2 页 | 流程图、前置提示、深度公式、观察空间、重建位置提示 | 已分批复核 |
| ## 法向半球 | [法向半球](10_ssao.md#法向半球)（H2） | `10_ssao` 第 3 页 | 半球图和权重图、64 个样本、平方插值和 K 键取子集 | 已分批复核 |
| ## 随机核心转动 | [随机核心转动](10_ssao.md#随机核心转动)（H2） | `10_ssao` 第 3 页 | 固定方向和旋转对照、4×4 噪声纹理及重复寻址 | 已分批复核 |
| ## SSAO着色器 | [SSAO 着色器](10_ssao.md#ssao-着色器)（H2） | `10_ssao` 第 3–5 页 | TBN、投影、深度比较、偏移、范围图、平滑曲线与原始 AO 图 | 已分批复核 |
| ## 环境遮蔽模糊 | [环境遮蔽模糊](10_ssao.md#环境遮蔽模糊)（H2） | `10_ssao` 第 5 页 | 单通道目标、16 个纹素均值、模糊后图 | 已分批复核 |
| ## 应用环境遮蔽 | [应用环境遮蔽](10_ssao.md#应用环境遮蔽)（H2） | `10_ssao` 第 1、6–7 页 | 淡蓝点光、仅调环境项、最终图、采样数与半径、平方 | 已分批复核 |
| ## 附加资源 | [附加资源](10_ssao.md#附加资源)（H2） | `10_ssao` 第 1–7 页 | 演示源码、四对着色器及三项附加阅读 | 已分批复核 |

非标题核验：环境项近似与入射遮蔽；球形核压灰/条带/噪声、改用法向半球；观察空间位置/法线/光源和正负深度区别；线性深度公式、RGBA16F和重建位置扩展；64核的方向与径向权重、lerp；4×4噪声与动态 noiseScale；Gram-Schmidt备用方向；投影/除W/出界/背景策略；负Z比较和bias；smoothstep软距离权重而非硬截断；1减遮挡归一化；R16F原AO与16采样模糊；只调制环境项；真实导入场景；核/半径/噪声/强度参数；可见度平方与屏幕信息局限。

本仓库补充：开篇职责边界、全景图、常见误解、进阶块、源码/对照表和整体回顾；它们不替代任何上游小节。

## 分批技术修订汇总

- Blinn-Phong：限定同半球及半程零向量前提，高光指数倍率为经验；不把经验模型表述为物理保证。
- 颜色：sRGB 是分段曲线，2.2 仅近似；区分输入解码、输出编码与参数贴图，使用明确 sRGB 附件验证硬件路径。
- 阴影：纯深度 FBO 可以完整；坐标映射不等于裁剪；PCF 平均比较结果，textureSize 返回整数向量；正面剔除有适用范围。
- 点阴影：每次 EmitVertex 前重新设置 gl_Layer 和其他输出；64次三维采样数量与径向距离度量明确。
- 切线：T 用线性变换、N 用逆转置；cross(N,T) 配合手性；transpose 等于 inverse 需要正交基。
- 视差：UV 位移不等于顶点位移，明确高度/深度及搜索方向；插值保护分母，保留掠射和轮廓限制。
- HDR/泛光：浮点有限范围，色调映射有损；九采样核与十遍/五组分离模糊的计数纠正；初始输入必须为亮区而非空目标。
- 延迟：不宣称分支优化必然无效或 MSAA 不可能；球体策略与复杂度限制写明，深度复制选同格式目标。
- SSAO：统一观察空间和深度符号，smoothstep 是软范围权重，只调制环境项，明确屏幕空间缺失信息。

上游标题条目合计：68。标题存在、编译成功和截图存在是独立检查，不能相互替代。
