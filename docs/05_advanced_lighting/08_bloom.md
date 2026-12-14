# 泛光

| 项目 | 信息 |
| --- | --- |
| 原文 | [Bloom](https://learnopengl.com/Advanced-Lighting/Bloom) |
| 作者 | Joey de Vries |
| 翻译 | [Django](http://bullteacher.com/) |
| 校对 | gjy_1992, [AoZhang](https://github.com/SuperAoao) |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/05%20Advanced%20Lighting/07%20Bloom/) |
| 本仓库示例 | [main.cpp](../../apps/05_advanced_lighting/08_bloom/main.cpp) |

> **译注**　中文站提示本节暂未完全重写，建议对照[英文原文](https://learnopengl.com/Advanced-Lighting/Bloom)阅读。中文站也提醒，重写前报告的问题可能会延后处理。

明亮的光源和区域经常很难向观察者表达出来，因为显示器的亮度范围是有限的。一种在显示器上区分明亮光源的方式是使它们发出光芒，光芒从光源向四周发散。这能给人一种这些光源或区域非常明亮的感觉。

> **译注**　想象一下阳光下的一张白纸。如果白纸和太阳在显示器上都显示成纯白色，我们怎么知道太阳更亮呢？给太阳加上一个光晕，它看起来就比白纸更亮了。

这种发光效果可以通过一种叫做**泛光**（Bloom）的后期处理效果来实现。泛光使场景中明亮的区域都具有类似发光的效果。下面是一组带有和不带有泛光的场景对照（图片由 Epic Games 提供）。

![上游教学图：bloom_example.png](../img/05/08/bloom_example.png)

泛光提供了一种表现物体明亮程度的视觉效果。当我们用微妙而自然的方式实现泛光时，它能显著增强场景的光照效果，让画面更有张力。

泛光和 HDR 结合使用效果很好。很多人以为 HDR 和泛光是一样的，认为两种技术是可以互换的，这是一种常见误解。它们是两种完全不同的技术，用于各自不同的目的。可以使用每个颜色分量为 8 位的普通帧缓冲来实现泛光效果，也可以只使用 HDR 而不使用泛光。只不过在有了 HDR 之后再实现泛光就更简单了，正如我们稍后会看到的。

为实现泛光，我们像平时那样渲染一个有光照的场景，得到场景的 HDR 颜色缓冲和一张只有明亮区域可见的图片。然后对提取的亮部图像进行模糊处理，并将结果加到原始 HDR 场景图像上。

**先在线性 HDR 空间中相加，最后再做色调映射与显示编码。**

应用决定亮度阈值、模糊权重与合成次序，OpenGL 提供 MRT 附件、采样和帧缓冲绑定，驱动执行每个 pass；GLFW 不会替两个 ping-pong 目标自动选择当前来源。

```mermaid
flowchart LR
    A[线性光照与发光物体] --> B[颜色附件0 场景 HDR]
    A --> C[颜色附件1 超阈值亮区]
    C --> D[水平与垂直模糊交替]
    B --> E[线性相加]
    D --> E
    E --> F[色调映射与最终编码]
```

我们来一步一步解释这个处理过程。我们在场景中渲染四个不同颜色的明亮光源，用立方体表示它们。下图中，发光立方体的光照强度参数在 1.5 到 15.0 之间。如果我们将场景渲染至 HDR 颜色缓冲，再把它显示出来，场景看起来会是这样的。

![上游教学图：bloom_scene.png](../img/05/08/bloom_scene.png)

得到这个 HDR 颜色缓冲纹理之后，我们提取所有超过一定亮度的片段。这样我们就得到了一张只有亮度超过阈值的区域才有颜色的图像。

![上游教学图：bloom_extracted.png](../img/05/08/bloom_extracted.png)

我们将提取出来的纹理进行模糊处理。泛光效果的强度很大程度上是由模糊过滤器的范围和强度决定的。

![上游教学图：bloom_blurred.png](../img/05/08/bloom_blurred.png)

最后，把模糊后的纹理加到原来的 HDR 场景纹理上。由于模糊的作用，明亮的区域在宽度和高度上都得到了扩展，因此场景中的明亮区域看起来就像在发光。

![上游教学图：bloom_small.png](../img/05/08/bloom_small.png)

泛光本身并不是个复杂的技术，但很难获得正确的效果。它的品质很大程度上取决于所用的模糊过滤器的质量和类型。简单地改改模糊过滤器就会极大地改变泛光效果的品质。

这四张图分别说明内容提取、空间扩散与合成的职责。亮部阈值并不决定扩散宽度，模糊次数也不会把低于阈值的整个原图重新变成亮区。

下面这几步就是泛光后处理特效的过程，它总结了实现泛光所需的步骤。

![上游教学图：bloom_steps.png](../img/05/08/bloom_steps.png)

下面的代码都取自 [08_bloom/main.cpp](../../apps/05_advanced_lighting/08_bloom/main.cpp)。第 1 页左侧是原场景，右侧加了泛光。除了看四盏灯，还可以留意绿灯正下方的地板。

```cpp
    // 绿灯靠近地板，便于观察非自发光表面也会进入亮区附件。
    constexpr std::array<glm::vec3, 4> positions{
        {{0.0F, 3.0F, 0.0F}, {3.0F, 2.0F, 1.0F}, {-3.0F, 1.5F, -1.0F}, {1.55F, 0.45F, -1.5F}}};
    constexpr std::array<glm::vec3, 4> colors{
        {{5.0F, 5.0F, 5.0F}, {10.0F, 0.0F, 0.0F}, {0.0F, 0.0F, 15.0F}, {0.0F, 5.0F, 0.0F}}};
```

![本仓库第 1 页实测，左侧原场景，右侧合成泛光](../img/05/08/08_bloom.png)

首先我们需要根据一定的阈值提取所有明亮的颜色。我们先来做这件事。

## 提取亮色

第一步我们要从渲染出来的场景中提取两张图片。我们可以渲染场景两次，每次使用不同的片段着色器，渲染到不同的帧缓冲中。可是，既然计算每个片段的颜色时我们就能判断它够不够亮，为什么要把整个场景再画一遍呢？

我们可以使用一个叫做 **MRT**（Multiple Render Targets，多渲染目标）的小技巧。它允许我们指定多个片段着色器输出，这样就能够在一次渲染中提取前两张图片了。在片段着色器的输出前，指定布局限定符 `location`，我们便可以控制每个输出写入哪个绘制缓冲。

```glsl
layout(location=0) out vec4 scene_color;
layout(location=1) out vec4 bright_color;
```

只有我们真的具有多个可供写入的缓冲区时，这种方式才能把两个结果都保存下来。你可能还记得[帧缓冲](../04_advanced_opengl/05_framebuffers.md)教程里，当把一张纹理附加到帧缓冲上时，我们可以指定一个颜色附件。原先只用到 `GL_COLOR_ATTACHMENT0`，现在再用上 `GL_COLOR_ATTACHMENT1`，就可以得到一个附加了两个颜色缓冲的帧缓冲对象。

> **本仓库示例**　两个输出的位置分别为 0 和 1。在 FBO 上附加两张 `GL_RGBA16F` 纹理，并用 `glDrawBuffers` 指定绘制缓冲列表。`location` 是这个列表中的索引。

```cpp
bool resize_target(gpu_resources& resources, color_target& target, int width, int height,
                   std::span<const GLint> formats, bool depth) {
    if (target.framebuffer == 0U) {
        // OpenGL: FBO 组织附件，纹理/RBO 才拥有实际存储。
        glGenFramebuffers(1, &target.framebuffer);
        resources.framebuffers.push_back(target.framebuffer);
        target.colors.resize(formats.size());
        glGenTextures(static_cast<GLsizei>(target.colors.size()), target.colors.data());
        resources.textures.insert(resources.textures.end(), target.colors.begin(),
                                  target.colors.end());
        if (depth) {
            // OpenGL: 创建供离屏深度/模板使用的渲染缓冲对象名称。
            glGenRenderbuffers(1, &target.depth_stencil);
            resources.renderbuffers.push_back(target.depth_stencil);
        }
    }
    // OpenGL: GL_FRAMEBUFFER 同时选择读目标与绘制目标。
    glBindFramebuffer(GL_FRAMEBUFFER, target.framebuffer);
    if (target.width != width || target.height != height) {
        for (std::size_t index{0U}; index < formats.size(); ++index) {
            bind_texture(0, target.colors[index]);
            glTexImage2D(GL_TEXTURE_2D, 0, formats[index], width, height, 0, GL_RGBA, GL_FLOAT,
                         nullptr);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            // OpenGL: location 与 glDrawBuffers 指定的附件槽一一对应。
            glFramebufferTexture2D(GL_FRAMEBUFFER,
                                   GL_COLOR_ATTACHMENT0 + static_cast<GLenum>(index), GL_TEXTURE_2D,
                                   target.colors[index], 0);
        }
        if (depth) {
            // OpenGL: 选择随后分配存储或挂接附件的 RBO。
            glBindRenderbuffer(GL_RENDERBUFFER, target.depth_stencil);
            glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, width, height);
            // OpenGL: 将 RBO 存储挂接到当前 FBO 的指定附件点。
            glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER,
                                      target.depth_stencil);
        }
        constexpr std::array<GLenum, 2> attachments{GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
        // OpenGL: 只启用本目标实际拥有的颜色输出。
        glDrawBuffers(static_cast<GLsizei>(formats.size()), attachments.data());
        target.width = width;
        target.height = height;
    }
    // OpenGL: 绘制前验证附件、读写选择等完整性条件。
    const GLenum status{glCheckFramebufferStatus(GL_FRAMEBUFFER)};
    if (status != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "Framebuffer incomplete: " << status << '\n';
        return false;
    }
    return true;
}
```

我们还需要通过 `glDrawBuffers` 显式告知 OpenGL 要渲染到多个颜色缓冲。新建的这个帧缓冲对象默认只启用第一个颜色附件。上面的函数把两个附件的枚举值按顺序传给 `glDrawBuffers`，这样输出位置 0 对应场景图，位置 1 对应亮区图。

本例为场景请求两个格式相同的浮点附件和一个深度附件。两张颜色图开始时都清为黑色：亮区背景也必须是黑色，不能带着普通清屏色进入模糊后被额外加回。

```cpp
        glClearColor(0.0F, 0.0F, 0.0F, 1.0F);
        constexpr std::array<GLint, 2> formats{GL_RGBA16F, GL_RGBA16F};
        if (!resize_target(resources, hdr, size, size, formats, true))
            return EXIT_FAILURE;
        glEnable(GL_DEPTH_TEST);
        // OpenGL: 同时清空两张颜色附件和共享深度，背景不参与亮区提取。
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
```

这样就省去了为提取明亮区域而额外渲染场景的步骤，因为我们现在可以直接从将要渲染的片段中提取它们。

```glsl
#version 330 core
in VertexData { vec3 position; vec3 normal; vec2 tex_coord; } vertex_in;
layout(location=0) out vec4 scene_color;
layout(location=1) out vec4 bright_color;
uniform sampler2D diffuse_texture;
uniform vec3 camera_pos;
uniform vec3 light_positions[4];
uniform vec3 light_colors[4];
uniform vec3 emission;
uniform int reverse_normals;
void main() {
    vec3 normal = normalize(vertex_in.normal) * (reverse_normals != 0 ? -1.0 : 1.0);
    vec3 albedo = texture(diffuse_texture,vertex_in.tex_coord * 4.0).rgb;
    vec3 color = albedo * 0.005;
    vec3 view_dir = normalize(camera_pos-vertex_in.position);
    for (int i=0; i<4; ++i) {
        vec3 delta = light_positions[i]-vertex_in.position;
        float distance_squared = max(dot(delta,delta),0.01);
        vec3 light_dir = normalize(delta);
        float diffuse = max(dot(normal,light_dir),0.0);
        float specular = diffuse > 0.0 ? pow(max(dot(normal,normalize(light_dir+view_dir)),0.0),32.0) : 0.0;
        color += (albedo * diffuse + vec3(specular * 0.1)) * light_colors[i] / distance_squared;
    }
    if (any(greaterThan(emission,vec3(0.0)))) color = emission;
    scene_color = vec4(color,1.0);
    float brightness = dot(color,vec3(0.2126,0.7152,0.0722));
    bright_color = brightness > 1.0 ? vec4(color,1.0) : vec4(0.0,0.0,0.0,1.0);
}
```

这里我们先正常计算光照，将其传递给第一个输出变量 `scene_color`。然后我们要判断它的亮度是否超过了一定阈值。可以把这一步想象成先把彩色图变成灰度图。在线性 sRGB 空间中，用 RGB 颜色向量和下面这组权重做点积，也就是将两个向量的对应分量分别相乘，再把结果加起来，就得到了相对亮度。

$$Y\approx0.2126R+0.7152G+0.0722B.$$

这个灰度值只用来判断亮不亮。只有 $Y>1$ 时，第二个输出 `bright_color` 才保留原来的 HDR 颜色，否则就输出黑色。试着算算蓝灯。它的颜色是 $(0,0,15)$，亮度为 $0.0722×15=1.083$，刚好超过阈值。换成 $(0,0,10)$，虽然蓝色分量仍远大于 1，亮度却只有 0.722，就不会被选中。

我们也希望表示光源的立方体发出光芒。本例用同一个着色器绘制地面、箱子和光源。先把 `emission` 设为零，画完普通物体再逐盏设置发光颜色。无论是反射光还是光源本身，都经过同样的亮度判断。

```cpp
        // OpenGL: 后续 uniform 更新和绘制使用当前绑定的程序。
        glUseProgram(program.id);
        set_mat4(program, "view", view);
        set_mat4(program, "projection", projection);
        set_vec3(program, "camera_pos", camera_position);
        set_vec3(program, "emission", glm::vec3{0.0F});
        set_int(program, "diffuse_texture", 0);
        // OpenGL: 将连续存放的四个光源位置和颜色分别上传到对应数组。
        glUniform3fv(program.uniforms.at("light_positions[0]"), 4, glm::value_ptr(positions[0]));
        glUniform3fv(program.uniforms.at("light_colors[0]"), 4, glm::value_ptr(colors[0]));
        bind_texture(0, wood);
        set_int(program, "reverse_normals", 0);
        draw_scene(program, cube, quad);
        for (std::size_t light{0U}; light < positions.size(); ++light) {
            set_vec3(program, "emission", colors[light]);
            draw_object(program, cube, model_matrix(positions[light], glm::vec3{0.3F}));
        }
```

使用 HDR 可以把阈值设为 1 或更高，区分普通白色表面与高强度结果。若输出先被压到 LDR 再提取，要想选出亮区，阈值就得低于 1，白墙、雪地等大片区域更容易一起被选中。它仍可工作，只是输入信息和阈值解释不同。

有了两个颜色缓冲，我们就有了一个正常场景的图像和一个提取出的亮区的图像。这些都在一个渲染步骤中完成。

![上游教学图：bloom_attachments.png](../img/05/08/bloom_attachments.png)

![本仓库第 2 页实测，左侧原场景，右侧四盏灯和地板反射光超过阈值](../img/05/08/bloom_bright.png)

有了一个提取出的亮区图像，我们现在需要对该图像进行模糊处理。我们可以使用简单的盒式过滤器，但我们最好还是使用一个更高级也更漂亮的模糊过滤器，**高斯模糊**（Gaussian Blur）。

## 高斯模糊

还记得我们在帧缓冲教程中做过的模糊效果吗？最简单的办法是把周围纹素的颜色相加，再除以样本数，让所有样本占同样的权重。这叫做盒式过滤。如果我们希望距离中心比较近的样本对结果影响更大，应该怎么选择权重呢？

看看下面的高斯曲线。它在中心的值最大，随着距离增加逐渐减小。我们可以用它来给每个样本分配权重。上一章用过的 3×3 加权模糊核就是一个小型的高斯近似。

![上游教学图：bloom_gaussian.png](../img/05/08/bloom_gaussian.png)

高斯曲线在中间的值最大，使用它的值作为权重，距离中心近的样本就有更大的影响。比如，如果我们从片段周围 32×32 的正方形区域采样，这个权重随着和中心的距离变大逐渐减小，通常这会得到更自然的模糊效果。

为了实现高斯模糊过滤器，我们需要一个二维权重矩阵，我们可以从二维高斯函数中获得权重。然而这个过程有个问题，计算量会很快变得很大。以一个 32×32 的模糊核为例，我们必须为每个输出片段从一个纹理中采样 1024 次！

幸运的是，高斯函数有个非常巧妙的特性，它允许我们把二维函数分解为两个一维函数，一个描述水平权重，另一个描述垂直权重。我们首先用水平权重在整个纹理上进行水平模糊，然后在得到的纹理上进行垂直模糊。这样每个位置只需做 32+32 次采样。这叫做两步高斯模糊。

![上游教学图：bloom_gaussian_two_pass.png](../img/05/08/bloom_gaussian_two_pass.png)

写成公式就是 $G(x,y)=g(x)g(y)$。边长为 $K$ 的二维核需要的采样次数由 $K^2$ 降到 $2K$。要得到等价的结果，权重必须可分离，边界处理也要一致。实际渲染中，中间纹理的有限精度还会带来舍入误差。

这意味着用这种方法对图像进行一次完整的二维模糊，至少需要两步。具体来说，我们将用一对像打乒乓球一样交替工作的帧缓冲（Ping-Pong Framebuffers）。先把亮区纹理水平模糊，写进第一个帧缓冲。接着把它的颜色纹理作为输入，垂直模糊后写进第二个帧缓冲。再把第二个的结果读出来，写回第一个，循环往复。

在我们研究这对帧缓冲之前，先讨论高斯模糊的片段着色器。

```glsl
#version 330 core
in vec2 tex_coord;
out vec4 frag_color;
uniform sampler2D image;
uniform int horizontal;
void main() {
    const float weights[5] = float[](0.2270270270,0.1945945946,0.1216216216,0.0540540541,0.0162162162);
    vec2 texel_size = 1.0 / vec2(textureSize(image,0));
    vec3 color = texture(image,tex_coord).rgb * weights[0];
    for (int i=1; i<5; ++i) {
        vec2 offset = horizontal != 0 ? vec2(texel_size.x * float(i),0.0) : vec2(0.0,texel_size.y * float(i));
        color += texture(image,tex_coord+offset).rgb * weights[i];
        color += texture(image,tex_coord-offset).rgb * weights[i];
    }
    frag_color = vec4(color,1.0);
}
```

这里我们使用一组较小的高斯权重做例子。根据 `uniform` 变量 `horizontal` 的值，我们把过滤分成水平和垂直两部分。`textureSize(image,0)` 返回第 0 级纹理的宽和高，类型为 `ivec2`。先把它转换成 `vec2`，再用 1.0 分别除以宽和高，就得到沿两个方向移动一个纹素所需的归一化纹理坐标偏移量。

本例每遍取中心一次与正负方向各四次，共九次采样，数组只有五项是因为两侧共享权重。中心权重与两侧权重总和约为 1，避免每次模糊顺便改变整体亮度。

我们为图像的模糊处理创建两个基本的帧缓冲，每个只有一个颜色缓冲纹理。

```cpp
    std::array<color_target, 2> ping_pong{};
```

得到 HDR 场景以后，我们从提取出来的亮区纹理开始，交替进行 5 遍水平和 5 遍垂直模糊。每一遍调用前面介绍的 `resize_target`，这次只传一个浮点格式，也不再需要深度附件。

```cpp
        // OpenGL: 后处理只绘制铺屏四边形，下一帧绘制几何前恢复深度测试。
        glDisable(GL_DEPTH_TEST);
        GLuint blurred{hdr.colors[1]};
        constexpr std::array<GLint, 1> blur_format{GL_RGBA16F};
        for (int pass{0}; pass < page.passes; ++pass) {
            color_target& destination{ping_pong[static_cast<std::size_t>(pass % 2)]};
            if (!resize_target(resources, destination, size, size, blur_format, false))
                return EXIT_FAILURE;
            glUseProgram(blur_program.id);
            set_int(blur_program, "image", 0);
            set_int(blur_program, "horizontal", pass % 2 == 0 ? 1 : 0);
            // OpenGL: blurred 只指向另一个目标，避免采样正在写入的附件。
            bind_texture(0, blurred);
            draw_mesh(quad);
            blurred = destination.colors[0];
        }
```

两张 ping-pong 纹理分别作为当前写入目标与另一个读取来源。第一次来源是提取亮区，此后来源是刚完成的另一张纹理。每一遍覆盖整个目标，深度测试关闭；最终索引从实际最后一次写入推导，不能固定认为总是编号 0。

> **原步骤提示与修订：** 第一遍不能从尚未初始化的 ping-pong 纹理读取；必须明确以 亮区附件为来源。“两个目标都空所以随意选一个”只对选择写入目的地成立，不对输入成立。对正在作为输出附件的同一图像进行纹理读取会形成反馈，不能把它当作可定义的就地模糊。

第 2 页只看提取结果，跳过模糊。第 3 页恰好运行两遍，第一张纹理还保留着水平模糊的结果。仔细看绿灯下方的亮斑，左边只向左右摊开，右边连上下边缘也柔和起来了。

![本仓库第 3 页实测，左侧水平模糊，右侧在此基础上再做垂直模糊](../img/05/08/bloom_axes.png)

第 1、4、5 页的循环运行 10 遍。每一遍只沿一个方向模糊，水平和垂直各做一遍才算一轮。所以这 10 遍合起来就是 5 轮二维高斯模糊。重复的轮数越多，光晕通常就会扩散得越远。纹理环绕为钳到边缘，防止光晕绕回图像另一侧；窗口变化时各目标在下次写入前更新尺寸。

通过对提取出的亮区纹理进行 5 轮这样的处理，我们就得到了模糊的场景亮区图像。

![上游教学图：bloom_blurred_large.png](../img/05/08/bloom_blurred_large.png)

![本仓库第 4 页实测，左侧提取亮区，右侧五轮水平与垂直模糊](../img/05/08/bloom_blurred_passes.png)

泛光的最后一步是把模糊处理的图像和场景原来的HDR纹理进行结合。

## 把两个纹理混合

有了场景的 HDR 纹理和模糊处理的亮区纹理，我们只需把它们结合起来就能实现泛光或称光晕效果了。最终的片段着色器（大部分和 HDR 教程用的差不多）要把两个纹理混合。

```glsl
#version 330 core
in vec2 tex_coord;
out vec4 frag_color;
uniform sampler2D scene_texture;
uniform sampler2D bloom_texture;
uniform bool add_bloom;
uniform float exposure;
void main() {
    vec3 hdr_color = texture(scene_texture,tex_coord).rgb;
    if (add_bloom) hdr_color += texture(bloom_texture,tex_coord).rgb;
    vec3 mapped = vec3(1.0)-exp(-max(hdr_color,vec3(0.0)) * exposure);
    frag_color = vec4(pow(mapped,vec3(1.0/2.2)),1.0);
}
```

要注意的是，我们要在应用色调映射之前添加泛光效果。这样添加的光晕也会一起映射到 LDR 范围。最终在同一个线性空间中计算 $C_{sum}=C_{scene}+C_{blurred}$，再做曝光映射，最后执行一次输出编码。本例这一步是片段程序中的纹理相加，不是依赖固定功能混合状态。

回到第 1 页，两个视口使用相同的场景纹理和曝光，只有右侧开启 `add_bloom`。看中间步骤时，我们把所选的亮区图或模糊图绑定到纹理单元 0，同样经过色调映射和显示编码，便于在普通窗口观察。

```cpp
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        // OpenGL: 清除整个默认帧缓冲，不能在两侧绘制之间清屏。
        glClearColor(0.015F, 0.02F, 0.03F, 1.0F);
        glClear(GL_COLOR_BUFFER_BIT);
        glUseProgram(post_program.id);
        set_int(post_program, "scene_texture", 0);
        set_int(post_program, "bloom_texture", 1);
        bind_texture(1, blurred);
        for (int side{0}; side < 2; ++side) {
            glViewport(left + side * size, bottom, size, size);
            const stage current{side == 0 ? page.left : page.right};
            GLuint image{hdr.colors[0]};
            if (current == stage::bright) {
                image = hdr.colors[1];
            } else if (current == stage::horizontal) {
                image = ping_pong[0].colors[0];
            } else if (current == stage::blurred) {
                image = blurred;
            }
            set_int(post_program, "add_bloom", current == stage::combined);
            set_float(post_program, "exposure", exposure * (side == 0 ? 1.0F : page.right_scale));
            bind_texture(0, image);
            draw_mesh(quad);
        }
```

把两个纹理结合以后，场景亮区便有了合适的光晕特效。

![上游教学图：bloom.png](../img/05/08/bloom.png)

有颜色的立方体看起来仿佛更亮，它们向外发射光芒，的确是一个更好的视觉效果。这个场景比较简单，所以泛光效果不算十分令人瞩目，但在照明更充足的场景中合理配置之后效果会有明显的不同。你可以在[这里](https://learnopengl.com/code_viewer_gh.php?code=src/5.advanced_lighting/7.bloom/bloom.cpp)找到这个简单示例的源代码。

第 5 页两边都合成了泛光，右侧的曝光是左侧的两倍。观察木箱和地板，连光晕以外的地方也亮了起来。调曝光会改变整幅画面的明暗，亮区提取的阈值和模糊次数都没有变。

![本仓库第 5 页实测，两侧都合成泛光，曝光分别为 1 和 2](../img/05/08/bloom_exposure.png)

这个教程我们只用了一个相对简单的高斯模糊过滤器，每个方向上使用五个不同的权重，取九个样本。调节模糊核半径、重复次数和合成强度都会影响观感，但更强、更宽不一定更好。可用多尺度下采样、多组权重或双线性采样等方法改善性能和光晕形状。本例按单侧视口的完整分辨率模糊。Kalogirou 和 Epic Games 的文章讨论了如何通过改进高斯模糊来提升泛光效果。

> **常见误解：** 在色调映射之后再相加编码颜色，与在线性 HDR 中先合成不是同一效果。看起来同样“发亮”并不能说明数值管线正确。

> **进阶（附件生命周期）：** **多遍后处理的关键是知道每张图在何时被写完、何时被读取。** 本例两个目的地交替，来源名称每遍更新，避免反馈，也保证最后合成拿到最后一遍而非倒数第二遍。扩展到更多尺度时，应为每一级记录尺寸、格式和来源，不要让一个泛用“当前纹理”变量隐含所有约定。资源 RAII 只管释放对象，不会自动恢复正确的绑定与阶段状态。

## 附加资源

- [帧缓冲（中文原教程）](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/04%20Advanced%20OpenGL/05%20Framebuffers.md)
- [Efficient Gaussian Blur with linear sampling](http://rastergrid.com/blog/2010/09/efficient-gaussian-blur-with-linear-sampling/)。非常详细地描述了高斯模糊，以及如何使用OpenGL的双线性纹理采样提升性能。
- [Bloom Post Process Effect](https://udn.epicgames.com/Three/Bloom.html)。来自Epic Games关于通过对权重的多个高斯曲线结合来提升泛光效果的文章。
- [How to do good bloom for HDR rendering](http://kalogirou.net/2006/05/20/how-to-do-good-bloom-for-hdr-rendering/)。Kalogirou的文章描述了如何使用更好的高斯模糊算法来提升泛光效果。

## 本仓库示例

源码：[main.cpp](../../apps/05_advanced_lighting/08_bloom/main.cpp)，目标 `05_advanced_lighting__08_bloom`。helper 保留在各文件匿名命名空间，不依赖共享源码；GLSL 为内嵌字符串。必需 uniform 在初始化时检查并缓存，资源由上下文有效期内的 RAII 守卫释放。

```powershell
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug --target 05_advanced_lighting__08_bloom
.\build\mingw-gcc-debug\apps\05_advanced_lighting\08_bloom\05_advanced_lighting__08_bloom.exe
```

依赖安装与其他 preset 见[构建指南](../build.md)。直接启动，窗口标题从左到右标明两侧设置。按**空格**循环翻页，WASD 移动，鼠标转向，滚轮调整视野，**Esc** 退出。按住 **Q/E** 降低或提高基准曝光（0.05–10），标题显示基准值。**R** 复位相机、视野和曝光，保留当前页。

| 页 | 左侧 | 右侧 |
| --- | --- | --- |
| 1 | 原场景 | 合成泛光 |
| 2 | 原场景 | 提取亮区 |
| 3 | 水平模糊 | 水平后再垂直模糊 |
| 4 | 提取亮区 | 五轮模糊 |
| 5 | 合成泛光 | 合成泛光，曝光 × 2 |

## 本章整体回顾

MRT 保留场景与亮部，交替目标完成可分离模糊，在线性 HDR 中合成后再映射和编码。

图片和示例资源见[图片记录](../img/05/README.md)与[资源来源](../../assets/chapter05_resources.md)。

技术核校：[英文原文](https://learnopengl.com/Advanced-Lighting/Bloom)、[OpenGL 3.3 Core 规范](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)、[GLSL 3.30 规范](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)。

下一节：[延迟着色法](09_deferred_shading.md)。
