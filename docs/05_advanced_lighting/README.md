# 高级光照教程（05 章）

本章承接[高级 OpenGL](../04_advanced_opengl/README.md)，学习 Blinn-Phong、Gamma、阴影、法线与视差贴图、HDR、泛光、延迟着色和 SSAO。教程参考 [LearnOpenGL-CN](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN) 与英文原文修订，内容对应与验证记录见 [覆盖清单](coverage.md)。

| 篇 | 教程 | 页数或模式数 |
| --- | --- | --- |
| 01 | [高级光照](01_advanced_lighting.md) | 4 |
| 02 | [Gamma 校正](02_gamma_correction.md) | 6 |
| 03 | [阴影映射](03_shadow_mapping.md) | 11 |
| 04 | [点光源阴影](04_point_shadows.md) | 6 |
| 05 | [法线贴图](05_normal_mapping.md) | 5 |
| 06 | [视差贴图](06_parallax_mapping.md) | 6 |
| 07 | [HDR](07_hdr.md) | 5 |
| 08 | [泛光](08_bloom.md) | 5 |
| 09 | [延迟着色法](09_deferred_shading.md) | 8 |
| 10 | [SSAO](10_ssao.md) | 7 |

## 构建与运行

10 个自包含目标，前六例共 38 页左右对照，后四例共 25 个模式；GLSL 内嵌，helper 在各文件匿名命名空间独立复制。复用 GLFW/GLAD/GLM/stb/Assimp，不增加 Conan 包。首次依赖准备、preset 和全部目标名称见[构建指南](../build.md#高级光照示例)。

Esc 退出，WASD/鼠标移动观察，滚轮改变 FOV，按空格循环切换。01–06 从第 1 页开始，07–10 从模式 0 开始。视差示例 Q/E 调深度尺度，HDR/泛光 Q/E 调曝光。

```powershell
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug --target 05_advanced_lighting__10_ssao
.\build\mingw-gcc-debug\apps\05_advanced_lighting\10_ssao\05_advanced_lighting__10_ssao.exe
```

## 窗口对照

直接启动前六个示例，窗口标题从左到右标出当前设置。两侧共用相机，按 `R` 恢复初始视角和视野。

| 示例 | 翻页顺序 | 观察重点 |
| --- | --- | --- |
| [高级光照](01_advanced_lighting.md#本仓库示例) | 1 与 4 → 0.5 与 0.5 → 8 与 32 → 8 与 16 | 左侧 Phong，右侧 Blinn-Phong。先看地板高光的边界，再比较亮斑宽度。 |
| [Gamma 校正](02_gamma_correction.md#本仓库示例) | 整体流程 → 遗漏解码 → 两种解码 → 两种编码 → 重复编码 → 衰减 | 对照箱体暗部和木纹。最后一页两侧使用同样的颜色处理，只改变衰减。 |
| [阴影映射](03_shadow_mapping.md#本仓库示例) | 开关 → 深度 → 两组偏移 → 剔除 → 环绕 → 远平面 → PCF → 两种深度 → 线性化 → 投影 | 第 6 页比较 XY 越界，第 7 页单独比较远平面检查。第 9、10 页固定在光源视角。 |
| [点光源阴影](04_point_shadows.md#本仓库示例) | 开关 → 距离 → 网格 → 方向 → 半径 → 六遍与分层 | 第 2 页找出光源看到的表面与当前片段不同的区域。第 6 页用相同的过滤比较两条绘制路径。 |
| [法线贴图](05_normal_mapping.md#本仓库示例) | 正面 → 错误空间 → 几何法线 → 两种光照空间 → Assimp | L 启停移动光源。第 2–4 页按 G 切换地面，T 启停旋转，R 恢复墙面和光源。 |
| [视差贴图](06_parallax_mapping.md#本仓库示例) | 基本偏移 → 偏移限制 → 边界 → 层数 → 砖墙 → 玩具箱 | Q/E 调深度尺度，R 恢复 0.1。比较砖缝和玩具箱棱锥边缘的阶梯。 |

## 章节主线

```mermaid
flowchart LR
    A[Blinn-Phong 与线性颜色] --> B[二维和点光源阴影]
    B --> C[TBN 法线与视差表面]
    C --> D[HDR 与泛光]
    D --> E[G 缓冲与球形光体积]
    E --> F[SSAO 邻域遮蔽]
```

## 资源与验证

94 个上游教学图片文件已本地化，出处及 blob SHA 见[图片记录](../img/05/README.md)。程序实际使用的 9 个材质资源与模型约定见[资源来源](../../assets/chapter05_resources.md)。本仓库场景截图单独标注，不能替代原理图。

第 11–13 批在 MinGW GCC Debug / GTX 1660 上实测前六例的 38 页，检查翻页、复位、缩放和退出，见[验证记录](coverage.md)。第 12 批使用默认 preset 全量重建 44 个目标，复验两个阴影示例的 17 页。第 13 批重建并复验两个贴图示例的 11 页。其余 25 个模式沿用此前的三帧运行记录。其他工具链/显卡、完整键鼠/缩放和性能基准未实测；未以该结果声称跨平台完成或固定帧率。原文中的自动曝光、位置重建、tile-based 和时间滤波仍作为扩展说明，当前没有对应实现。

上一章：[高级 OpenGL](../04_advanced_opengl/README.md) · 下一章：[PBR](../06_pbr/README.md)。
