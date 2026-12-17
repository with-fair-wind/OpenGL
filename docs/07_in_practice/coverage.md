# 第 07 章实战 · 中文底本盘点

## 当前进度

第 22 批只盘点底本。中文源码目录中实战编号为 06，PBR 编号为 07，本仓库接在[第 06 章 PBR](../06_pbr/README.md)之后。前两篇为独立专题，其余 13 篇构成连续的二维游戏案例。三篇碰撞教程分别计数。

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
