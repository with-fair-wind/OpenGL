# 第 07 章实战 · 覆盖与验证记录

## 当前进度

第 22 批（`22106f8`）完成中文底本盘点。第 23 批（[`6729c16`](https://github.com/with-fair-wind/OpenGL/commit/6729c162dc30f0828d983db96f5710b7d815f745)）新增[《调试》](01_debugging.md)与 [`07_in_practice__01_debugging`](../../apps/07_in_practice/01_debugging/main.cpp)，共 3 页，其中 1 页左右对照。第 24 批（[`6f9ae9d`](https://github.com/with-fair-wind/OpenGL/commit/6f9ae9d159c009049df8c878d5aeb6ec439fa1ca)）新增[《文本渲染》](02_text_rendering.md)与 [`07_in_practice__02_text_rendering`](../../apps/07_in_practice/02_text_rendering/main.cpp)，也有 3 页，其中 1 页左右对照。

第 25 批（[`466ef51`](https://github.com/with-fair-wind/OpenGL/commit/466ef512a66b7a4ad6bf3a7109725d2ab75df957)）新增[《Breakout》](03_breakout.md)和[《准备工作》](04_setting_up.md)。前者是系列引言，后者有一个独立目标、两页单幅画面。第 26 批（[`11b803c`](https://github.com/with-fair-wind/OpenGL/commit/11b803ceda5ddc1f0c54891b97491f29c91354e2)）新增[《渲染精灵》](05_rendering_sprites.md)和一个独立目标，共 3 页，后两页左右对照。

第 27 批（[`0dcb306`](https://github.com/with-fair-wind/OpenGL/commit/0dcb306b3018b5c72c6ae78eccd0253ec0601b62)）新增[《关卡》](06_levels.md)和 [`07_in_practice__06_levels`](../../apps/07_in_practice/06_levels/main.cpp)，共 5 页单幅画面。第 28 批（[`37b9ecd`](https://github.com/with-fair-wind/OpenGL/commit/37b9ecd459d0f567c1c62174ee4c4afc74ba0b09)）新增[《球》](07_ball.md)和 [`07_in_practice__07_ball`](../../apps/07_in_practice/07_ball/main.cpp)，四份布局均为单幅画面。

第 29 批（[`6cb2a64`](https://github.com/with-fair-wind/OpenGL/commit/6cb2a64d3b7f746ede44acca2fb9b8c8645f6ae5)）新增[《碰撞检测》](08_collision_detection.md)和 [`07_in_practice__08_collision_detection`](../../apps/07_in_practice/08_collision_detection/main.cpp)。4 份运动布局、3 幅砖角特写各有一组左右对照。

第 30 批（[`e59abde`](https://github.com/with-fair-wind/OpenGL/commit/e59abde2131071d85e3a5127294a93eeaddecc4b)）新增[《碰撞处理》](09_collision_resolution.md)和 [`07_in_practice__09_collision_resolution`](../../apps/07_in_practice/09_collision_resolution/main.cpp)。完整模式与仅处理砖块的模式为单幅画面，粘板对照计 1 页。

第 31 批（[`81189bb`](https://github.com/with-fair-wind/OpenGL/commit/81189bb6c38b691451316c9d2fea8b157321defe)）新增[《粒子》](10_particles.md)和 [`07_in_practice__10_particles`](../../apps/07_in_practice/10_particles/main.cpp)。混合切换使用单幅画面。

第 32 批（[`e8f673c`](https://github.com/with-fair-wind/OpenGL/commit/e8f673c63a8b82ee98bda98bd242a6867a26c531)）新增[《后期处理》](11_postprocessing.md)和 [`07_in_practice__11_postprocessing`](../../apps/07_in_practice/11_postprocessing/main.cpp)。三种特效在单幅画面中切换。

第 33 批（[`aa1954d`](https://github.com/with-fair-wind/OpenGL/commit/aa1954d7918d930ddcde78b88d9e7346c5fd2967)）新增[《道具》](12_powerups.md)和 [`07_in_practice__12_powerups`](../../apps/07_in_practice/12_powerups/main.cpp)。随机与指定掉落共用单幅画面。

第 34 批（[`eaf7cde`](https://github.com/with-fair-wind/OpenGL/commit/eaf7cde508e046816a626694b18e53e55baa1567)）新增[《音效》](13_audio.md)和 [`07_in_practice__13_audio`](../../apps/07_in_practice/13_audio/main.cpp)，在单幅场景中演示循环音乐和事件音效。

第 35 批（[`651f786`](https://github.com/with-fair-wind/OpenGL/commit/651f7861e8974bcf918e8cd12c5bdc0e880a4bc4)）新增[《渲染文本》](14_render_text.md)和 [`07_in_practice__14_render_text`](../../apps/07_in_practice/14_render_text/main.cpp)。选关、生命值和胜利提示在同一画布上叠加。

第 36 批（[`86a1352`](https://github.com/with-fair-wind/OpenGL/commit/86a1352b0626344332a4406196072def6aff3026)）新增[《结语》](15_final_thoughts.md)，保留五项自选练习，不新增程序。全章 15 篇现均有正文和小节映射，共 13 个主示例、12 页左右对照。内容与实现仍待分别验收。

## 待验收项

- **[第 47 批全仓回归](../../README.md#第-47-批全仓回归与交付审查)**　13 个正式目标各配置采集 77 个状态，覆盖 12 页左右对照。66 对画面直接一致，飞行、暂停位置和胜利特效共 11 对在统一时钟后匹配。184 段摘录逐字匹配。本次未复测第 46 批的隔离资源异常路径。
- **[第 46 批实战章验收](#第-46-批实战章验收)**　已提交（[`bb745d3`](https://github.com/with-fair-wind/OpenGL/commit/bb745d387ef419ed0d9ee315181dcbaa5f471d78)）。复核 15 篇底本映射和源码摘录，运行 13 个正式窗口，检查全部 12 页左右对照。补测模型图元、文件截断、重载恢复和调试输出。正文译义、教学深度、音效听感和最终显示效果仍待人工确认。
- **[第 39 批全量回归](#第-39-批全量回归)**　已提交（[`a9cfe72`](https://github.com/with-fair-wind/OpenGL/commit/a9cfe72ea14194c4755561a9cce27f7dfb31c813)）。已核对本机两种配置的窗口和选定交互。画面语义和教程内容仍待人工验收。
- **[第 38 批源码与资源复审](#第-38-批源码与资源复审)**　已提交（[`aff1fe8`](https://github.com/with-fair-wind/OpenGL/commit/aff1fe8b04c2b28fd8c8d0ea967cd3cc9b7bf8ed)）。两套 MinGW GCC 配置均构建通过。[本批核对范围](../../README.md#第-38-批源码与资源核对范围)不含整章交互和画面验收。
- **[第 37 批内容复审](#第-37-批内容复审)**　已提交（[`7e6f07a`](https://github.com/with-fair-wind/OpenGL/commit/7e6f07a1496c9d0b53ca296eda92207ab21d902c)）。已核对底本结构、图序与源码摘录。正文、译注和案例适配仍待逐项人工验收。[构建核对](../../README.md#验证范围)覆盖 Debug 和 Release，本批未运行示例。
- **内容**　《调试》已按固定底本核对 15 个标题、4 个重要提示、2 处译注、排错练习、附加资源和 9 张原图。正文中的 20 段 C++ 和 5 段 GLSL 均逐字匹配本例源码，含 1 段故意编译失败的顶点着色器。措辞、技术修订与仓库示例的对应关系待人工审核。未逐一测试历史外链。
- **实现**　《调试》已在 Windows MinGW GCC Debug 与 Release 上运行。普通上下文和无扩展路径另用临时副本模拟。未在仅支持 ARB 或不提供调试输出的实体显卡上复验，未实际运行 RenderDoc、CodeXL 或 Nsight。
- **第 24 批内容**　按固定底本核对 6 个标题、1 个注意块、3 处译注、5 张原图、字形度量表和扩展阅读。第 2 页的错误排版对照是补充。底本没有独立练习，关闭混合是正文案例。正文、纠错及代码适配见[第 24 批记录](#第-24-批文本渲染)。
- **第 24 批实现**　正式目标已在 Windows MinGW GCC Debug 与 Release 验证。失败路径和缓存内部数据另用临时副本检查。未测试其他工具链或显卡。仅支持随附字体的可打印 ASCII 和正行距、256 级灰度的非空位图。复杂文字排版、批量合并绘制及距离场是延伸讨论。
- **第 25 批内容**　已对照两篇的 6 个标题、两组各 6 项的清单、2 个提示、1 处译注、9 个代码查看器链接和 3 张原图。没有独立练习。引言中的目标画面属于系列预告，木箱预览为本仓库补充。措辞和技术修订见[第 25 批记录](#第-25-批二维游戏入门)。
- **第 25 批实现**　已检查 MinGW GCC Debug、Release 正式窗口，另用临时副本验证异常和缓存。未覆盖其他工具链或显卡。《准备工作》中的菜单和胜利状态仅作声明。
- **第 26 批内容**　《渲染精灵》已逐节核对 6 个标题、2 个提示、3 张正文图、1 份纹理和 3 个代码查看器链接。底本没有单列练习或译注。支点和着色对照是补充。原文措辞、技术修订及源码对应关系待人工审核。
- **第 26 批实现**　MinGW GCC Debug 和 Release 正式目标已验证三页、按键、缩放与退出。矩阵读回和失败路径使用临时副本。未验证其他工具链和显卡。
- **第 27 批内容**　核对《关卡》的 3 个标题、1 个原注、三行六列矩阵、4 份关卡数据链接、6 个类文件链接、4 个纹理链接和 5 张原图。没有独立练习、译注或附加资源小节。自制布局、纹理与原例的对应关系和技术修订待人工审核。
- **第 27 批实现**　MinGW GCC Debug、Release 正式目标已验证五页、移除砖块、重读、挡板边界、缩放与退出。异常输入另用临时副本检查。未验证其他显卡和工具链。
- **第 28 批内容**　《球》对照 1 个标题、开头原注和底边提示、6 组代码、2 个源码链接、1 个纹理链接及 1 段视频。底本没有下级标题、独立练习、译注或附加资源小节。措辞、技术修订和示例适配待人工审核。
- **第 28 批实现**　MinGW GCC Debug 和 Release 正式窗口验证贴板、发射、三边反弹、穿砖、底部出界、复位和缩放。精确边界与缺纹理另用临时副本验证。未测试其他工具链或显卡。球与砖块、挡板相互穿过是本节保留的中间效果。
- **第 29 批内容**　核对 1 个 H1、2 个 H2、原注、限制运算提示、5 组 C++ 示例及提示中的标量函数、6 张图和 2 段视频。没有独立练习、译注或附加资源小节。原文措辞、技术修订和本例左右对照待人工审核。
- **第 29 批实现**　MinGW GCC Debug 和 Release 均已验证两种检测、四份布局、三幅特写、暂停、恢复、重置、缩放和退出。另用临时副本检查算法与错误输入。未测其他显卡或工具链。只销毁可破坏砖，碰到砖块或挡板时球继续穿过。
- **第 30 批内容**　按固定底本核对 8 个标题、1 个原注、8 组源码、2 条反弹规则、3 项局限、1 张原图、2 段视频、2 个源码链接和 Box2D 资源。无独立练习或另列译注。原文措辞、修订依据与案例适配待人工审核。
- **第 30 批实现**　已验证 MinGW GCC Debug 和 Release 正式窗口的砖块反弹、挡板接球、粘板对照、底部复位、布局切换、单步和缩放。临时副本另测边界和缺图。沿用离散检测和按轴推出，仍有高速穿透、同时接触和角点选轴局限。未测其他工具链或显卡。
- **第 31 批内容**　按底本顺序核对 1 个 H1、开篇原注、11 组代码、1 张图、1 段视频、1 个纹理链接和 3 个源码链接。没有下级标题、单列练习、译注或附加资源小节。保留结尾自由实验。原文措辞、技术修订和示例适配待人工审核。
- **第 31 批实现**　已验证 MinGW GCC Debug 和 Release 正式窗口的拖尾、混合切换、隐藏与恢复、暂停、单步、失球、复位和缩放。临时副本另测粒子池、时间步、混合状态和失败路径。未测其他工具链或显卡。
- **第 32 批内容**　按固定底本核对 H1、H2、2 个提示、1 处译注、6 步流程、3 项特效、6 组代码、原图、视频及 3 个源码链接。无单列练习或附加资源小节。正文措辞、技术纠错和示例适配待人工审核。
- **第 32 批实现**　已在 Windows MinGW GCC Debug 与 Release 正式窗口核对各特效、叠加、撞击、逐步恢复和窗口缩放。另用临时副本检查多重采样解析、卷积输出、状态及错误路径。未验证其他显卡和工具链。
- **第 33 批内容**　按固定底本核对 1 个 H1、3 个 H2、2 个提示、1 处译注、10 组代码、6 种道具、原图、视频、6 个纹理链接和 5 个源码链接。无单列练习或附加资源小节。措辞、技术修订和示例适配待人工审核。
- **第 33 批实现**　MinGW GCC Debug 与 Release 正式窗口已检查定向掉落、接取与漏接、粘球、穿透、互斥、暂停、单步、失球复位与缩放。另用临时副本核对随机判定、计时、清理、边界和缺文件路径。未测其他工具链和显卡。
- **第 34 批内容**　按固定底本核对 1 个 H1、3 个 H2、原注、重要提示、1 组引擎初始化与循环播放代码、1 张图、5 组音频链接及试听、1 段视频、更新后的源码和 C++ 教程。无公式、单列练习、译注或附加资源小节。措辞、技术修订与播放方案待人工审核。
- **第 34 批实现**　MinGW GCC Debug 与 Release 正式窗口已检查四类事件、试听、操作与缩放。临时副本另测 PCM、声部进度、叠加、续播和失败路径。实际听感、其他工具链及设备尚未验收。原音效示例保留失球即复位的行为。
- **第 35 批内容**　底本含 1 个 H1、3 个 H2、1 个页首原注、16 组代码、4 张图、6 个代码查看器链接和字体链接，无单列练习、译注或附加资源小节。文字、技术修订和案例适配待人工审核。
- **第 35 批实现**　MinGW GCC Debug 和 Release 正式窗口已核对选关、失球、获胜、返回和缩放。画面及失败路径用临时副本检查，详见[渲染文本验证](#渲染文本验证)。尚未覆盖其他工具链和显卡。
- **第 36 批内容**　核对 1 个 H1、2 个 H2、原注、2 处译注、设计模式延伸阅读、实例化链接及五项自选练习。正文措辞与技术补充待人工审核。
- **第 36 批实现**　本篇没有独立程序或上游正文编程案例。核对既有代码和关卡数据，详见[结语验证](#结语验证)。仅在临时副本中试验了跳过重复绑定，正式程序保持原样。未测量性能。

## 第 46 批实战章验收

**内容复核**　15 篇中文底本的 Git 对象与[固定版本](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/tree/331560886468e28f28326429334fc48470f9c27b/docs/06%20In%20Practice)一致。核对 66 项标题的顺序与层级、24 个提示块、43 处底本图片引用和 184 段 C++、GLSL 源码摘录。另有 10 处站外图片链接，未检查站外可用性。[9 个本地视频](../img/07/README.md)中，前 6 个与底本 Git 对象一致，后 3 个与记录的 SHA-256 一致，未播放。本批补充[法线与帧缓冲诊断](01_debugging.md#调试着色器输出)、[着色器文件读取](04_setting_up.md#资源管理)和[关卡重载](06_levels.md#关卡)。

**正式窗口**　Windows、MinGW GCC Debug 和 Release，沿用[第 39 批](../../README.md#第-39-批回归方法与结果)的独立构建目录，启用警告即错误，分别构建 `apps/07_in_practice/all`。每套配置均无参数启动 13 个正式目标，在 728×416 客户区检查交互，另测 779×269、517×383 和恢复至 728×416，最后恢复初始窗口尺寸。全部用 Esc 退出，退出码为 0。仅《调试》按 C 后的预期编译错误写入标准错误。逐页查看 Release 的 12 页左右对照，另查下表中的交互和标题。

| 示例 | 核对结果 |
| --- | --- |
| 01 调试 | D 触发轮询与回调，F 切换高严重性过滤后中等级别的应用消息消失。M 从 core/KHR 切至 ARB，C 报告第 4 行的 `missing_position`，画面继续显示。R 切换正反面，第 2 页右侧能辨认背面法线，第 3 页保留右上角预览。 |
| 02 文本渲染 | 走完图集、基线和双行文本。右侧 `gpq` 的下伸部越过基线。第 3 页按 B 关闭混合，重新进入后恢复。 |
| 04 准备工作、05 渲染精灵 | 从清屏切到木箱，按 D 位移后 R 复位。核对两种旋转支点和着色对照，角度按 15° 递增或递减，在 0° 和 90° 停止，R 恢复 45°。 |
| 06 关卡、07 球 | 遍历 5 页关卡，X 移除一块后切页再返回，砖块状态保留。C 后显示 `Complete`，R 恢复，P 循环切换挡板状态。《球》遍历 4 份布局并检查发射、暂停、复位。 |
| 08 碰撞检测、09 碰撞处理 | 检查 4 份布局和间隙、相切、重叠 3 幅特写。第一关默认发射至出界，矩形和圆检测分别移除 18、14 块。粘板对照先单步再运行至第 60 步，左侧翻转 60 次，右侧修正 1 次。 |
| 10 粒子、11 后期处理 | 暂停后隐藏、恢复拖尾并切换混合。切换晃动、反色倒转和混沌。I 触发第二关撞击并暂停，连续 6 次 N 后 `Hit` 由 6 降到 0，画面恢复清晰。 |
| 12 道具、13 音效、14 渲染文本 | 前两例切换 4 份布局，G 显示六种道具，R 清空。后两例按 M 暂停音乐，7–0 依次显示 `Brick`、`Solid`、`Pickup`、`Paddle`。菜单 S、W 选关从 1 到 4 再回到 1，Enter 开始，K、V 触发胜利，Enter 返回菜单。 |

**动态画面对照**　每套配置用 `PrintWindow` 记录 217 个正式窗口状态，其中 188 对像素一致。其余 29 对涉及持续按键位移、发射至暂停间的步数、道具位置或计时特效。另用 10 个目标的正式对象文件重新链接临时副本，只替换 `glfwGetTime`，以 50 毫秒为单位推进时钟。移动、飞行、暂停、单步、特效和胜利等 55 对画面逐像素一致。两组结果分别统计。

**调试输出**　修订前在前两页每帧绑定默认帧缓冲，调整大小时重复绑定深度渲染缓冲。本机首轮 Debug 日志记录了 4,650 条 `REDUNDANT_FBO` 和 5 条 `REDUNDANT_RBO` 提示，次数随帧数和驱动变化。现在仅在第三页进入离屏绘制时绑定该帧缓冲，分配深度存储后解除渲染缓冲绑定。两套配置复测均未出现这两类提示，19 个状态的画面分别与调整绑定前一致，D 键演示的错误仍可定位。

**隔离资源测试**　用同一份源码另编译《调试》《准备工作》《关卡》，将资源或着色器目录指向临时副本。两套配置各测 13 组输入，结果一致。有效输入可启动并正常退出，拒绝的输入均报告路径并以退出码 1 结束。

| 临时输入 | 结果 |
| --- | --- |
| 背包 OBJ 追加辅助点线，分别放在独立对象和原有对象中 | 修订前分别报缺法线和非三角形。按图元分类后，两种文件的 3 页画面均与正式目标一致。 |
| 纯点、纯线、缺法线三角形 | 前两种报告没有三角形，后一种报告缺少法线。 |
| 顶点源码中插入 NUL、片段源码中插入 Ctrl+Z、空文件、CRLF 且末行无换行 | 修订前前两种只编译了有效前缀。修订后分别定位到第 19 行和第 10 行，空文件在编译前报错，合法 CRLF 文件可加载。第 04–14 篇的 `read_source` 实现一致。 |
| 关卡中插入 Ctrl+Z、NUL、行宽不一、合法 CRLF 矩阵 | 修订前含 Ctrl+Z 的文件被截短后仍可加载。修订后依次报告第 2 行第 2 列、第 1 行第 2 列、第 2 行行宽错误，最后一份加载成功。第 06–14 篇均以二进制模式打开关卡。 |

另在《关卡》运行时按 C 清除普通砖，换入含 Ctrl+Z 的临时文件再按 R。标题显示 `Reload failed`，画面与清除后逐像素一致。恢复文件再按 R，标题回到 `Active`，画面与启动时一致。

**待验收**　未逐项复测全部道具叠加和失球路径，未在其他显卡、工具链或跨 DPI 环境复测。音频只核对状态和事件，听感待确认。底本映射与代码匹配结果不能代替全文译义、推导和画面效果的人工验收。

## 第 39 批全量回归

本章 13 个正式目标在 MinGW GCC Debug 和 Release 下均通过启动、缩放、恢复与 Esc 退出检查。每套配置记录 77 个状态，74 对客户区画面摘要一致。另有 3 对动态画面在临时副本中对齐时间后摘要一致。[构建、采集与对照方法](../../README.md#第-39-批回归方法与结果)

调试与文本渲染各切换 3 页，后者在第 3 页按 B 关闭混合。准备工作与渲染精灵分别走完 2、3 页。关卡遍历 5 份布局，第 1 页用 C 清除普通砖，R 重读。碰撞检测遍历四份布局和三幅砖角特写，碰撞处理进入粘板对照并用 N 单步。上述检查覆盖本章计入总数的 12 页左右对照。

《球》至《渲染文本》均测试发射和暂停。另测粒子暂停时隐藏、恢复拖尾和切换混合，后期处理在反色、混沌、正常之间切换，道具用 G 展示六种掉落并用 R 复位。《音效》和《渲染文本》用 M 暂停音乐，未做听感验收。

首轮误将《道具》的 L 换关操作用于《渲染文本》。核对程序和索引后，按菜单 S、W 验证 1 → 4 → 1 循环，Enter 开始，复位后用 K、V 完成最后一砖，再按 Enter 返回菜单。两套配置均通过。动态差异为《球》的飞行和暂停位置，以及《渲染文本》的胜利特效。

## 第 38 批源码与资源复审

13 个目标共涉及 32 个不同的 `assets/` 文件。7 段内嵌着色器中，6 段编译成功，《调试》的 `broken_vertex_source` 按预期报告 `missing_position` 未声明。第 04–14 篇的外部着色器按各自目录配对，21 对均编译、链接通过。第 10 篇起增加粒子程序，第 11 篇起增加后期处理，第 14 篇另有文本程序。

5 份关卡的 453 个格子均为 0–5，各文件行宽一致。6 个道具名称拼出的 PNG 都能解码。[Lato](../../assets/fonts/lato/README.md) 文件的 SHA-256 与记录一致，FreeType 在 48 像素字号下成功渲染字符码 32–126。

[音频资源](../img/07/README.md#13-音效)只检查结构。3 份 WAV 为 44.1 kHz 单声道 16 位 PCM。两份 MP3 的帧头和帧长度能遍历至文件末尾，`brick.mp3` 为 7 帧，`orbit.mp3` 为 614 帧。未调用音频解码器或播放音频。

## 第 37 批内容复审

本章 15 篇中文底本的 Git 对象与固定提交一致。按正文顺序核对 66 个标题及其层级，定位 24 个提示块。下表按引用次数统计与底本文件一致的图片（含普通链接）和逐字匹配本章示例文件的 C++、GLSL 代码块。各篇原有逐节映射和历史验证记录保留。

| 教程 | 底本标题 | 图片 | 源码摘录 | 复审要点与修订 |
| --- | ---: | ---: | ---: | --- |
| [01 调试](01_debugging.md) | 15 | 9 | 25 | 补消息过滤的三项条件与应用插入消息对照。保留轮询、回溯、排错练习与外部工具。 |
| [02 文本渲染](02_text_rendering.md) | 6 | 5 | 22 | 字形度量、基线、步进与混合。和第 14 篇的游戏画布坐标分开。 |
| [03 Breakout](03_breakout.md) | 2 | 2 | 0 | 系列目标、游戏规则与学习前提。引言没有独立目标。 |
| [04 准备工作](04_setting_up.md) | 4 | 1 | 15 | 游戏循环、状态和资源管理。清屏与资源预览分开。 |
| [05 渲染精灵](05_rendering_sprites.md) | 6 | 4 | 11 | 二维投影、精灵绘制、旋转支点和颜色调制。 |
| [06 关卡](06_levels.md) | 3 | 5 | 14 | 文本矩阵、砖块类型、关卡装载和挡板移动。 |
| [07 球](07_ball.md) | 1 | 1 | 9 | 球的贴板、发射、积分与边界反弹。砖块碰撞留到下一篇。 |
| [08 碰撞检测](08_collision_detection.md) | 3 | 6 | 6 | 矩形重叠与圆到矩形最近点。砖角特写展示误判。 |
| [09 碰撞处理](09_collision_resolution.md) | 8 | 1 | 11 | 碰撞方向、穿透修正、挡板反弹、粘板问题与离散步长限制。 |
| [10 粒子](10_particles.md) | 1 | 2 | 14 | 粒子池、重生、寿命更新和绘制后的混合状态。 |
| [11 后期处理](11_postprocessing.md) | 2 | 1 | 12 | 离屏场景、解析、全屏绘制和三种效果的触发。 |
| [12 道具](12_powerups.md) | 4 | 1 | 17 | 六类掉落、激活与更新，区分同类计时与互斥。 |
| [13 音效](13_audio.md) | 4 | 1 | 7 | 循环音乐与四种事件的调用位置。保留原库说明和本地 Windows 实现的区别。 |
| [14 渲染文本](14_render_text.md) | 4 | 4 | 20 | 字形绘制、生命值、选关与胜利提示。正文中的感叹号不计作提示块。 |
| [15 结语](15_final_thoughts.md) | 3 | 0 | 0 | 五项优化均为自选练习，保留设计模式和实例化阅读入口。 |
| **合计** | **66** | **43** | **183** | |

另有 10 处站外纹理链接。按[媒体记录](../img/07/README.md)复核 9 处视频引用，前 6 份与底本 Git 对象一致，后 3 份与记录的 SHA-256 一致，未播放。第 22 批原记 25 个提示块，其中《渲染文本》的胜利文案含连续感叹号。按独立提示块计为 24 个。调试过滤表采用 [KHR_debug](https://registry.khronos.org/OpenGL/extensions/KHR/KHR_debug.txt) 的枚举名。

## 第 36 批结语

[固定中文底本](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/06%20In%20Practice/2D-Game/11%20Final%20thoughts.md)取自 `LearnOpenGL-CN/LearnOpenGL-CN` 的 `new-theme` 分支，提交 `331560886468e28f28326429334fc48470f9c27b`，文件 `docs/06 In Practice/2D-Game/11 Final thoughts.md`，Git blob `ecb6102f0c384a30ca7b04f2be0e8263fc7a0f30`。按[中文站](https://learnopengl-cn.github.io/06%20In%20Practice/2D-Game/11%20Final%20thoughts/)顺序对照[英文原文](https://learnopengl.com/In-Practice/2D-Game/Final-thoughts)。底本没有代码块、公式、图片或音视频。下表未单列路径的函数均来自[第 14 篇源码](../../apps/07_in_practice/14_render_text/main.cpp)。

| 底本位置 | 本地小节 | 案例与实现 | 图示、公式或资源 | 核对与修订 |
| --- | --- | --- | --- | --- |
| H1 结语，1–17 | [结语](15_final_thoughts.md#结语) | 整合正射投影、精灵、碰撞与粒子。游戏架构有多种选择，结合粒子池讨论抽象与实践 | 页首原注、《游戏编程模式》及中文版译注 | 保留作者鼓励继续实践的建议 |
| H2 优化，19–23 | [优化](15_final_thoughts.md#优化)开头及第 1 项 | 教学优先，合并精灵纹理并用 UV 选区。对照[字形图集](../../apps/07_in_practice/02_text_rendering/main.cpp) | 位图字体类比、缓存局部性译注 | 区分减少绑定与缩短采样时间 |
| 24 | 第 2 项，实例化渲染 | 四边形、模型矩阵、批量提交、粒子与字形 | [实例化](../04_advanced_opengl/10_instancing.md) | 修复底本的多余标记。补充实例属性和批次条件 |
| 25 | 第 3 项，三角形带 | `sprite_renderer::init_render_data`、`draw_quad` | 6 条顶点记录减至 4 条，节省 1/3 | 使用 `GL_TRIANGLE_STRIP`，限定为非索引四边形的顶点数据 |
| 26 | 第 4 项，空间划分 | `game::hit_bricks`、BSP、八叉树、k-d 树与二维网格 | [碰撞检测](08_collision_detection.md) | 检查球覆盖的所有区域，保留精确检测和复杂度权衡 |
| 27–29 | 第 5 项及练习 | 状态缓存、按程序和资源分组、混合与帧缓冲依赖 | [第一关](../../assets/levels/one.lvl)的提交次数推演为本仓库补充 | 区分调用与实际变化，保留五项任选的练习性质 |
| H2 开始创作！，31–33 | [开始创作！](15_final_thoughts.md#开始创作) | 自由组合精灵、碰撞、后期处理、文本和粒子 | 无独立配图 | 补回英文原文提到的三维应用，另举原创场景 |
| 仓库补充 | [本章整体回顾](15_final_thoughts.md#本章整体回顾) | 从输入、更新到绘制与交换缓冲 | 一帧的流程图 | 标明应用、GLFW、OpenGL 与驱动的职责 |

### 结语验证

- **内容**　逐段对照中英文正文，按原顺序保留五项练习及两处译注。核对《游戏编程模式》主页、对象池和空间划分两章的页面标题。站内实例化链接改指本仓库对应教程。未把当前程序描述为已完成五项优化。
- **文档检查**　核对新篇标题层级、提示和译注、五项练习的顺序以及章索引与覆盖清单入口。全仓库 60 篇正文之间的 59 处下一节衔接正确，末篇回指优化练习与章索引。检查 Markdown 行内本地链接及标题锚点，未发现失效引用。
- **技术依据**　对照 [OpenGL 3.3 Core](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) 第 2 章的三角形带、实例属性与实例化绘制，第 3 章的纹理绑定和第 4 章的混合规则。查阅[实例化示例](../../apps/04_advanced_opengl/10_instancing/main.cpp)的矩阵属性，以及第 14 篇的精灵缓冲、碰撞遍历和后期处理顺序。三分之一只针对单个非索引四边形的顶点记录。
- **第一关核算**　按 `one.lvl` 的行序跳过 12 个空格，将 1 归为坚固砖、2–5 归为普通砖。100 块普通砖和 8 块坚固砖分为 13 段，首段 35 块。只统计初始布局中 `game_level::draw` 的砖块，不计背景、挡板、界面等绘制。
- **临时验证**　以 `651f786` 的第 14 篇为基础，使用 MinGW GCC Debug 目标的编译和链接选项在 `build/` 下构建静音隐藏窗口副本。首次逐砖绑定，第二次进入砖块绘制时清空缓存，仅在与上一块砖纹理相同时跳过绑定。两次均请求绑定 108 次，实际调用 `glBindTexture` 分别为 108 次和 13 次，`glDrawArrays` 均为 108 次。两次 `glReadPixels` 读回的 800 × 600 菜单 RGB 完全一致，未检测到 OpenGL 错误。只验证这一状态下的调用和输出，未重跑正式窗口或全仓库回归。

## 第 35 批渲染文本

[中文底本](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/06%20In%20Practice/2D-Game/10%20Render%20Text.md)取自 `LearnOpenGL-CN/LearnOpenGL-CN` 的 `new-theme` 分支，提交 `331560886468e28f28326429334fc48470f9c27b`，文件 `docs/06 In Practice/2D-Game/10 Render Text.md`，Git blob `ce8bdc15fab843744f4faf991fb06854d94156d4`。对照[英文原文](https://learnopengl.com/In-Practice/2D-Game/Render-text)、[本例源码](../../apps/07_in_practice/14_render_text/main.cpp)与[图示记录](../img/07/README.md#14-渲染文本)。第 22 批盘点表把本篇提示记为 2 处，复读固定文件只见第 9 行一个 `note`，第 306 行的连续感叹号属于胜利文案。下表按提示块的实际位置记录。

| 底本位置 | 本地小节 | 案例与实现 | 图片、公式及资源 | 核对与修订 |
| --- | --- | --- | --- | --- |
| H1 渲染文本，1–47 | [渲染文本](14_render_text.md#渲染文本) | 前置教程、渲染器职责、逐字形更新 VBO，`text_renderer::render_text` | 原注、渲染器与着色器共 4 个原例链接 | 区分原例与本地 C++23 代码 |
| 48–80 | 同上，纵向定位与初始化 | 左上角投影、H 顶边、绕序、加载 24 像素字体 | `glyph_offset.png`，偏移为 H 和当前字形的顶距之差乘缩放，OCR A Extended 链接 | 参考字形不保证覆盖所有字形。沿用 Lato，补充覆盖率和正面判断 |
| H2 玩家生命值，81–148 | [玩家生命值](14_render_text.md#玩家生命值) | 初始三次、底部出界、余命与关卡复位，`advance`、`reset_level`、`draw_overlay` | `render_text_lives.png`，左上角计数 | 球的左上角到达底边时整球出界。区分失球与耗尽 |
| H2 关卡选择，149–192 | [关卡选择](14_render_text.md#关卡选择) | 默认菜单、W/S 双向取模、Enter 进场、预览与操作提示 | `render_text_select.png`，四关下标 0–3 | 菜单冻结模拟，保留绘制。显示编号从 1 算起 |
| 193–262 | 同上，长按与单次输入 | 保留原例第二个数组、按下检查、消费、释放时复位各步。对应 `on_key`、`process_input` | 原例按键状态与处理标记 | 本例只累计独立按下，忽略重复，切换时清空单次动作 |
| H2 获胜，263–343 | [获胜](14_render_text.md#获胜) | `is_completed`、复位、混沌、祝贺和返回，保留自定义建议和 Game 源码链接 | `render_text_win.png`，Enter 回菜单，Esc 退出 | 纠正原译文对坚固砖的误述。画面特效与提示分层 |
| 仓库补充 | [本仓库示例](14_render_text.md#本仓库示例)、[本章整体回顾](14_render_text.md#本章整体回顾) | K 准备最后一砖，V 竖直发射 | 游戏状态图、窗口操作 | 快捷演示只设初始局面，走同一碰撞代码 |

### 渲染文本核校依据

- [FreeType 字形加载](https://freetype.org/freetype2/docs/tutorial/step1.html)与[字形度量](https://freetype.org/freetype2/docs/glyphs/glyphs-3.html)用于核对位图定位、基线、字号与字体上升部的区别。
- [OpenGL 3.3 Core](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)第 2、3、4 章用于核对顶点缓冲、窗口坐标下的正面和混合。[GLFW 3.4 输入指南](https://www.glfw.org/docs/3.4/input_guide.html#input_key)用于核对按下、重复和松开事件。

### 渲染文本验证

- **构建**　Windows、MinGW GCC 16.2、Conan 2。使用仓库 `mingw-gcc` 主机与构建配置，分别执行 Debug、Release 的 `conan install`（`--build=missing`）。两次均从源码构建 Assimp 5.4.3，3MF 导出器关闭。分别执行 `cmake --preset mingw-gcc-debug`、`cmake --build --preset mingw-gcc-debug --target 07_in_practice__14_render_text --parallel 4` 及对应的 Release 命令，均成功。本批只构建并运行新增目标。
- **正式窗口**　两版均用窗口消息复核标题与客户区尺寸。S 从第 1 关回绕至第 4 关，按下 W 并发送 10 次重复事件只回到第 1 关。再依次切到 2、3、4、1。客户区改为 901 × 501、523 × 691，恢复 800 × 600。M 暂停音乐，Enter 开始，P 暂停，N 后仍保持暂停，R 复位。每次按 V 后用 A 移开挡板，余命从 3 到 2、1，第三次漏接回到菜单并恢复为 3。
- **胜利与重新开始**　两版均再次进场，按 K、V，出现 `Brick` 和 `Win: Enter`。Enter 回菜单，重复事件未直接开局。松开再按 Enter，空格发射，Esc 退出。两次退出码为 0，标准错误为空。
- **画面与失败路径**　用对应配置的编译和链接选项构建静音临时副本，跳过音频初始化，固定步长，在交换前用 `glReadPixels` 读取默认帧缓冲。核对初始化后解包对齐恢复为 4、字形方向、左上角数字、失球后保留砖块缺口、坚固砖保留时仍可获胜、混沌背景上文字可读。两版的[四张示例画面](../img/07/README.md#14-渲染文本)分别逐字节一致，各自返回菜单的 RGB 与初始菜单相同。另在两份临时副本中分别指定不存在的字体和片段着色器，均打印路径并以 1 退出。未改动正式资源。
- **内容与范围**　19 段 C++ 与 1 段 GLSL 分别逐字匹配 `main.cpp` 和 `text.fs`。检查本地链接、锚点、原图顺序及格式。未逐一检查历史外链。没有从头打通四份布局，未检查最终桌面显示、跨 DPI、其他显卡和工具链。文字只覆盖随附字体的可打印 ASCII，译义与教学深度待人工审核。

## 第 34 批音效

[固定底本](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/06%20In%20Practice/2D-Game/09%20Audio.md)来自 `LearnOpenGL-CN/LearnOpenGL-CN` 的 `new-theme` 分支，提交 `331560886468e28f28326429334fc48470f9c27b`，路径 `docs/06 In Practice/2D-Game/09 Audio.md`，Git blob `28cb07960c6527fa4d677355273f570f66f1b9a8`。按[中文站](https://learnopengl-cn.github.io/06%20In%20Practice/2D-Game/09%20Audio/)顺序逐段对照[英文原文](https://learnopengl.com/In-Practice/2D-Game/Audio)与[原例源码](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/game_audio)。下表按底本行号定位，对应[本例源码](../../apps/07_in_practice/13_audio/main.cpp)与[媒体记录](../img/07/README.md#13-音效)。

| 底本位置 | 本地小节 | 案例与实现 | 图示与资源 | 修订或补充 |
| --- | --- | --- | --- | --- |
| H1 音效，1–17 | [音效](13_audio.md#音效)开篇 | 无声的游戏、读入文件、解码、管理多路声音与选库 | 作者、译者、校对信息和原注 | 区分 OpenGL 和应用的职责。自己处理音频是一个选项 |
| H2 irrKlang，19–27 | [irrKlang](13_audio.md#irrklang) | 2D 播放、3D 音源、听者位置、方向和衰减，保留枪声举例 | `irrklang.png`、格式与效果、重要提示 | 修正标志图替代文本。相机可作为听者参照，3D 是概念说明，原例只用 2D |
| 29–33 | 许可和接入 | 预编译包、头文件、导入库、运行库与 MP3 插件 | 原下载链接、`irrKlang.lib`、`irrKlang.dll`、`ikpMP3.dll` | “证书”改为“许可证”。保留历史版本及 Windows 操作，补充获取限制、架构与编译器要求 |
| H2 添加音乐，35–54 | [添加音乐](13_audio.md#添加音乐) | 原例的包含路径、命名空间、设备初始化、`Game::Init` 里循环播放和资源释放。对应 `game::init`、`audio_engine::init` | `breakout.mp3` 下载与试听，本例 `orbit.mp3` | 原作者的自述改为第三人称。原例代码按调用顺序说明，仓库摘录展示实际后端 |
| 56–58 | 循环参数和播放 | `sound_clip::load` 解码并创建声部，`play(true)` 循环播放 | 文件名、布尔参数、缓冲区和样本寿命 | 修正命名空间大小写与布尔类型。区分设备初始化失败和无需跟踪的播放返回值 |
| H2 添加音效，60–78 | [添加音效](13_audio.md#添加音效) | 普通砖、坚固砖、拾取和接球分别对应 `brick`、`solid`、`pickup`、`paddle` | 依次保留 `bleep.mp3`、`solid.wav`、`powerup.wav`、`bleep.wav` 的下载与试听 | 五个 HTML 音频控件均改为 GFM 试听链接。独立音频保留外链，本地合成对应的一首音乐和四种提示音 |
| 80–86 | 事件、视频和延伸实验 | `hit_bricks` 与 `do_collisions` 触发一次播放。仍可探索内存管理、特效与事件回调 | `game_audio` 源码、带声音的 `audio.mp4` 和 irrKlang C++ 教程 | 保留视频与结尾建议。补充穿透、互斥、粘球及同一声音重叠播放 |
| 仓库补充 | [本仓库示例](13_audio.md#本仓库示例)、[本章整体回顾](13_audio.md#本章整体回顾) | M 控制音乐，7、8、9、0 试听，V、L、空格、2 重现实际碰撞 | 声音与绘制链路图，标题反馈 | 明确暂停范围、声部上限和无输出时的行为 |

### 音效核校依据

- 英文原例用 1.5。[下载页](https://www.ambiera.com/irrklang/downloads.html)列出 1.6，当前仅向已有许可的用户开放。按[许可证](https://www.ambiera.com/irrklang/license.html)、[官方入门示例](https://www.ambiera.com/irrklang/tutorial-helloworld.html)、[ISoundEngine](https://www.ambiera.com/irrklang/docu/classirrklang_1_1_i_sound_engine.html)和[常见问题](https://www.ambiera.com/irrklang/faq.html)核对 `irrklang`、`play2D`、插件与 `drop`。保留这条教学路径，未分发或运行专有 SDK。
- [OpenGL 3.3 Core](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)负责图形接口，[GLFW 3.4](https://www.glfw.org/docs/3.4/input_guide.html)提供按键事件。按 Microsoft 的[解码流程](https://learn.microsoft.com/en-us/windows/win32/medfound/tutorial--decoding-audio)、[XAudio2 版本](https://learn.microsoft.com/en-us/windows/win32/xaudio2/xaudio2-versions)与[播放步骤](https://learn.microsoft.com/en-us/windows/win32/xaudio2/how-to--play-a-sound-with-xaudio2)适配 Windows 10 及以上环境。沿用三对 GLSL 330 着色器，不增加图形扩展或 Conan 包。
- 按 [XAUDIO2_BUFFER](https://learn.microsoft.com/en-us/windows/win32/api/xaudio2/ns-xaudio2-xaudio2_buffer)、[提交缓冲区](https://learn.microsoft.com/en-us/windows/win32/api/xaudio2/nf-xaudio2-ixaudio2sourcevoice-submitsourcebuffer)、[暂停](https://learn.microsoft.com/en-us/windows/win32/api/xaudio2/nf-xaudio2-ixaudio2sourcevoice-stop)、[读取声部状态](https://learn.microsoft.com/en-us/windows/win32/api/xaudio2/nf-xaudio2-ixaudio2sourcevoice-getstate)和[销毁声部](https://learn.microsoft.com/en-us/windows/win32/api/xaudio2/nf-xaudio2-ixaudio2voice-destroyvoice)核对循环范围、共享 PCM、暂停续播和释放次序。每个文件解码后上限 16 MiB，短音效每类最多同时播放四次，满时略过新触发。这些是本例的取舍。

### 音效验证

- 两种配置分别运行 `cmake --preset mingw-gcc-debug`、`cmake --build --preset mingw-gcc-debug --parallel 5` 及对应的 `mingw-gcc-release` 命令。两版均构建成功，本批运行的是 `07_in_practice__13_audio`。
- 两版正式窗口均以 M 暂停和恢复音乐，7、8、9、0 逐一核对事件名，试听期间客户区与初始帧相同。第一份布局按 V，先打碎普通砖再落回挡板。第二份布局空格发射撞坚固砖。按 2 接住粘性道具显示 `Pickup` 与 `Hold 20`，移开挡板漏接时没有拾取事件。检查 A/D、P、N、L、R、Esc，901 × 501、523 × 691 的留边与恢复到 800 × 600 的画面，退出码为 0，标准错误为空。
- Release 临时副本读取实际解码结果和声部状态。按音乐、普通砖、坚固砖、拾取、挡板顺序，五段 44.1 kHz 单声道各有 706800、7536、10143、19404、7056 个采样，峰值非零。音乐暂停后读指针保持不动，继续并复位场景后累计播放 710011 个采样，超过一轮且仍有一个缓冲区。暂停音乐时四类短音可并发，同类五连发时四个声部各排一段，播完后可复用。另核对真实打砖和接球时对应队列有数据。
- 临时副本模拟创建输出声部失败，打印错误码，显示 `No output` 对应状态，仍能处理事件并绘制。缺 MP3、损坏 WAV 和缺片段着色器均报告相应路径并以 1 退出。未改动正式资源。未做物理设备听感、热插拔、其他驱动与工具链验收。
- 逐字比对 7 段 C++ 与本例 `main.cpp`，检查标题树、原注、重要提示、原音频链接、示例源码、图示、站内链接与锚点。五条原音频地址均能取得相应的 MP3 或 WAV 文件头。原图 Git blob 一致，原视频解码得到 1439 帧画面和 2252 个音频样本块。视频与示例音轨来源分别见[媒体记录](../img/07/README.md#13-音效)。

## 第 33 批道具

[固定底本](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/06%20In%20Practice/2D-Game/08%20Powerups.md)来自 `LearnOpenGL-CN/LearnOpenGL-CN` 的 `new-theme` 分支，提交 `331560886468e28f28326429334fc48470f9c27b`，路径 `docs/06 In Practice/2D-Game/08 Powerups.md`，Git blob `bded52442fe936dd0fa9b0b7c9d7469f6e48775e`。按[中文站](https://learnopengl-cn.github.io/06%20In%20Practice/2D-Game/08%20Powerups/)的顺序逐段对照[英文原文](https://learnopengl.com/In-Practice/2D-Game/Powerups)。以下按底本行号定位，对应[本例源码](../../apps/07_in_practice/12_powerups/main.cpp)与[媒体记录](../img/07/README.md#12-道具)。

| 底本位置 | 本地小节 | 案例与实现 | 图示、数值与资源 | 修订或补充 |
| --- | --- | --- | --- | --- |
| H1 道具，1–39 | [道具](12_powerups.md#道具)开篇 | 摧毁砖块、掉落、接触与效果。`power_up` 继承 `game_object` | 60 × 20，速度 (0, 150)，原 PowerUp 头文件 | 保留原注与译注，按语境将“充电”改为“道具”，纠正“道具快”。类型改用枚举 |
| 41–56 | 六种效果与灰度纹理 | 加速、粘球、穿透、加宽、反色倒转、混沌。`game::init` 解码上传，[sprite.fs](../../apps/07_in_practice/12_powerups/sprite.fs) 着色 | 原图 `powerups.png` 和六个纹理链接 | 用自制灰度标签区分编号与效果，保留乘色过程。挡板宽度按逻辑画布计算 |
| 58–71 | 容器和两个管理函数 | `game` 保存动态数组，生成与更新职责分开 | 类型、持续时间、激活状态 | 区分同类共享配置和每次掉落的独立计时 |
| H2 SpawnPowerUps，73–112 | [SpawnPowerUps](12_powerups.md#spawnpowerups) | `power_specs`、`should_spawn`、`spawn_power_ups`。普通砖销毁后按原顺序逐种判定 | 逐种概率 1/75、1/15，时长依次 0、20、10、0、15、15 秒，保留原颜色、位置和纹理映射 | 修正原例括号和取模偏差。0 表示本轮直接改动，不保持无限长的活动记录 |
| H2 激活道具，114–155 | [激活道具](12_powerups.md#激活道具) | `hit_bricks`、矩形接触、`do_collisions`。掉落、漏接、拾取与隐藏 | 挡板与道具两个轴同时相交，上边缘到 600 时整块出界 | 出界后跳过碰撞。贴板时继续检测拾取 |
| 157–198 | 激活分支与球对象 | `activate_power_up` 的六个分支，速度乘 1.2、宽度加 50、挡板与小球变色、两种后期效果互斥 | 原 BallObject 头文件与实现 | 纠正链接文字 GameObject。被互斥规则拒绝的道具不开始计时。重复拾取设上限 |
| 200–230 | Sticky 与 Pass-Through | 2 后 V 查看贴板，空格释放。3 后 V 穿透，L 到第二份布局再接 3 后斜向发射看坚固砖 | 保留方向、差向量与按轴响应说明 | 纠正 Stikcy。贴板状态和粘性能力分离。只跳过普通砖的碰撞响应，检测、销毁和掉落保留 |
| H2 更新道具，232–296 | [更新道具](12_powerups.md#更新道具) | `update_power_ups` 移动、扣除步数、关闭效果、恢复颜色、移除记录 | 120 步/秒，`remove_if` 和 `erase` 提示 | 纠正小于零、lambda 拼写和尾段含义。仅在效果已经结束且道具已销毁时清理 |
| 298–313 | 同类效果叠加 | `is_other_power_up_active` 排除当前已到期项，再检查同类 | 0 秒与 12 秒拾取粘性道具，分别在 20 和 32 秒到期 | 独立计时，最后一份到期才恢复 |
| 315–337 | 绘制与复位 | 遍历未销毁道具，合成到上一节的场景中。失球、R 或 L 恢复状态 | 原视频 `powerups.mp4` 和 Game 头文件、实现 | 保留结尾游戏代码链接。清空未落地和已激活的记录，恢复球速、尺寸、颜色和后期效果 |
| 本仓库补充 | [本仓库示例](12_powerups.md#本仓库示例)、[整体回顾](12_powerups.md#本章整体回顾) | 1–6 在挡板上方生成，G 同时放出，V 竖直发射，L 换布局，P 暂停，N 单步 | 5 张实测截图、道具生命周期流程图 | 仅控制演示的生成类型、位置或发射方向，不绕过拾取。自然随机掉落仍有效 |

### 道具修订依据

- [英文原文](https://learnopengl.com/In-Practice/2D-Game/Powerups)和[游戏实现](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/game_powerups)逐种判断，允许同一块砖掉落多种道具。按 [uniform_int_distribution](https://eel.is/c++draft/rand.dist.uni.int) 在闭区间上均匀抽取。本例在普通运行时用 `std::random_device` 播种，指定掉落不消耗随机序列。
- 两版教程把 `remove_if` 描述为将待删项移到尾部。按 C++ 标准草案 [alg.remove](https://eel.is/c++draft/alg.remove) 和 [vector.modifiers](https://eel.is/c++draft/vector.modifiers)，它稳定地压紧保留项并返回新的逻辑末尾，尾段的值未指定，再由 `erase` 缩短容器。用 `std::reference_wrapper` 保存纹理引用，让道具满足移动赋值要求，纹理仍由资源管理器持有。
- 对照 [GLSL 3.30](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf) 的向量乘法、[OpenGL 3.3 Core](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) 的二维纹理采样与 §4.1.7 混合。片段着色器将采样 RGB 逐分量乘以道具色，保留纹理 alpha。两种负面效果沿用[后期处理](11_postprocessing.md)的屏幕绘制。按 [GLFW 3.4 输入指南](https://www.glfw.org/docs/3.4/input_guide.html)区分持续移动与单次按下。
- 计时在模拟步开头更新，刚拾取的效果从下一步扣时。进入粘球时小球回到挡板中心，粘性过期不强制发球。速度与宽度保留到本轮结束。考虑键盘可连续生成，速率限制在每秒 1,500 个画布单位，宽度限制在 800，减少高速穿透和越界风险。仍为离散碰撞检测，未引入连续碰撞算法。

### 道具验证

- 固定正文与原图核对 Git blob。视频从底本外链获取，SHA-256 见媒体记录。Windows Media Foundation 解码 1,080 帧，与采样表一致。五个源码链接均返回对应声明或实现，六个外链纹理均返回 PNG。核对 16 段 C++ 和 1 段完整 GLSL 的逐字引用、本地链接、图片及章节导航。
- 在 Windows 用 `cmake --preset mingw-gcc-debug`、`cmake --build --preset mingw-gcc-debug` 及对应 Release 预设增量构建，三对着色器用 `glslang -l` 配对检查。`main.cpp` 通过 `clang-format --dry-run --Werror`。
- 正式窗口检查 L、1–6、G、A/D、F、空格、V、P、N、R、Esc。对比六种标签、接取与漏接、加速后标题 364 → 437、加宽 100 → 150、粘球后释放、连续穿砖、两种后期效果和失球复位。暂停与单步后各自重复截图一致。两种构建的反色倒转均与原图中心对称位置的 RGB 分量互补。901 × 501 和 523 × 691 下检查 4:3 视口及留边。均正常退出，标准错误为空。
- 跨构建比对四份初始布局、横竖缩放、失球与尺寸复位、六种掉落、单步和加宽共 11 组。仅布局 3、4 分别有 47、8 个 RGB 分量相差 1 级。随机掉落与实际按键时刻会影响球路截图，未要求飞行画面逐像素相同。
- 临时 Release 副本用固定种子 33 调用生成逻辑 75,000 次，按表中顺序出现 980、1,031、1,019、976、4,843、4,942 次，其中 871 次判定产生多种道具。此记录只描述这组样本。另验四类限时效果错开 117 步拾取后的独立到期、双向互斥、漏接出界、拾取边界、速率与宽度上限、贴板时计时、穿透仍掉落、坚固砖反弹和失球清空。模拟缺少精灵片段着色器和加速纹理，均报告具体路径并以 1 退出。正式目标没有额外的测试入口。

## 第 32 批后期处理

[固定底本](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/06%20In%20Practice/2D-Game/07%20Postprocessing.md)来自 `LearnOpenGL-CN/LearnOpenGL-CN` 的 `new-theme` 分支，提交 `331560886468e28f28326429334fc48470f9c27b`，路径 `docs/06 In Practice/2D-Game/07 Postprocessing.md`，Git blob `2b7d34c910fc558f280338334efcea3531801f3f`。按[中文站](https://learnopengl-cn.github.io/06%20In%20Practice/2D-Game/07%20Postprocessing/)原有顺序对照[英文原文](https://learnopengl.com/In-Practice/2D-Game/Postprocessing)。以下按底本行号定位，均对应[本例源码](../../apps/07_in_practice/11_postprocessing/main.cpp)和[媒体记录](../img/07/README.md#11-后期处理)。

| 底本位置 | 本地小节 | 案例与实现 | 图示、公式与资源 | 修订或补充 |
| --- | --- | --- | --- | --- |
| H1 后期处理，1–19 | [后期处理](11_postprocessing.md#后期处理)开篇 | 回顾反相、灰度、模糊、锐化与边缘检测，多重采样帧缓冲和颜色纹理 | 帧缓冲、抗锯齿及 Bit blit 链接 | 保留原注、重要提示和译注。区分帧缓冲对象、渲染缓冲与纹理 |
| 21–38 | 六步流程与三项特效 | 绑定、绘制、解析、回到默认目标、采样、绘制屏幕四边形。S、C、H 切换 | 原图 `postprocessing_effects.png` | 第二个 shake 应为 confuse。chaos 沿圆形轨迹平移，图像本身不旋转 |
| 40–80 | [顶点着色器](../../apps/07_in_practice/11_postprocessing/postprocessing.vs) | 翻转两个纹理坐标分量、周期偏移与重复寻址、独立晃动 | 0.3 倍正弦与余弦，0.01 倍两个频率不同的余弦 | 复用精灵单位四边形，说明坐标原点、映射及最大像素位移 |
| 82–147 | [片段着色器](../../apps/07_in_practice/11_postprocessing/postprocessing.fs)与 `configure_kernels` | 原色、九点边缘检测、反色、九点模糊，初始化时上传三组 uniform | $1/300$ 归一化偏移、中心 8 周围 −1、模糊权重和 1 | 两个变换互斥。组合时保留晃动位移，片段分支只选一种。反色省去无用的九次采样 |
| 149–174 | `post_processor` 与 `game::render` | 初始化、读写切换、绘制整个场景、同尺寸解析、屏幕四边形与开关 | 原例 PostProcessor 头文件及实现链接 | 两个附件均用 RGBA8，按实现上限请求样本数。窗口缩放只改变最后一遍视口。暂停复用解析纹理 |
| H2 Shake it，176–225 | [Shake it](11_postprocessing.md#shake-it) | 普通砖销毁，坚固砖触发，重复撞击重置，逐步递减并停用 | $0.05\times120=6$ 步。2 后空格看正常速度，I 停在撞击当步 | 原 `ShakeTime` 对应 `shake_steps`。在处理新碰撞前倒计时，避免当步扣减及浮点尾差 |
| 227–231 | [Shake it](11_postprocessing.md#shake-it)结尾 | 短时晃动与模糊的视觉反馈，保留另外两种特效在道具中的用途 | 原视频 `postprocessing_shake.mp4` 和更新的 Game 源码链接 | 视频按原外链本地化。第 32 批时下一节尚未编写，当时保留文字预告。现已链接到[道具](12_powerups.md) |
| 本仓库补充 | [本仓库示例](11_postprocessing.md#本仓库示例)、[整体回顾](11_postprocessing.md#本章整体回顾) | 同帧切换、撞击暂停与单步、粒子控制 | 6 张实测截图和流程图 | 暂停仅切换特效时保持源纹理不变。单步或改变粒子显示后重新生成。单幅画面不计左右对照页 |

### 后期处理修订依据

- [OpenGL 3.3 Core](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) §4.4.2、§4.4.4 说明多重采样存储和帧缓冲完整性。原例请求 8 个样本，本例取 8 与 `GL_MAX_SAMPLES` 的较小值，读回 `GL_RENDERBUFFER_SAMPLES`。没有深度测试的二维场景只需颜色附件。
- 同一规范 §4.3.2 先规定多样本到单样本的解析，后文对样本数相同的条件存在歧义。对照 [ARB_framebuffer_object](https://raw.githubusercontent.com/KhronosGroup/OpenGL-Registry/main/extensions/ARB/ARB_framebuffer_object.txt) 及[后续核心规范](https://registry.khronos.org/OpenGL/specs/gl/glspec46.core.pdf)的 `BlitFramebuffer` 限制，区分解析与两端均多重采样的拷贝。本例只使用 3.3 接口，以同格式、同尺寸、`GL_NEAREST` 解析颜色。最后一遍的线性过滤和重复寻址由纹理参数决定。
- [GLSL 3.30](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf) 中的齐次顶点位置和二维纹理采样对应两个不同阶段。原例的偏移表是 9 个二维向量，偏移量随纹理尺寸换算，不能把 $1/300$ 当成一个纹素。按原例保留两个卷积核和片段分支顺序，最终输出完整画面的 RGB 和不透明 alpha，绘制后恢复混合。
- [GLFW 3.4 窗口指南](https://www.glfw.org/docs/3.4/window_guide.html#window_fbsize)与[计时说明](https://www.glfw.org/docs/3.4/input_guide.html#time)用于核对帧缓冲像素尺寸与秒单位。用模拟时间代替直接传入持续增长的窗口计时值，让暂停与单步同时控制画面偏移和运动。手动晃动预览独立于撞击倒计时。

### 后期处理验证

- 核对固定正文和原图 Git blob。视频从原外链获取，SHA-256 见媒体记录，Windows Media Foundation 解码 164 帧，与采样表相符。三个源码查看器均能读取相应声明或实现。核对 10 段 C++、两份完整 GLSL 的逐字引用，检查本地链接、锚点和图片。
- Windows 下用 `cmake --preset mingw-gcc-debug`、`cmake --build --preset mingw-gcc-debug` 及对应 Release 预设增量构建，三对着色器分别用 `glslang -l` 检查。`main.cpp` 通过 `clang-format --dry-run --Werror`。
- 两种构建的正式窗口均检查 1–4、A/D、F、空格、P、N、S、C、H、I、B、T、R 和 Esc。查看三种效果、晃动与反色或混沌组合、粒子叠加与隐藏。按 I 停在 `Hit 6`，N 逐步到 0，P 继续后失球恢复第二份布局。901 × 501 与 523 × 691 的视口及留边正确，恢复尺寸后回到初始画面。均正常退出，标准错误为空。
- 初测暂停时重复解析，粒子附近存在微小色差。改为暂停时复用同一张解析纹理后，普通和混沌模式各自切回时逐像素一致。两种构建中，反色倒转与原图中心对称位置的 RGB 各分量相加均为 255。跨构建另比对四份静止布局、横竖缩放、失球与尺寸恢复、撞击当步和六步后共 10 组。最终复验仅布局 3、4 分别有 24、4 个 RGB 分量相差 1 级，其余组一致。跨构建按差异分量低于 0.1% 且最大差值不超过 1 级检查。
- 临时 Release 副本在 OpenGL 3.3 上读回当前上限 32、渲染缓冲 8 样本、解析目标无多重采样。检查两端完整性、已知颜色解析、纯色区域两种卷积及反色、组合与留边、读写绑定和混合恢复。以每秒 30、60、144 次更新验证坚固砖保留且计时 6 步，另验普通砖销毁且不晃动。模拟后期片段着色器缺失、`time` 位置无效、两个帧缓冲分别缺少附件，均报告对应路径、名称或目标并以 1 退出。未在样本上限低于 8 的实体显卡上复验。

## 第 31 批粒子

[固定底本](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/06%20In%20Practice/2D-Game/06%20Particles.md)来自 `LearnOpenGL-CN/LearnOpenGL-CN` 的 `new-theme` 分支，提交 `331560886468e28f28326429334fc48470f9c27b`，路径 `docs/06 In Practice/2D-Game/06 Particles.md`，Git blob `8f828e9a8ea5be7b7aea36e2cc6460a05ae36542`。按[中文站](https://learnopengl-cn.github.io/06%20In%20Practice/2D-Game/06%20Particles/)的单标题顺序逐段核对[英文原文](https://learnopengl.com/In-Practice/2D-Game/Particles)。下表以底本行号定位，均对应[本例源码](../../apps/07_in_practice/10_particles/main.cpp)和[媒体记录](../img/07/README.md#10-粒子)。

| 底本位置 | 本地位置 | 案例与实现 | 图示、公式与资源 | 修订或补充 |
| --- | --- | --- | --- | --- |
| H1 粒子，1–19 | [粒子](10_particles.md#粒子)开篇 | 透明精灵、发射器和火焰，生命值与回收 | 原图 `particles_example.jpg` | 保留作者、译者、校对情况及原注。统一“粒子”，补回英文中的发光条件 |
| 21–38 | `particle` 与火焰、球的例子 | 位置、速度、颜色、寿命，三个区域的上升速度与亮度，其他特效和跟随小球 | $y$ 轴方向、原视频 `particles.mp4` | 明确向上为正的假设与本例左上角原点的差别。火焰是分析插图，运行案例是拖尾 |
| 40–78 | 顶点和片段着色器 | [particle.vs](../../apps/07_in_practice/10_particles/particle.vs)、[particle.fs](../../apps/07_in_practice/10_particles/particle.fs)，保留可按粒子改变缩放量的建议 | 单位角点乘 10 再加 `offset`，采样结果乘 `color` | 将“缩小了 10 倍”改为放大，区分顶点属性与每次绘制的 uniform |
| 80–115 | 数组与两轮更新 | `particle_generator::update` 先重生再衰减，避免无限追加 | 500 个默认构造的槽位，每步 2 个 | 以定长数组代替逐个追加，纠正 `nr_partiles`。保留原例每帧发射的说明 |
| 117–141 | `first_unused_particle` | 上次位置到末尾、绕回开头、满池覆盖 0，寿命与容量的取舍 | 每秒 240 个，寿命 3 秒约需 720 个 | 下一个空位很可能在附近，没有顺序保证。索引由每个生成器自己保存 |
| 143–159 | `respawn_particle` 与第二轮更新 | 物体位置、随机偏移、随机灰度、寿命、速度与淡出 | 速度向量的 0.1 倍，更新位置时相减。寿命 1 秒，alpha 每秒减 2.5 | 亮度下限含 0.5。横纵独立扰动，alpha 限制为非负，区分不可见与可复用 |
| 161–184 | `draw`、`draw_quad` 与生成器封装 | B 切换目标因子，逐粒设置位置与颜色，绘制后恢复。保留火焰中心叠加的解释 | 两条 RGB 公式，生成器头文件和实现链接 | 共用纹理在循环前绑定一次，复用精灵 VAO，跳过完全透明的粒子。纠正 `offse` 与初始混合状态 |
| 186–218 | `game::init`、`game::advance` | 加载程序与纹理，构造生成器，随球更新 | 原链接 `particle.png`，运行用 `glow.png`。球心到左上角的换算为 $12.5-5=7.5$ | 说明原例半径一半的近似。`update` 分步调用 `advance`，飞行时发射。纠正 `Updata` |
| 220–238 | `game::render` 与结尾 | 挡板后、球前绘制，保留原例游戏类实现链接与自由实验 | 对照开篇拖尾视频 | 完整保留渲染次序，失球时清空粒子 |
| 本仓库补充 | [本仓库示例](10_particles.md#本仓库示例)、[整体回顾](10_particles.md#本章整体回顾) | 暂停后 B 切换混合、T 隐藏或显示、N 单步 | 两张同帧截图、流程图 | 进阶讨论容量、亮度叠加与固定时间步。隐藏时模拟继续 |

### 粒子修订依据

- [GLSL 3.30](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf) 的运算符与 `gl_Position` 说明适用于本例。先缩放单位四边形，再平移并投影。片段着色器中的两个 `vec4` 按 RGBA 分量相乘。`scale` 是画布单位，窗口缩放后未必对应 10 个物理像素。
- [OpenGL 3.3 Core §4.1.7](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) 规定混合初始关闭，初始方程为 `GL_FUNC_ADD`，初始因子为 `GL_ONE`、`GL_ZERO`。中英文所说的默认目标因子是前面精灵案例的设置。公式只比较 RGB，未将颜色方程套到 alpha 上。
- [GLFW 3.4 输入指南](https://www.glfw.org/docs/3.4/input_guide.html)中计时器以秒为单位。沿用上节每帧最多计入 0.1 秒、按 1/120 秒推进的做法。在同样的模拟时间内，发射次数不随显示帧数变化。重置时使用同一个随机种子。
- 固定底本链接的 500 × 500 纹理在中心 (250, 250) 的 RGBA 为 (0, 31, 68, 0)，左边缘 (0, 250) 为 (0, 31, 68, 255)。保留原文件供查阅，程序用自制白色渐隐纹理表现亮色拖尾，仍从文件解码、上传、采样，并用粒子颜色调制。

### 粒子验证

- 固定正文、原图、视频与纹理分别核对 Git blob。Windows Media Foundation 将 MP4 解码为 549 帧，与采样表一致。三个源码查看器链接均返回对应实现或声明。核对 12 段 C++ 与两份完整 GLSL 的逐字引用，以及章节导航和本地资源。
- 在 Windows 上用 `cmake --preset mingw-gcc-debug`、`cmake --build --preset mingw-gcc-debug` 及对应 Release 预设增量构建。两对 GLSL 330 着色器另用 `glslang -l` 配对检查，`main.cpp` 通过 `clang-format --dry-run --Werror`。
- 正式窗口检查 1–4、A/D、F、空格、P、B、T、N、R 和 Esc。四种布局互异。暂停时三种显示效果可区分，切回原设置的画面逐像素一致，隐藏后切换混合画面不变。单步后画面改变并保持静止。继续后撞砖、失球，自动复位与手动复位均恢复初始画面。901 × 501 和 523 × 691 下检查 4:3 视口及留边，恢复原尺寸后画面一致。两种构建均正常退出，标准错误为空。
- 临时 Release 副本检查 500 个槽位初始化、查找回绕、满池回退、首次发射、反向位移、透明先于回收、暂停及失球清空。以 30、60、144 次/秒传入时间间隔，半秒后均有 120 个存活粒子。另用固定物体连续发射 2,400 步，索引回绕 9 次，结束时有 240 个存活粒子。两种模式绘制后读回 RGB 混合因子均为 `GL_SRC_ALPHA` 和 `GL_ONE_MINUS_SRC_ALPHA`。分别模拟缺光点纹理、缺片段着色器、无效 `offset` 名称，均报告对应路径或名称并以 1 退出。未向正式目标增加测试入口。

## 第 30 批碰撞处理

[固定底本](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/06%20In%20Practice/2D-Game/05%20Collisions/03%20Collision%20resolution.md)来自 `LearnOpenGL-CN/LearnOpenGL-CN` 的 `new-theme` 分支，提交 `331560886468e28f28326429334fc48470f9c27b`，路径 `docs/06 In Practice/2D-Game/05 Collisions/03 Collision resolution.md`，Git blob `ed94435bb979d5fa513d6562de3aed463a82a8ee`。按[中文站](https://learnopengl-cn.github.io/06%20In%20Practice/2D-Game/05%20Collisions/03%20Collision%20resolution/)原顺序逐段对照[英文原文](https://learnopengl.com/In-Practice/2D-Game/Collisions/Collision-resolution)，保留从 H1 直接进入 H3 的结构。下表均对应[本例源码](../../apps/07_in_practice/09_collision_resolution/main.cpp)和[媒体记录](../img/07/README.md#09-碰撞处理)。

| 上游小节 | 本地位置 | 案例与操作 | 图示与计算 | 状态与修订 |
| --- | --- | --- | --- | --- |
| H1 碰撞处理 | [碰撞处理](09_collision_resolution.md#碰撞处理) | 从上一节的穿砖现象引出重新定位与改变速度 | 两项响应目标 | 保留原注及引入顺序 |
| H3 碰撞重定位 | [碰撞重定位](09_collision_resolution.md#碰撞重定位) | 由球心、最近点求侵入量 | 原图 1，半径 12.5 与距离 10 | 将差向量、侵入长度和移出向量分开 |
| H3 碰撞方向 | [碰撞方向](09_collision_resolution.md#碰撞方向) | 两条反弹规则、四个边框的备选方案、`vector_direction` 和枚举 | 四个单位方向的点积比较，保留《变换》链接 | 点积给出夹角余弦。方向定义为向外，画布 y 轴向下 |
| H3 AABB - 圆碰撞检测 | [AABB - 圆碰撞检测](09_collision_resolution.md#aabb---圆碰撞检测) | 元组、最近点、检测、遍历与轴向响应。B 后按空格看球落出场景 | 轴向侵入量、角点与盒内特例 | 用 `using` 与结构化绑定代替 `typedef` 和按序号读取。坚固砖保留并反弹 |
| H2 玩家 - 球碰撞 | [玩家 - 球碰撞](09_collision_resolution.md#玩家---球碰撞) | 1 后发射，D 移动挡板接球。`bounce_on_paddle` 计算有符号比例和候选速度 | 半宽 50，强度 2，保存旧速率并归一化 | 修正「正交化」，区分速度与速率，限制边缘偏移 |
| H3 粘板 | [粘板](09_collision_resolution.md#粘板) | C 进入对照，N 单步或空格播放。左侧 `reverse`，右侧 `separate` | 原视频 1，复现球心进入挡板后的反复翻转 | 负 y 向上，修正后推回上沿并限制再次响应 |
| H3 底部边界 | [底部边界](09_collision_resolution.md#底部边界) | 完整模式失球后 `reset_level`、`reset_player`，保留原 Game 头文件及实现链接 | 原视频 2，比较 y = 575 和 y = 600 | 整球出界才复位，从内存中的初始布局恢复砖块 |
| H2 一些注意事项 | [一些注意事项](09_collision_resolution.md#一些注意事项) | 高速穿透、同时碰撞与角点误判，分离轴定理与 Box2D | 离散步长和碰撞时刻 | 同一分量翻转两次才会抵消，区分静态相交与连续检测 |
| 本仓库补充 | [本仓库示例](09_collision_resolution.md#本仓库示例)、[整体回顾](09_collision_resolution.md#本章整体回顾) | 四份已有布局，三种演示，P 暂停、N 单步、R 复位 | 流程图、3 张实测截图 | 粘板对照从相同嵌入状态开始，只计一页 |

### 碰撞处理修订依据

- 参考 [GLM 1.0.1 几何函数](https://github.com/g-truc/glm/blob/1.0.1/glm/detail/func_geometric.inl)核对点积、长度和归一化。元组中的差向量为最近点减圆心，取反后选移出方向。球心在盒外时，沿两点连线的侵入长度为半径减距离，按轴推出时使用对应分量的绝对值。球心位于盒内或边界时选择最近的面，补上球心到面的距离，不归一化零向量。
- 本篇按中英文碰撞处理代码把相切纳入检测，上节的圆形检测用严格小于。示例对仍在接近的速度分量做反转。挡板响应以初始水平速度乘 [−1, 1] 内的触球比例和强度，再恢复原速率。中英文的“正 y”均与代码负号冲突。这里按左上角原点采用负 y，额外移到挡板上方，避免向上运动时重复反弹。
- 按英文[头文件](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/game_collisions.h)和[实现](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/game_collisions)核对方向、砖块销毁、挡板和重置流程。底边判断使用外接矩形左上角。完整模式按当前布局的已加载副本复位，B 模式单独保留未加入挡板响应和自动复位的中间案例。
- 依据[分离轴定理的适用范围](https://textbooks.cs.ksu.edu/cis580/04-collisions/04-separating-axis-theorem/index.html)、[Box2D 模拟](https://box2d.org/documentation/md_simulation.html)和[碰撞时刻](https://box2d.org/documentation/md_collision.html)修正“几乎所有场景”和“与时间步无关”的说法。Box2D 仅作延伸阅读。按 [GLFW 3.4](https://www.glfw.org/docs/3.4/input_guide.html)计时，单帧计入最多 0.1 秒，球按 1/120 秒推进。[OpenGL 3.3 Core](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)的视口变换不改变逻辑画布中的碰撞坐标。

### 碰撞处理验证

- Windows 下以 `mingw-gcc-debug`、`mingw-gcc-release` 执行 `cmake --preset` 和 `cmake --build --preset` 增量构建。两配置各 52 个可执行目标，本批运行新增目标。着色器同内容副本通过 `glslang -l` 链接。
- 每个配置采集 22 张正式窗口客户区截图。核对 1–4、A/D、F、空格、B、C、P、N、R、Esc。B 模式第一关处理一次砖块碰撞后落出画布。完整模式保持挡板不动时失球并恢复初始画面，向右移动挡板能接到第一次反弹。粘板对照 60 步后左边响应 60 次、右边 1 次。两配置 14 组固定状态逐像素一致。901 × 501、523 × 691 客户区居中留边，恢复 800 × 600 后画面一致。
- Release 临时副本验证四面反弹、相切后分离、角点并列、圆心在边上和盒内、坚固砖保留、七处触板偏移的方向及速率、贴板不反弹和整球出界。模拟 30、60、144 帧/秒均能失球复位。缺失球纹理时打印路径并返回 1。
- 11 段 C++ 逐字匹配 `main.cpp`。原图、视频核对固定版本 Git blob。两段 MP4 保留为本地 GFM 链接，Windows Media Foundation 分别解码 137 和 297 帧。原例两个代码查看器链接均返回 HTTP 200。73 份 Markdown 的 2,240 个本地引用（含 494 个锚点）检查通过。

## 第 29 批碰撞检测

[固定底本](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/06%20In%20Practice/2D-Game/05%20Collisions/02%20Collision%20detection.md)为 `LearnOpenGL-CN/LearnOpenGL-CN` 的 `new-theme` 分支，提交 `331560886468e28f28326429334fc48470f9c27b`，路径 `docs/06 In Practice/2D-Game/05 Collisions/02 Collision detection.md`，Git blob `447ecce4b5b46aaa22ba2ddb77a137cf238926cf`。按[中文站](https://learnopengl-cn.github.io/06%20In%20Practice/2D-Game/05%20Collisions/02%20Collision%20detection/)的顺序对照[英文原文](https://learnopengl.com/In-Practice/2D-Game/Collisions/Collision-detection)。下表使用[本例源码](../../apps/07_in_practice/08_collision_detection/main.cpp)和[媒体编号](../img/07/README.md#08-碰撞检测)。

| 上游段落 | 本地位置 | 案例与操作 | 图示与计算 | 状态与修订 |
| --- | --- | --- | --- | --- |
| H1 碰撞检测 | [碰撞检测](08_collision_detection.md#碰撞检测) | 原注、顶点数据与简单碰撞外形、近似带来的误判 | 补充硬币和正方形的类比 | 区分能包住物体与能贴合轮廓 |
| H2 AABB - AABB 碰撞 · 包围盒和投影 | [AABB - AABB 碰撞](08_collision_detection.md#aabb---aabb-碰撞) | 左侧用基类引用调用矩形重载。保留在纸上画矩形验证的建议 | 图 1、2，左上角加尺寸得到右下角，两轴区间分别比较 | 用轴对齐包围盒，区分单轴重叠和双轴重叠。`>=` 包含接触 |
| 同节 · 组织检测和更新 | [左侧运动画面](08_collision_detection.md#aabb---aabb-碰撞) | `do_collisions` 声明及左侧循环，`update` 每步先移动再检测。1 后按空格 | 视频 1，矩形检测销毁砖块 | 跳过已销毁砖，坚固砖仍保留，引出擦角误判 |
| H2 AABB - 圆碰撞检测 · 最近点 | [AABB - 圆碰撞检测](08_collision_detection.md#aabb---圆碰撞检测) | C 查看角部误判、相切和重叠。保留重要提示、标量伪代码、42 与 4.20 两例和分量限制 | 图 3–6，圆心、半径、中心差、半边长、最近点和距离 | 修正限制范围及相对偏移，补回盒中心，说明圆心在盒内的情况 |
| 同节 · 重载及结果 | [右侧运动画面](08_collision_detection.md#aabb---圆碰撞检测) | `closest_point`、圆形重载与右侧循环，按空格比较同一球路 | 视频 2，比较距离和半径 | `<` 排除相切。检测不改变球速，保留下一节碰撞响应引导 |
| 本仓库补充 | [本仓库示例](08_collision_detection.md#本仓库示例)、[整体回顾](08_collision_detection.md#本章整体回顾) | 左右同时显示，两份关卡的销毁状态独立。C 暂停运动查看几何关系 | 流程图、4 张截图、砖角数值推导 | 补充固定步长与漏检限制。标题数字只计可破坏砖 |

### 碰撞检测修订依据

- 中英文说明中的“大于”按矩形代码改为“大于或等于”。包围盒的轴对齐指边与坐标轴平行。球的外接正方形可完全包住圆，却把四角的空白也算在内。`solid` 沿用《关卡》的不可破坏属性。
- 以 [GLM 1.0.1 的 clamp](https://github.com/g-truc/glm/blob/1.0.1/glm/detail/func_common.inl) 和 [length](https://github.com/g-truc/glm/blob/1.0.1/glm/detail/func_geometric.inl) 核对分量限制和长度。标量限制区间按英文示例改为 [3, 6]。`clamped` 为相对偏移，`closest = aabb_center + clamped` 才是画布上的点。圆心在盒内时最近点为圆心。差矢量方向取最近点减圆心，与代码一致。
- 底本注释与返回式对相切的处理不同，采用中英文返回式 `length < radius`。采用何种接触判据由应用决定。按 [C++ 重载决议](https://eel.is/c++draft/over.ics.rank)说明两次调用的静态类型，修正“重载变量”。碰撞后的位置和速度调整称为碰撞响应。
- [GLFW 3.4](https://www.glfw.org/docs/3.4/input_guide.html)提供按键和计时，按[帧缓冲尺寸](https://www.glfw.org/docs/3.4/window_guide.html#window_fbsize)设置两个视口。[OpenGL 3.3 Core](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)的视口变换用于绘制，碰撞由 CPU 在相同的逻辑坐标中计算。初始球心从上一节的 400 左移到 396，保留初速度。每帧最多累计 0.1 秒，每 1/120 秒移动并检测一次，仍可能错过两次采样间的接触。

### 碰撞检测验证

- Windows 上以 `mingw-gcc-debug` 和 `mingw-gcc-release` 执行 `cmake --preset`、`cmake --build --preset` 增量构建。两个配置各有 51 个可执行目标，本批只运行新目标。`glslang -l` 对同内容的 `.vert`、`.frag` 副本链接通过。
- 两个配置各采集 18 张正式客户区截图。检查 1–4、A/D、F、空格、P、C、R、Esc，1091 × 351 和 523 × 691 时两个 4∶3 画面居中留边，恢复 1200 × 450 后与初始画面一致。暂停进入三幅特写再返回，原画面逐像素不变。两个配置对比了 13 组固定状态的图像，像素一致。
- 按 1 后直接发射，分别比较第一关两侧起止画面的 120 个格子中心。左侧消失 18 块，右侧消失 14 块，坚固砖保留。放大特写半径为 100，最近点为 (360, 310)，三次距离约为 113.14、100、89.44。左侧均命中，右侧只在第三次命中。
- Release 临时副本用 20,000 个圆心位置与独立的轴向距离及距离平方判据交叉核对。覆盖边相切、角相切、圆心在盒内、重复检测、坚固砖、复位。模拟 30、60、144 帧/秒均得到 18 和 14。缺球纹理时打印路径并返回 1。
- 6 段 C++ 对应源码，限制函数以概念伪代码和等价公式保留。六图两视频逐个核对底本 Git blob。两段 MP4 以 GFM 本地链接保留，Windows Media Foundation 分别解码 142 和 425 帧。72 份 Markdown 中的 2,187 个本地引用（含 477 个锚点）均可解析。

## 第 28 批球

[固定底本](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/06%20In%20Practice/2D-Game/05%20Collisions/01%20Ball.md)来自 `LearnOpenGL-CN/LearnOpenGL-CN` 的 `new-theme` 分支，提交 `331560886468e28f28326429334fc48470f9c27b`，路径 `docs/06 In Practice/2D-Game/05 Collisions/01 Ball.md`，Git blob `5a319fe0563f9b9b7d288de2c6943ed5ed56aafc`。逐段对照[中文站](https://learnopengl-cn.github.io/06%20In%20Practice/2D-Game/05%20Collisions/01%20Ball/)与[英文原文](https://learnopengl.com/In-Practice/2D-Game/Collisions/Ball)。下表依次列出唯一正文标题下的各段，均对应[球的示例源码](../../apps/07_in_practice/07_ball/main.cpp)。

| 上游段落 | 本地位置 | 案例与操作 | 图示与计算 | 状态与修订 |
| --- | --- | --- | --- | --- |
| H1 球 · 开头至类声明 | [球](07_ball.md#球) | 原注、游戏目的、半径、固定状态、继承和构造 | 直径为半径的两倍 | 按正文实际输入把「任意键」改成空格。保留构造、移动和复位接口 |
| 构造与 Move、底边提示、源码链接 | [球](07_ball.md#球) | `ball_object::move` 更新位置、检查左右和顶部、放回边界。保留重要提示和两个链接 | 位移为速度乘帧间隔，右界为画布宽减直径 | 只反转向外的法向速度分量，顶角同时检查两轴。底部不反弹 |
| 创建球、Update | [球](07_ball.md#球) | 加载 `face`，`on_paddle` 定位，`game::update` 调用 `move` | [球纹理](../../assets/textures/in_practice/awesomeface.png)，半径 12.5，初速度 (100, −350)，左上角 (387.5, 555) | 保留贴板位置公式和更新顺序。补充球心与左上角的区别 |
| ProcessInput、Render、结果与下一节 | [球](07_ball.md#球) | A/D 跟随、空格释放、球最后绘制、穿过砖块和挡板。下一节引出碰撞检测 | [底本原视频](../img/07/07/no_collisions.mp4) | 只销毁可破坏砖的说明留在引出下一节的段落。本节不销毁砖块 |
| 本仓库补充 | [本仓库示例](07_ball.md#本仓库示例)、[本章整体回顾](07_ball.md#本章整体回顾) | 1–4 选布局、F 切换方向、P 暂停、R 复位、Esc 退出 | 正文流程图、[贴板](../img/07/07/lab_start.png)和[穿砖](../img/07/07/lab_bricks.png)实测 | 补充边界处剩余路程、连续输入和单次按键的区别。未引入计命或胜负判定 |

### 球的修订依据

- 中英文开场提到任意键，后文和代码均指定空格。保留 A/D、空格的次序，对照原[头文件](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/ball_object_collisions.h)与[实现](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/ball_object_collisions)。把「潜在地初始化」改为基类先初始化。纹理由资源管理器持有，`std::optional` 延迟构造球，不需要无纹理的默认对象或裸指针。
- 贴板时也可以随挡板移动，只有自由飞行才按速度积分。挡板先限制到 [0, 700]，再按实际位置计算球的左上角。按 [GLFW 3.4 输入和计时](https://www.glfw.org/docs/3.4/input_guide.html)跟踪按下和松开，忽略重复，帧间隔以秒计。本例沿用上一节单帧最多计入 0.1 秒的做法。
- 把「任何边界」「反转球的速度」分别限定为三条边和对应的速度分量。放回边界会舍去越界路程，正文只把保留余程作为进阶讨论。默认从中央发射时，落出画布前横向距离不足以碰墙。靠近右端发射可见右墙反弹，贴板时按 F 镜像水平初速度可复验左墙。
- [GLSL 3.30](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)中的 `gl_Position` 输出齐次顶点位置。[OpenGL 3.3 Core §2.19](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)规定图元裁剪。裁剪不修改 CPU 端运动状态。以左上角纵坐标达到 600 作为完全出界的标记，等待读者复位。[帧缓冲大小](https://www.glfw.org/docs/3.4/window_guide.html#window_fbsize)只改变像素视口。

### 球的验证

- Windows 上以 `mingw-gcc-debug` 和 `mingw-gcc-release` 分别执行 `cmake --preset` 和 `cmake --build --preset` 增量构建，各有 50 个可执行目标。本批运行新目标。两份外部着色器以同内容的 `.vert`、`.frag` 副本通过 `glslang -l` 链接。
- 每个配置采集 18 张正式窗口客户区截图，检查 1–4、A/D、F、空格、P、R、Esc。贴板时球心的横坐标为 50、400、750，纵坐标均为 567.5。按 P 暂停后移动键不改变画面。检查两侧墙和顶边反弹、穿过砖块、出界显示 `Out`、复位。901 × 501 和 523 × 691 客户区均居中留边，恢复 800 × 600 后画面与初始一致。两配置对比固定状态的像素，运动帧按轨迹判断。
- Release 临时副本另测贴板静止、初速度、相反方向同按、发射后不再跟随、两个顶角同时反转、零时间步、穿过挡板、完全出界与复位。缺失球纹理时打印路径并返回 1。
- 正文 9 段 C++ 逐字对照 `main.cpp`。按[媒体记录](../img/07/README.md#07-球)核对纹理与视频的 Git blob。视频以 GFM 链接保留，使用 Windows Media Foundation 解码 178 帧。两个原始源码链接均返回 HTTP 200。

## 第 27 批关卡

[固定底本](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/06%20In%20Practice/2D-Game/04%20Levels.md)为 `LearnOpenGL-CN/LearnOpenGL-CN` 的 `new-theme` 分支，提交 `331560886468e28f28326429334fc48470f9c27b`，路径 `docs/06 In Practice/2D-Game/04 Levels.md`，Git blob `5e79f0e93f7162134dc8c88ba2c936d94d385f5d`。按[中文站](https://learnopengl-cn.github.io/06%20In%20Practice/2D-Game/04%20Levels/)原顺序对照[英文原文](https://learnopengl.com/In-Practice/2D-Game/Levels)。以下各项共用[关卡目标](../../apps/07_in_practice/06_levels/main.cpp)。[图片记录](../img/07/README.md#06-关卡)区分原图、自制纹理及窗口实测。

| 上游小节 | 本地位置 | 案例与操作 | 图示与计算 | 状态与修订 |
| --- | --- | --- | --- | --- |
| H1 关卡 · 开头至矩阵示例 | [关卡](06_levels.md#关卡) | 原注、四项设计要求、`game_object` 与 `game_level`、0 / 1 / 大于 1 的含义。按 5 读取 [example.lvl](../../assets/levels/example.lvl) | 图 1，3 行 6 列，中排两处空位 | 矩阵逐格一致。速度是向量，精灵引用资源管理器中的纹理 |
| H1 关卡 · 加载到自定义关卡 | [关卡](06_levels.md#关卡) | `load` 逐行读取，`init` 按行列定位，区分坚固砖、四色普通砖和白色乘数。`draw` 跳过已销毁的砖，`is_completed` 检查剩余可破坏砖 | 图 2，格宽、格高、位置及灰度乘色 | 修正整数除法、空位和行列含义。X/C、R 与完成状态实测图为补充。[第 46 批](#第-46-批实战章验收)补测截断文件重载失败后保留原关卡 |
| H2 在游戏中 | [在游戏中](06_levels.md#在游戏中) | `levels` 和 `current`，按 1–4 选关，`game::init` 加载背景、笑脸与两种砖。第一关按 P 显示无挡板场景 | 图 3，关卡占上半幅，背景铺满画布 | 保留 Standard、A few small gaps、Space invader、Bounce galore 数据链接和背景署名。索引从 0 开始 |
| H2 玩家挡板 | [玩家挡板](06_levels.md#玩家挡板) | 创建挡板并最后绘制。按 1 后连按两次 P 固定挡板，再按 P 以 A/D 移动 | 图 4、5，100 × 20，初始 (350, 580)，速率 500 单位/秒 | 保留静态与可移动两个阶段，先求位移再限制横坐标 |
| 本仓库补充 | [本仓库示例](06_levels.md#本仓库示例)、[整体回顾](06_levels.md#本章整体回顾) | 按空格循环，R 重读文件。正文就近补充重读失败、按键状态与帧间隔 | 流程图、3 张窗口截图 | 单幅画面均不计入左右对照 |

### 关卡修订依据

- 保留开场原注、类文件链接、矩阵、四关、背景与挡板的讲解顺序。改正「他们」、重复的「首先…先」等字句。类名和函数名在源码说明中换成本例拼写。`GameObject` 的速度用二维向量，挡板的速率用标量。纹理按引用共享，挡板初始坐标在 `init` 前算好。
- 格子尺寸取决于列数和行数，包含空位。中英文代码的高度除法两侧均为整数，按 [C++ 除法规则](https://eel.is/c++draft/expr.mul)会截断。本例先转换类型。用 [`from_chars`](https://eel.is/c++draft/charconv.from.chars) 检查错误码和结束位置，完整读取后才替换原有砖块。
- 中文示例的 `Level = 1` 指向第二关，英文示例从 0 开始。保留四个原数据入口，另对照[英文仓库中的关卡文件](https://github.com/JoeyDeVries/LearnOpenGL/tree/master/resources/levels)。四个代码查看器的关卡页面未能直接打开，未逐一确认其他历史外链。程序采用[自制布局](../../assets/levels/)和夜空、灰度砖块、挡板纹理，保留四类布局的加载与呈现步骤。按顺序各有 8 × 15、8 × 15、9 × 13、6 × 13 格（行 × 列）。第五页另用原矩阵。
- [GLSL 3.30](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf) 的同维向量乘法逐分量计算。[片段着色器](../../apps/07_in_practice/06_levels/sprite.fs)给颜色乘数的 alpha 取 1，保留纹理透明度。[OpenGL 3.3 Core](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) 的混合规则决定透明边缘与背景的合成。示例关闭深度测试并按顺序提交精灵。
- 原程序只在移动前检查边界，仍可能走出画面。按 [GLFW 3.4 输入与计时](https://www.glfw.org/docs/3.4/input_guide.html)记录按下和释放，以秒计时，移动后限制到 [0, 700]。单帧最多计入 0.1 秒是示例选择。[帧缓冲像素尺寸](https://www.glfw.org/docs/3.4/window_guide.html#window_fbsize)用于调整视口，逻辑画布固定为 800 × 600。

### 关卡验证

- 在 Windows 下分别用 `mingw-gcc-debug`、`mingw-gcc-release` 执行 `cmake --preset` 与 `cmake --build --preset` 增量构建。两个配置均生成 49 个可执行目标。本批只运行新目标。`glslang -l` 另对同内容的 `.vert` 和 `.frag` 副本做链接检查。
- 两个配置各采集 18 张正式目标客户区图像，同一操作的像素逐一相同。两个配置各逐格核对五份矩阵共 453 个格子的中心像素，空位、坚固砖和四种颜色与编号相符。检查 1–5、空格从第 5 页回到第 1 页、P 隐藏和固定、A/D 移动、X/C、R、切页保留进度及 Esc 正常退出。第 5 页非空格中心计数 16 → 15 → 6，完成后只剩第一行，重读恢复 16 块。
- 与隐藏挡板画面对比，挡板在画布底部第 580–599 行，左端、居中、右端分别占第 0–99、350–449、700–799 列。901 × 501 与 523 × 691 客户区按 4∶3 居中留黑边，恢复 800 × 600 后像素与初始画面相同。
- Release 临时副本使用独立关卡路径。启动缺文件时返回 1 并打印路径。重读空文件、空行、列数不齐、负数、无符号整数溢出、数字夹字符、纯空白行、小数均报告失败并保留已销毁砖块的状态。另检查全空位、全坚固砖、混合空白符、编号 6 默认白色和 A/D 同按抵消。
- 正文 14 段 C++ 逐字匹配 `main.cpp`。5 张原图与底本 Git blob 一致。核对本地链接、锚点、图片和代码块格式。

## 第 26 批渲染精灵

[固定底本](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/06%20In%20Practice/2D-Game/03%20Rendering%20Sprites.md)为 `LearnOpenGL-CN/LearnOpenGL-CN` 的 `new-theme` 分支，提交 `331560886468e28f28326429334fc48470f9c27b`，路径 `docs/06 In Practice/2D-Game/03 Rendering Sprites.md`，Git blob `573cfb481c7eca38546fe3acffb316ed1edca4c3`。按[中文站](https://learnopengl-cn.github.io/06%20In%20Practice/2D-Game/03%20Rendering%20Sprites/)的顺序对照[英文原文](https://learnopengl.com/In-Practice/2D-Game/Rendering-Sprites)。各页均在 [`07_in_practice__05_rendering_sprites`](../../apps/07_in_practice/05_rendering_sprites/main.cpp) 内切换。图号按[原图及纹理清单](../img/07/README.md#05-渲染精灵)排列。

| 底本标题 | 本地小节 | 案例、图示与核校结果 |
| --- | --- | --- |
| H1 渲染精灵 | [渲染精灵](05_rendering_sprites.md) | 保留译稿提示、精灵定义、手工设置形状的局限与抽象渲染类的动机。修正原作者姓名拼写 |
| H2 2D投影矩阵 | [2D投影矩阵](05_rendering_sprites.md#2d投影矩阵) | 图 1，三页共用 `game::init`。保留六参数正射投影、左上角原点与像素对应关系。补充 x、y 映射式、三个坐标点和视口缩放说明 |
| H2 渲染精灵 | [渲染精灵](05_rendering_sprites.md#渲染精灵-1) | 固定视角提示、两个着色阶段、单个 vec4 属性、颜色乘数、渲染器声明与默认参数。保留前一篇从文件加载资源的步骤，渲染器持有程序引用。第 3 页补充白色与绿色乘数的对照 |
| H3 初始化 | [初始化](05_rendering_sprites.md#初始化) | `init_render_data` 上传六个位置与 UV，三个页面共享 VAO 和 VBO。保留左上角定位和缩放说明，补充绕序、纹理方向、属性引用和释放时机 |
| H3 渲染 | [渲染](05_rendering_sprites.md#渲染) | 图 2，`draw_sprite` 完整变换及绘制，保留头文件与实现链接。分解半尺寸平移、旋转和逆平移，补充矩阵公式。第 2 页用支点 (0,0) 和 (0.5,0.5) 比较，灰框标初始矩形，青色十字标固定点 |
| H2 你好，精灵 | [你好，精灵](05_rendering_sprites.md#你好精灵) | 图 3 与独立笑脸纹理链接。保留加载、采样器、投影、渲染器构造、RGBA 纹理和游戏类链接。第 1 页沿用 (200,200)、300 × 400、45°、绿色。用 `std::optional` 管理渲染器的构造和销毁，说明旋转前左上角与旋转后顶点的区别 |

### 精灵技术核校

- 按 [OpenGL 3.3 Core](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) 的裁剪、坐标变换、顶点数组、面剔除和混合规则，以及 [GLSL 3.30](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf) 的向量乘法规则核校。投影输出为裁剪坐标，本例 w 为 1。y 从 0 到 600 对应 NDC 从 +1 到 −1。投影翻转绕序后保留默认逆时针正面。固定视角下可省去单位观察矩阵。
- [GLM 1.0.1 投影实现](https://github.com/g-truc/glm/blob/1.0.1/glm/ext/matrix_clip_space.inl)、[矩阵变换实现](https://github.com/g-truc/glm/blob/1.0.1/glm/ext/matrix_transform.inl)及[角度参数](https://github.com/g-truc/glm/blob/1.0.1/glm/ext/matrix_transform.hpp)用于核对矩阵乘法顺序、单位矩阵和角度转弧度。按 [GLFW 3.4](https://www.glfw.org/docs/3.4/window_guide.html#window_fbsize) 的帧缓冲像素尺寸设置视口。
- 原例的 3 个查看器链接均保留。精灵渲染器实现页本次未能直接读取，已另附[英文仓库实现](https://github.com/JoeyDeVries/LearnOpenGL/blob/master/src/7.in_practice/3.2d_game/0.full_source/sprite_renderer.cpp)对照。底本纹理和入门章同名图片的 alpha 数据不同，另存到实战纹理目录，未改动前面章节。

### 渲染精灵验证

- **构建与文档**　`mingw-gcc-debug`、`mingw-gcc-release` 配置及增量构建通过，各有 48 个可执行目标。本批只运行新增目标。核对 9 段 C++ 与 [`main.cpp`](../../apps/07_in_practice/05_rendering_sprites/main.cpp)、2 段 GLSL 与实际读取的 [`sprite.vs`](../../apps/07_in_practice/05_rendering_sprites/sprite.vs)、[`sprite.fs`](../../apps/07_in_practice/05_rendering_sprites/sprite.fs)。glslang 独立编译、链接通过。3 张原图和 1 张纹理按 Git blob 验证。本地链接、图片与锚点检查通过，`clang-format` 和 `git diff --check` 无错误。
- **正式窗口**　两种配置均无参数启动，空格循环三页，A、D 调至 0° 与 90°，继续按键不越界，R 恢复 45°。第 1 页从 800 × 600 调到 901 × 501、523 × 691 再恢复。两配置对应的 10 组画面逐字节一致，回绕、复位和恢复尺寸均还原原画面。Esc 退出码为 0，标准错误为空。
- **视觉**　核看[原例](../img/07/05/lab_sprite.png)、[支点对照](../img/07/05/lab_pivot.png)和[颜色对照](../img/07/05/lab_color.png)。0°、45°、90° 时两个十字分别固定在 (194,204) 和 (600,300)。第 3 页对应位置的 RGB 从 (254,222,87) 变为 (0,222,0)，透明角落的浅、深灰格颜色保持一致。
- **临时 Release 副本**　OpenGL 3.3.0 NVIDIA 610.88。读回 uniform，画布两角投影为 (−1,1)、(1,−1)，第 1 页模型变换后的中心为 (350,400)，原左上角顶点约为 (385.355,152.513)。确认背面剔除、混合开启，深度测试关闭。模拟缺着色器、编译失败、链接失败、无效 uniform、缺纹理、纹理上传错误及 VBO 分配参数错误，均有相应诊断并返回失败。未增加正式测试入口。

## 第 25 批二维游戏入门

沿用 `LearnOpenGL-CN/LearnOpenGL-CN` 的 `new-theme` 分支，完整提交 `331560886468e28f28326429334fc48470f9c27b`。源目录是 `docs/06 In Practice/2D-Game/`。以下各节按固定 Markdown 和中文站顺序核对，图片来源及哈希见[图片记录](../img/07/README.md#03-breakout)。

| 本地篇目 | 固定源文件及 Git blob | 站点对照 |
| --- | --- | --- |
| [03 Breakout](03_breakout.md) | [`01 Breakout.md`](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/06%20In%20Practice/2D-Game/01%20Breakout.md) · `fcd2364d37714cbf1096091bba9d388a5bddf220` | [中文站](https://learnopengl-cn.github.io/06%20In%20Practice/2D-Game/01%20Breakout/) · [英文原文](https://learnopengl.com/In-Practice/2D-Game/Breakout) |
| [04 准备工作](04_setting_up.md) | [`02 Setting up.md`](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/06%20In%20Practice/2D-Game/02%20Setting%20up.md) · `0c5963b497261da28e41f21315621fac2a2a8938` | [中文站](https://learnopengl-cn.github.io/06%20In%20Practice/2D-Game/02%20Setting%20up/) · [英文原文](https://learnopengl.com/In-Practice/2D-Game/Setting-up) |

| 底本标题 | 本地小节 | 案例、图示与核校结果 |
| --- | --- | --- |
| H1 Breakout | [Breakout](03_breakout.md) | 技术演示过渡到实际应用、主机版图 1、六项机制、突破砖墙和名称解释。按[美国经典街机博物馆](https://www.classicarcademuseum.org/breakout)纠正中英文将 1976 年街机版与主机版混为一谈的表述。区分左右要保留水平偏移的符号 |
| H1 OpenGL Breakout | [OpenGL Breakout](03_breakout.md#opengl-breakout) | 单 H1 格式下保留为 H2。六项目标、预期画面图 2、入门和帧缓冲前置阅读、下一节链接。限定 GPU 负责渲染，补充一帧的流程和漏检示意。无独立源码案例 |
| H1 准备工作 | [准备工作](04_setting_up.md) | 保留译稿尚未重写的提示和设计选择提示。`game` 声明、尺寸、动作、三个状态、初始化、输入、更新与绘制。保留原例空函数阶段及两个链接。窗口层转换动作，游戏对象不依赖 GLFW 类型 |
| H2 工具类 | [工具类](04_setting_up.md#工具类) | 保留着色器与纹理的四个链接。`shader` 支持两段或三段源码、编译、链接和 uniform，`texture_2d` 接收 RGBA 字节和尺寸。仅实现 2D 纹理 |
| H2 资源管理 | [资源管理](04_setting_up.md#资源管理) | 保留单一职责、文件加载译注、静态管理的取舍及两个链接。区分共享静态缓存和单例。`game` 持有 `resource_manager`，按名缓存和释放。`init` 直接使用加载返回值，第 2 页按 `test` 再取程序。两个外部着色器文件用于复现文件读取步骤。[第 46 批](#第-46-批实战章验收)补测 NUL、Ctrl+Z 和空文件 |
| H2 程序 | [程序](04_setting_up.md#程序) | 保留[入口程序](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/program)、窗口及回调、时间差、清屏和原图 1。GLAD 替代 GLEW。第 1 页只清屏。第 2 页补充木箱预览、速度与位移计算及复位，不计作左右对照 |

### 框架技术核校

- [GLFW 3.4 上下文](https://www.glfw.org/docs/3.4/context_guide.html)、[键盘与时间](https://www.glfw.org/docs/3.4/input_guide.html)、[帧缓冲尺寸](https://www.glfw.org/docs/3.4/window_guide.html#window_fbsize)用于核对函数加载顺序、按键重复与未知键、秒和像素。窗口可缩放，保持 800 × 600 逻辑画布。单帧上限 0.1 秒为本例选择。
- [OpenGL 3.3 Core](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)与 [GLSL 3.30](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)用于核对对象生命期、VAO、`gl_VertexID`、正面绕序、深度比较及混合。英文正文只提到混合，配套入口还启用了面剔除，本例保留两项。按 §4.1.5 说明相等深度在 `GL_LESS` 下的结果，避免断言一定发生深度冲突。
- [原资源管理实现](https://github.com/JoeyDeVries/LearnOpenGL/blob/master/src/7.in_practice/3.2d_game/0.full_source/resource_manager.cpp)使用静态表和显式清理。这里利用局部游戏对象的析构顺序，避免退出窗口之后才释放 OpenGL 资源。原例的 9 个代码查看器链接均保留。直接请求返回 HTTP 406，网页检索能读取部分页面，未能逐一确认可用性。正文另附[英文仓库的完整版本](https://github.com/JoeyDeVries/LearnOpenGL/tree/master/src/7.in_practice/3.2d_game/0.full_source)备用。

### 准备工作验证

- **构建**　`mingw-gcc-debug`、`mingw-gcc-release` 配置及增量构建通过，各有 47 个可执行目标。此批只运行[新增目标](../../apps/07_in_practice/04_setting_up/main.cpp)。使用已有 stb、GLFW、GLAD、GLM 和入门章的 `container.jpg`，没有新增 Conan 依赖。
- **窗口**　两个正式版本无参数启动，第 1 页客户区全黑。空格切到第 2 页，木箱居中。按住 A、D 到达左右边界，800 × 600 画面中横向范围分别为 0–255、544–799。两次 R 都恢复至 272–527。调整至 901 × 501 和 523 × 691 后保持正方形，恢复原尺寸、回绕和重新进入预览均符合预期。两配置的 11 组对应画面逐字节一致，Esc 退出码为 0，标准错误为空。[实测截图](../img/07/04/lab_preview.png)取自 Release。
- **补充验证**　临时 Release 副本报告 OpenGL 3.3.0 NVIDIA 610.88。测试了同名资源复用、缺名查询、带几何阶段的链接、未知键及重复事件、混合与剔除启用和深度测试关闭、离开作用域后的绑定状态。缺着色器文件、编译错误、同名 uniform 类型冲突导致的链接错误、无效 uniform、缺纹理、无效上传宽度均输出对应诊断并返回失败。未向正式程序添加测试入口。
- **文档与资源**　从 [`main.cpp`](../../apps/07_in_practice/04_setting_up/main.cpp) 摘录 15 段 C++，逐字核对缩进和注释。[顶点](../../apps/07_in_practice/04_setting_up/preview.vs)和[片段](../../apps/07_in_practice/04_setting_up/preview.fs)着色器由正式程序加载。两个 GLSL 330 阶段另经 glslang 16.7.0 编译和链接。三张底本图已逐一核对 Git blob，本地链接、锚点和图片路径检查通过。

## 第 24 批文本渲染

固定底本为 [`new-theme` 分支的 `docs/06 In Practice/02 Text Rendering.md`](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/06%20In%20Practice/02%20Text%20Rendering.md)，commit `331560886468e28f28326429334fc48470f9c27b`，Git blob `b68c78d271151b3057b8861efb40f97400439250`。对照[中文站](https://learnopengl-cn.github.io/06%20In%20Practice/02%20Text%20Rendering/)和[英文原文](https://learnopengl.com/In-Practice/Text-Rendering)。以下各页均在[同一目标](../../apps/07_in_practice/02_text_rendering/main.cpp)内按空格切换，图号按[原图清单](../img/07/README.md#02-文本渲染)排列。

| 底本标题 | 本地小节 | 案例、图示与核校结果 |
| --- | --- | --- |
| H1 文本渲染 | [文本渲染](02_text_rendering.md) | 保留字符数量、尺寸、特殊符号、竖排与线段、网格、纹理三种思路。补充职责和全景图 |
| H2 经典文本渲染：位图字体 | [经典文本渲染：位图字体](02_text_rendering.md#经典文本渲染位图字体) | 第 1 页，图 1。按 UV 取六个字形、混合成 OpenGL，保留生成器、效率和字符集限制。说明固定的是位图分辨率。图集在启动时生成，补充 O 的格号计算 |
| H2 现代文本渲染：FreeType | [现代文本渲染：FreeType](02_text_rendering.md#现代文本渲染freetype) | 三页共用 `load_font`。图 2 和五项度量表。保留安装与头文件提示、加载字体面、48 像素、试载 X、下伸部译注、映射表、逐字形生成纹理、行对齐和释放步骤。保留 Arial 来源说明，改用 [Lato](../../assets/fonts/lato/README.md) 和 Conan 链接目标 |
| H3 着色器 | [着色器](02_text_rendering.md#着色器) | `setup` 与 `render`，打包位置和 UV 的译注、采样红通道、颜色 uniform、非预乘混合、正射投影和左下角译注。动态 VBO 预留 6 × 4 个 float。补充固定画布和视口 |
| H3 渲染一行文本 | [渲染一行文本](02_text_rendering.md#渲染一行文本) | 第 2、3 页，图 3–5。完整 `draw_quad`、`render_text` 和两行调用。按度量值生成顶点、更新 VBO、绘制、移动笔尖。补齐独列公式的缩放倍数。第 2 页补充底边和基线对照。第 3 页保留原例文本、坐标、颜色、比例，B 关闭混合，源码链接指向英文仓库 |
| H2 更进一步 | [更进一步](02_text_rendering.md#更进一步) | 动态生成图集对应第 1 页，说明绑定与绘制次数的区别。保留放大、旋转和 Valve 论文，修正 Signed Distance Field 为有符号距离场。补充字符与字形映射的边界 |

### 技术核校

- [FreeType 教程](https://freetype.org/freetype2/docs/tutorial/step1.html)、[字号](https://freetype.org/freetype2/docs/reference/ft2-sizing_and_scaling.html#ft_set_pixel_sizes)和[字形度量](https://freetype.org/freetype2/docs/glyphs/glyphs-3.html)给出包含路径、名义尺寸、基线与笔尖语义。[宽度传 0](https://github.com/freetype/freetype/blob/VER-2-14-3/src/base/ftobjs.c#L3328-L3329) 时沿用高度对应的名义尺寸，实际字形宽高由光栅化决定。
- 按[字符映射](https://freetype.org/freetype2/docs/reference/ft2-character_mapping.html#ft_get_char_index)、[字形槽](https://freetype.org/freetype2/docs/reference/ft2-glyph_retrieval.html)和[位图布局](https://freetype.org/freetype2/docs/reference/ft2-basic_types.html#ft_bitmap)处理。ASCII 0–127 中略过控制字符，检查缺字，空格只前进。`FT_LOAD_RENDER` 请求渲染，检查实际灰度格式。前进量按本例的 26.6 定点数除以 64，下一次加载前复制数据。
- [OpenGL 3.3 Core](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) §3.7.1、§3.8、§4.1.7 和 [GLSL 3.30](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)用于核对像素解包、纹理和混合。中英文均把默认行对齐误写为纹理大小限制。紧密单通道数据使用解包对齐 1，`GL_RED`、`GL_UNSIGNED_BYTE` 输入存到 `GL_R8`。灰度覆盖率经 `.r` 传给 alpha。关闭混合仍写入 RGB。
- [GLM 1.0.1 正射投影](https://github.com/g-truc/glm/blob/1.0.1/glm/ext/matrix_clip_space.inl)和 [GLFW 3.4 帧缓冲尺寸](https://www.glfw.org/docs/3.4/window_guide.html#window_fbsize)用于核对窗口与画布的关系。

### 文本渲染验证

- **构建**　两个 MinGW GCC 预设分别重新执行 `conan install`、配置和增量构建，全工程均有 46 个可执行目标。本批只运行新增正式目标。`clang-format` 检查通过。glslang 16.7.0 单独编译并链接两段 GLSL 330 成功。
- **正式窗口**　两个配置均无参数启动，空格循环三页。第 2 页从 800 × 600 改为 901 × 501、523 × 691 再恢复，基线画面恢复一致。第 3 页 B 关闭及恢复混合，关闭后翻页再进入时默认开启。Esc 退出码均为 0，标准错误为空。两配置的 9 组对应客户区像素一致。核看[图集](../img/07/02/lab_atlas.png)、[基线](../img/07/02/lab_baseline.png)、[文字](../img/07/02/lab_blend.png)与[矩形](../img/07/02/lab_quads.png)。
- **临时 Release 副本**　字体路径不存在、模拟第 70 号码位缺字、上传宽度为负、查询无效 uniform 均报告对应错误并返回失败。正常上传及缺字、上传错误时，预设的解包对齐 8 均恢复为 8。缓存含 95 条记录、94 张独立纹理。空格前进 12 像素，X 位图 31 × 35，g、p、q 的高度和顶部距离分别为 33、25 像素。仅为本机随附字体实测。
- **文档**　20 段 C++、2 段 GLSL 连同缩进及注释逐字匹配对应源码。5 张原图的 Git blob 已核对。4 张实测图取自 Release 正式目标。本地链接、锚点与图片路径检查通过。历史外链未逐一测试。

## 第 23 批调试

底本为下表第 01 篇 `docs/06 In Practice/01 Debugging.md`，Git blob `32c0c2a99bad1d0063b23fc0dda6e205f4325b4e`。按[中文站](https://learnopengl-cn.github.io/06%20In%20Practice/01%20Debugging/)的讲解顺序逐节对照[英文原文](https://learnopengl.com/In-Practice/Debugging)。图号按[原图清单](../img/07/README.md)排列。操作见[章节索引](README.md#窗口操作)。

| 底本标题 | 本地小节 | 案例、图示与核校结果 |
| --- | --- | --- |
| H1 调试 | [调试](01_debugging.md) | 保留视觉错误的引入，限定 GLSL 调试能力。全景图和职责说明为补充 |
| H2 glGetError() | [glGetError()](01_debugging.md#glgeterror) | D，图 1。保留全表、栈下溢与检查区间两处译注、分布式提示、四次查询、宏和错误绑定。按 3.3 Core §2.5 说明读取与清除范围，区分旧栈操作。补充 GLAD 后置检查 |
| H2 调试输出 | [调试输出](01_debugging.md#调试输出) | M。保留 4.3 与扩展提示，按能力判断，不沿用对平台支持的猜测 |
| H3 GLFW中的调试输出 | [GLFW中的调试输出](01_debugging.md#glfw中的调试输出) | 创建前提示、失败重试、实际标志、性能提示、函数地址、回调字段和 ID。保留四个示例 ID，不对所有驱动硬编码屏蔽。纠正同步输出枚举 |
| H3 过滤调试输出 | [过滤调试输出](01_debugging.md#过滤调试输出) | F、D，图 2。先禁用所有类别，再开启 API 高严重等级错误 |
| H3 回溯调试错误源 | [回溯调试错误源](01_debugging.md#回溯调试错误源) | D，图 3。同步回调断点与调用栈 |
| H3 自定义错误输出 | [自定义错误输出](01_debugging.md#自定义错误输出) | 应用插入中等级消息，区别于错误标记。保留[源程序排错练习](https://github.com/JoeyDeVries/LearnOpenGL/blob/master/src/7.in_practice/1.debugging/debugging.cpp)，D 隔离复现错误纹理目标、缺少当前程序两种故障 |
| H2 调试着色器输出 | [调试着色器输出](01_debugging.md#调试着色器输出) | 第 2 页与 R，图 4。保留正 X、正 Z 判断。另用实测正反面两图解释负分量截断及映射公式，纠正黑色必然代表传值失败的推断。[第 46 批](#第-46-批实战章验收)补充三角形与辅助点线的法线检查 |
| H2 OpenGL GLSL参考编译器 | [OpenGL GLSL参考编译器](01_debugging.md#opengl-glsl参考编译器) | C，图 5。保留六种后缀、命令与错误输出。纠正工具拼写与阶段版本，不按厂商判断驱动宽严 |
| H2 帧缓冲输出 | [帧缓冲输出](01_debugging.md#帧缓冲输出) | 第 3 页，图 6 及本地预览。保留纹理附件提示、两阶段源码和助手函数。矩形一次初始化，视口控制位置，补充读写反馈和解码。[第 46 批](#第-46-批实战章验收)说明默认帧缓冲的恢复时机 |
| H2 外部调试软件 | [外部调试软件](01_debugging.md#外部调试软件) | 保留捕获、性能与资源检查用途，避免把工具实现一概描述为注入驱动 |
| H3 RenderDoc | [RenderDoc](01_debugging.md#renderdoc) | 图 7。启动、抓帧、管线与事件检查，补充第 3 页跟踪纹理的方法 |
| H3 CodeXL | [CodeXL](01_debugging.md#codexl) | 图 8。保留历史使用方式，注明 AMD 已归档 |
| H3 NVIDIA Nsight | [NVIDIA Nsight](01_debugging.md#nvidia-nsight) | 图 9。区分旧 IDE 集成与独立工具，保留 VOGL、APItrace |
| H2 附加资源 | [附加资源](01_debugging.md#附加资源) | 黑屏排查与调试输出两条资源，更新 Vallentin 链接 |

依据包括 [OpenGL 3.3 Core](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)、[GLSL 3.30](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)、[KHR_debug](https://registry.khronos.org/OpenGL/extensions/KHR/KHR_debug.txt)、[ARB_debug_output](https://registry.khronos.org/OpenGL/extensions/ARB/ARB_debug_output.txt)、[GLFW 3.4 窗口提示](https://www.glfw.org/docs/3.4/window_guide.html)与[入口加载](https://www.glfw.org/docs/3.4/context_guide.html)。工具状态见 [glslang](https://github.com/KhronosGroup/glslang)、[RenderDoc](https://github.com/baldurk/renderdoc)、[CodeXL 归档](https://github.com/GPUOpen-Archive/CodeXL)和 [Nsight Graphics](https://developer.nvidia.com/nsight-graphics)。

### 实现验证

- **构建与窗口**　MinGW GCC 16.2，`mingw-gcc-debug`、`mingw-gcc-release`，驱动报告 OpenGL 3.3.0 NVIDIA 610.88。两个版本均无参数启动，GLFW 调试属性与调试位均为 1。空格循环三页、R 切换正反面、1080×600 缩至 901×501 再恢复，Esc 退出码为 0。两个版本的 8 组对应客户区画面逐字节相同，编译反例后和翻页回绕后恢复的光照图与初始帧相同。
- **错误与过滤**　D 的轮询序列为 `0, 1280, 1281, 0, 1280, 1280, 1282`。本机 KHR、ARB 的 All 各收到 5 条高严重等级 API 错误和 1 条应用消息。High 均保留 5 条 API 错误，纯轮询没有回调。初测切到 ARB 后丢失回调，修复了两套入口共用总开关时的启停逻辑并复测。消息数与 ID 不作为跨驱动保证。
- **回溯与 GLSL**　GDB 18.1 条件断点命中 `debug::on_message`，经 GLAD 回到 `diagnose` 的错误 `glTexImage2D` 调用。C 报告第 4 行未声明的 `missing_position`。glslang 16.7.0 独立校验四段有效着色器均返回 0，反例返回 2。工具只用于本次核验，不参与工程构建。
- **兼容与失败**　临时 Release 副本模拟首次窗口创建失败并屏蔽两种扩展，重试普通 3.3 Core 成功，GLFW 调试属性为 0。D 仍得到相同序列，三页正常切换。另模拟缺失 OBJ、检查空帧缓冲，两次分别报告路径和不完整状态 36055，均返回 1。

## 第 22 批底本盘点（历史）

以下为编写前的盘点，现状见[当前进度](#当前进度)。

第 22 批只盘点底本。中文源码目录中实战编号为 06，PBR 编号为 07。本仓库将实战接在[第 06 章 PBR](../06_pbr/README.md)之后。前两篇为独立专题，其余 13 篇构成连续的二维游戏案例。三篇碰撞教程分别计数。

- **内容待补齐**　15 篇均未编写。下表保留原标题及层级，列出后续逐节核校的讲解、案例和资源。尚未完成整章英文与规范核校。
- **实现待补齐**　尚无本章程序、素材或运行记录。表中编号仅用于盘点，未分配本地文件、构建目标或按键。落地时逐节补入本地标题、源码与窗口操作、图示、修订依据及验证结果。
- **版本**　[中文 Markdown](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/tree/331560886468e28f28326429334fc48470f9c27b/docs/06%20In%20Practice) 使用 `new-theme` 分支的 `331560886468e28f28326429334fc48470f9c27b`。逐篇核对了文件的 Git blob 哈希。[中文站发布快照](https://github.com/LearnOpenGL-CN/learnopengl-cn.github.io/tree/31958b28800aa5236c0283f82bffd52b9abead39/06%20In%20Practice) 使用 `master` 分支的 `31958b28800aa5236c0283f82bffd52b9abead39`，已核对 15 个对应的 `index.html` 路径，未对比渲染后的全文。

## 篇目与案例

源文件路径相对于 `docs/06 In Practice/`。H1、H2、H3 表示底本标题级别，同级标题按出现顺序列出。图、视频、音频按正文嵌入次数统计，普通下载链接另计。

| 序号与源文件 | 原标题树 | 讲解、案例与推导 | 图 / 视频 / 音频 | 提示 / 译注 |
|---|---|---|---:|---:|
| 01 [`01 Debugging.md`](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/06%20In%20Practice/01%20Debugging.md) | H1 调试 → H2 glGetError() → H2 调试输出 → H3 GLFW中的调试输出 → H3 过滤调试输出 → H3 回溯调试错误源 → H3 自定义错误输出 → H2 调试着色器输出 → H2 OpenGL GLSL参考编译器 → H2 帧缓冲输出 → H2 外部调试软件 → H3 RenderDoc → H3 CodeXL → H3 NVIDIA Nsight → H2 附加资源 | 读出并排空错误标记，定位文件与行号。再做回调、过滤、断点和自定义消息，显示着色器中间值和离屏附件。保留编译器、三种工具、VOGL、APItrace 和两条附加资源。 | 9 / 0 / 0 | 4 / 2 |
| 02 [`02 Text Rendering.md`](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/06%20In%20Practice/02%20Text%20Rendering.md) | H1 文本渲染 → H2 经典文本渲染：位图字体 → H2 现代文本渲染：FreeType → H3 着色器 → H3 渲染一行文本 → H2 更进一步 | 从位图字体过渡到 FreeType。保留基线和字形度量图、字号、单通道纹理、行对齐、字形前进量、投影、混合、动态四边形、图集与距离场论文。 | 5 / 0 / 0 | 1 / 3 |
| 03 [`2D-Game/01 Breakout.md`](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/06%20In%20Practice/2D-Game/01%20Breakout.md) | H1 Breakout → H1 OpenGL Breakout | 两段 H1 分别交代原游戏的规则与本系列的目标。包括挡板反弹方向、失球、砖块、胜利条件和预期效果。 | 2 / 0 / 0 | 0 / 0 |
| 04 [`2D-Game/02 Setting up.md`](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/06%20In%20Practice/2D-Game/02%20Setting%20up.md) | H1 准备工作 → H2 工具类 → H2 资源管理 → H2 程序 | 交代游戏状态、输入和逐帧时间，依次处理着色器、纹理、资源管理器、初始化、循环与释放。 | 1 / 0 / 0 | 2 / 1 |
| 05 [`2D-Game/03 Rendering Sprites.md`](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/06%20In%20Practice/2D-Game/03%20Rendering%20Sprites.md) | H1 渲染精灵 → H2 2D投影矩阵 → H2 渲染精灵 → H3 初始化 → H3 渲染 → H2 你好，精灵 | 左上角原点与正交投影，纹理四边形与 VAO，平移到中心旋转再移回、缩放、着色与绘制。 | 3 / 0 / 0 | 2 / 0 |
| 06 [`2D-Game/04 Levels.md`](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/06%20In%20Practice/2D-Game/04%20Levels.md) | H1 关卡 → H2 在游戏中 → H2 玩家挡板 | 从数字矩阵和砖块类型推导格子大小与位置。保留四份关卡数据、背景、可破坏砖块、挡板移动与边界。 | 5 / 0 / 0 | 1 / 0 |
| 07 [`2D-Game/05 Collisions/01 Ball.md`](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/06%20In%20Practice/2D-Game/05%20Collisions/01%20Ball.md) | H1 球 | 球的位置、半径、速度、初始贴板、发射和墙面反弹。保留未处理砖块碰撞的中间画面。 | 0 / 1 / 0 | 2 / 0 |
| 08 [`2D-Game/05 Collisions/02 Collision detection.md`](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/06%20In%20Practice/2D-Game/05%20Collisions/02%20Collision%20detection.md) | H1 碰撞检测 → H2 AABB - AABB 碰撞 → H2 AABB - 圆碰撞检测 | 先做两轴区间重叠，再从球心减去盒心，按半尺寸分量限制，求最近点并比较半径。保留两版检测的差异。 | 6 / 2 / 0 | 2 / 0 |
| 09 [`2D-Game/05 Collisions/03 Collision resolution.md`](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/06%20In%20Practice/2D-Game/05%20Collisions/03%20Collision%20resolution.md) | H1 碰撞处理 → H3 碰撞重定位 → H3 碰撞方向 → H3 AABB - 圆碰撞检测 → H2 玩家 - 球碰撞 → H3 粘板 → H3 底部边界 → H2 一些注意事项 | 保留原文从 H1 直接进入 H3 的三节。用点积判断方向，按穿透量移出，按触板偏移改变速度。讲清粘板、重置、穿透、多次反弹、角点误判及 Box2D。 | 1 / 2 / 0 | 1 / 0 |
| 10 [`2D-Game/06 Particles.md`](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/06%20In%20Practice/2D-Game/06%20Particles.md) | H1 粒子 | 从发射器、寿命、速度、颜色推到池中复用、重生、逐帧衰减、着色器偏移与加法混合，恢复混合状态。 | 1 / 1 / 0 | 1 / 0 |
| 11 [`2D-Game/07 Postprocessing.md`](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/06%20In%20Practice/2D-Game/07%20Postprocessing.md) | H1 后期处理 → H2 Shake it | 多重采样离屏绘制、解析到纹理、全屏四边形。保留三种效果及撞击坚硬砖块时的计时与震动。 | 1 / 1 / 0 | 2 / 1 |
| 12 [`2D-Game/08 Powerups.md`](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/06%20In%20Practice/2D-Game/08%20Powerups.md) | H1 道具 → H2 SpawnPowerUps → H2 激活道具 → H2 更新道具 | 六种道具的贴图、生成概率、掉落、拾取、互斥、计时、叠加到期与清理。 | 1 / 1 / 0 | 2 / 1 |
| 13 [`2D-Game/09 Audio.md`](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/06%20In%20Practice/2D-Game/09%20Audio.md) | H1 音效 → H2 irrKlang → H2 添加音乐 → H2 添加音效 | 音频引擎、二维与三维播放、循环背景音乐，区分普通砖、坚硬砖、拾取与挡板的音效。 | 1 / 1 / 5 | 2 / 0 |
| 14 [`2D-Game/10 Render Text.md`](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/06%20In%20Practice/2D-Game/10%20Render%20Text.md) | H1 渲染文本 → H2 玩家生命值 → H2 关卡选择 → H2 获胜 | 回用第 2 篇。对照两种 Y 轴约定、字形纵向偏移与顶点绕序，显示生命数、选关菜单和胜利状态。 | 4 / 0 / 0 | 2 / 0 |
| 15 [`2D-Game/11 Final thoughts.md`](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/06%20In%20Practice/2D-Game/11%20Final%20thoughts.md) | H1 结语 → H2 优化 → H2 开始创作！ | 保留游戏架构讨论、设计模式延伸阅读与译注。图集、实例化、三角形带、空间划分、减少状态切换是原文自选优化练习。 | 0 / 0 / 0 | 1 / 2 |

## 资源与核校重点

- 15 篇共 66 个标题、115 个围栏代码块、25 个提示块和 10 处“译注”标记。第 4–15 篇都有译稿尚未完全重写的提示。
- 原作者为 Joey de Vries。按上表序号，01 由 Krasjet 翻译、AoZhang 校对，02 由 Geequlim 翻译、gjy_1992 和 BLumia 校对。03 由 HHz 翻译，04、05 由 ZMANT 翻译，03–05 均由 Krasjet 校对。06、11–13、15 由包纸翻译，07–09、14 由 aillieo 翻译，10 由 ZMANT 翻译，06–15 均未列校对人。
- 40 处嵌图含 39 处 Markdown 图片和 1 个 HTML 图片。另有 13 条图片资源链接、46 条代码查看器链接（含关卡数据）。9 个视频中 6 个在源码树的 `docs/img/06/Breakout/` 下，3 个指向英文站。5 个音频播放器另有同文件下载链接。转成 GFM 时按目标文件位置重算媒体路径，逐项核实来源、可用性与许可。本批未复制媒体或验证全部外链。
- 推导分散在图、代码和行内公式中。尤其要保留两篇碰撞教程中的向量记号、最近点和碰撞方向推导，粒子篇的坐标、偏移和颜色记号，以及两篇文本教程各自的字形定位计算。
- 《调试》正文中同步输出的枚举拼写有误。[英文案例](https://learnopengl.com/In-Practice/Debugging)和 [KHR_debug](https://registry.khronos.org/OpenGL/extensions/KHR/KHR_debug.txt) 对应 `GL_DEBUG_OUTPUT_SYNCHRONOUS`。在 3.3 上须核对驱动扩展和实际加载的入口，区分 KHR 与 ARB 路径，保留无调试输出时的错误检查。
- 《后期处理》列表的第二个 `shake` 应为 [`confuse`](https://learnopengl.com/In-Practice/2D-Game/Postprocessing)，对应颜色反相和两个坐标轴翻转。《音效》的 `irrklang.png` 误标为 GLM，落地时改正替代文本。字体、音频库和资产的选型与授权待逐篇核实。
