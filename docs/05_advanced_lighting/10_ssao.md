# SSAO

| 项目 | 信息 |
| --- | --- |
| 原文 | [SSAO](https://learnopengl.com/Advanced-Lighting/SSAO) |
| 作者 | Joey de Vries |
| 翻译 | Krasjet |
| 校对 | 未校对 |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/05%20Advanced%20Lighting/09%20SSAO/) |
| 本仓库示例 | [main.cpp](../../apps/05_advanced_lighting/10_ssao/main.cpp) |

> **译注**　中文站提示本节暂未完全重写，建议对照[英文原文](https://learnopengl.com/Advanced-Lighting/SSAO)阅读。

我们已经在前面的基础教程中简单介绍过**环境光照**（Ambient Lighting）。当时我们给场景的总体光照加上了一个固定的环境光分量，用它来近似那些没有被光源直接照亮的地方所接收到的间接光。但在现实中，间接光照的强度也会随着位置而变化。

站起来看一看你房间的拐角或者是褶皱，是不是这些地方会看起来有一点暗？周围的几何体挡住了来自许多方向的环境光。我们可以通过估计这种遮挡，让褶皱、孔洞和相互靠近的表面变暗。这种方法叫做**环境光遮蔽**（Ambient Occlusion）。

下面这幅图展示了在使用和不使用 SSAO 时场景的不同。特别注意对比褶皱部分。

![上游教学图：ssao_example.png](../img/05/10/ssao_example.png)

**SSAO 会根据周围的深度信息，为每个片段估算一个遮蔽因子。** 这个因子之后会被用来减弱片段的环境光照分量。我们在片段周围选取一些样本，将它们投影回屏幕，再检查这些位置记录的表面是否挡在样本前面。

> **补充（屏幕空间的限制）**　这个方法只能利用当前视图中记录的表面，无法直接看到屏幕外或被前方物体遮住的几何体。

最初的做法是在片段周围的一个球体内选取样本，组成一个球形采样核（Kernel）。观察下面这幅图。落入附近几何体内部的样本越多，我们估计这个片段能接收到的环境光照就越少。

![上游教学图：ssao_crysis_circle.png](../img/05/10/ssao_crysis_circle.png)

很明显，采样的数量会影响结果。样本太少，遮蔽程度就只有少数几个可能的值，很容易出现条带。给每个片段的采样核加上随机旋转会怎么样呢？看看下面的对照，原来有规律的条带被打散了，但也引入了噪声。

![上游教学图：ssao_banding_noise.jpg](../img/05/10/ssao_banding_noise.jpg)

![上游教学图：ssao_crysis.jpg](../img/05/10/ssao_crysis.jpg)

再看一看墙面。即使没有其它物体挡在前面，为什么一面平坦的墙也会变灰呢？对于一个以片段为中心的球形采样核，差不多一半的样本天然就落在表面下方。

出于这个原因，我们改用一个沿表面法线朝外的**半球**。这样，平坦表面背后的样本就不会再被当作来自周围物体的遮挡了。

![上游教学图：ssao_hemisphere.png](../img/05/10/ssao_hemisphere.png)

OpenGL 提供纹理、MRT 和片段程序，驱动执行采样，应用定义位置空间、比较符号、核分布和背景策略；GLFW 负责窗口和输入，不能替算法判断屏幕外有什么。

```mermaid
flowchart LR
    A[观察空间 G 缓冲] --> B[位置/法线/正线性深度]
    C[半球样本与4x4噪声] --> D[局部 TBN 旋转]
    B --> D
    D --> E[观察空间样本投影回屏幕]
    E --> F[邻域深度比较与距离权重]
    F --> G[原始 AO]
    G --> H[模糊]
    H --> I[只调制环境项]
    B --> I
    I --> J[直接光相加及最终输出]
```

## 样本缓冲

SSAO 需要获取几何体的信息，因为我们需要一些方式来确定一个片段的遮蔽因子。让我们先列出从生成遮蔽因子到计算最终光照所需要的数据。

- 逐片段**位置**向量
- 逐片段的**法线**向量
- 逐片段的**反照率**
- **采样核**
- 用来旋转采样核的随机向量

> **本仓库示例**　本例在上一篇延迟渲染基础上保留位置、法线与反照率/镜面数据，再添加采样核和随机旋转纹理。AO 本身主要读取位置与法线；颜色在最后照明时使用，不是邻域遮挡测试的必需输入。

![上游教学图：ssao_overview.png](../img/05/10/ssao_overview.png)

> **原前置提示：** 先理解几何遍和铺屏光照的分工。本篇改在观察空间计算：位置和法线都包含 view 变换，点光位置也由 CPU 乘 view；不能让灯仍处于世界空间。

位置附件用 RGBA16F，RGB 保存观察位置，A 保存正线性深度 $s=-z_{eye}$，背景清为 0。对于常规投影，若只有窗口深度 d，也可恢复

$$s=\frac{2nf}{f+n-(2d-1)(f-n)}.$$

本例已有观察位置，直接取 -Z 得到同一量，无须从 gl_FragCoord.z 再解一次。保存的正距离可以超过 1，必须使用浮点格式或另行归一化。与上一篇世界位置 A=1 的布局相比，这是有意的布局变更。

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
    vertex_out.position = (view * world).xyz;
    vertex_out.normal = transpose(inverse(mat3(view * model))) * a_normal;
    vertex_out.tex_coord = a_tex_coord;
    gl_Position = projection * view * world;
}
```

```glsl
#version 330 core
in VertexData { vec3 position; vec3 normal; vec2 tex_coord; } vertex_in;
layout(location=0) out vec4 g_position;
layout(location=1) out vec4 g_normal;
layout(location=2) out vec4 g_albedo_spec;
uniform sampler2D diffuse_texture;
uniform sampler2D specular_texture;
void main() {
    g_position = vec4(vertex_in.position,-vertex_in.position.z);
    g_normal = vec4(normalize(vertex_in.normal),1.0);
    g_albedo_spec = vec4(texture(diffuse_texture,vertex_in.tex_coord).rgb,
                         texture(specular_texture,vertex_in.tex_coord).r);
}
```

位置纹理使用钳到边缘防止周期重复；AO 阶段仍显式排除投影出屏幕的样本，而不是把边缘像素当作已知的屏外几何。所有附件随实际窗口像素数变化。

> **保留扩展提示：** 可由深度与逆投影重建位置，省掉大尺寸位置附件，但增加重建计算，也要正确处理投影约定、深度范围和背景。当前程序保留完整位置，便于逐项观察，不宣称已经采用该优化。

## 法向半球

我们需要沿着表面法线方向生成大量的样本。就像我们在这篇教程开始时介绍的那样，我们希望这些样本分布在一个半球内。由于为每个表面法线方向都生成一套采样核非常困难，也不切实际，我们将在[切线空间](05_normal_mapping.md)（Tangent Space）内生成采样核，法向量指向正 z 方向。

这样一来，不论屏幕上某个片段的法线指向哪个方向，我们都只需要把同一组样本旋转到这个方向上就行了。

![上游教学图：ssao_hemisphere.png](../img/05/10/ssao_hemisphere.png)

本例使用固定随机种子生成 64 个样本。方向由均匀的 Z∈[0,1] 和方位角构造，再乘随机半径；随后根据样本序号施加 $\operatorname{lerp}(0.1,1,t^2)$，让较多样本集中在靠近中心的位置。方向与径向分布是两回事，不能把这种加权核称为整体积均匀分布。

```cpp
    std::mt19937 generator{42U};
    std::uniform_real_distribution<float> random{0.0F, 1.0F};
    std::array<glm::vec3, 64> kernel{};
    for (std::size_t index{0U}; index < kernel.size(); ++index) {
        const float z{random(generator)};
        const float angle{random(generator) * 2.0F * std::numbers::pi_v<float>};
        const float radial{std::sqrt(std::max(0.0F, 1.0F - z * z))};
        glm::vec3 sample{radial * std::cos(angle), radial * std::sin(angle), z};
        sample *= random(generator);
        const float fraction{static_cast<float>(index) / static_cast<float>(kernel.size())};
        sample *= std::lerp(0.1F, 1.0F, fraction * fraction);
        kernel[index] = sample;
    }
```

这里 $\operatorname{lerp}(a,b,t)=a+t(b-a)$。平方 t 让靠前的样本维持较小缩放，再逐渐扩展；这是强调局部接触遮蔽的经验分布，而不是对真实照明积分的无偏估计。

![上游教学图：ssao_kernel_weight.png](../img/05/10/ssao_kernel_weight.png)

## 随机核心转动

通过给采样核引入一些随机性，我们可以用较少的样本取得不错的结果。我们可以为屏幕上的每个片段创建一个随机旋转向量，但这会占用不少存储空间。所以，更好的方法是创建一个小的随机旋转向量纹理平铺在屏幕上。

> **本仓库示例**　固定核在相邻像素上会重复相同的相对方向，因此用一张很小的噪声图改变切线朝向。4×4 纹理保存 XY 平面上的单位方向，Z=0，采用最近过滤与重复环绕；它是方向数据，不采用 sRGB 格式。

```cpp
GLuint make_noise_texture(gpu_resources& resources, std::mt19937& generator) {
    std::uniform_real_distribution<float> random{0.0F, 1.0F};
    std::array<glm::vec3, 16> noise{};
    for (glm::vec3& direction : noise) {
        const float angle{random(generator) * 2.0F * std::numbers::pi_v<float>};
        direction = {std::cos(angle), std::sin(angle), 0.0F};
    }
    static_assert(sizeof(glm::vec3) == 3U * sizeof(float));
    GLuint texture{0U};
    glGenTextures(1, &texture);
    resources.textures.push_back(texture);
    bind_texture(0, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB16F, 4, 4, 0, GL_RGB, GL_FLOAT, noise.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    return texture;
}
```

噪声 UV 乘以 `textureSize(g_position,0)/4`，使一个噪声周期在窗口中覆盖约 4×4 像素。分辨率不能永远写死为 800×600，否则缩放后图案尺度改变。这个噪声向量只是构造局部基的辅助方向，不是材质的真实切线，也不要求模型提供 UV 切线属性。

## SSAO 着色器

新建 R16F 颜色目标保存单通道 AO；值 1 表示不衰减环境项，0 表示完全衰减。它是颜色附件中的灰度参数，不是拿默认帧缓冲的深度附件来写 AO。

首先我们从 G 缓冲中取出当前片段在观察空间中的位置和法线，然后从噪声纹理中取出一个随机向量。还记得法线贴图教程最后用到的格拉姆–施密特正交化（Gram–Schmidt Process）吗？我们可以从随机向量中减去它在法线方向上的投影，得到一个垂直于法线的向量。将它归一化，就得到了切线。再用法线和切线做叉乘，得到副切线。

> **补充（构造局部坐标系）**　先读取当前观察位置与法线，对噪声向量做 Gram-Schmidt：$T=\operatorname{normalize}(R-N\operatorname{dot}(R,N))$，$B=N\times T$，构造 `mat3(T,B,N)`。当辅助向量近似平行于法线时要选备用方向，不能归一化零向量。

将第 i 个局部样本变为 $P_i=P+TBN\,k_i\,radius$，再乘 projection 得到裁剪位置。除 W 后把 XY 从 NDC 映射到 [0,1]，用于读取相机在该屏幕位置记录的最近几何。

```glsl
#version 330 core
in vec2 tex_coord;
out float occlusion_factor;
uniform sampler2D g_position;
uniform sampler2D g_normal;
uniform sampler2D noise_texture;
uniform vec3 samples[64];
uniform mat4 projection;
uniform float radius;
uniform float bias;
void main() {
    vec4 position_data = texture(g_position,tex_coord);
    if (position_data.a <= 0.0) { occlusion_factor = 1.0; return; }
    vec3 position = position_data.xyz;
    vec3 normal = normalize(texture(g_normal,tex_coord).xyz);
    vec2 noise_scale = vec2(textureSize(g_position,0)) / 4.0;
    vec3 random_vector = texture(noise_texture,tex_coord * noise_scale).xyz;
    vec3 tangent = random_vector - normal * dot(random_vector,normal);
    if (dot(tangent,tangent) < 0.000001)
        tangent = cross(normal,abs(normal.z) < 0.9 ? vec3(0,0,1) : vec3(0,1,0));
    tangent = normalize(tangent);
    mat3 tbn = mat3(tangent,cross(normal,tangent),normal);
    float occluded = 0.0;
    for (int i=0; i<64; ++i) {
        vec3 sample_position = position + tbn * samples[i] * radius;
        vec4 clip = projection * vec4(sample_position,1.0);
        if (clip.w <= 0.0) continue;
        vec2 uv = clip.xy / clip.w * 0.5 + 0.5;
        if (any(lessThan(uv,vec2(0.0))) || any(greaterThan(uv,vec2(1.0)))) continue;
        vec4 sampled = texture(g_position,uv);
        if (sampled.a <= 0.0) continue;
        float sample_depth = sampled.z;
        float range_weight = smoothstep(0.0,1.0,radius / max(abs(position.z-sample_depth),0.0001));
        occluded += (sample_depth >= sample_position.z + bias ? 1.0 : 0.0) * range_weight;
    }
    occlusion_factor = 1.0 - occluded / 64.0;
}
```

这里保留负的观察空间 Z 做比较：离相机近的 Z 较大；若记录的 `sample_depth >= sample_position.z + bias`，表示可见表面挡在假想样本点前面。底本旧版用正线性深度时就需要相应改变符号，不能只把读取通道从 Z 换成 A 而照抄比较方向。本例 A 的正距离用来标记有效性和诊断显示，Z 用于统一的观察空间比较。

radius=0.75、bias=0.025 都按本场景世界尺度解释。核旋转只有方向作用，视图变换是刚体变换，因此观察空间距离与场景单位一致。偏移防止表面误判自身，但过大也会丢失真实接触遮蔽。

仅仅比较深度就够了吗？想象一下，我们正在为靠近一个箱子边缘的片段计算遮蔽。一些样本投影到了箱子外面，查询得到的却是远处墙壁的深度。两个在屏幕上相邻的点，在观察空间中可能相隔很远。若不检查距离，物体边缘就容易出现一圈不自然的暗晕。

![上游教学图：ssao_range_check.png](../img/05/10/ssao_range_check.png)

本例对深度差加入 $w=\operatorname{smoothstep}(0,1,radius/|z-z_s|)$ 的权重，并保护近零分母。差值小时权重接近 1，差值大时逐渐减小。这个公式是软衰减，不是“超过 radius 一律为零”的硬裁剪。

![上游教学图：ssao_smoothstep.png](../img/05/10/ssao_smoothstep.png)

把加权遮挡累加后除以 64，再用 1 减去得到环境可见性。W≤0、投影在屏幕外或采到背景时，本例不增加遮挡，仍以 64 归一化；这让屏幕边缘趋向少遮挡，承认缺少信息，而不是伪造屏外表面。

模式 2 显示原始 AO。它能表现接触与墙角，也会有周期噪声和欠采样图案。

![上游教学图：ssao_without_blur.png](../img/05/10/ssao_without_blur.png)

## 环境遮蔽模糊

用另一个 R16F 目标保存平滑结果，避免在同一张 AO 图上读写反馈。原噪声图周期是 4×4，本例用 4×4 共 16 次邻域均值降低可见噪声；采样偏移通过当前纹理实际尺寸求得。

```glsl
#version 330 core
in vec2 tex_coord;
out float occlusion_factor;
uniform sampler2D image;
void main() {
    vec2 texel_size = 1.0 / vec2(textureSize(image,0));
    float sum = 0.0;
    for (int x=-2; x<2; ++x) for (int y=-2; y<2; ++y)
        sum += texture(image,tex_coord+vec2(x,y) * texel_size).r;
    occlusion_factor = sum / 16.0;
}
```

![上游教学图：ssao.png](../img/05/10/ssao.png)

普通均值会把几何边缘两侧也混在一起，不能保证只消除噪声而不损失细节。更高级的双边过滤可参考深度与法线保护边界，但本例保持原教程的基本模糊算法，模式 3 单独显示其结果。

## 应用环境遮蔽

照明阶段从观察空间 G 缓冲中读取数据，视线为 `normalize(-position)`，光源也已在观察空间。只把环境项乘以 AO，然后加上直接漫反射与镜面项；若把整个颜色乘 AO，会连直接光也不合理地压暗。

```glsl
#version 330 core
in vec2 tex_coord;
out vec4 frag_color;
uniform sampler2D g_position;
uniform sampler2D g_normal;
uniform sampler2D g_albedo_spec;
uniform sampler2D raw_ao;
uniform sampler2D blurred_ao;
uniform vec3 light_pos;
uniform int mode;
void main() {
    vec4 position_data = texture(g_position,tex_coord);
    if (mode == 2 || mode == 3) {
        float value = mode == 2 ? texture(raw_ao,tex_coord).r : texture(blurred_ao,tex_coord).r;
        frag_color = vec4(vec3(value),1.0);
        return;
    }
    if (position_data.a <= 0.0) { frag_color = vec4(0.015,0.02,0.03,1.0); return; }
    vec3 position = position_data.xyz;
    vec3 normal = normalize(texture(g_normal,tex_coord).xyz);
    if (mode == 4) { frag_color = vec4(vec3(position_data.a/15.0),1.0); return; }
    if (mode == 5) { frag_color = vec4(normal*0.5+0.5,1.0); return; }
    vec4 material = texture(g_albedo_spec,tex_coord);
    float ao = mode == 1 ? 1.0 : texture(blurred_ao,tex_coord).r;
    if (mode == 6) ao = pow(ao,2.0);
    vec3 ambient = 0.35 * material.rgb * ao;
    vec3 delta = light_pos-position;
    vec3 light_dir = normalize(delta);
    vec3 view_dir = normalize(-position);
    float diffuse = max(dot(normal,light_dir),0.0);
    float specular = diffuse > 0.0 ? pow(max(dot(normal,normalize(light_dir+view_dir)),0.0),32.0) : 0.0;
    vec3 direct = (material.rgb * diffuse + vec3(material.a * specular)) * vec3(2.0,2.0,3.0) /
        max(dot(delta,delta),0.1);
    vec3 mapped = vec3(1.0)-exp(-(ambient+direct));
    frag_color = vec4(pow(mapped,vec3(1.0/2.2)),1.0);
}
```

模式 0 应用模糊 AO，模式 1 关闭 AO，其余照明条件不变。模式 4 显示正线性深度，模式 5 显示观察空间法线，帮助区分几何错误与 AO 参数错误。

![上游教学图：ssao_final.png](../img/05/10/ssao_final.png)

上游使用复杂模型，本仓库实际导入木箱模型，置于有地板与两面墙的场景中。几何、核采样、模糊与最终照明四个阶段都已执行，不以一张预先画好的暗纹理代替 AO。

核大小、半径、噪声周期、偏移与最终强度都影响结果，没有适合任意尺度场景的一组常数。当前核和循环均为 64；修改核数量时必须同步数组、上传数量、循环与归一化，不能只改一个 CPU 数字。增大半径会考虑更远的几何，也可能增加边缘伪影。

原文还提到用幂控制强度：对 0–1 的可见性做 $AO^p$，p>1 通常更暗。模式 6 实际采用平方，便于比较这种艺术控制；它不是更精确的遮挡估计。更少样本可能更快，增加模糊也可能遮盖部分噪声，但都需要对目标场景观察与测量。

> **常见误解：** SSAO 不能看到相机后方、屏幕外或被前层表面盖住的全部几何。相机移动时遮蔽变化不一定是灯光在变，可能只是算法获得或失去了屏幕空间信息。

> **进阶（屏幕空间边界）：** **AO 结果应被看作局部估计，而不是完整的环境照明。** 有限视图和单层深度会在物体边缘、薄表面与远近突变处产生缺失或假遮挡。先检查有效像素、投影出界和深度符号，再调整半径与模糊；仅加深颜色可能让伪影更明显。若引入时间滤波，还需处理相机与物体运动造成的历史失效，不能简单把上一帧 AO 无条件平均进来。

## 附加资源

- [John Chapman](http://john-chapman-graphics.blogspot.com/)
- [SSAO教程](http://john-chapman-graphics.blogspot.com/2013/01/ssao-tutorial.html)
- [延迟着色法](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/05%20Advanced%20Lighting/08%20Deferred%20Shading.md)
- [博客](https://mynameismjp.wordpress.com/2010/09/05/position-from-depth-3/)
- [切线空间](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/05%20Advanced%20Lighting/04%20Normal%20Mapping.md)
- [这里](http://learnopengl.com/code_viewer.php?code=advanced-lighting/ssao)
- [顶点](http://learnopengl.com/code_viewer.php?code=advanced-lighting/ssao_geometry&type=vertex)
- [片段](http://learnopengl.com/code_viewer.php?code=advanced-lighting/ssao_geometry&type=fragment)
- [顶点](http://learnopengl.com/code_viewer.php?code=advanced-lighting/ssao&type=vertex)
- [片段](http://learnopengl.com/code_viewer.php?code=advanced-lighting/ssao&type=fragment)
- [片段](http://learnopengl.com/code_viewer.php?code=advanced-lighting/ssao_blur&type=fragment)
- [片段](http://learnopengl.com/code_viewer.php?code=advanced-lighting/ssao_lighting&type=fragment)
- [SSAO教程](http://john-chapman-graphics.blogspot.nl/2013/01/ssao-tutorial.html)
- [了解你的SSAO效果](https://mtnphil.wordpress.com/2013/06/26/know-your-ssao-artifacts/)
- [深度值重构SSAO](http://ogldev.atspace.co.uk/www/tutorial46/tutorial46.html)

## 本仓库示例

源码：[main.cpp](../../apps/05_advanced_lighting/10_ssao/main.cpp)，目标 `05_advanced_lighting__10_ssao`。helper 保留在各文件匿名命名空间，不依赖共享源码；GLSL 为内嵌字符串。必需 uniform 在初始化时检查并缓存，资源由上下文有效期内的 RAII 守卫释放。

```powershell
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug --target 05_advanced_lighting__10_ssao
.\build\mingw-gcc-debug\apps\05_advanced_lighting\10_ssao\05_advanced_lighting__10_ssao.exe
```

依赖安装与其他 preset 见[构建指南](../build.md)。Esc 退出，WASD 移动，鼠标转向，滚轮调整 FOV，空格依次切换以下模式，从模式 0 开始。

| 模式 | 可观察内容 |
| --- | --- |
| 0 | 模糊 AO 只调制环境项 |
| 1 | 关闭 AO |
| 2 | 原始 AO |
| 3 | 模糊 AO |
| 4 | 正线性观察深度 |
| 5 | 观察空间法线 |
| 6 | 平方 AO 可见性，强化遮蔽 |

![本仓库模式 0 实测截图](../img/05/10/10_ssao.png)

## 本章整体回顾

观察空间几何、半球核、随机旋转、邻域比较和模糊共同产生 AO，只调制环境项并承认屏幕空间限制。

图片和示例资源见[图片记录](../img/05/README.md)与[资源来源](../../assets/chapter05_resources.md)。

技术核校：[英文原文](https://learnopengl.com/Advanced-Lighting/SSAO)、[OpenGL 3.3 Core 规范](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)、[GLSL 3.30 规范](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)。

下一节：[PBR：理论](../06_pbr/01_theory.md)。
