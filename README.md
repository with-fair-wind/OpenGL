# OpenGL Lab

OpenGL Lab 是面向初学者的 Windows 图形编程学习仓库，使用 C++23 和 OpenGL 3.3 Core。中文教程以 [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/) 为底本，结合 [LearnOpenGL 英文原文](https://learnopengl.com/)、官方规范及仓库示例核校。刚开始学习可以从[认识 OpenGL](docs/01_getting_started/01_opengl.md)读起。

## 当前目标

- 使用 CMake 管理构建。
- 使用 `CMakePresets.json` 固定常用构建入口。
- 使用 Conan 2 获取第三方依赖。
- 使用 C++23 编写示例和后续封装代码。
- OpenGL 学习路径先从 OpenGL 3.3 Core Profile 开始。

## 当前进度与教程入口

| 章节与教程 | 篇数 | 主示例 | 可执行目标 | 左右对照页 | 分批记录与待验收项 |
| --- | ---: | ---: | ---: | ---: | --- |
| [01 入门](docs/01_getting_started/README.md) | 10 | 7 | 11 | 按案例切换 | [第 1–4 批](docs/01_getting_started/coverage.md) · [第 40 批](docs/01_getting_started/coverage.md#第-40-批入门章验收) |
| [02 光照](docs/02_lighting/README.md) | 7 | 6 | 6 | 22 | [第 5–6 批](docs/02_lighting/coverage.md) · [第 41 批](docs/02_lighting/coverage.md#第-41-批光照章验收) |
| [03 模型加载](docs/03_model_loading/README.md) | 3 | 3 | 3 | 7 | [第 7 批](docs/03_model_loading/coverage.md) · [第 42 批](docs/03_model_loading/coverage.md#第-42-批模型加载章验收) |
| [04 高级 OpenGL](docs/04_advanced_opengl/README.md) | 11 | 11 | 11 | 48 | [第 8–10 批](docs/04_advanced_opengl/coverage.md) · [第 43 批](docs/04_advanced_opengl/coverage.md#第-43-批高级-opengl-章验收) |
| [05 高级光照](docs/05_advanced_lighting/README.md) | 10 | 10 | 10 | 63 | [第 11–15 批](docs/05_advanced_lighting/coverage.md) · [第 44 批](docs/05_advanced_lighting/coverage.md#第-44-批高级光照章验收) |
| [06 PBR](docs/06_pbr/README.md) | 4 | 3 | 3 | 22 | [第 16–18 批](docs/06_pbr/coverage.md) · [第 45 批](docs/06_pbr/coverage.md#第-45-批-pbr-章验收) |
| [07 实战](docs/07_in_practice/README.md) | 15 | 13 | 13 | 12 | [第 23–36 批](docs/07_in_practice/coverage.md) · [第 46 批](docs/07_in_practice/coverage.md#第-46-批实战章验收) |
| **合计** | **60** | **53** | **57** | **174** | 第 1–46 批已提交 |

入门章的 7 个主示例之外，还有文件着色器教学目标和 3 个练习目标。第 02–06 章有 162 页左右对照。《调试》和《文本渲染》各有 3 页，各自的第 2 页为左右对照。《渲染精灵》的第 2、3 页也是左右对照。《碰撞检测》的四份布局和三幅砖角特写各计一页，《碰撞处理》的粘板对照计一页，合计 174 页。入门章有独立的切换方式，不计入页数。

第 07 章已写[《调试》](docs/07_in_practice/01_debugging.md)、[《文本渲染》](docs/07_in_practice/02_text_rendering.md)、[《Breakout》](docs/07_in_practice/03_breakout.md)、[《准备工作》](docs/07_in_practice/04_setting_up.md)、[《渲染精灵》](docs/07_in_practice/05_rendering_sprites.md)、[《关卡》](docs/07_in_practice/06_levels.md)、[《球》](docs/07_in_practice/07_ball.md)、[《碰撞检测》](docs/07_in_practice/08_collision_detection.md)、[《碰撞处理》](docs/07_in_practice/09_collision_resolution.md)、[《粒子》](docs/07_in_practice/10_particles.md)、[《后期处理》](docs/07_in_practice/11_postprocessing.md)、[《道具》](docs/07_in_practice/12_powerups.md)、[《音效》](docs/07_in_practice/13_audio.md)、[《渲染文本》](docs/07_in_practice/14_render_text.md)和[《结语》](docs/07_in_practice/15_final_thoughts.md)。《Breakout》和《结语》分别是系列引言和回顾，均无独立程序。《准备工作》《关卡》《球》《粒子》《后期处理》《道具》《音效》和《渲染文本》均为单幅画面。

### 验证范围

#### 第 47 批全仓回归与交付审查

**本机运行通过，整章内容和最终观感待人工确认。** 以第 46 批提交 [`bb745d3`](https://github.com/with-fair-wind/OpenGL/commit/bb745d387ef419ed0d9ee315181dcbaa5f471d78) 为基准。Windows、MSYS2 UCRT64 GCC 16.2.0、Intel Iris Xe。Debug 和 Release 各构建并启动 57 个正式程序，覆盖 174 页左右对照。两套配置各采集 272 个状态，包括单幅画面、选关和按键后的状态。

| 章 | 正式目标 | 每套采集状态 | 两套画面一致 | 需对齐时间 | 源码摘录 |
| --- | ---: | ---: | ---: | ---: | ---: |
| [01 入门](docs/01_getting_started/coverage.md#待验收项) | 11 | 33 | 26 | 7 | 97 |
| [02 光照](docs/02_lighting/coverage.md#待验收项) | 6 | 22 | 20 | 2 | 67 |
| [03 模型加载](docs/03_model_loading/coverage.md#待验收项) | 3 | 7 | 4 | 3 | 38 |
| [04 高级 OpenGL](docs/04_advanced_opengl/coverage.md#待验收项) | 11 | 48 | 47 | 1 | 124 |
| [05 高级光照](docs/05_advanced_lighting/coverage.md#待验收项) | 10 | 63 | 63 | 0 | 117 |
| [06 PBR](docs/06_pbr/coverage.md#待验收项) | 3 | 22 | 22 | 0 | 85 |
| [07 实战](docs/07_in_practice/coverage.md#待验收项) | 13 | 77 | 66 | 11 | 184 |
| **合计** | **57** | **272** | **248** | **24** | **712** |

**构建与启动**　复用已有 Conan 工具链和依赖，从两个空目录配置 Ninja。按下列命令构建全部应用，保留原有的根目录 `compile_commands.json`。日常开发和首次安装依赖见[构建指南](docs/build.md)。

```powershell
cmake --preset mingw-gcc-debug -B build/review47/debug -DOPENGL_LAB_ENABLE_WARNINGS_AS_ERRORS=ON
cmake --build build/review47/debug --target apps/all --parallel 6
cmake --preset mingw-gcc-release -B build/review47/release -DOPENGL_LAB_ENABLE_WARNINGS_AS_ERRORS=ON
cmake --build build/review47/release --target apps/all --parallel 6
```

两套编译数据库各有 57 条启用 C++23 和 `-Werror` 的命令，与叶子 CMake 声明、源文件和实际程序逐项匹配。教程中的 58 条启动命令覆盖全部 57 个目标。正式程序均从示例目录外无参数启动，调整客户区至 728×416，操作后恢复初始尺寸，按 Esc 退出。114 次退出码均为 0，标准错误为空。

**画面与时间**　用 `PrintWindow` 采集各程序客户区，比较完整的 32 位像素数据。第 02–06 章走完 162 页并回到首页。第 07 章覆盖 12 页对照，另查发射、暂停、选关和胜利返回。24 处差异涉及动画、运动位置和胜利特效。用相关 18 个目标的本次构建对象重新链接临时副本，仅替换 `glfwGetTime`，固定时间或每次推进 50 毫秒。复测的 93 对画面全部一致，包含原先有差异的 24 对。正式程序保持原样。

**与第 39 批对照**　按[当时的摘要规则](#第-39-批回归方法与结果)，分别将本次正式窗口与同配置的历史记录比较。Debug 有 242 对相同，Release 有 243 对相同。差异均出现在随时间变化的场景，包括暂停时停在不同位置的球。第 39 批留有统一时钟记录的 12 个目标，两套配置各有 50 个可比状态，本次摘要均与当时相同。

**交付文件核对**

- 按各章清单核对 60 份固定中文底本的 Git 对象，共 409 个标题。353 处底本图片引用按原顺序匹配文件内容。另有 13 处站外图片引用，本批未核实站外可用性。
- 712 段 C++ 和 GLSL 摘录逐字匹配源码，另有 9 段入门章独立示例或变体。59 处下一节链接按阅读顺序衔接。核对仓库 Markdown 中的本地链接、图片和标题锚点，同时按 Git 记录检查路径大小写。
- 核对 100 份运行资源及模型材质引用。用 stb_image 解码 77 张图像，用 Assimp 导入 7 个模型，用 FreeType 渲染 Lato 字符码 32–126。检查 5 份关卡的 453 个格子。音频只核对文件和窗口状态，未做听感验收。
- 在 OpenGL 3.3 Core 上单独编译 172 段内嵌着色器，171 段成功。[《调试》的错误示例](docs/07_in_practice/01_debugging.md)按预期报告 `missing_position` 未声明。22 对外部着色器全部编译、链接通过，99 项活动 uniform 的名称均能在对应 C++ 源码中找到。

**验收边界**　逐章修订及专项验证见进度表中的第 40–46 批记录。两套配置可能产生相同的绘制错误。各章仍需人工核对译义、推导、案例教学效果和最终桌面观感。本次没有从空 Conan 缓存安装依赖，未覆盖其他工具链、显卡、跨 DPI 切换或全部输入组合。

#### 第 23–46 批验证记录

**[第 46 批实战章验收](docs/07_in_practice/coverage.md#第-46-批实战章验收)**　修复辅助点线干扰法线检查、重复绑定产生调试提示、着色器和关卡被截断后仍可加载的问题。MinGW GCC Debug 和 Release 各验证 13 个正式窗口、217 个状态。188 对画面逐像素一致，动态场景另用统一时钟复测 55 对，结果一致。整章内容、观感和音效听感仍待人工确认。

**[第 45 批 PBR 章验收](docs/06_pbr/coverage.md#第-45-批-pbr-章验收)**　修复近景法线贴图失效和天空盒随平移轻微变化的问题，统一雕塑材质映射，过滤模型中的辅助点线。MinGW GCC Debug 和 Release 各验证 3 个正式窗口，22 页默认画面和 15 组近景在两套配置间逐像素一致。整章仍待人工确认。

**[第 44 批高级光照章验收](docs/05_advanced_lighting/coverage.md#第-44-批高级光照章验收)**　三个模型示例跳过点和线，法线贴图示例增加逐面 UV 检查和材质缺图诊断。MinGW GCC Debug 和 Release 各验证 10 个正式窗口，63 页初始画面逐像素一致。补齐两张砖墙贴图的本地引用，整章仍待人工确认。

**[第 43 批高级 OpenGL 章验收](docs/04_advanced_opengl/coverage.md#第-43-批高级-opengl-章验收)**　修复三个示例把点、线索引混入三角形的问题，补齐后视镜练习图。MinGW GCC Debug 和 Release 各验证 11 个正式窗口、48 页对照。47 页静态画面一致，爆破动画在临时副本中固定时间后也一致。整章仍待人工确认。

**[第 42 批模型加载章验收](docs/03_model_loading/coverage.md#第-42-批模型加载章验收)**　修复纯点线模型打开空白窗口的问题，区分贴图无效和采样器缺失。MinGW GCC Debug 和 Release 各验证 3 个正式目标、7 页对照。临时副本另测混合图元、贴图缓存、纯色回退与错误处理。整章仍待人工确认。

**[第 41 批光照章验收](docs/02_lighting/coverage.md#第-41-批光照章验收)**　《多光源》让六盏灯共用当前片段的两张贴图采样结果。四页画面与修改前一致。光照章 6 个正式目标在 MinGW GCC Debug 和 Release 下均走完 22 页，另测缩放、移动、转向与复位。教程补充手电筒边界计算与实测对照，整章仍待人工确认。

**[第 40 批入门章验收](docs/01_getting_started/coverage.md#第-40-批入门章验收)**　复查 10 篇教程，修正首帧视口和回调注册时序。MinGW GCC Debug 和 Release 各验证 11 个正式窗口、64 个状态，另用临时副本检查首帧视口。着色器练习与摄像机缩放新增 5 张实测图。整章内容和画面仍待人工确认。

**第 39 批全量回归**　以第 38 批（[`aff1fe8`](https://github.com/with-fair-wind/OpenGL/commit/aff1fe8b04c2b28fd8c8d0ea967cd3cc9b7bf8ed)）为基准，在两个空构建目录中启用警告即错误，MinGW GCC Debug 和 Release 均构建通过。每套配置的 57 个正式程序均完成窗口缩放、恢复和 Esc 退出，覆盖 174 页左右对照。详见[回归方法与结果](#第-39-批回归方法与结果)。

**第 38 批源码与资源复审**　以[第 37 批](https://github.com/with-fair-wind/OpenGL/commit/7e6f07a1496c9d0b53ca296eda92207ab21d902c)为基准，修复两处 IBL 环境图格式检查，移除实例化示例未使用的 stb_image 依赖。MinGW GCC Debug、Release 增量构建均通过。详见[本批核对范围](#第-38-批源码与资源核对范围)和各章覆盖清单。

**第 37 批内容复审**　按上表各章清单的固定提交核对 60 篇中文底本。409 个标题按顺序对应到本地小节，353 处图片引用按出场顺序与底本文件逐一匹配，另有 13 处站外图片仅核对链接。702 段 C++ 与 GLSL 摘录逐字匹配示例文件。各章清单列出逐篇修订和复审范围。

**第 37 批构建核对**　在已有的 MinGW GCC 构建目录执行 `cmake --build --preset mingw-gcc-debug --parallel 6` 和 `cmake --build --preset mingw-gcc-release --parallel 6`，两种配置均构建通过，各自核对了 CMake 清单中的 57 个可执行文件。本次未从空目录配置，未启动窗口或复测交互与画面。内容与实现仍待分别验收。

**第 36 批实战**　[结语](docs/07_in_practice/coverage.md#结语验证)保留五项自选优化练习。临时副本核对了第一关的重复纹理绑定与画面一致性。全章 15 篇均有正文，内容与实现仍待分别验收。

**第 35 批实战**　[渲染文本](docs/07_in_practice/coverage.md#渲染文本验证)已在 MinGW GCC Debug 和 Release 验证选关、失球、获胜和重新开始。画面与缺文件路径另用临时副本核对。

**第 34 批实战**　[音效](docs/07_in_practice/coverage.md#音效验证)已在 MinGW GCC Debug 和 Release 核对四类碰撞、试听与缩放。另用临时副本检查音乐循环、暂停续播、重叠播放和错误路径。教程、实现与实际听感待人工审核。

**第 33 批实战**　[道具](docs/07_in_practice/coverage.md#道具验证)已在 MinGW GCC Debug 和 Release 检查六种掉落和拾取、粘球、穿透、互斥、暂停与复位。同类计时与到期清理另用临时副本验证。

**第 32 批实战**　[后期处理](docs/07_in_practice/coverage.md#后期处理验证)已在 MinGW GCC Debug 和 Release 核对多重采样解析、三种特效、组合预览和撞击晃动。

**第 31 批实战**　[粒子](docs/07_in_practice/coverage.md#粒子验证)已在 MinGW GCC Debug 和 Release 核对拖尾、混合切换、暂停单步和清空轨迹。

**第 30 批实战**　[碰撞处理](docs/07_in_practice/coverage.md#碰撞处理验证)已在 MinGW GCC Debug 和 Release 核对砖块反弹、挡板接球、粘板对照和失球复位。

**第 29 批实战**　[碰撞检测](docs/07_in_practice/coverage.md#碰撞检测验证)已用 MinGW GCC Debug 和 Release 对照同一球路下的两种检测，核对砖角间隙、相切、重叠和砖块销毁结果。

**第 28 批实战**　[球](docs/07_in_practice/coverage.md#球的验证)已用 MinGW GCC Debug 和 Release 核对贴板、发射、三边反弹、穿过砖块、出界与复位。

**第 27 批实战**　[关卡](docs/07_in_practice/coverage.md#关卡验证)已用 MinGW GCC Debug 和 Release 核对五页画面、挡板边界、通关与重载。错误输入另用临时副本验证。

**第 26 批实战**　[渲染精灵](docs/07_in_practice/coverage.md#渲染精灵验证)已用 MinGW GCC Debug 和 Release 核对原例、支点与着色对照、按键和缩放。

**第 25 批实战**　[二维游戏框架](docs/07_in_practice/coverage.md#准备工作验证)已用 MinGW GCC Debug 和 Release 检查起始页、资源预览、按键、边界与缩放。

**第 24 批实战**　[文本渲染示例](docs/07_in_practice/coverage.md#文本渲染验证)已用 MinGW GCC Debug 和 Release 检查图集、基线对照、混合切换和窗口缩放。

**第 23 批实战**　[调试示例](docs/07_in_practice/coverage.md#实现验证)已在 MinGW GCC Debug 和 Release 下验证窗口操作、调试回调、错误轮询、着色器日志和帧缓冲预览。第 19–22 批的统计与验收范围限于前六章。

#### 前六章验证记录

第 19 批（已提交为 [`f7ccb98`](https://github.com/with-fair-wind/OpenGL/commit/f7ccb98d84de25c7d04aa12ef83de2e33c7b088a)）以 [`cd3b9c3`](https://github.com/with-fair-wind/OpenGL/commit/cd3b9c3b35a340c208ca2948d91a39204317a38f) 为盘点基准。六章清单共记录 343 项[中文底本](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN)标题映射，45 篇正文有 467 处 Markdown 图片引用，包含原理图和本仓库截图，同一图片多次出现按多次计算。

Windows 下 `mingw-gcc-debug` 增量构建通过，44 个目标均有对应产物。第 19 批检查了教程、索引、覆盖清单中的本地链接和资源引用，沿用前 18 批的窗口实测结果。

第 20 批复审（[`6101fee`](https://github.com/with-fair-wind/OpenGL/commit/6101fee1adcffb9f072254e3442749a30043f774)）以 `f7ccb98` 为基准。45 篇中的 518 段 C++ 与 GLSL 源码摘录逐字匹配对应文件，另有 9 段独立示例或变体。底本有 288 处嵌入图和 18 处指向图片的普通链接，合计 306 处。已核对它们在正文中的顺序和文件内容。

第 20 批增量构建通过。45 条示例启动命令都不带参数，指向 44 个不同的可执行文件。文件着色器目标在暗红色案例与运行说明中各出现一次。该批未重新运行窗口。

**第 21 批统一回归**（[`ecd3a21`](https://github.com/with-fair-wind/OpenGL/commit/ecd3a21f3deaebc23435ae393b2f0a9cdbb1dfef)）　Windows、MinGW GCC Debug、GeForce GTX 1660，驱动报告 OpenGL 3.3.0 NVIDIA 610.88。修复前三章 8 个目标的纹理上传错误处理后，重新运行全部 44 个程序。无参数启动、窗口缩放和 Esc 退出均通过。第 02–06 章的 162 页已逐页检查，入门章另测分组案例、文件版和三个练习。

正常回归在实际程序窗口发送键盘、鼠标和尺寸变更消息，采集客户区画面。失败分支和内部状态另用 `build/` 下的临时副本验证。具体操作、画面和未测范围见各章覆盖清单的“第 21 批统一回归”。

**第 22 批 Release 回归**　以 `ecd3a21` 为基准，在 Windows、MinGW GCC 16.2、GeForce GTX 1660 上全新构建 `mingw-gcc-release`（`-O3 -DNDEBUG`）。

- **文档复核**　45 篇教程中的 518 段源码摘录仍可在仓库源码中逐字找到，另 9 段为独立示例或变体。本批复查了根目录说明、构建指南、六章教程与索引以及七份覆盖清单的本地链接、锚点和图片。
- **正式程序**　44 个目标均无参数启动，通过窗口消息操作，缩放再恢复，按 Esc 退出，退出码均为 0，标准错误为空。第 02–06 章的 33 个程序按空格走完 162 页并回到首页。入门章另测分组案例、文件版和练习。
- **画面核对**　客户区截图未捕获有效的 OpenGL 画面。用同一套编译和链接选项构建临时副本，在交换缓冲前读取默认帧缓冲的 RGB，共采集 472 帧。162 页中有 156 页与第 21 批的客户区画面逐字节一致，6 个动画页分别间隔取样复核。25 个带 R 复位的示例在选定页复位后均恢复原画面。
- **专项复测**　7 个目标在两块 96 DPI 屏幕间往返，客户区尺寸保持不变，临时副本跨屏前后的画面一致。另用临时副本运行 43 组失败与回退检查，包括着色器替换、纹理上传、模型与 HDR 加载、帧缓冲检查和窗口 MSAA 降级。具体结果见各章清单。

**第 22 批待审核范围**　内容仍需人工确认译义、讲解深度和案例适配。该批 Release 的画面证据来自交换前读回，尚未确认最终桌面显示效果。未覆盖不同 DPI 间切换、文件管理器手动拖放、其他显卡或工具链。旧模式与历史数值保留在各章清单中，当前操作见各章索引。

### 第 39 批回归方法与结果

在 Windows 上使用 MSYS2 UCRT64 GCC 16.2.0 和 Intel Iris Xe。复用两套预设已有的 Conan 工具链与依赖，分别从空目录生成 Ninja 构建。两份编译数据库各含 57 条带 `-Werror` 的 C++23 编译命令。以下为本批使用的命令，日常配置仍见[构建说明](docs/build.md)。

```powershell
cmake --preset mingw-gcc-debug -B build/review39/debug -DOPENGL_LAB_ENABLE_WARNINGS_AS_ERRORS=ON
cmake --build build/review39/debug --parallel 6
cmake --preset mingw-gcc-release -B build/review39/release -DOPENGL_LAB_ENABLE_WARNINGS_AS_ERRORS=ON
cmake --build build/review39/release --parallel 6
```

正式目标从示例目录外无参数启动。将客户区调至 728 × 416，检查标题与画面，再恢复原尺寸。两套配置均以 Esc 退出，退出码为 0，标准错误为空。第 02–06 章按空格逐页核对页码并回到第 1 页。第 07 章另核对选关、碰撞特写、粘板对照、发射和暂停等状态。表中的状态数包含单幅画面及多次按键后的结果，按每套配置统计，与进度表中的左右对照页数分列。

| 章节 | 目标 | 采集状态 | 正式程序摘要相同 | 另做时间对齐 |
| --- | ---: | ---: | ---: | ---: |
| [01 入门](docs/01_getting_started/coverage.md#第-39-批全量回归) | 11 | 33 | 26 | 7 |
| [02 光照](docs/02_lighting/coverage.md#第-39-批全量回归) | 6 | 22 | 20 | 2 |
| [03 模型加载](docs/03_model_loading/coverage.md#第-39-批全量回归) | 3 | 7 | 4 | 3 |
| [04 高级 OpenGL](docs/04_advanced_opengl/coverage.md#第-39-批全量回归) | 11 | 48 | 47 | 1 |
| [05 高级光照](docs/05_advanced_lighting/coverage.md#第-39-批全量回归) | 10 | 63 | 63 | 0 |
| [06 PBR](docs/06_pbr/coverage.md#第-39-批全量回归) | 3 | 22 | 22 | 0 |
| [07 实战](docs/07_in_practice/coverage.md#第-39-批全量回归) | 13 | 77 | 74 | 3 |
| **合计** | **57** | **272** | **256** | **16** |

用 `PrintWindow` 读取各程序客户区，比较 32 位位图数据的 SHA-256 前 12 位十六进制数。两次独立运行未同步时钟。对出现差异的 12 个目标，用各自构建的目标文件重新链接临时副本，替换 `glfwGetTime`，固定时间或按 50 毫秒步长推进。16 对动态画面在时间对齐后摘要均相同。正式程序保持原样。另选 13 个目标在两套配置下验证切换及复位，不计入上表。

本次验证覆盖本机的窗口响应与所测画面的一致性。没有从空 Conan 缓存安装依赖，也未覆盖其他编译器、显卡或全部输入组合。两套配置可能出现相同的绘制错误，画面是否符合教程仍需逐项验收。

### 第 38 批源码与资源核对范围

- **构建入口**　逐项比对叶子 CMake、两套编译数据库和生成的程序。57 个目标均能对应源文件、C++23 选项及可执行文件。40 个目标使用资源根目录，12 个使用外部着色器目录，其中 11 个两者都用。另有 16 个目标不需要这两处路径。
- **文件与加载**　从源文件中的路径、材质名、道具名及 OBJ → MTL → 贴图引用追踪到 `assets/` 下 100 个不同文件。包括 77 张图像、7 个 OBJ、5 个 MTL、5 份关卡、1 个字体和 5 个音频文件。计入材质声明的贴图，即使某个示例只取模型几何。用项目依赖实际解码图像、导入模型和渲染字形。关卡检查矩阵，音频检查文件结构。各章共享的资源在总数里只计一次。
- **着色器**　用临时程序在 Intel Iris Xe 的 OpenGL 3.3 Core 上下文中逐段编译 75 段顶点、91 段片段、6 段几何着色器。171 段通过，《调试》中引用未声明变量 `missing_position` 的反例按预期失败。另将 44 个外部着色器文件按示例目录配成 22 对，全部编译和链接通过，99 项活动 uniform 均能在对应 C++ 文件中找到名称。内嵌着色器未逐一组合链接。
- **验证边界**　沿用现有目录执行 `cmake --build --preset mingw-gcc-debug --parallel 6` 和 `cmake --build --preset mingw-gcc-release --parallel 6`。用隐藏窗口的临时副本验证[实例化](docs/04_advanced_opengl/coverage.md#第-38-批源码与资源复审)和[两个 IBL 示例](docs/06_pbr/coverage.md#第-38-批源码与资源复审)首帧。未逐个启动正式程序、比对画面或试听音频。整章内容与实现仍待分别验收。

## 依赖

Conan 当前管理这些库：

- `glfw`: 创建窗口、OpenGL 上下文、处理输入。
- `glad`: 加载 OpenGL 函数。
- `glm`: 图形数学库。
- `stb`: 加载图片纹理。
- `assimp`: 导入模型、节点、网格和材质数据。
- `freetype`：为[文本渲染](docs/07_in_practice/02_text_rendering.md)加载 [Lato](assets/fonts/lato/README.md) 并生成字形位图。旧构建目录需重新执行 `conan install`。

## 项目结构

```text
.
|-- apps/                    # 按 LearnOpenGL 章节组织的可执行示例
|   |-- 01_getting_started/
|   |   |-- 01_hello_window/
|   |   |-- 02_hello_triangle/
|   |   |-- 03_shaders/
|   |   |-- 04_textures/
|   |   |-- 05_transformations/
|   |   |-- 06_coordinate_systems/
|   |   `-- 07_camera/
|   |-- 02_lighting/
|   |   |-- 01_colors/
|   |   |-- 02_basic_lighting/
|   |   |-- 03_materials/
|   |   |-- 04_lighting_maps/
|   |   |-- 05_light_casters/
|   |   `-- 06_multiple_lights/
|   |-- 03_model_loading/
|   |   |-- 01_assimp/
|   |   |-- 02_mesh/
|   |   `-- 03_model/
|   |-- 04_advanced_opengl/   # 11 例：深度测试至离屏 MSAA
|   |-- 05_advanced_lighting/ # 10 例：Blinn-Phong 至 SSAO
|   |-- 06_pbr/               # 3 例：直接光照、漫反射与镜面 IBL
|   `-- 07_in_practice/       # 13 例：调试、文本渲染和二维游戏框架至渲染文本
|-- assets/                  # 音频、纹理、字体与模型
|   |-- audio/
|   |-- fonts/
|   |-- textures/
|   `-- models/
|-- cmake/                   # 项目级 CMake helper
|-- conan/                   # 本仓库 Conan profile
|-- docs/                    # 分章节中文教程与构建指南
|   |-- 01_getting_started/
|   |-- 02_lighting/
|   |-- 03_model_loading/
|   |-- 04_advanced_opengl/
|   |-- 05_advanced_lighting/
|   |-- 06_pbr/
|   |-- 07_in_practice/
|   |-- img/
|   `-- build.md
|-- CMakeLists.txt           # 根构建入口
|-- CMakePresets.json        # 常用 configure/build preset
`-- conanfile.py             # Conan 2 依赖声明
```

每个主示例目录独立维护一个 `main.cpp` 和一个 `CMakeLists.txt`。窗口、Shader、纹理等辅助代码保留在各文件的匿名命名空间中，便于逐篇学习和对照。GLSL 通常内嵌在示例源码中，文件着色器教学目标和实战章的资源管理、精灵、关卡、球、碰撞检测、碰撞处理、粒子、后期处理、道具、音效和渲染文本示例加载独立的 `.vs` 和 `.fs` 文件。文件版和三个练习与着色器主示例共用同一份 `CMakeLists.txt`。当前没有共享库、`src/`、`include/` 或 `tests/` 目录。

## 构建

示例直接启动，多模式案例用窗口按键切换。完整构建矩阵、Conan 安装方式、产物布局和运行命令见 [构建指南](docs/build.md)。

当前以 configure + build 作为冒烟检查，尚未接入 CTest 测试用例、测试框架或 CI。

## 学习路线

第一阶段进入[入门](docs/01_getting_started/README.md)，依次运行以下示例。切换方式见[窗口操作](docs/01_getting_started/README.md#窗口操作)。

1. 创建窗口 / 你好，窗口：`apps/01_getting_started/01_hello_window/`
2. 你好，三角形：`apps/01_getting_started/02_hello_triangle/`
3. 着色器：`apps/01_getting_started/03_shaders/`
4. 纹理：`apps/01_getting_started/04_textures/`
5. 变换：`apps/01_getting_started/05_transformations/`
6. 坐标系统：`apps/01_getting_started/06_coordinate_systems/`
7. 摄像机：`apps/01_getting_started/07_camera/`

第二阶段进入光照。六个示例均直接启动，按 **空格** 切换左右对照，按 **Esc** 退出。投光物和多光源还支持 WASD 移动、方向键转向和 R 复位。[查看各页效果](docs/02_lighting/README.md#窗口对照)

1. 颜色：`apps/02_lighting/01_colors/`
2. 基础光照：`apps/02_lighting/02_basic_lighting/`
3. 材质：`apps/02_lighting/03_materials/`
4. 光照贴图：`apps/02_lighting/04_lighting_maps/`
5. 投光物：`apps/02_lighting/05_light_casters/`
6. 多光源：`apps/02_lighting/06_multiple_lights/`

第三阶段进入[模型加载](docs/03_model_loading/README.md#窗口对照)。三个示例共 7 页，按空格翻页，按 Esc 退出。

1. Assimp 导入、节点树遍历与法线和 UV 对照：`apps/03_model_loading/01_assimp/`
2. Mesh 索引复用、五张贴图与 GPU 资源生命周期：`apps/03_model_loading/02_mesh/`
3. Model 多网格、贴图复用与回退、背包和舞台光照：`apps/03_model_loading/03_model/`

第四阶段进入[高级 OpenGL](docs/04_advanced_opengl/README.md)：深度测试 → 模板测试 → 混合 → 面剔除 → 帧缓冲 → 立方体贴图 → 高级数据 → 高级 GLSL → 几何着色器 → 实例化 → 抗锯齿。每节均有独立示例。[11 个示例的窗口对照](docs/04_advanced_opengl/README.md#窗口对照)可按空格翻页，三维场景按 `R` 复位相机，07 按 `C` 换色。启动命令、键鼠操作和空格切换方式见[构建指南](docs/build.md#高级-opengl-示例)。

第五阶段进入[高级光照](docs/05_advanced_lighting/README.md)：Blinn-Phong → Gamma → 二维/点光源阴影 → 法线/视差贴图 → HDR/泛光 → 延迟着色与 SSAO。10 个独立目标可在窗口内切换案例。[全部 10 例的窗口对照](docs/05_advanced_lighting/README.md#窗口对照)可按空格翻页、按 `R` 复位相机。教学图片、材质和验证边界见该章覆盖清单。

第六阶段进入 [PBR](docs/06_pbr/README.md)：微表面/辐射度量理论 → 直接光 BRDF → 漫反射环境卷积 → 镜面分割求和。三个示例均可按空格翻页，R 复位相机。直接光照比较输出变换、环境项和材质，漫反射 IBL 比较六面转换、卷积和光照组合，镜面 IBL 比较 GGX 预过滤、BRDF 查找表、镜面权重以及同一材质和模型在两种 HDR 环境中的外观。编号差异和技术纠错见[覆盖清单](docs/06_pbr/coverage.md)。

第七阶段进入[实战](docs/07_in_practice/README.md)。启动调试示例后保留终端，按 D 查看错误，F 切换过滤，M 选择可用路径，C 查看编译反例。空格切换光照、法线对照和帧缓冲预览，R 切换正反面。文本渲染示例用空格依次查看图集、基线和两行文字，最后一页按 B 比较混合前后的四边形。

二维游戏系列从[《Breakout》](docs/07_in_practice/03_breakout.md)开始。阅读规则后运行[《准备工作》](docs/07_in_practice/04_setting_up.md)的框架，按空格检查纹理加载，按 A、D 移动，R 复位。接着运行[《渲染精灵》](docs/07_in_practice/05_rendering_sprites.md)的示例，比较绕左上角与中心旋转的区别。运行[《关卡》](docs/07_in_practice/06_levels.md)时，按 1–5 选页或空格翻页，前四页用 P 切换挡板状态，A/D 移动。按 X/C 移除一块或全部可破坏砖，R 重读当前文件。

[《球》](docs/07_in_practice/07_ball.md)用 A/D 移动挡板，空格发射。贴板时按 F 切换发射方向，飞行时按 P 暂停或继续，R 复位，1–4 选择布局。此时只处理左右墙和顶边的反弹。

[《碰撞检测》](docs/07_in_practice/08_collision_detection.md)沿用《球》的操作。直接按空格发射，比较左右两边消失的砖块。按 C 查看砖角特写，对照外接矩形与圆形的检测结果。

[《碰撞处理》](docs/07_in_practice/09_collision_resolution.md)按 B 查看只处理砖块的反弹，按 1–4 切回完整模式，学习挡板接球和失球复位。按 C 进入粘板对照，N 单步或空格播放。

[《粒子》](docs/07_in_practice/10_particles.md)按空格发射，P 暂停后用 B 对照加法与普通混合，T 隐藏或显示拖尾，N 单步。

[《后期处理》](docs/07_in_practice/11_postprocessing.md)按 S 预览晃动，C 反色倒转，H 切换混沌。按 I 观察球撞上坚固砖的瞬间，用 N 逐步查看晃动如何结束。

[《道具》](docs/07_in_practice/12_powerups.md)按空格发射小球，打碎普通砖可随机掉落道具。按 1–6 在挡板上方生成指定道具，G 同时放出六种，V 竖直发射，L 切换布局。

[《音效》](docs/07_in_practice/13_audio.md)启动后循环播放背景音乐。按 M 暂停或继续音乐，7、8、9、0 分别试听普通砖、坚固砖、拾取和挡板音效。无需安装 irrKlang。

[《渲染文本》](docs/07_in_practice/14_render_text.md)启动后按 W/S 选关，Enter 确认。运行时左上角显示生命值。按 K 再按 V 可观察最后一砖消失后的胜利提示，Enter 回到菜单。
