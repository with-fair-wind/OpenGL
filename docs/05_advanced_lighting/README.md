# 高级光照教程（05 章）

本章承接[高级 OpenGL](../04_advanced_opengl/README.md)，学习 Blinn-Phong、Gamma、阴影、法线与视差贴图、HDR、泛光、延迟着色和 SSAO。

本章有 10 篇教程、10 个主示例，共 63 页左右对照。第 11–15 批已提交，详见[当前进度](coverage.md#当前进度)、[内容复审](coverage.md#第-20-批内容复审)、[Debug 回归](coverage.md#第-21-批统一回归)、[Release 回归](coverage.md#第-22-批-release-回归)和[待验收项](coverage.md#待验收项)。正文依据 [LearnOpenGL CN](https://learnopengl-cn.github.io/) 和 [LearnOpenGL 英文原文](https://learnopengl.com/) 核校。

| 篇 | 教程 | 对照页数 |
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

GLSL 内嵌，辅助函数在各文件匿名命名空间独立复制。复用 GLFW/GLAD/GLM/stb/Assimp，不增加 Conan 包。首次依赖准备、preset 和全部目标名称见[构建指南](../build.md#高级光照示例)。

Esc 退出，WASD/鼠标移动观察，滚轮改变 FOV，按空格循环切换。全部示例从第 1 页开始。视差示例 Q/E 调深度尺度，HDR/泛光 Q/E 调曝光。

```powershell
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug --target 05_advanced_lighting__10_ssao
.\build\mingw-gcc-debug\apps\05_advanced_lighting\10_ssao\05_advanced_lighting__10_ssao.exe
```

## 窗口对照

直接启动任一示例，窗口标题从左到右标出当前设置。两侧共用相机，按 `R` 恢复初始视角和视野。

| 示例 | 翻页顺序 | 观察重点 |
| --- | --- | --- |
| [高级光照](01_advanced_lighting.md#本仓库示例) | 1 与 4 → 0.5 与 0.5 → 8 与 32 → 8 与 16 | 左侧 Phong，右侧 Blinn-Phong。先看地板高光的边界，再比较亮斑宽度。 |
| [Gamma 校正](02_gamma_correction.md#本仓库示例) | 整体流程 → 遗漏解码 → 两种解码 → 两种编码 → 重复编码 → 衰减 | 对照箱体暗部和木纹。最后一页两侧使用同样的颜色处理，只改变衰减。 |
| [阴影映射](03_shadow_mapping.md#本仓库示例) | 开关 → 深度 → 两组偏移 → 剔除 → 环绕 → 远平面 → PCF → 两种深度 → 线性化 → 投影 | 第 6 页比较 XY 越界，第 7 页单独比较远平面检查。第 9、10 页固定在光源视角。 |
| [点光源阴影](04_point_shadows.md#本仓库示例) | 开关 → 距离 → 网格 → 方向 → 半径 → 六遍与分层 | 第 2 页找出光源看到的表面与当前片段不同的区域。第 6 页用相同的过滤比较两条绘制路径。 |
| [法线贴图](05_normal_mapping.md#本仓库示例) | 正面 → 错误空间 → 几何法线 → 两种光照空间 → Assimp | L 启停移动光源。第 2–4 页按 G 切换地面，T 启停旋转，R 恢复墙面和光源。 |
| [视差贴图](06_parallax_mapping.md#本仓库示例) | 基本偏移 → 偏移限制 → 边界 → 层数 → 砖墙 → 玩具箱 | Q/E 调深度尺度，R 恢复 0.1。比较砖缝和玩具箱棱锥边缘的阶梯。 |
| [HDR](07_hdr.md#本仓库示例) | 存储格式 → 截断 → 两条曲线 → 低曝光 → 高曝光 | 第 2 页按 P 切换左侧直通，其余页 Q/E 调基准曝光。R 恢复曝光 1 并关闭直通。 |
| [泛光](08_bloom.md#本仓库示例) | 有无泛光 → 亮区 → 两个方向 → 五轮模糊 → 曝光 | Q/E 调基准曝光，R 恢复为 1。留意绿灯下的地板。 |
| [延迟着色法](09_deferred_shading.md#本仓库示例) | 光照 → 位置与法线 → 材质 → 正向标记 → 复制深度 → 半径 → 球体投影 → 逐球累加 | 第 5 页看箱子遮住了哪些灯，第 7 页看投影内哪些表面实际在球内。 |
| [SSAO](10_ssao.md#本仓库示例) | 开关 → 深度与法线 → 旋转 → 范围权重 → 模糊 → 半径 → 强度 | 按 K 切换 64 和 16 个样本。第 3 页看条带与噪声，第 4 页看箱子轮廓，R 恢复 64 个样本。 |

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

第 11–15 批在 MinGW GCC Debug / GTX 1660 上分批检查翻页、复位、缩放和退出。阴影、法线与视差、HDR 与泛光、延迟着色与 SSAO 的专项检查和未测范围见[分批验证记录](coverage.md#分批验证记录)。

自动曝光、位置重建、分块光照和时间滤波保留为扩展说明。旧版模式和命令行测试见[历史记录](coverage.md#历史记录)。

上一章：[高级 OpenGL](../04_advanced_opengl/README.md) · 下一章：[PBR](../06_pbr/README.md)。
