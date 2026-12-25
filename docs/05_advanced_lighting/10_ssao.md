# SSAO

| 项目 | 信息 |
| --- | --- |
| 原文 | [SSAO](https://learnopengl.com/Advanced-Lighting/SSAO) |
| 作者 | Joey de Vries |
| 翻译 | Krasjet |
| 校对 | 未校对 |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/05%20Advanced%20Lighting/09%20SSAO/) |
| 本仓库示例 | [main.cpp](../../apps/05_advanced_lighting/10_ssao/main.cpp) |

> **译注**　中文站提示本节暂未完全重写，建议对照[英文原文](https://learnopengl.com/Advanced-Lighting/SSAO)阅读。中文站也提醒，重写前报告的问题可能会延后处理。

我们已经在前面的基础教程中简单介绍过**环境光照**（Ambient Lighting）。当时我们给场景的总体光照加上了一个固定的环境光分量，用它来近似那些没有被光源直接照亮的地方所接收到的间接光。但在现实中，间接光照的强度也会随着位置而变化。

站起来看一看你房间的拐角或者是褶皱，是不是这些地方会看起来有一点暗？周围的几何体挡住了来自许多方向的环境光。我们可以通过估计这种遮挡，让褶皱、孔洞和相互靠近的表面变暗。这种方法叫做**环境光遮蔽**（Ambient Occlusion）。

下面这幅图展示了在使用和不使用 SSAO 时场景的不同。特别注意对比褶皱部分。

![上游教学图：ssao_example.png](../img/05/10/ssao_example.png)

尽管这不是一个非常明显的效果，启用 SSAO 的图像确实给我们更真实的感觉，这些小的遮蔽细节给整个场景带来了更强的深度感。

环境光遮蔽这一技术会带来很大的性能开销，因为它还需要考虑周围的几何体。我们可以从每个着色点向周围发射大量光线来确定其遮蔽量，但是这在实时运算中会很快变成大问题。2007 年，Crytek 在《孤岛危机》中使用了**屏幕空间环境光遮蔽**（Screen-Space Ambient Occlusion，SSAO）。它利用屏幕上记录的深度估计遮挡，省去了在整个场景中追踪这些光线的工作。

**SSAO 会根据周围的深度信息，为每个片段估算一个遮蔽因子。** 这个因子之后会被用来减弱片段的环境光照分量。我们在片段周围选取一些样本，将它们投影回屏幕，再检查这些位置记录的表面是否挡在样本前面。

> **补充（屏幕空间的限制）**　这个方法只能利用当前视图中记录的表面，无法直接看到屏幕外或被前方物体遮住的几何体。

最初的做法是在片段周围的一个球体内选取样本，组成一个球形采样核（Kernel）。观察下面这幅图。落入附近几何体内部的样本越多，我们估计这个片段能接收到的环境光照就越少。

![上游教学图：ssao_crysis_circle.png](../img/05/10/ssao_crysis_circle.png)

上图中那些落在几何体内部的灰色样本，投影到屏幕上时，前面已经有了一个更靠近相机的表面。它们会增加遮蔽量。注意我们比较的是这个表面和假想样本点的深度。原片段只是采样核的中心。

很明显，渲染效果的质量和精度与采样数量有直接关系。如果样本数量太低，遮蔽程度就只有少数几个可能的值，我们会得到一种叫做**条带**（Banding）的效果。如果样本数量太高，又会影响性能。我们可以通过随机旋转采样核，用较少的样本获得较好的结果。然而随机性会引入明显的噪声图案，之后还需要通过模糊来改善。下面这幅图片（[John Chapman](http://john-chapman-graphics.blogspot.com/) 的佛像）展示了条带和随机性造成的效果。

![上游教学图：ssao_banding_noise.jpg](../img/05/10/ssao_banding_noise.jpg)

你可以看到，尽管我们在低样本数的情况下得到了很明显的条带，引入随机性之后这些条带就被打散了。

Crytek 开发的 SSAO 技术会产生一种特殊的视觉风格。下面这幅图展示了《孤岛危机》的 SSAO，仔细看看墙面。

![上游教学图：ssao_crysis.jpg](../img/05/10/ssao_crysis.jpg)

再看一看墙面。即使没有其它物体挡在前面，为什么一面平坦的墙也会变灰呢？对于一个以片段为中心的球形采样核，差不多一半的样本天然就落在表面下方。

出于这个原因，我们改用一个沿表面法线朝外的**半球**。这样，平坦表面背后的样本就不会再被当作来自周围物体的遮挡了。

![上游教学图：ssao_hemisphere.png](../img/05/10/ssao_hemisphere.png)

通过在**法向半球**（Normal-oriented Hemisphere）内采样，我们就不会把表面下方的样本也算进去，从而减轻那种灰蒙蒙的感觉。这个 SSAO 教程将基于法向半球法和 John Chapman 出色的 [SSAO 教程](http://john-chapman-graphics.blogspot.com/2013/01/ssao-tutorial.html)。

![本仓库第 1 页实测，左侧关闭 SSAO，右侧开启，注意箱底和墙角](../img/05/10/10_ssao.png)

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

有了逐片段的观察空间位置，我们就可以把采样半球对准片段在观察空间中的表面法线。对于每一个核样本，我们会从纹理中读取线性深度来比较。采样核会根据旋转向量偏转，得到的遮蔽因子之后用来限制最终的环境光照分量。

> **本仓库示例**　本例在上一篇延迟渲染基础上保留位置、法线与反照率/镜面数据，再添加采样核和随机旋转纹理。AO 本身主要读取位置与法线；颜色在最后照明时使用，不是邻域遮挡测试的必需输入。

![上游教学图：ssao_overview.png](../img/05/10/ssao_overview.png)

由于 SSAO 是一种屏幕空间技巧，我们对铺屏四边形上的每个片段计算这一效果。在这个阶段，我们无法直接访问所有场景几何体。我们能做的是先把几何数据渲染到屏幕空间纹理中，之后再将它们发送给 SSAO 着色器。如果你看了前一篇教程，你会发现这和延迟渲染很相似。它们能很好地配合，因为我们已经把位置和法线向量存到了 G 缓冲中。

> **提示**　在这个教程中，我们将在一个简化的延迟渲染器上实现 SSAO。如果还不熟悉几何处理阶段与光照处理阶段，请先读一读[延迟着色法](09_deferred_shading.md)。

> **本仓库的坐标约定：** 先理解几何遍和铺屏光照的分工。本篇改在观察空间计算：位置和法线都包含 view 变换，点光位置也由 CPU 乘 view；不能让灯仍处于世界空间。

由于我们已经有了逐片段的位置与法线数据，只需要更新一下几何处理阶段的片段着色器，让它包含片段的线性深度。回忆我们在深度测试那一节学过的知识，使用标准 OpenGL 透视投影和默认深度范围时，可以从 `gl_FragCoord.z` 提取线性深度。设窗口深度为 $d$，近平面和远平面的距离分别为 $n$ 和 $f$。先用 $2d-1$ 回到 NDC，再反解投影。

$$s=\frac{2nf}{f+n-(2d-1)(f-n)}.$$

下面的代码都取自 [10_ssao/main.cpp](../../apps/05_advanced_lighting/10_ssao/main.cpp)。顶点着色器先把位置变到观察空间，法线则使用模型观察矩阵左上角 3×3 部分的逆转置。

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

有了观察空间位置，直接取 $s=-z_{eye}$ 就得到了同一个正线性深度。我们把它放到 `g_position` 的 alpha 分量中，省得再声明一个颜色附件。它表示沿观察方向的深度，不等于从相机到片段的直线距离。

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

> **提示**　通过深度值重建实际位置也是可能的，Matt Pettineo 在他的[博客](https://mynameismjp.wordpress.com/2010/09/05/position-from-depth-3/)里提到了这一技巧。这样做需要在着色器里进行一些计算，但省去了在 G 缓冲中储存完整位置的开销。为了示例简单，这里保留完整位置。

位置纹理用 `GL_RGBA16F`，RGB 保存观察空间位置，A 保存正线性深度，背景清为 0。下面是 `resize_target` 中为每个颜色附件设置纹理的部分。

```cpp
            bind_texture(0, target.colors[index]);
            glTexImage2D(GL_TEXTURE_2D, 0, formats[index], width, height, 0,
                         formats[index] == GL_R16F ? GL_RED : GL_RGBA, GL_FLOAT, nullptr);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            // OpenGL: location 与 glDrawBuffers 指定的附件槽一一对应。
            glFramebufferTexture2D(GL_FRAMEBUFFER,
                                   GL_COLOR_ATTACHMENT0 + static_cast<GLenum>(index), GL_TEXTURE_2D,
                                   target.colors[index], 0);
```

这样我们就有了一张可以用来取得每个核样本对应深度的纹理。教程中的近、远平面距离为 0.1 和 50，本例为 0.1 和 100。使用浮点格式，深度就不会被限制在 $[0,1]$。如果改用无符号归一化定点格式储存正深度，可以先除以远平面距离，读出时再乘回来。还要考虑量化误差，以及怎样另行保存有正有负的位置分量。

位置纹理使用 `GL_CLAMP_TO_EDGE` 钳到边缘防止周期重复；AO 阶段仍显式排除投影出屏幕的样本，而不是把边缘像素当作已知的屏外几何。所有附件随单侧视口尺寸变化。

第 2 页左侧将正深度除以 15 来显示，越远越白。右侧把观察空间法线映射到颜色范围。移动相机时，留意两张图怎样随视角改变。

![本仓库第 2 页实测，左侧线性深度，右侧观察空间法线](../img/05/10/ssao_inputs.png)

接下来我们需要真正的半球采样核和一些随机旋转它的方法。

## 法向半球

我们需要沿着表面法线方向生成大量的样本。就像我们在这篇教程开始时介绍的那样，我们希望这些样本分布在一个半球内。由于为每个表面法线方向都生成一套采样核非常困难，也不切实际，我们将在[切线空间](05_normal_mapping.md)（Tangent Space）内生成采样核，法向量指向正 z 方向。

这样一来，不论屏幕上某个片段的法线指向哪个方向，我们都只需要把同一组样本旋转到这个方向上就行了。

![上游教学图：ssao_hemisphere.png](../img/05/10/ssao_hemisphere.png)

假设我们有一个单位半球，我们可以生成一个有 64 个样本的采样核。先选取一个方向，再乘以随机半径。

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

在切线空间中，样本的 X 和 Y 分量可以在 −1 到 1 之间，Z 分量在 0 到 1 之间。如果 Z 也允许取 −1 到 1 的值，我们就可以向整个球面取样了。这里从均匀的 Z 和方位角算出方向，XY 平面上的投影长度为 $\sqrt{1-z^2}$。这样得到的是半球面上均匀的方向，乘上均匀随机半径之后，样本并不在半球体积内均匀分布。

我们更愿意把注意力放在靠近当前片段的遮蔽上，也就是让更多的核样本靠近原点分布。我们可以用一个加速插值函数实现它。上面循环的最后几行把样本序号除以 64 得到 $t$，再用 `std::lerp` 在 0.1 和 1.0 之间按 $t^2$ 插值。

这里 $\operatorname{lerp}(a,b,t)=a+t(b-a)$。平方 t 让靠前的样本维持较小缩放，再逐渐扩展；这是强调局部接触遮蔽的经验分布，而不是对真实照明积分的无偏估计。

![上游教学图：ssao_kernel_weight.png](../img/05/10/ssao_kernel_weight.png)

每个核样本将会被用来偏移观察空间中的片段位置，从而采样周围的几何体。我们在教程开始时看到，如果采样核的朝向没有变化，我们将需要大量的样本来获得自然的结果。

## 随机核心转动

通过给采样核引入一些随机性，我们可以用较少的样本取得不错的结果。我们可以为屏幕上的每个片段创建一个随机旋转向量，但这会占用不少存储空间。所以，更好的方法是创建一个小的随机旋转向量纹理平铺在屏幕上。

> **本仓库示例**　固定核在相邻像素上会重复相同的相对方向，因此用一张很小的噪声图改变切线朝向。4×4 纹理保存 XY 平面上的单位方向，Z=0，采用最近过滤与重复环绕；它是方向数据，不采用 sRGB 格式。

我们创建一个 4×4 的随机向量数组。把 Z 分量设为 0，在 XY 平面上选取不同的方向，再把这 16 个向量传给纹理。记得设定它的环绕方式为 `GL_REPEAT`，从而保证它能平铺在屏幕上。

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

第 3 页左侧固定参考方向，右侧使用这张纹理。按 K 换成 16 个样本，看看箱底一层一层的条带怎样变成了细小的噪点。

![本仓库第 3 页实测，64 个样本，左侧固定方向，右侧随机旋转](../img/05/10/ssao_rotation.png)

![本仓库第 3 页实测，按 K 切到 16 个样本，两侧均未模糊](../img/05/10/ssao_rotation_16.png)

现在我们有了所有的相关输入数据，接下来我们需要实现 SSAO。

## SSAO 着色器

SSAO 着色器在二维的铺屏四边形上运行，它为每个生成的片段计算遮蔽值，供最终的光照着色器使用。由于我们需要储存 SSAO 阶段的结果，还需要创建一个帧缓冲对象。

```cpp
        constexpr std::array<GLint, 3> formats{GL_RGBA16F, GL_RGBA16F, GL_RGBA8};
        constexpr std::array<GLint, 1> ao_format{GL_R16F};
        if (!resize_target(resources, g_buffer, size, size, formats, true) ||
            !resize_target(resources, raw_ao, size, size, ao_format, false) ||
            !resize_target(resources, blurred_ao, size, size, ao_format, false))
            return EXIT_FAILURE;
```

由于环境遮蔽的结果是一个灰度值，我们只需要纹理的红色分量。这里选择单通道浮点内部格式 `GL_R16F`，用 `GL_RED` 指定外部格式。存入的值表示环境可见度，1 表示环境光不受影响，0 表示完全遮蔽。

先看看完整过程。我们先把场景渲染到 G 缓冲，再用位置、法线、噪声和采样核渲染 SSAO 纹理。经过下一节的模糊处理，最后把结果交给光照着色器。下面这段代码负责第二步。左右两侧的采样参数相同时可以直接共用结果。

```cpp
                glViewport(0, 0, size, size);
                glBindFramebuffer(GL_FRAMEBUFFER, raw_ao.framebuffer);
                glUseProgram(ssao_program.id);
                set_int(ssao_program, "g_position", 0);
                set_int(ssao_program, "g_normal", 1);
                set_int(ssao_program, "noise_texture", 2);
                set_mat4(ssao_program, "projection", projection);
                set_float(ssao_program, "radius", current.radius);
                set_int(ssao_program, "sample_count", sample_count);
                set_int(ssao_program, "rotate_kernel", current.rotate);
                set_int(ssao_program, "range_check", current.range_check);
                set_float(ssao_program, "bias", 0.025F);
                // OpenGL: 所有页面采样同一组切线空间偏移量。
                glUniform3fv(ssao_program.uniforms.at("samples[0]"), 64, glm::value_ptr(kernel[0]));
                bind_texture(0, g_buffer.colors[0]);
                bind_texture(1, g_buffer.colors[1]);
                bind_texture(2, noise);
                draw_mesh(quad);
```

下面是完整的 SSAO 片段着色器。我们来一步步讨论它。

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
uniform int sample_count;
uniform bool rotate_kernel;
uniform bool range_check;
void main() {
    vec4 position_data = texture(g_position,tex_coord);
    if (position_data.a <= 0.0) { occlusion_factor = 1.0; return; }
    vec3 position = position_data.xyz;
    vec3 normal = normalize(texture(g_normal,tex_coord).xyz);
    vec2 noise_scale = vec2(textureSize(g_position,0)) / 4.0;
    vec3 random_vector = rotate_kernel ? texture(noise_texture,tex_coord * noise_scale).xyz
                                       : vec3(1.0,0.0,0.0);
    vec3 tangent = random_vector - normal * dot(random_vector,normal);
    if (dot(tangent,tangent) < 0.000001)
        tangent = cross(normal,abs(normal.z) < 0.9 ? vec3(0,0,1) : vec3(0,1,0));
    tangent = normalize(tangent);
    mat3 tbn = mat3(tangent,cross(normal,tangent),normal);
    float occluded = 0.0;
    // 16 个样本时每隔四项取一个，覆盖整个核的距离尺度。
    for (int i=0; i<64; i+=64/sample_count) {
        vec3 sample_position = position + tbn * samples[i] * radius;
        vec4 clip = projection * vec4(sample_position,1.0);
        if (clip.w <= 0.0 || abs(clip.z) > clip.w) continue;
        vec2 uv = clip.xy / clip.w * 0.5 + 0.5;
        if (any(lessThan(uv,vec2(0.0))) || any(greaterThan(uv,vec2(1.0)))) continue;
        vec4 sampled = texture(g_position,uv);
        if (sampled.a <= 0.0) continue;
        float sample_depth = sampled.z;
        float difference = max(abs(position.z-sample_depth),0.0001);
        float range_weight = range_check ? smoothstep(0.0,1.0,radius / difference) : 1.0;
        occluded += (sample_depth >= sample_position.z + bias ? 1.0 : 0.0) * range_weight;
    }
    occlusion_factor = 1.0 - occluded / float(sample_count);
}
```

注意这里有一个 `noise_scale` 变量。我们想要把噪声纹理平铺在屏幕上，但纹理坐标的取值只在 0.0 和 1.0 之间。因此我们要把纹理坐标乘以画面尺寸除以噪声纹理尺寸得到的比例。例如单侧画面是 500×500，噪声纹理是 4×4，就要在两个方向上各重复 125 次。

```glsl
    vec2 noise_scale = vec2(textureSize(g_position,0)) / 4.0;
    vec3 random_vector = rotate_kernel ? texture(noise_texture,tex_coord * noise_scale).xyz
                                       : vec3(1.0,0.0,0.0);
```

首先我们从 G 缓冲中取出当前片段在观察空间中的位置和法线，然后从噪声纹理中取出一个随机向量。还记得法线贴图教程最后用到的格拉姆–施密特正交化（Gram–Schmidt Process）吗？我们可以从随机向量中减去它在法线方向上的投影，得到一个垂直于法线的向量。将它归一化，就得到了切线。再用法线和切线做叉乘，得到副切线。

> **补充（构造局部坐标系）**　先读取当前观察位置与法线，对噪声向量做 Gram-Schmidt：$T=\operatorname{normalize}(R-N\operatorname{dot}(R,N))$，$B=N\times T$，构造 `mat3(T,B,N)`。当辅助向量近似平行于法线时要选备用方向，不能归一化零向量。

这里的随机向量用来改变切线绕法线的朝向。我们只要求半球对准法线，不要求切线沿着模型纹理的 U 方向，因此不需要逐顶点传入切线和副切线。

这与[法线贴图](05_normal_mapping.md#复杂物体)中的切线基有一个关键区别。砖墙凹凸的方向必须与纹理对应，转动切线会改变砖缝的光照。SSAO 则有意转动采样方向，让相邻片段沿不同方向检查遮挡。第 3 页可以看到，箱底附近的条带在右侧变成了较细的噪点。木箱仍需要 UV，因为几何遍要用它读取材质。

接下来我们对每个核样本进行迭代。我们先把各个样本从切线空间变换到观察空间，乘以 `radius` 调整偏移的大小，最后再加到当前片段的位置上。教程以 64 个样本和半径 1.0 为例。仓库默认半径为 0.75，第 6 页可以看到半径为 1.0 时的结果。

```glsl
        vec3 sample_position = position + tbn * samples[i] * radius;
        vec4 clip = projection * vec4(sample_position,1.0);
        if (clip.w <= 0.0 || abs(clip.z) > clip.w) continue;
        vec2 uv = clip.xy / clip.w * 0.5 + 0.5;
        if (any(lessThan(uv,vec2(0.0))) || any(greaterThan(uv,vec2(1.0)))) continue;
```

为什么还要乘投影矩阵？我们知道样本在观察空间中的位置，却还不知道该去纹理的哪一点查询。乘以 `projection` 得到裁剪坐标，做透视除法后得到标准化设备坐标，再把 XY 从 $[-1,1]$ 映射到 $[0,1]$。用这两个分量采样，就能得到相机沿那条视线看到的最近表面。

```glsl
        vec4 sampled = texture(g_position,uv);
        if (sampled.a <= 0.0) continue;
        float sample_depth = sampled.z;
```

这里保留负的观察空间 Z 做比较：离相机近的 Z 较大；若记录的 `sample_depth >= sample_position.z + bias`，表示可见表面挡在假想样本点前面。若从 A 读取正线性深度，要先取负号还原观察空间 Z，不能只把读取通道从 Z 换成 A 而照抄比较方向。本例 A 的正距离用来标记有效性和诊断显示，Z 用于统一的观察空间比较。

举个例子，假想样本点的 Z 为 −4，采到的表面 Z 为 −3，它离相机更近，满足 $-3\geq -4+0.025$，会增加遮蔽量。若表面 Z 为 −5，就在样本点后面，不增加遮蔽。这里的偏移量 `bias` 用来减轻表面错误地遮挡自己的问题。

仅仅比较深度就够了吗？想象一下，我们正在为远处墙面上的一个片段计算遮蔽。它在屏幕上紧挨着前景箱子的边缘，一些样本投影到了箱子上。虽然它们在屏幕上挨得很近，箱子却离墙很远。如果不检查距离，箱子轮廓外就容易出现一圈不自然的暗晕。

![上游教学图：ssao_range_check.png](../img/05/10/ssao_range_check.png)

我们引入一个范围测试，减弱这类相隔很远的表面对遮蔽因子的影响。

```glsl
        float difference = max(abs(position.z-sample_depth),0.0001);
        float range_weight = range_check ? smoothstep(0.0,1.0,radius / difference) : 1.0;
        occluded += (sample_depth >= sample_position.z + bias ? 1.0 : 0.0) * range_weight;
```

本例对深度差加入 $w=\operatorname{smoothstep}(0,1,radius/|z-z_s|)$ 的权重，并保护近零分母。差值小时权重接近 1，差值大时逐渐减小。这个公式是软衰减，不是“超过 radius 一律为零”的硬裁剪。

这里使用了 GLSL 的 `smoothstep` 函数。它把第三个参数限制在这里的 0 到 1 之间，再按 $t^2(3-2t)$ 平滑插值。深度差不超过半径时权重为 1，差值是半径两倍时权重为 0.5。

![上游教学图：ssao_smoothstep.png](../img/05/10/ssao_smoothstep.png)

如果深度差一超过半径就突然移除遮蔽贡献，范围检测本身也可能带来一道明显的边缘。第 4 页左侧不使用范围权重，右侧使用上面的平滑曲线。

![本仓库第 4 页实测，左侧无范围权重，右侧使用平滑权重，注意箱顶外侧的墙面](../img/05/10/ssao_range_weight.png)

最后一步，我们将遮蔽贡献之和除以采样数，再用 1 减去这个比例，以便直接用结果缩放环境光照分量。

```glsl
    occlusion_factor = 1.0 - occluded / float(sample_count);
```

当样本位于相机后方、超出近远裁剪面、投影落到画面外或采到背景时，本例跳过这次贡献。分母仍为所选的 64 或 16，因此屏幕边缘的遮蔽可能偏弱。下面这幅图展示了纳米装模型躺在地板上的场景，环境遮蔽着色器产生了这样的纹理。

![上游教学图：ssao_without_blur.png](../img/05/10/ssao_without_blur.png)

可见，环境遮蔽产生了非常强烈的深度感。仅仅通过环境遮蔽纹理我们就已经能清晰地看出模型躺在地板上，而没有浮在空中。

现在的效果仍然不够完美，因为重复的噪声纹理在图中清晰可见。为了创建一个平滑的环境遮蔽结果，我们需要模糊环境遮蔽纹理。

## 环境遮蔽模糊

用另一个 R16F 目标保存平滑结果，避免在同一张 AO 图上读写反馈。原噪声图周期是 4×4，本例用 4×4 共 16 次邻域均值降低可见噪声；采样偏移通过当前纹理实际尺寸求得。

在 SSAO 阶段和光照阶段之间，切换到前面创建的 `blurred_ao` 帧缓冲，把原始可见度纹理作为输入。

```cpp
                glBindFramebuffer(GL_FRAMEBUFFER, blurred_ao.framebuffer);
                glUseProgram(blur_program.id);
                set_int(blur_program, "image", 0);
                bind_texture(0, raw_ao.colors[0]);
                draw_mesh(quad);
```

由于噪声纹理重复平铺，我们可以利用这个周期写出一个简单的模糊着色器。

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

这里我们遍历周围的纹素。X、Y 两个方向的偏移都取 −2、−1、0、1，循环不包含 2。`textureSize` 返回 `ivec2`，我们把它转成 `vec2` 再取倒数，得到移动一个纹素所需要的纹理坐标偏移。把 16 个结果取平均，就获得了一个简单但有效的模糊效果。

![上游教学图：ssao.png](../img/05/10/ssao.png)

![本仓库第 5 页实测，左侧原始可见度，右侧 4×4 均值模糊](../img/05/10/ssao_filter.png)

普通均值会把几何边缘两侧也混在一起，不能保证只消除噪声而不损失细节。更高级的双边过滤可参考深度与法线保护边界，但本例保持原教程的基本模糊算法，第 5 页右侧显示其结果。

这样我们就得到了一张包含逐片段环境可见度的纹理，在光照处理阶段中可以直接使用。

## 应用环境遮蔽

把遮蔽效果应用到光照方程中极其简单。我们要做的只是将逐片段的环境可见度乘到环境光分量上。先来看我们把哪些纹理交给了铺屏光照程序。

```cpp
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            glViewport(left + side * size, bottom, size, size);
            glUseProgram(lighting_program.id);
            set_int(lighting_program, "g_position", 0);
            set_int(lighting_program, "g_normal", 1);
            set_int(lighting_program, "g_albedo_spec", 2);
            set_int(lighting_program, "raw_ao", 3);
            set_int(lighting_program, "blurred_ao", 4);
            set_vec3(lighting_program, "light_pos",
                     glm::vec3{view * glm::vec4{2.0F, 4.0F, 2.0F, 1.0F}});
            set_int(lighting_program, "mode", static_cast<int>(current.output));
            bind_texture(0, g_buffer.colors[0]);
            bind_texture(1, g_buffer.colors[1]);
            bind_texture(2, g_buffer.colors[2]);
            bind_texture(3, raw_ao.colors[0]);
            bind_texture(4, blurred_ao.colors[0]);
            draw_mesh(quad);
```

如果我们使用上一节中的 Blinn-Phong 延迟光照着色器并做一点修改，就会得到下面这个片段着色器。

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

照明阶段从观察空间 G 缓冲中读取数据，视线为 `normalize(-position)`，光源也已在观察空间。只把环境项乘以 AO，然后加上直接漫反射与镜面项；若把整个颜色乘 AO，会连直接光也不合理地压暗。

通过在场景中加入一个淡蓝色的点光源，我们就会得到下面这个结果。

![上游教学图：ssao_final.png](../img/05/10/ssao_final.png)

上游使用复杂模型，本仓库实际导入木箱模型，置于有地板与两面墙的场景中。几何、核采样、模糊与最终照明四个阶段都已执行，不以一张预先画好的暗纹理代替 AO。

回到第 1 页，对比左侧和右侧大箱子与地板接触的部分。两边使用相同的光源和反照率。左边把可见度固定为 1，右边使用模糊后的结果。

你可以在[这里](http://learnopengl.com/code_viewer.php?code=advanced-lighting/ssao)找到完整的源代码，和以下着色器。

- 几何：[顶点](http://learnopengl.com/code_viewer.php?code=advanced-lighting/ssao_geometry&type=vertex)，[片段](http://learnopengl.com/code_viewer.php?code=advanced-lighting/ssao_geometry&type=fragment)
- SSAO：[顶点](http://learnopengl.com/code_viewer.php?code=advanced-lighting/ssao&type=vertex)，[片段](http://learnopengl.com/code_viewer.php?code=advanced-lighting/ssao&type=fragment)
- 模糊：[顶点](http://learnopengl.com/code_viewer.php?code=advanced-lighting/ssao&type=vertex)，[片段](http://learnopengl.com/code_viewer.php?code=advanced-lighting/ssao_blur&type=fragment)
- 光照：[顶点](http://learnopengl.com/code_viewer.php?code=advanced-lighting/ssao&type=vertex)，[片段](http://learnopengl.com/code_viewer.php?code=advanced-lighting/ssao_lighting&type=fragment)

屏幕空间环境遮蔽是一个可高度自定义的效果，它很大程度上依赖于我们根据场景类型调整参数。对所有类型的场景并不存在什么完美的参数组合。一些场景只在小半径下表现得好，又有些场景需要更大的半径和更多的样本才能看起来更真实。

![本仓库第 6 页实测，左侧半径 0.25，右侧半径 1.0，两侧均已模糊](../img/05/10/ssao_radius.png)

可以调整的参数有采样核大小、半径和噪声纹理的大小等。按 K 切换每个片段的采样数。数组始终有 64 项，取 16 个样本时按下标 0、4、8 一直到 60 取样。这样既能减少采样次数，又不会只用到靠近原点的前 16 项。噪声纹理仍为 4×4。

你也可以对最终可见度取一个用户指定的幂来增加遮蔽效果的强度。第 7 页右侧使用平方。例如可见度原来是 0.6，平方以后只有 0.36，环境光会更暗。这是控制观感的方法，并不会让遮挡估计更准确。

![本仓库第 7 页实测，左侧原可见度，右侧用可见度的平方调制环境光](../img/05/10/ssao_power.png)

多试试不同的场景和不同的参数，来体会 SSAO 的可定制性。尽管 SSAO 是一个很细微的效果，甚至不容易注意到，它却能在光照合适的场景中显著增强接触感。

> **常见误解：** SSAO 不能看到相机后方、屏幕外或被前层表面盖住的全部几何。相机移动时遮蔽变化不一定是灯光在变，可能只是算法获得或失去了屏幕空间信息。

> **进阶（屏幕空间边界）：** **AO 结果应被看作局部估计，而不是完整的环境照明。** 有限视图和单层深度会在物体边缘、薄表面与远近突变处产生缺失或假遮挡。先检查有效像素、投影出界和深度符号，再调整半径与模糊；仅加深颜色可能让伪影更明显。若引入时间滤波，还需处理相机与物体运动造成的历史失效，不能简单把上一帧 AO 无条件平均进来。

## 附加资源

- [SSAO教程](http://john-chapman-graphics.blogspot.nl/2013/01/ssao-tutorial.html)。John Chapman优秀的SSAO教程；本教程很大一部分代码和技巧都是基于他的文章
- [了解 SSAO 的伪影](https://mtnphil.wordpress.com/2013/06/26/know-your-ssao-artifacts/)。关于理解 SSAO 常见伪影的一篇很棒的文章
- [深度值重构SSAO](http://ogldev.atspace.co.uk/www/tutorial46/tutorial46.html)。OGLDev的一篇在SSAO之上的拓展教程，它讨论了通过仅仅深度值重构位置矢量，节省了存储开销巨大的位置矢量到G缓冲的过程

相关中文教程原稿见[延迟着色法](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/05%20Advanced%20Lighting/08%20Deferred%20Shading.md)和[切线空间](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/05%20Advanced%20Lighting/04%20Normal%20Mapping.md)。

## 本仓库示例

源码：[main.cpp](../../apps/05_advanced_lighting/10_ssao/main.cpp)，目标 `05_advanced_lighting__10_ssao`。helper 保留在各文件匿名命名空间，不依赖共享源码；GLSL 为内嵌字符串。必需 uniform 在初始化时检查并缓存，资源由上下文有效期内的 RAII 守卫释放。

```powershell
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug --target 05_advanced_lighting__10_ssao
.\build\mingw-gcc-debug\apps\05_advanced_lighting\10_ssao\05_advanced_lighting__10_ssao.exe
```

依赖安装与其他 preset 见[构建指南](../build.md)。直接启动，窗口标题从左到右标明两侧设置。按**空格**循环翻页，WASD 移动，鼠标转向，滚轮调整视野，**Esc** 退出。按 **K** 在 64 和 16 个样本间切换，标题显示当前采样数。按 **R** 复位相机、视野和采样数，保留当前页。

| 页 | 左侧 | 右侧 |
| --- | --- | --- |
| 1 | 关闭 SSAO | 启用 SSAO |
| 2 | 线性深度 | 观察空间法线 |
| 3 | 固定朝向 | 随机旋转 |
| 4 | 不加范围权重 | 平滑范围权重 |
| 5 | 原始可见度 | 均值模糊 |
| 6 | 半径 0.25 | 半径 1.0 |
| 7 | 普通强度 | 可见度平方 |

## 本章整体回顾

观察空间几何、半球核、随机旋转、邻域比较和模糊共同产生 AO，只调制环境项并承认屏幕空间限制。

图片和示例资源见[图片记录](../img/05/README.md)与[资源来源](../../assets/chapter05_resources.md)。

技术核校：[英文原文](https://learnopengl.com/Advanced-Lighting/SSAO)、[OpenGL 3.3 Core 规范](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)、[GLSL 3.30 规范](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)。

下一节：[PBR：理论](../06_pbr/01_theory.md)。
