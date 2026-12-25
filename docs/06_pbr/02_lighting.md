# 光照

| 项目 | 信息 |
| --- | --- |
| 原文 | [Lighting](https://learnopengl.com/PBR/Lighting) |
| 作者 | Joey de Vries |
| 翻译 | [KenLee](https://hellokenlee.github.io/) |
| 校对 | JeremyYvv |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/07%20PBR/02%20Lighting/) |
| 本仓库示例 | [`06_pbr__02_lighting`](../../apps/06_pbr/02_lighting/main.cpp) |

**直接 PBR 将每个已知解析光源的贡献，按同一 BRDF 与投影余弦求和。** 应用负责光强、距离、材质和单位，GLFW 创建上下文，OpenGL/驱动按程序与纹理状态执行。设置 uniform 与随后绘制的每一个球是两个阶段；本例先上传四灯参数再绘制物体，避免首帧使用未设置的光源。

```mermaid
flowchart LR
    A[材质常量或五张贴图] --> C[在线性空间计算 BRDF]
    B[四盏点光源 I除以距离平方] --> C
    C --> D[乘 N·L 并累加]
    D --> E[补充环境项]
    E --> F[一次色调映射与输出编码]
```

> **常见误解：** 不能把 N·L 同时乘进 incident 和最终累加；否则会重复计算投影效应。这里 incident 是经距离缩放、尚未乘余弦的向量。

在[上一个教程](01_theory.md)中，我们讨论了一些PBR的基础知识。在本章节中，我们把重点放在将之前讨论的理论转化为实际的渲染器，这个渲染器将使用直接的（或解析的）光源：比如点光源，定向灯或聚光灯。

我们先来看看上一章提到的反射方程的最终版：

$$
L_o(p,\omega_o) = \int\limits_{\Omega}
        (k_d\frac{c}{\pi} + \frac{DFG}{4(\omega_o \cdot n)(\omega_i \cdot n)})
        L_i(p,\omega_i) n \cdot \omega_i  d\omega_i
$$

我们大致上清楚这个反射方程在干什么，但仍然有一些疑问。比如说，我们究竟怎样表示场景中的辐照度（Irradiance）和辐亮度（Radiance）$L$？在上一节中我们看到，辐照度告诉我们单位面积接收了多少辐射通量。若还要分清这些光从哪个方向来，就需要用到入射辐亮度 $L_i$。

> **补充（光源的单位）**　上一节区分了辐射通量 $\Phi$、辐射强度 $I$、辐亮度 $L$ 与辐照度 $E$。本例的 RGB 强度采用一致的相对单位，未按实际光源的瓦特数标定。

基于以上的知识，我们如何将其转化为之前的教程中所积累的一些光照知识呢？想象一下，我们有一个向所有方向均匀发光的点光源，它的总辐射通量用 RGB 表示为 **（23.47, 21.31, 20.79）**。由于整个球面的立体角是 $4\pi$，光源在每个方向上的辐射强度（Radiant Intensity）就是 $I=\Phi/(4\pi)$。然而，当我们为表面上的一个点 $p$ 着色时，假定光源位于它上方且没有遮挡，在半球域 $\Omega$ 的所有可能的入射方向上，只有一个方向 $\omega_i$ 直接指向该点光源。假设场景中只有这一个光源，暂不考虑间接光，那么其他方向对 $p$ 点的贡献都为零：

![](../img/06/02/lighting_radiance_direct.png)

如果一开始我们先忽略距离衰减，无论把光源放在哪儿，都可以用同一个常量向量来表示它的强度。移动光源仍可能改变入射角，因而改变表面接收到的光照。

然而，计算光照还需要将位置 $p$ 作为输入。同一个点光源照在不同的地方，点 $p$ 和光源之间的距离 $d$ 也会不同。光源本身的辐射强度 $I$ 没有改变，但正对光源的表面接收到的辐照度变成了 $I/d^2$。如果表面倾斜，还得乘上入射角的余弦。

在实现上，我们先从光源位置减去 $p$ 得到 `delta`，再算出距离的平方和指向光源的单位向量 `l`。下面的 `incident` 是 $I/d^2$，`nl` 是 $\max(n\cdot l,0)$。我们把它们分开保存，等到最后累加时才相乘。写成代码的话会是这样：

源码摘录：[`apps/06_pbr/02_lighting/main.cpp`](../../apps/06_pbr/02_lighting/main.cpp)。 以下片段都来自这个目标。先看五页共用的片段着色器中，处理一盏灯的那部分循环体。

```glsl
        vec3 delta = light_positions[index] - vertex_in.position;
        float distance2 = max(dot(delta, delta), 0.0001);
        vec3 l = delta * inversesqrt(distance2);
        float nl = max(dot(n, l), 0.0);
        float nv = max(dot(n, v), 0.0);
        if (nl <= 0.0 || nv <= 0.0 || dot(v + l, v + l) < 0.000001) continue;
        vec3 h = normalize(v + l);
        vec3 incident = light_colors[index] / distance2;
```

除了一些术语上的差异外，这段代码对你来说应该很熟悉。还记得我们之前是怎么计算漫反射光照的吗？当涉及直接光照（Direct Lighting）时，我们同样需要知道光从哪个方向照过来，以及它对这个片段有多大的贡献。

> **重要：**
>
> 请注意，这个假设成立的条件是点光源体积无限小，相当于在空间中的一个点。如果我们认为该光源是具有体积的，它的辐亮度会在不只一个入射光方向上非零。
>

对于其它类型的光源，我们也可以类似地计算它们的贡献。比如，定向光（Directional Light）拥有恒定的入射方向 $\omega_i$，没有距离衰减因子。聚光灯的辐射强度则随出射方向变化，我们需要根据光线和聚光灯轴线之间的夹角来缩放它。

这也让我们回到了对表面上方的半球域 $\Omega$ 求积分的问题上。由于我们事先知道所有点光源的位置，而每个点光源只有一个方向上的光线会影响这个点，我们可以直接遍历所有有贡献的光源，按各自的方向计算反射光，再把它们加起来。这使得 PBR 对直接光源的计算相对简单。而在之后考虑环境照明的 [IBL](03_diffuse_irradiance.md) 教程中，光线可能从任何一个方向入射，我们就要对整个半球做数值积分了。

> **补充（从积分到求和）**　理想点光源在给定表面点处的入射光可以用方向上的 δ 分布来表示。对这个分布积分，就留下了指向光源的那个方向对应的一项。

## 一个PBR表面模型

现在让我们开始写片段着色器来实现上述的PBR模型吧~ 首先我们需要把PBR相关的输入放进片段着色器。

源码摘录：[`apps/06_pbr/02_lighting/main.cpp`](../../apps/06_pbr/02_lighting/main.cpp)。

```glsl
#version 330 core
in VertexData { vec3 position; vec3 normal; vec2 tex_coord; } vertex_in;
out vec4 frag_color;
uniform vec3 camera_pos;
uniform vec3 albedo;
uniform float metallic;
uniform float roughness;
uniform float ao;
uniform int textured;
uniform int normal_mapping;
uniform int display_mode;
uniform int ambient_mode;
uniform int emissive;
uniform sampler2D albedo_map;
uniform sampler2D normal_map;
uniform sampler2D metallic_map;
uniform sampler2D roughness_map;
uniform sampler2D ao_map;
uniform vec3 light_positions[4];
uniform vec3 light_colors[4];
const float pi = 3.141592653589793;
```

我们把通用的顶点着色器的输出作为输入的一部分。另一部分输入则是物体表面模型的一些材质参数。 第 1–4 页用 uniform 指定材质，第 5 页改从纹理中读取。位置和法线要和光源、摄像机放在同一个坐标系里。这里是本例的顶点着色器，它把世界空间位置、用逆转置矩阵变换过的法线以及纹理坐标传给片段着色器。

```glsl
#version 330 core
layout(location=0) in vec3 a_pos;
layout(location=1) in vec3 a_normal;
layout(location=2) in vec2 a_tex_coord;
out VertexData { vec3 position; vec3 normal; vec2 tex_coord; } vertex_out;
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
void main() {
    vec4 world = model * vec4(a_pos, 1.0);
    vertex_out.position = world.xyz;
    vertex_out.normal = transpose(inverse(mat3(model))) * a_normal;
    vertex_out.tex_coord = a_tex_coord;
    gl_Position = projection * view * world;
}
```

然后在片段着色器的开始部分，我们做一下光照算法通常都需要的计算，取得单位法线 `n` 和从片段指向观察者的单位向量 `v`。先看常量材质，`material_normal()` 此时只需把插值后的法线归一化。

源码摘录：[`apps/06_pbr/02_lighting/main.cpp`](../../apps/06_pbr/02_lighting/main.cpp)。

```glsl
    vec3 n = material_normal();
    vec3 v = normalize(camera_pos - vertex_in.position);
```

### 直接光照

在本教程的例子中，我们会使用总共 4 个点光源来照亮场景。为了计算反射方程，我们循环遍历每一个光源，算出它在当前片段处的入射方向和经过距离衰减的贡献，分别乘以对应的 BRDF 和入射角余弦（负值取零），然后将结果相加。我们可以把这个循环看作在物体表面的半球域内对所有直接光源求积分。首先，我们来计算一些可以预先算好的光照变量。

先在 C++ 的 `setup_surface` 中设置四个光源的位置和 RGB 辐射强度。这四盏灯各通道的强度都取 300，已经是按单位立体角给出的值。

```cpp
    constexpr std::array<glm::vec3, 4> positions{glm::vec3{-10.0F, 10.0F, 10.0F},
                                                 {10.0F, 10.0F, 10.0F},
                                                 {-10.0F, -10.0F, 10.0F},
                                                 {10.0F, -10.0F, 10.0F}};
    for (std::size_t index{0U}; index < positions.size(); ++index) {
        const std::string position{"light_positions[" + std::to_string(index) + "]"};
        const std::string color{"light_colors[" + std::to_string(index) + "]"};
        set_vec3(program, position.c_str(), positions[index]);
        set_vec3(program, color.c_str(), {300.0F, 300.0F, 300.0F});
    }
```

再看片段着色器里的循环。这里先把累加过程放在一起，下面我们再逐项计算其中的 `f`、`d` 和 `g`。

源码摘录：[`apps/06_pbr/02_lighting/main.cpp`](../../apps/06_pbr/02_lighting/main.cpp)。

```glsl
    vec3 outgoing = vec3(0.0);
    for (int index = 0; index < 4; ++index) {
        vec3 delta = light_positions[index] - vertex_in.position;
        float distance2 = max(dot(delta, delta), 0.0001);
        vec3 l = delta * inversesqrt(distance2);
        float nl = max(dot(n, l), 0.0);
        float nv = max(dot(n, v), 0.0);
        if (nl <= 0.0 || nv <= 0.0 || dot(v + l, v + l) < 0.000001) continue;
        vec3 h = normalize(v + l);
        vec3 incident = light_colors[index] / distance2;
        vec3 f = fresnel_schlick(max(dot(h, v), 0.0), f0);
        float d = distribution_ggx(n, h, r);
        float g = geometry_smith(n, v, l, r);
        vec3 specular = d * g * f / max(4.0 * nv * nl, 0.0001);
        vec3 kd = (1.0 - f) * (1.0 - metal);
        outgoing += (kd * base_color / pi + specular) * incident * nl;
    }
```

我们在线性空间内计算光照，在着色器的最后进行输出编码。对于这里的点光源，我们使用距离平方的倒数作为衰减因子。想象一个以光源为中心的球面，半径变为两倍时，球面面积变成原来的四倍。同样的辐射通量分布在四倍的面积上，单位面积接收到的功率就只有原来的四分之一了。

> **重要：**
>
> 你可能仍然想使用带常数项、一次项和二次项的衰减公式。它通常不符合点光源的平方反比定律，却可以让你对光照随距离衰减的方式有更多的控制。
>

然后，对于每一个光源我们都想计算完整的 Cook-Torrance 镜面反射 BRDF 项：

$$
\frac{DFG}{4(\omega_o \cdot n)(\omega_i \cdot n)}
$$

首先我们想计算的是光线到达界面时，有多少能量被反射。我们从[上一个教程](01_theory.md)知道可以使用菲涅尔方程计算。这里用 `clamp` 把 `pow` 的底数限制在 [0, 1]，避免点积的舍入误差使底数变成负数，在画面上产生黑点等异常。

源码摘录：[`apps/06_pbr/02_lighting/main.cpp`](../../apps/06_pbr/02_lighting/main.cpp)。

```glsl
vec3 fresnel_schlick(float cos_theta, vec3 f0) {
    return f0 + (1.0 - f0) * pow(clamp(1.0 - cos_theta, 0.0, 1.0), 5.0);
}
```

Fresnel-Schlick近似法接收一个参数`F0`，被称为0°入射角的反射率，或者说是直接(垂直)观察表面时有多少光线会被反射。 这个参数`F0`会因为材料不同而不同，而且对于金属材质会带有颜色。在PBR金属度工作流中我们简单地认为大多数的电介质在`F0`为0.04的时候看起来视觉上是正确的，对于金属表面我们用材质的基础颜色指定`F0`。 因此代码上看起来会像是这样：

源码摘录：[`apps/06_pbr/02_lighting/main.cpp`](../../apps/06_pbr/02_lighting/main.cpp)。

```glsl
    vec3 f0 = mix(vec3(0.04), base_color, metal);
```

可以看到，在本例中，非金属表面的 `f0` 为 0.04，纯金属表面的 `f0` 则为 `base_color`。金属度介于 0 和 1 之间时，我们在这两者之间进行线性插值。

有了 `f0`，就可以在每次循环中根据半程向量与观察方向的夹角算出 $F$。剩下的项就是法线分布函数 $D$ 和几何遮蔽函数 $G$ 了。

在直接PBR光照着色器中$D$和$G$的计算代码类似于：

源码摘录：[`apps/06_pbr/02_lighting/main.cpp`](../../apps/06_pbr/02_lighting/main.cpp)。

```glsl
// GLSL: 参数 r 是感知粗糙度；GGX 的 alpha=r²，公式中的 alpha²=r⁴。
float distribution_ggx(vec3 n, vec3 h, float r) {
    float alpha = r * r;
    float alpha2 = alpha * alpha;
    // GLSL: r 至少为 0.05。保留法向入射处的窄峰，避免两个接近 1 的量相减。
    float nh = clamp(dot(n, h), 0.0, 1.0);
    float nh2 = nh * nh;
    float denominator = (1.0 - nh2) + nh2 * alpha2;
    return alpha2 / (pi * denominator * denominator);
}
float geometry_schlick_ggx(float nx, float k) {
    return nx / max(nx * (1.0 - k) + k, 0.000001);
}
float geometry_smith(vec3 n, vec3 v, vec3 l, float r) {
    float k = (r + 1.0) * (r + 1.0) / 8.0;
    return geometry_schlick_ggx(max(dot(n, v), 0.0), k) *
           geometry_schlick_ggx(max(dot(n, l), 0.0), k);
}
```

这里需要特别注意，我们把同一个粗糙度参数 $r$ 直接传给 `distribution_ggx` 和 `geometry_smith`。对照[理论](01_theory.md)中的公式，前者先算 $\alpha=r^2$，所以分子中的 $\alpha^2$ 就是 $r^4$。后者在直接光照下用 $k=(r+1)^2/8$，再分别计算观察方向和光源方向的遮蔽。后面为 IBL 预计算查找表时会用到不同的重映射。

现在两个函数都给出了定义，在计算反射的循环中计算NDF和G项就变得很简单：

源码摘录：[`apps/06_pbr/02_lighting/main.cpp`](../../apps/06_pbr/02_lighting/main.cpp)。

```glsl
        vec3 f = fresnel_schlick(max(dot(h, v), 0.0), f0);
        float d = distribution_ggx(n, h, r);
        float g = geometry_smith(n, v, l, r);
```

这样我们就可以计算 Cook-Torrance BRDF 的镜面反射项了：

源码摘录：[`apps/06_pbr/02_lighting/main.cpp`](../../apps/06_pbr/02_lighting/main.cpp)。

```glsl
        vec3 specular = d * g * f / max(4.0 * nv * nl, 0.0001);
```

注意分母中的 `max`。当 $n\cdot l$ 或 $n\cdot v$ 非正，或者 $v+l$ 太短而无法可靠地归一化时，我们在循环开始就跳过这盏灯。对其余情况，我们给 $4(n\cdot v)(n\cdot l)$ 设了 0.0001 的下限，因而在极小的掠射角余弦处会有近似误差。GGX 分布中的分母另算，粗糙度已经限制在 [0.05, 1]，这里无需再截去分布的峰值。

现在我们终于可以计算每个光源在反射方程中的贡献值了！因为菲涅尔方程直接给出了 $k_S=F$，从 $k_S$ 我们很容易计算余下可用于漫反射的份额 $k_D$：

源码摘录：[`apps/06_pbr/02_lighting/main.cpp`](../../apps/06_pbr/02_lighting/main.cpp)。

```glsl
        vec3 kd = (1.0 - f) * (1.0 - metal);
```

我们可以把 $k_S$ 看作入射光能中在界面被反射的比例，剩下的光能进入材质。对于常见的不透明金属，这部分能量主要被吸收，所以如果表面是纯金属的，我们会把系数 $k_D$ 变为 0。镜面反射项 `specular` 已经乘过 $F$，不需要再乘一次 $k_S$。这样，我们终于集齐了计算出射光所需的所有变量：

源码摘录：[`apps/06_pbr/02_lighting/main.cpp`](../../apps/06_pbr/02_lighting/main.cpp)。

```glsl
        outgoing += (kd * base_color / pi + specular) * incident * nl;
```

最终的结果 `outgoing`，或者说直接光照下的出射辐亮度 $L_o$，实际上就是反射方程在半球域 $\Omega$ 上积分的结果。这里最多只有 4 个入射方向会影响片段的着色。因此，我们可以直接循环 $N$ 次来计算这些入射光的贡献（$N$ 也就是场景中点光源的数目）。

剩下的工作就是给 `outgoing` 加上一个环境光照项，然后我们就拥有了片段的最后颜色。第 2 页左侧关闭这一项，右侧加上 `0.03 * base_color * occlusion`。它是对间接光的简单近似。表示灯位置的小球则直接使用自发光颜色。

源码摘录：[`apps/06_pbr/02_lighting/main.cpp`](../../apps/06_pbr/02_lighting/main.cpp)。

```glsl
    vec3 ambient = ambient_mode != 0 ? 0.03 * base_color * occlusion : vec3(0.0);
    vec3 color = emissive != 0 ? albedo : ambient + outgoing;
```

> **进阶（点光源奇点）：** **距离平方模型要求接收点不与理想点光源重合。** 理想点源没有有限面积，d 趋零时模型发散。本例用距离平方下限防止除零，并为常用材质粗糙度设下限；这些是数值保护，不是面积光源的物理解法。物体靠近真实灯具时，需要有限形状与角度分布来描述光源，同时保持场景长度单位与光强单位的一致性。

### 线性空间和HDR渲染

直到现在，我们假设所有的光照计算都在线性颜色空间中进行，因此我们需要在着色器最后做 [Gamma 校正](../05_advanced_lighting/02_gamma_correction.md)。在线性空间中计算光照是非常重要的，如果把已经编码的颜色直接相加，我们就会得到不正常的光照。另外，我们希望光照的输入尽可能接近它们的物理取值，这样不同光源的强度可能相差很大。累加后的出射辐亮度很容易超过 1，直接写入本例默认的低动态范围（LDR）颜色缓冲时，超出范围的值都会被截断。所以在 Gamma 校正之前我们先做色调映射，把高动态范围（HDR）的结果映射到 LDR 显示范围内。

源码摘录：[`apps/06_pbr/02_lighting/main.cpp`](../../apps/06_pbr/02_lighting/main.cpp)。

```glsl
        color = color / (color + vec3(1.0));
        frag_color = vec4(pow(max(color, vec3(0.0)), vec3(1.0 / 2.2)), 1.0);
```

这里采用逐通道 Reinhard 映射和近似 1/2.2 输出编码。这两个步骤在所有光源、环境项合成之后，每片段只执行一次，不是每盏灯算完就执行一次。此例无需中间 HDR 附件，是因为浮点着色计算先于最终写入；若继续泛光或其他后处理，则应保留 HDR 附件再统一映射。

![](../img/06/02/lighting_linear_vs_non_linear_and_hdr.png)

采用线性颜色空间和HDR在PBR渲染管线中非常重要。如果没有这些操作，几乎是不可能正确地捕获到因光照强度变化的细节，这最终会导致你的计算变得不正确，在视觉上看上去非常不自然。

第 1 页左侧故意跳过最后两步，右侧保留它们。看看下排红球的暗部和左上方的小高光。以一个颜色通道为例，线性值 2 和 8 直接写出都会被截到 1，经过 Reinhard 映射后分别为 2/3 和 8/9，编码后仍然能分辨。

![本仓库第 1 页实测，左侧直接写出线性值，右侧先色调映射再编码](../img/06/02/local_default.png)

### 完整的直接光照PBR着色器

现在剩下的事情就是把做好色调映射和 Gamma 校正的颜色值传给片段着色器的输出，然后我们就拥有了自己的直接光照PBR着色器。 为了完整性，这里给出了完整的代码：

源码摘录：[`apps/06_pbr/02_lighting/main.cpp`](../../apps/06_pbr/02_lighting/main.cpp)。

```glsl
#version 330 core
in VertexData { vec3 position; vec3 normal; vec2 tex_coord; } vertex_in;
out vec4 frag_color;
uniform vec3 camera_pos;
uniform vec3 albedo;
uniform float metallic;
uniform float roughness;
uniform float ao;
uniform int textured;
uniform int normal_mapping;
uniform int display_mode;
uniform int ambient_mode;
uniform int emissive;
uniform sampler2D albedo_map;
uniform sampler2D normal_map;
uniform sampler2D metallic_map;
uniform sampler2D roughness_map;
uniform sampler2D ao_map;
uniform vec3 light_positions[4];
uniform vec3 light_colors[4];
const float pi = 3.141592653589793;

// GLSL: 参数 r 是感知粗糙度；GGX 的 alpha=r²，公式中的 alpha²=r⁴。
float distribution_ggx(vec3 n, vec3 h, float r) {
    float alpha = r * r;
    float alpha2 = alpha * alpha;
    // GLSL: r 至少为 0.05。保留法向入射处的窄峰，避免两个接近 1 的量相减。
    float nh = clamp(dot(n, h), 0.0, 1.0);
    float nh2 = nh * nh;
    float denominator = (1.0 - nh2) + nh2 * alpha2;
    return alpha2 / (pi * denominator * denominator);
}
float geometry_schlick_ggx(float nx, float k) {
    return nx / max(nx * (1.0 - k) + k, 0.000001);
}
float geometry_smith(vec3 n, vec3 v, vec3 l, float r) {
    float k = (r + 1.0) * (r + 1.0) / 8.0;
    return geometry_schlick_ggx(max(dot(n, v), 0.0), k) *
           geometry_schlick_ggx(max(dot(n, l), 0.0), k);
}
vec3 fresnel_schlick(float cos_theta, vec3 f0) {
    return f0 + (1.0 - f0) * pow(clamp(1.0 - cos_theta, 0.0, 1.0), 5.0);
}
vec3 material_normal() {
    vec3 n = normalize(vertex_in.normal);
    if (textured == 0 || normal_mapping == 0) return n;
    vec3 q1 = dFdx(vertex_in.position);
    vec3 q2 = dFdy(vertex_in.position);
    vec2 st1 = dFdx(vertex_in.tex_coord);
    vec2 st2 = dFdy(vertex_in.tex_coord);
    // GLSL: 在依赖片段数据的退化判断之前完成需要隐式导数的采样。
    vec3 sampled = texture(normal_map, vertex_in.tex_coord).xyz * 2.0 - 1.0;
    float determinant = st1.x * st2.y - st1.y * st2.x;
    // GLSL: 放大时两个 UV 导数一起变小，用较长导数的长度平方衡量相对退化程度。
    float uv_scale_squared = max(dot(st1, st1), dot(st2, st2));
    if (abs(determinant) <= 1e-7 * uv_scale_squared) return n;
    vec3 tangent = (q1 * st2.y - q2 * st1.y) / determinant;
    vec3 bitangent = (-q1 * st2.x + q2 * st1.x) / determinant;
    tangent -= n * dot(n, tangent);
    if (dot(tangent, tangent) < 0.0000001) return n;
    tangent = normalize(tangent);
    float sign_uv = dot(cross(n, tangent), bitangent) < 0.0 ? -1.0 : 1.0;
    bitangent = sign_uv * cross(n, tangent);
    return normalize(mat3(tangent, bitangent, n) * sampled);
}

void main() {
    vec3 base_color = textured != 0 ? texture(albedo_map, vertex_in.tex_coord).rgb : albedo;
    float metal = textured != 0 ? texture(metallic_map, vertex_in.tex_coord).r : metallic;
    float r = clamp(textured != 0 ? texture(roughness_map, vertex_in.tex_coord).r : roughness, 0.05, 1.0);
    float occlusion = textured != 0 ? texture(ao_map, vertex_in.tex_coord).r : ao;
    vec3 n = material_normal();
    vec3 v = normalize(camera_pos - vertex_in.position);
    vec3 f0 = mix(vec3(0.04), base_color, metal);
    vec3 outgoing = vec3(0.0);
    for (int index = 0; index < 4; ++index) {
        vec3 delta = light_positions[index] - vertex_in.position;
        float distance2 = max(dot(delta, delta), 0.0001);
        vec3 l = delta * inversesqrt(distance2);
        float nl = max(dot(n, l), 0.0);
        float nv = max(dot(n, v), 0.0);
        if (nl <= 0.0 || nv <= 0.0 || dot(v + l, v + l) < 0.000001) continue;
        vec3 h = normalize(v + l);
        vec3 incident = light_colors[index] / distance2;
        vec3 f = fresnel_schlick(max(dot(h, v), 0.0), f0);
        float d = distribution_ggx(n, h, r);
        float g = geometry_smith(n, v, l, r);
        vec3 specular = d * g * f / max(4.0 * nv * nl, 0.0001);
        vec3 kd = (1.0 - f) * (1.0 - metal);
        outgoing += (kd * base_color / pi + specular) * incident * nl;
    }
    vec3 ambient = ambient_mode != 0 ? 0.03 * base_color * occlusion : vec3(0.0);
    vec3 color = emissive != 0 ? albedo : ambient + outgoing;
    if (display_mode == 1) {
        // GLSL: 故意省略色调映射和输出编码，作为错误对照。
        frag_color = vec4(color, 1.0);
    } else {
        color = color / (color + vec3(1.0));
        frag_color = vec4(pow(max(color, vec3(0.0)), vec3(1.0 / 2.2)), 1.0);
    }
}
```

希望经过上一个教程的[理论知识](01_theory.md)以及学习过关于渲染方程的一些知识后，这个着色器看起来不会太可怕。如果我们采用这个着色器，加上4个点光源和一些球体，同时令这些球体的金属性(metallic)和粗糙度(roughness)沿垂直和水平方向分别变化，我们会得到这样的结果：

![](../img/06/02/lighting_result.png)

从下往上球体的金属度从 0.0 变到 1.0，从左到右球体的粗糙度从光滑端变到 1.0。你可以看到仅仅改变这两个值，显示的效果就会发生巨大的改变！

本例第 1、2 页用下面的 `draw_grid` 绘制球阵列。每行 7 个球，两个端点之间只有 6 个间隔，因而用 `count - 1` 作除数。最左列将粗糙度从 0 提高到 0.05，避免把理想镜面代进普通的 GGX 公式。

```cpp
/** @brief 横向覆盖粗糙度两端，纵向由底到顶覆盖非金属至金属。 */
void draw_grid(const shader_program& program, const mesh& sphere) {
    constexpr int count{7};
    for (int row{0}; row < count; ++row) {
        set_float(program, "metallic", static_cast<float>(row) / static_cast<float>(count - 1));
        for (int column{0}; column < count; ++column) {
            set_float(program, "roughness",
                      std::clamp(static_cast<float>(column) / static_cast<float>(count - 1), 0.05F,
                                 1.0F));
            draw_object(program, sphere,
                        model_matrix({static_cast<float>(column - 3) * 2.5F,
                                      static_cast<float>(row - 3) * 2.5F, 0.0F},
                                     {1.0F, 1.0F, 1.0F}));
        }
    }
}
```

第 2 页两侧都已做色调映射和输出编码。比较背光区域，右侧的常量环境项让球的暗部更容易辨认。右侧与第 1 页右侧的设置完全相同。

![本仓库第 2 页实测，左侧只有直接光，右侧加入常量环境项](../img/06/02/local_ambient.png)

若想单独看清金属度的作用，按空格切到第 3 页。粗糙度都为 0.35，左边的非金属球有红色漫反射和近白色高光。右边的金属球没有漫反射，红色主要集中在四处反光上。

![本仓库第 3 页实测，左侧非金属，右侧金属](../img/06/02/local_metallic.png)

再按一次空格。第 4 页固定金属度为 1，只把粗糙度从左边的 0.20 提高到右边的 0.65。对照上一节的微平面示意图，找一找四盏灯的反光，看看高光的范围和峰值发生了什么变化。

![本仓库第 4 页实测，左侧光滑金属，右侧较粗糙的金属](../img/06/02/local_roughness.png)

你可以在[这里](https://learnopengl.com/code_viewer_gh.php?code=src/6.pbr/1.1.lighting/lighting.cpp)找到整个demo的完整代码。

## 带贴图的 PBR

让我们的系统接受纹理作为参数，可以给我们更多自定义物体材质的空间。我们把前面固定的材质参数换成每个纹素都可以不同的值。第 5 页使用 `load_material` 载入锈铁的五张贴图，`bind_material` 把它们按顺序绑定到纹理单元 0–4，对应片段着色器开头的五个采样器。

源码摘录：[`apps/06_pbr/02_lighting/main.cpp`](../../apps/06_pbr/02_lighting/main.cpp)。

```cpp
/** @brief 仅反照率使用硬件 sRGB 解码；其余四张均为线性数据。 */
material_maps load_material(gpu_resources& resources, const char* name) {
    constexpr std::array<const char*, 5> files{"albedo.png", "normal.png", "metallic.png",
                                               "roughness.png", "ao.png"};
    material_maps result{};
    for (std::size_t index{0U}; index < files.size(); ++index) {
        const auto path{asset_path("textures/pbr") / name / files[index]};
        result.textures[index] = load_texture(resources, path, index == 0U);
    }
    return result;
}
```

```cpp
void bind_material(const material_maps& material) {
    for (std::size_t index{0U}; index < material.textures.size(); ++index) {
        bind_texture(static_cast<int>(index), material.textures[index]);
    }
}
```

法线贴图中的法线在切线空间里。这里用位置和纹理坐标的屏幕空间导数求出切线和副切线，将采样到的法线从 [0, 1] 还原到 [−1, 1]，再变换到世界空间。若纹理坐标退化或者切线过短，就沿用插值后归一化的几何法线。

**放大纹理时，怎样区分正常的缩放和退化的 UV？** [`dFdx` 和 `dFdy`](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf) 给出纹理坐标随窗口坐标的变化率。放大球面后，一个像素覆盖的纹理范围变小。若两个导数都缩为原来的 $k$ 倍，它们张成的平行四边形面积就缩为原来的 $k^2$ 倍。即使两个方向仍然垂直，面积也可能小于固定阈值。

这里把面积与较长导数的长度平方比较。两者随缩放乘上相同的因子，判定结果就能保持一致。两个导数都为零时，`<=` 也能在除法前拦住这个片段。`1e-7` 是本例的经验阈值，两个方向接近平行或长度相差悬殊时都会触发回退。只有判断大小时才取绝对值，求切线和副切线时仍用带符号的行列式。

源码摘录：[`apps/06_pbr/02_lighting/main.cpp`](../../apps/06_pbr/02_lighting/main.cpp)。

```glsl
vec3 material_normal() {
    vec3 n = normalize(vertex_in.normal);
    if (textured == 0 || normal_mapping == 0) return n;
    vec3 q1 = dFdx(vertex_in.position);
    vec3 q2 = dFdy(vertex_in.position);
    vec2 st1 = dFdx(vertex_in.tex_coord);
    vec2 st2 = dFdy(vertex_in.tex_coord);
    // GLSL: 在依赖片段数据的退化判断之前完成需要隐式导数的采样。
    vec3 sampled = texture(normal_map, vertex_in.tex_coord).xyz * 2.0 - 1.0;
    float determinant = st1.x * st2.y - st1.y * st2.x;
    // GLSL: 放大时两个 UV 导数一起变小，用较长导数的长度平方衡量相对退化程度。
    float uv_scale_squared = max(dot(st1, st1), dot(st2, st2));
    if (abs(determinant) <= 1e-7 * uv_scale_squared) return n;
    vec3 tangent = (q1 * st2.y - q2 * st1.y) / determinant;
    vec3 bitangent = (-q1 * st2.x + q2 * st1.x) / determinant;
    tangent -= n * dot(n, tangent);
    if (dot(tangent, tangent) < 0.0000001) return n;
    tangent = normalize(tangent);
    float sign_uv = dot(cross(n, tangent), bitangent) < 0.0 ? -1.0 : 1.0;
    bitangent = sign_uv * cross(n, tangent);
    return normalize(mat3(tangent, bitangent, n) * sampled);
}
```

注意 `texture` 的位置。开头两个开关是 uniform，同一次绘制中所有片段的选择一致。后面的退化判断却可能因片段而异，因此需要隐式导数的采样放在这些判断之前。最后，我们用纹理坐标取出其余参数，接下来的光照计算仍然使用同一套公式。

源码摘录：[`apps/06_pbr/02_lighting/main.cpp`](../../apps/06_pbr/02_lighting/main.cpp)。

```glsl
    vec3 base_color = textured != 0 ? texture(albedo_map, vertex_in.tex_coord).rgb : albedo;
    float metal = textured != 0 ? texture(metallic_map, vertex_in.tex_coord).r : metallic;
    float r = clamp(textured != 0 ? texture(roughness_map, vertex_in.tex_coord).r : roughness, 0.05, 1.0);
    float occlusion = textured != 0 ? texture(ao_map, vertex_in.tex_coord).r : ao;
```

不过需要注意的是，一般来说反照率（Albedo）纹理在美术人员创建的时候就已经在 sRGB 空间了，因此我们需要在光照计算之前先把它转换到线性空间。本例使用 `GL_SRGB8_ALPHA8`，采样时 RGB 已自动解码，不必再做一次 `pow`。法线、金属度、粗糙度和环境光遮蔽（AO）贴图在这里都存储数值数据，使用 `GL_RGBA8`，不做 sRGB 解码。

> **进阶（颜色与数据）：** **sRGB 解码由纹理内部格式决定，不由文件扩展名决定。** 同为 PNG 的反照率和粗糙度可以分别承担颜色与数值数据的角色，不能按“所有 PNG 都要 Gamma”处理。采样器从 sRGB 内部格式解码 RGB，但不会替应用识别材质语义；选择格式前必须知道各通道代表什么。若资产将 AO、粗糙度与金属度打包进一张图，该图应保持线性数据格式。

只是把之前的球体的材质性质换成纹理属性，就在视觉上有巨大的提升：

![](../img/06/02/lighting_textured.png)

你可以在[这里](https://learnopengl.com/code_viewer_gh.php?code=src/6.pbr/1.2.lighting_textured/lighting_textured.cpp)找到纹理贴图示例的全部代码，以及我用的[纹理](http://freepbr.com/materials/rusted-iron-pbr-metal-material-alt/)。如果材质包中缺少 AO 贴图，可以补一张全白的贴图，表示无遮挡。本仓库的 `rusted_iron` 已包含 `ao.png`。注意金属表面在场景中看起来有点黑，因为我们忽略了它们的漫反射。等考虑了环境镜面光照，它们看起来就会更自然。

第 5 页两侧使用相同的锈铁材质。左侧保留几何法线，右侧启用法线贴图。观察反光在锈斑边缘如何破碎，再看看球的外轮廓，法线贴图并没有挪动球面上的顶点。

![本仓库第 5 页实测，左侧几何法线，右侧启用锈铁法线贴图](../img/06/02/local_normal.png)

按 R 复位，保持观察方向不变，向前滚动滚轮放大球面。对照下图右上方的锈斑，同一片亮斑在右侧分散成细小的反光点。再按 R 就能回到上图的视野。

![本仓库第 5 页近景，10° 视野下左侧使用几何法线，右侧保留锈铁法线细节](../img/06/02/local_normal_close.png)

相比起在网上找到的其他PBR渲染结果来说，尽管在视觉上不算是非常震撼，因为我们还没考虑到[基于图像的光照(IBL)](03_diffuse_irradiance.md)，但我们现在也算是有了一个基于物理的渲染器了。你会发现你的光照看起来更加真实了。

## 本仓库示例

源码：[`apps/06_pbr/02_lighting/main.cpp`](../../apps/06_pbr/02_lighting/main.cpp)，目标 `06_pbr__02_lighting`。直接启动进入第 1 页，空格循环翻页，标题栏按左右顺序列出对照条件。WASD 移动，鼠标转向，滚轮调整视野，R 恢复相机和视野并保留当前页，Esc 退出。

| 页 | 左侧 | 右侧 |
| --- | --- | --- |
| 1 · 输出 | 直接写出线性值 | Reinhard 和近似 Gamma 编码 |
| 2 · 环境光 | 仅四盏点光源 | 再加常量环境项 |
| 3 · 金属度 | 0 | 1 |
| 4 · 粗糙度 | 0.20 | 0.65 |
| 5 · 锈铁 | 几何法线 | 法线贴图 |

两个正方形视口共用相机，调整窗口大小时多余区域留空。四盏灯的标记球位于阵列前方，初始视野里看不到它们。按住 S 后退，或用滚轮扩大视野，就能看到它们的位置。

```powershell
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug --target 06_pbr__02_lighting
.\build\mingw-gcc-debug\apps\06_pbr\02_lighting\06_pbr__02_lighting.exe
```

依赖尚未安装时先按[构建指南](../build.md)执行 Conan；资源路径基于编译期资源根。

## 本章整体回顾

直接光把反射积分化为解析灯光求和，五张材质贴图分别提供线性颜色或数值数据，最后统一完成显示变换。下一篇以 HDR 环境替代任意常量环境项。

图片、资源和逐项验证边界见[覆盖清单](coverage.md)、[图片记录](../img/06/README.md)及[运行资源来源](../../assets/chapter06_resources.md)。

技术核校：[英文原文](https://learnopengl.com/PBR/Lighting)、[OpenGL 3.3 Core 规范](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)、[GLSL 3.30 规范](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)、[PBRT 微表面理论](https://pbr-book.org/4ed/Reflection_Models/Roughness_Using_Microfacet_Theory)、[PBRT 积分与重要性采样](https://pbr-book.org/4ed/Monte_Carlo_Integration/Improving_Efficiency)、[PBRT 点光源](https://www.pbr-book.org/4ed/Light_Sources/Point_Lights)。

下一节：[漫反射辐照度](03_diffuse_irradiance.md)
