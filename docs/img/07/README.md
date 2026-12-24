# 第 07 章图片记录

## 01 调试

[《调试》](../../07_in_practice/01_debugging.md)的 9 张教学图片按原文顺序排列，作者 Joey de Vries，翻译 Krasjet，校对 AoZhang。图中模型与工具界面归各自作者。按[固定底本](../../07_in_practice/coverage.md#第-22-批底本盘点历史)的 Git blob 核对原文件。

| 序号 | 本地文件 | 原图 | Git blob SHA-1 |
| ---: | --- | --- | --- |
| 1 | [debugging_glgeterror.png](01/debugging_glgeterror.png) | [docs/img/06/01/debugging_glgeterror.png](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/01/debugging_glgeterror.png) | `f23a237f550e9c7a4c47dcab5bad0fff3345eccf` |
| 2 | [debugging_debug_output.png](01/debugging_debug_output.png) | [docs/img/06/01/debugging_debug_output.png](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/01/debugging_debug_output.png) | `06814b8a260f0dbbaf300e75f7817ddd7e468cf8` |
| 3 | [debugging_debug_output_breakpoint.png](01/debugging_debug_output_breakpoint.png) | [docs/img/06/01/debugging_debug_output_breakpoint.png](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/01/debugging_debug_output_breakpoint.png) | `cecc965c7c241502f9cead591ff1a5a330ee6acc` |
| 4 | [debugging_glsl_output.png](01/debugging_glsl_output.png) | [docs/img/06/01/debugging_glsl_output.png](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/01/debugging_glsl_output.png) | `f600f3e0cbd6a616eba33c68ad4d6c122ff424b1` |
| 5 | [debugging_glsl_reference_compiler.png](01/debugging_glsl_reference_compiler.png) | [docs/img/06/01/debugging_glsl_reference_compiler.png](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/01/debugging_glsl_reference_compiler.png) | `26786688b8f7148d651e610ea057cbeb76cdd77b` |
| 6 | [debugging_fbo_output.png](01/debugging_fbo_output.png) | [docs/img/06/01/debugging_fbo_output.png](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/01/debugging_fbo_output.png) | `27f57c915f1bf7ac433d96e5d0ee5ef9ae630e12` |
| 7 | [debugging_external_renderdoc.png](01/debugging_external_renderdoc.png) | [docs/img/06/01/debugging_external_renderdoc.png](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/01/debugging_external_renderdoc.png) | `8527c1ca32b2fc914d78507facf718bac632c1e3` |
| 8 | [debugging_external_codexl.png](01/debugging_external_codexl.png) | [docs/img/06/01/debugging_external_codexl.png](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/01/debugging_external_codexl.png) | `9ca4d6c7c17dc4783150efc0d128348de80a2e0d` |
| 9 | [debugging_external_nsight.png](01/debugging_external_nsight.png) | [docs/img/06/01/debugging_external_nsight.png](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/01/debugging_external_nsight.png) | `cc4ae3bbd9403716760a116d2cd96b6fd6e6cf31` |

### 本仓库实测

第 23 批使用 Windows、MinGW GCC 和 [07_in_practice__01_debugging](../../../apps/07_in_practice/01_debugging/main.cpp) 采集 1080×600 客户区，模型为[自制背包](../../../assets/models/trail_pack/README.md)。Debug 与 Release 的对应帧一致。

- 第 2 页的[正面](01/lab_normals.png)和[背面](01/lab_rear.png)，左侧原始法线，右侧映射到颜色范围。
- 第 3 页的[附件预览](01/lab_fbo.png)，右上角显示着色器采样的法线纹理。

## 02 文本渲染

[《文本渲染》](../../07_in_practice/02_text_rendering.md)的 5 张教学图片按正文顺序排列，作者 Joey de Vries，翻译 Geequlim，校对 gjy_1992、BLumia。第 1 图使用 Codehead 位图字体生成器制作的图集。文件按[固定底本](../../07_in_practice/coverage.md#第-22-批底本盘点历史)的 Git blob 逐一核验。

| 序号 | 本地文件 | 原图 | Git blob SHA-1 |
| ---: | --- | --- | --- |
| 1 | [bitmapfont.png](02/bitmapfont.png) | [docs/img/06/02/bitmapfont.png](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/02/bitmapfont.png) | `e029219080e839ba8771e498c3dad7529e1598f9` |
| 2 | [glyph.png](02/glyph.png) | [docs/img/06/02/glyph.png](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/02/glyph.png) | `a4820897f67d2276a7788d32158d204ecfa76ab3` |
| 3 | [glyph_offset.png](02/glyph_offset.png) | [docs/img/06/02/glyph_offset.png](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/02/glyph_offset.png) | `9927d23a63cb9dbad6e6737eefdb69e8809385b1` |
| 4 | [text_rendering.png](02/text_rendering.png) | [docs/img/06/02/text_rendering.png](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/02/text_rendering.png) | `a808cffb9ff179d4decd1db7df9a951c579d180b` |
| 5 | [text_rendering_quads.png](02/text_rendering_quads.png) | [docs/img/06/02/text_rendering_quads.png](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/02/text_rendering_quads.png) | `a02d81ea4e1bc62cbd3c70a33594680bd2a103e3` |

本仓库另附 MinGW GCC Release 正式目标的 800 × 600 客户区截图，字体为 [Lato](../../../assets/fonts/lato/README.md)。依次为[整张图集与取样](02/lab_atlas.png)、[底边与基线对照](02/lab_baseline.png)、[开启混合](02/lab_blend.png)和[关闭混合](02/lab_quads.png)。

## 03 Breakout

[系列引言](../../07_in_practice/03_breakout.md)由 Joey de Vries 撰写，HHz 翻译，Krasjet 校对。两张图仅作教程说明。第一张展示 Atari 主机版，第二张展示 LearnOpenGL 教程的预期效果。

| 序号 | 本地文件 | 固定底本原图 | Git blob SHA-1 |
| ---: | --- | --- | --- |
| 1 | [breakout2600.png](03/breakout2600.png) | [01/breakout2600.png](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/Breakout/01/breakout2600.png) | `3d9ba04a6c7fc8cd0b432b831d98b781b609d83f` |
| 2 | [cover.png](03/cover.png) | [01/cover.png](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/Breakout/01/cover.png) | `35a66bb466fbf9cdc23d81e972aee99223a4c5a9` |

## 04 准备工作

[《准备工作》](../../07_in_practice/04_setting_up.md)由 Joey de Vries 撰写，ZMANT 翻译，Krasjet 校对。

| 序号 | 本地文件 | 固定底本原图 | Git blob SHA-1 |
| ---: | --- | --- | --- |
| 1 | [setting-up.png](04/setting-up.png) | [02/setting-up.png](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/Breakout/02/setting-up.png) | `12b1de82935eae1be771cd2b23422f76bcc767e1` |

另附本仓库的[第 2 页实测图](04/lab_preview.png)。截图来自 MinGW GCC Release 正式目标的 800 × 600 客户区，复用[入门章木箱纹理](../../../assets/textures/getting_started/container.jpg)。

## 05 渲染精灵

[《渲染精灵》](../../07_in_practice/05_rendering_sprites.md)由 Joey de Vries 撰写，ZMANT 翻译，Krasjet 校对。按固定底本保留三张正文图及一条纹理链接。原始路径为 `docs/img/06/Breakout/03/`。

| 用途 | 本地文件 | 固定底本 | Git blob SHA-1 |
| --- | --- | --- | --- |
| 图 1 · 坐标映射 | [projection.png](05/projection.png) | [原图](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/Breakout/03/projection.png) | `512f87b0aa0ab066dc4567f1fb3116fb2b50c234` |
| 图 2 · 旋转支点 | [rotation-origin.png](05/rotation-origin.png) | [原图](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/Breakout/03/rotation-origin.png) | `602f8e326f0785fccf7cccabf8f5c8d365e7e07e` |
| 纹理 · 透明笑脸 | [awesomeface.png](../../../assets/textures/in_practice/awesomeface.png) | [原图](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/Breakout/03/awesomeface.png) | `c7bfec6614d6120050aa7c36f582f91ba8a271bc` |
| 图 3 · 绿色精灵 | [rendering-sprites.png](05/rendering-sprites.png) | [原图](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/Breakout/03/rendering-sprites.png) | `89a38beb84325fdc736ea220efc978b28503c89b` |

本节 512 × 512 的笑脸纹理与入门章同名文件的透明通道有差异。程序和教程链接共用 `assets/textures/in_practice/` 下的底本原文件。另附本仓库 MinGW GCC Release 正式目标的 800 × 600 客户区截图，包括[原例](05/lab_sprite.png)、[旋转原点](05/lab_pivot.png)和[颜色与透明度](05/lab_color.png)。

## 06 关卡

[《关卡》](../../07_in_practice/06_levels.md)由 Joey de Vries 撰写，包纸翻译，底本未列校对者。图 1–5 按[固定底本](../../07_in_practice/coverage.md#第-27-批关卡)顺序保留，原始目录为 `docs/img/06/Breakout/04/`。英文原文将场景背景署名给 Tenha。教程内容与图示的[授权说明](https://learnopengl.com/About)见 LearnOpenGL，© Joey de Vries（[@JoeyDeVriez](https://twitter.com/JoeyDeVriez)），[CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)。原图未改动，中文说明和代码按本仓库实现调整。

| 序号与内容 | 本地文件 | 原图 | Git blob SHA-1 |
| --- | --- | --- | --- |
| 1 · 矩阵示例 | [levels-example.png](06/levels-example.png) | [原图](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/Breakout/04/levels-example.png) | `baf16d237aa2cc70d87bcfc8aad4d84ec80a0c30` |
| 2 · 两张砖块纹理 | [block-textures.png](06/block-textures.png) | [原图](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/Breakout/04/block-textures.png) | `03a455b6ee4652484601f29bee48b2b1cfadeebc` |
| 3 · 背景与关卡 | [levels.png](06/levels.png) | [原图](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/Breakout/04/levels.png) | `cfbb130bb33f55d0ecda441e0348845c931c2619` |
| 4 · 挡板纹理 | [paddle.png](06/paddle.png) | [原图](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/Breakout/04/paddle.png) | `9281f44a3a42430fba5fca24c56093f4393dc1e4` |
| 5 · 玩家挡板 | [levels-player.png](06/levels-player.png) | [原图](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/Breakout/04/levels-player.png) | `572b794166b464e05600437d62b978e817e710ca` |

本仓库另附 MinGW GCC Release 正式目标的 800 × 600 客户区截图，包括[第 5 页矩阵](06/lab_example.png)、[移除可破坏砖](06/lab_complete.png)和[第 1 页挡板](06/lab_player.png)。

程序使用本仓库绘制的[夜空背景](../../../assets/textures/in_practice/background.png)、[普通砖](../../../assets/textures/in_practice/block.png)、[坚固砖](../../../assets/textures/in_practice/block_solid.png)和[挡板](../../../assets/textures/in_practice/paddle.png)，沿用上一节的笑脸纹理。正文另保留原教程相应的四个纹理链接。[关卡文件](../../../assets/levels/)中 `example.lvl` 对应正文的三行六列矩阵，`one.lvl` 至 `four.lvl` 是本仓库另行设计的四份布局。

## 07 球

[《球》](../../07_in_practice/07_ball.md)由 Joey de Vries 撰写，aillieo 翻译，底本标注暂未校对。以下两份文件均按[固定底本](../../07_in_practice/coverage.md#第-28-批球)的 Git blob 核对，位于原目录 `docs/img/06/Breakout/05/01/`。原教程[授权说明](https://learnopengl.com/About)见 LearnOpenGL，© Joey de Vries（[@JoeyDeVriez](https://twitter.com/JoeyDeVriez)），[CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)。媒体未经修改，正文按本仓库示例适配。

| 用途 | 本地文件 | 固定版本 | Git blob SHA-1 |
| --- | --- | --- | --- |
| 球纹理，与《渲染精灵》共用 | [awesomeface.png](../../../assets/textures/in_practice/awesomeface.png) | [原图](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/Breakout/05/01/awesomeface.png) | `c7bfec6614d6120050aa7c36f582f91ba8a271bc` |
| 贴板、发射和穿过砖块 | [no_collisions.mp4](07/no_collisions.mp4) | [原视频](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/Breakout/05/01/no_collisions.mp4) | `fbfba0d5e3dd7f91c962ce8d938813d7da518025` |

[贴板](07/lab_start.png)与[穿过砖块](07/lab_bricks.png)是本仓库 MinGW GCC Release 正式目标的 800 × 600 客户区截图。背景、关卡、砖块和挡板沿用[上一节](#06-关卡)。

## 08 碰撞检测

[《碰撞检测》](../../07_in_practice/08_collision_detection.md)由 Joey de Vries 撰写，aillieo 翻译，底本标注暂未校对。按[固定底本](../../07_in_practice/coverage.md#第-29-批碰撞检测)的顺序保留 `docs/img/06/Breakout/05/02/` 中的六张图和两段视频。媒体未经修改。© Joey de Vries（[@JoeyDeVriez](https://twitter.com/JoeyDeVriez)），[英文原文](https://learnopengl.com/In-Practice/2D-Game/Collisions/Collision-detection)，依据[授权说明](https://learnopengl.com/About)采用 [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)。

| 用途 | 本地文件 | 固定版本 | Git blob SHA-1 |
| --- | --- | --- | --- |
| 图 1 · 球的包围盒 | [collisions_ball_aabb.png](08/collisions_ball_aabb.png) | [底本文件](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/Breakout/05/02/collisions_ball_aabb.png) | `74d53dd9b50b70e67b6798712394d4c672e50d5b` |
| 图 2 · 投影重叠 | [collisions_overlap.png](08/collisions_overlap.png) | [底本文件](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/Breakout/05/02/collisions_overlap.png) | `67043f63175b439a8da233007f2d046adf758b28` |
| 视频 1 · 矩形检测 | [collisions.mp4](08/collisions.mp4) | [底本文件](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/Breakout/05/02/collisions.mp4) | `f8af93ba904fddea476b25f14e2620892d5b194f` |
| 图 3 · 砖角误判 | [collisions_ball_aabb_touch.png](08/collisions_ball_aabb_touch.png) | [底本文件](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/Breakout/05/02/collisions_ball_aabb_touch.png) | `602dc6830422b9c59f23fb101619d319ac2fc2c8` |
| 图 4 · 圆心和半径 | [collisions_circle.png](08/collisions_circle.png) | [底本文件](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/Breakout/05/02/collisions_circle.png) | `8977ef2c42beb3bb6f99a88adc0e35b01be37015` |
| 图 5 · 限制中心差矢量 | [collisions_aabb_circle.png](08/collisions_aabb_circle.png) | [底本文件](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/Breakout/05/02/collisions_aabb_circle.png) | `b57284b36d4256628b86c918cbfcfb8dfc023bf8` |
| 图 6 · 比较距离和半径 | [collisions_aabb_circle_radius_compare.png](08/collisions_aabb_circle_radius_compare.png) | [底本文件](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/Breakout/05/02/collisions_aabb_circle_radius_compare.png) | `51291b8d204298d7055ee01be6d2ca48c8fc7b79` |
| 视频 2 · 圆形检测 | [collisions_circle.mp4](08/collisions_circle.mp4) | [底本文件](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/Breakout/05/02/collisions_circle.mp4) | `e7ae7add4aa8cd6c33933c1e9903ec2ca3996bb9` |

本仓库另附 MinGW GCC Release 正式窗口的 1200 × 450 客户区截图，包括[砖角间隙](08/lab_corner.png)、[相切](08/lab_tangent.png)、[重叠](08/lab_overlap.png)和[第一关出界后的两份布局](08/lab_out.png)。关卡与纹理沿用[关卡](#06-关卡)和[球](#07-球)两节。

## 09 碰撞处理

[《碰撞处理》](../../07_in_practice/09_collision_resolution.md)由 Joey de Vries 撰写，aillieo 翻译，底本标注暂未校对。按[固定底本](../../07_in_practice/coverage.md#第-30-批碰撞处理)保留 `docs/img/06/Breakout/05/03/` 中的原图与两段视频。媒体未经修改。© Joey de Vries（[@JoeyDeVriez](https://twitter.com/JoeyDeVriez)），[英文原文](https://learnopengl.com/In-Practice/2D-Game/Collisions/Collision-resolution)，依据[授权说明](https://learnopengl.com/About)采用 [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)。

| 用途 | 本地文件 | 固定版本 | Git blob SHA-1 |
| --- | --- | --- | --- |
| 图 1 · 侵入量与重定位 | [collisions_aabb_circle_resolution.png](09/collisions_aabb_circle_resolution.png) | [底本文件](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/Breakout/05/03/collisions_aabb_circle_resolution.png) | `dca19e73211c515cca03ecf801bb0df83ae743f3` |
| 视频 1 · 粘板问题 | [collisions_sticky_paddle.mp4](09/collisions_sticky_paddle.mp4) | [底本文件](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/Breakout/05/03/collisions_sticky_paddle.mp4) | `44b554813ad74256c483197db3c71c2d7d1cb898` |
| 视频 2 · 碰撞处理与复位 | [collisions_complete.mp4](09/collisions_complete.mp4) | [底本文件](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/Breakout/05/03/collisions_complete.mp4) | `3ab6caa8f459f650e1c03148932432fd89a57589` |

本仓库另附 MinGW GCC Release 正式窗口的 800 × 600 客户区截图，包括[砖块反弹](09/lab_brick.png)、[挡板接球](09/lab_caught.png)和[粘板对照](09/lab_sticky.png)。沿用[关卡](#06-关卡)和[球](#07-球)的布局和纹理。

## 10 粒子

[《粒子》](../../07_in_practice/10_particles.md)由 Joey de Vries 撰写，[ZMANT](https://github.com/Itanq) 翻译，底本未列校对者。按[固定底本](../../07_in_practice/coverage.md#第-31-批粒子)保留 `docs/img/06/Breakout/06/` 下的原图、视频与纹理链接。三份文件未经修改。© Joey de Vries（[@JoeyDeVriez](https://twitter.com/JoeyDeVriez)），[英文原文](https://learnopengl.com/In-Practice/2D-Game/Particles)。按[授权说明](https://learnopengl.com/About)，图片和视频采用 [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)，英文原例代码另按 [CC BY-NC 4.0](https://creativecommons.org/licenses/by-nc/4.0/) 授权。本例将原有算法改写为 C++23，并调整了发射时机、偏移和混合对照方式。

| 用途 | 本地文件 | 固定来源 | Git blob |
| --- | --- | --- | --- |
| 原图 · 火焰 | [particles_example.jpg](10/particles_example.jpg) | [底本文件](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/Breakout/06/particles_example.jpg) | `0e43488ce49eb4e78467d022fbbdb0a2aeb42b9f` |
| 视频 · 球的拖尾 | [particles.mp4](10/particles.mp4) | [底本文件](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/Breakout/06/particles.mp4) | `c0d13fc2b36359931901653be325ff96d971adba` |
| 原例的纹理链接 | [particle.png](10/particle.png) | [底本文件](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/Breakout/06/particle.png) | `bc0f6ba7a8141deb2de67b967c3cf043d6cd1b1f` |

[本仓库光点纹理](../../../assets/textures/in_practice/glow.png)是自制的 64 × 64 RGBA 图。RGB 为白色，令 $r$ 为像素中心到图心的距离除以 32，alpha 取 $\max(0,1-r^2)^2$，量化到 8 位。示例沿用[关卡](#06-关卡)和[球](#07-球)的其他资源。两张 800 × 600 截图来自同一个 MinGW GCC Release 正式窗口，暂停后按 B 比较[加法混合](10/lab_add.png)和[普通混合](10/lab_alpha.png)。

## 11 后期处理

[《后期处理》](../../07_in_practice/11_postprocessing.md)由 Joey de Vries 撰写，[包纸](https://github.com/ShirokoSama) 翻译，底本未列校对者。按[固定底本](../../07_in_practice/coverage.md#第-32-批后期处理)保留原图和外链视频，文件均未修改。© Joey de Vries（[@JoeyDeVriez](https://twitter.com/JoeyDeVriez)），[英文原文](https://learnopengl.com/In-Practice/2D-Game/Postprocessing)。按[授权说明](https://learnopengl.com/About)，图片和视频采用 [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)，英文原例代码采用 [CC BY-NC 4.0](https://creativecommons.org/licenses/by-nc/4.0/)。本例改用 C++23、共享单位四边形和固定步数倒计时。

| 用途 | 本地文件 | 来源 | 校验值 |
| --- | --- | --- | --- |
| 原图 · 三种效果 | [postprocessing_effects.png](11/postprocessing_effects.png) | [底本文件](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/Breakout/07/postprocessing_effects.png) | Git blob `344eb8cc3a88c487a49d4160c5a82002d45cf0e7` |
| 视频 · 坚固砖撞击 | [postprocessing_shake.mp4](11/postprocessing_shake.mp4) | [底本引用的英文站视频](https://learnopengl.com/video/in-practice/breakout/postprocessing_shake.mp4) | SHA-256 `0759d37d32f3aca45973cb1f93c8045d3ccf507ef28e431fdaf3372d3811cfa0` |

本仓库另附 MinGW GCC Release 正式窗口的 800 × 600 客户区截图。第一组在同一暂停时刻切换[原图](11/lab_normal.png)、[晃动](11/lab_shake.png)、[反色倒转](11/lab_confuse.png)与[混沌](11/lab_chaos.png)。第二组按 I 后对比[撞击当步](11/lab_impact.png)和[六步后](11/lab_expired.png)。示例沿用[粒子](#10-粒子)及此前的布局和纹理。

## 12 道具

[《道具》](../../07_in_practice/12_powerups.md)由 Joey de Vries 撰写，[包纸](https://github.com/ShirokoSama) 翻译，底本未列校对者。按[固定底本](../../07_in_practice/coverage.md#第-33-批道具)保留原图和外链视频，文件未经修改。© Joey de Vries（[@JoeyDeVriez](https://twitter.com/JoeyDeVriez)），[英文原文](https://learnopengl.com/In-Practice/2D-Game/Powerups)。按[授权说明](https://learnopengl.com/About)，图片和视频采用 [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)，英文原例代码采用 [CC BY-NC 4.0](https://creativecommons.org/licenses/by-nc/4.0/)。本例用 C++23 改写，增加定向演示、按模拟步计时和重复拾取的边界处理。

| 用途 | 本地文件 | 来源 | 校验值 |
| --- | --- | --- | --- |
| 六种道具原图 | [powerups.png](12/powerups.png) | [底本文件](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/Breakout/08/powerups.png) | Git blob `ff56be040e3e9d13ecbb3d20ff9bacf1377241cb` |
| 掉落和拾取视频 | [powerups.mp4](12/powerups.mp4) | [底本引用的英文站视频](https://learnopengl.com/video/in-practice/breakout/powerups.mp4) | SHA-256 `3b4e7a78ff32b6c5f2d205b489f81df834bbaeac05d657bedccf71de34ba238e` |

正文保留六个纹理下载链接。运行示例使用本仓库自制的 60 × 20 RGBA 灰度标签，按键编号和像素字形直接绘制在带透明切角的底板上。六张标签依次为 [1 FAST](../../../assets/textures/in_practice/powerups/speed.png)、[2 HOLD](../../../assets/textures/in_practice/powerups/sticky.png)、[3 PASS](../../../assets/textures/in_practice/powerups/pass.png)、[4 WIDE](../../../assets/textures/in_practice/powerups/wide.png)、[5 FLIP](../../../assets/textures/in_practice/powerups/confuse.png) 和 [6 EDGE](../../../assets/textures/in_practice/powerups/chaos.png)。颜色由精灵程序设置，场景资源沿用[上一节](#11-后期处理)。

本仓库截图均来自 MinGW GCC Release 正式窗口的 800 × 600 客户区，分别展示[六种掉落](12/lab_gallery.png)、[加宽与粘球](12/lab_held.png)、[穿透](12/lab_pass.png)、[反色倒转](12/lab_confuse.png)和[混沌](12/lab_chaos.png)。

## 13 音效

[《音效》](../../07_in_practice/13_audio.md)由 Joey de Vries 撰写，[包纸](https://github.com/ShirokoSama) 翻译，底本未列校对者。按[固定底本](../../07_in_practice/coverage.md#第-34-批音效)保留标志图和原例演示视频，文件未修改。© Joey de Vries（[@JoeyDeVriez](https://twitter.com/JoeyDeVriez)），[英文原文](https://learnopengl.com/In-Practice/2D-Game/Audio)。[授权说明](https://learnopengl.com/About)列明图片和视频采用 [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)，英文示例代码采用 [CC BY-NC 4.0](https://creativecommons.org/licenses/by-nc/4.0/)。irrKlang 标志用于识别 [Ambiera 的音频库](https://www.ambiera.com/irrklang/)，底本替代文本中的 GLM 已更正。

| 用途 | 本地文件 | 来源 | 校验值 |
| --- | --- | --- | --- |
| 音频库标志 | [irrklang.png](13/irrklang.png) | [底本文件](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/Breakout/09/irrklang.png) | Git blob `125d1244dfa9f3f2a165e7f5610a2f39ac4e7224` |
| 带声音的原例视频 | [audio.mp4](13/audio.mp4) | [LearnOpenGL](https://learnopengl.com/video/in-practice/breakout/audio.mp4) | SHA-256 `de59c1f4fa4fac826f3bf5914704af16a0d09e55554cf6dba66a76071c05de07` |

原作者创作的背景音乐和标注来自 Freesound 的四段独立音效保留原站下载与试听链接。上述图像和视频的许可说明未单列这些音频文件，本仓库没有将它们作为独立素材打包。

[本例](../../../apps/07_in_practice/13_audio/main.cpp)沿用[道具场景](#12-道具)，音乐与提示音为本仓库独立合成，均为 44.1 kHz 单声道。用正弦基音、谐波、音高变化和衰减包络合成采样，未采样原曲或原音效。MP3 使用 LAME 编码，WAV 使用 16 位 PCM。以下文件由示例运行时读取。

| 文件 | 听辨线索 |
| --- | --- |
| [orbit.mp3](../../../assets/audio/in_practice/orbit.mp3) | 低音、分解和弦、旋律与节拍组成的八小节循环，编码前 16 秒 |
| [brick.mp3](../../../assets/audio/in_practice/brick.mp3) | 打碎普通砖时的短促上滑音 |
| [solid.wav](../../../assets/audio/in_practice/solid.wav) | 撞击坚固砖时的低音和短促的高音起音 |
| [pickup.wav](../../../assets/audio/in_practice/pickup.wav) | 挡板接住道具时的四个上行音符 |
| [paddle.wav](../../../assets/audio/in_practice/paddle.wav) | 接球时的下滑音 |

## 14 渲染文本

[《渲染文本》](../../07_in_practice/14_render_text.md)由 Joey de Vries 撰写，[aillieo](https://github.com/aillieo) 翻译，底本未列校对者。四图依照[固定底本](../../07_in_practice/coverage.md#第-35-批渲染文本)原顺序保存，未修改。© Joey de Vries，[英文原文](https://learnopengl.com/In-Practice/2D-Game/Render-text)与[授权说明](https://learnopengl.com/About)，[CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)。

| 用途 | 本地文件 | 底本文件 | Git blob |
| --- | --- | --- | --- |
| 顶边偏移 | [glyph_offset.png](14/glyph_offset.png) | [原图](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/Breakout/10/glyph_offset.png) | `f66d27a13d380f273aae7bfa11883a25ba7f40e6` |
| 剩余生命值 | [render_text_lives.png](14/render_text_lives.png) | [原图](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/Breakout/10/render_text_lives.png) | `927cb7d5b70798c854ebfd778f44fe0975103a8e` |
| 选关提示 | [render_text_select.png](14/render_text_select.png) | [原图](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/Breakout/10/render_text_select.png) | `7b690010431f226e59c758da4dfb6623f680aaab` |
| 胜利提示 | [render_text_win.png](14/render_text_win.png) | [原图](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/Breakout/10/render_text_win.png) | `84c1147d74f66c211bf5f1047c779566ae298a53` |

[本仓库示例](../../../apps/07_in_practice/14_render_text/main.cpp)沿用[道具场景](#12-道具)、[本地音频](#13-音效)和 [Lato 字体](../../../assets/fonts/lato/README.md)。

以下为本仓库 MinGW GCC Debug 临时副本的 800 × 600 画面。使用正式资源和着色器，跳过音频初始化，在交换前读回默认帧缓冲。与上方四张原图分开记录。

| 画面 | 复现步骤 |
| --- | --- |
| [选关](14/lab_menu.png) | 启动时预览第一份布局 |
| [漏接](14/lab_miss.png) | Enter、V，按住 A 让球从底边出界，余命为 2，底行中间保留缺口 |
| [最后一砖](14/lab_last.png) | 运行中按 K，保留坚固砖和一块可破坏砖 |
| [胜利](14/lab_win.png) | 接着按 V，碰撞后复位布局，叠加混沌效果和胜利消息 |
