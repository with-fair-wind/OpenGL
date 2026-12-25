# 第 06 章：PBR

本章接续高级光照，按理论 → 直接光照 → 漫反射 IBL → 镜面 IBL 学习。本地沿用英文主线顺序编号为 06，对应中文底本的第 07 章。

本章有 4 篇教程、3 个主示例，共 22 页左右对照。《理论》没有独立程序。第 16–18 批已提交，详见[当前进度](coverage.md#当前进度)、[内容复审](coverage.md#第-20-批内容复审)、[Debug 回归](coverage.md#第-21-批统一回归)、[Release 回归](coverage.md#第-22-批-release-回归)和[待验收项](coverage.md#待验收项)。正文依据 [LearnOpenGL CN](https://learnopengl-cn.github.io/) 和 [LearnOpenGL 英文原文](https://learnopengl.com/) 核校。

| 篇目 | 核心内容 | 实际目标与页码 |
| --- | --- | --- |
| [01 理论](01_theory.md) | 微表面、能量、辐射度量、BRDF 与材质 | 概念篇；摘录标注后续真实源码，数值求积另标伪代码 |
| [02 光照](02_lighting.md) | 四点光源、GGX/Smith/Schlick、五贴图 | `06_pbr__02_lighting`，[5 页左右对照](02_lighting.md#本仓库示例) |
| [03 漫反射辐照度](03_diffuse_irradiance.md) | HDR、六面转换、E/π 卷积与间接光 | `06_pbr__03_diffuse_irradiance`，[5 页左右对照](03_diffuse_irradiance.md#本仓库示例) |
| [04 镜面反射 IBL](04_specular_ibl.md) | GGX 预过滤、LUT、五材质、模型和双环境 | `06_pbr__04_specular_ibl`，[12 页左右对照](04_specular_ibl.md#本仓库示例) |

三个独立 C++23/OpenGL 3.3 示例沿用匿名命名空间 helper，不新增公共库或 Conan 依赖。图片、材质与 HDR 都在仓库内，参见[图片记录](../img/06/README.md)与[运行资源来源](../../assets/chapter06_resources.md)。实际示例中的摘录逐字对应相应 main.cpp，作者、翻译和校对信息保留在各篇开头。

```mermaid
flowchart LR
    A[理论与单位] --> B[直接光源有限和]
    B --> C[环境的漫反射积分]
    C --> D[镜面分割求和]
    D --> E[多材质与模型]
```

构建与运行命令见[构建指南](../build.md#pbr-示例)。Esc 退出，WASD 移动，鼠标转向，滚轮修改 FOV。三个示例都从第 1 页开始，空格翻页，R 复位相机并保留当前页。02 和 03 翻页时保留相机状态，04 翻页时自动复位。02 比较材质和输出，03 比较全景与六面转换、卷积前后的天空盒、粗糙度对环境反射权重的影响以及直接光与漫反射 IBL。04 比较预过滤级别、跨面接缝、源图采样和查找表权重，最后用两种环境观察球阵列、五种贴图材质与雕塑。IBL 预计算发生在进入渲染循环之前。

[第 45 批](coverage.md#第-45-批-pbr-章验收)用 Debug 和 Release 复测了 22 页，另测锈铁法线近景、天空盒平移和雕塑材质映射。第 16–18 批在 MinGW GCC Debug / GTX 1660 上分批实测了全部对照页。环境转换、卷积和 BRDF 查找表的数值检查见[分批验证记录](coverage.md#分批验证记录)，旧版程序的运行数据见[历史记录](coverage.md#历史记录)。

下一节：[理论](01_theory.md)。本章之后进入[第 07 章实战](../07_in_practice/README.md)。
