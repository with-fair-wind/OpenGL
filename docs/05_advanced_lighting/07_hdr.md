# HDR

| 项目 | 信息 |
| --- | --- |
| 原文 | [HDR](https://learnopengl.com/Advanced-Lighting/HDR) |
| 作者 | Joey de Vries |
| 翻译 | Krasjet |
| 校对 | 暂无 |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/05%20Advanced%20Lighting/06%20HDR/) |
| 本仓库示例 | [main.cpp](../../apps/05_advanced_lighting/07_hdr/main.cpp) |

> **译注**　中文站提示本节暂未完全重写，建议对照[英文原文](https://learnopengl.com/Advanced-Lighting/HDR)阅读。中文站也提醒，重写前报告的问题可能会延后处理。

一般来说，当颜色储存在我们之前使用的无符号归一化定点颜色缓冲中时，各个分量会被限制在 0.0 到 1.0 之间。一直以来我们都尝试将亮度和颜色值设置在这个范围内，让它们与场景契合。这样能够给出还不错的效果。但是如果我们遇上了一个特定的区域，其中有多个明亮的光源使这些数值的总和超过了 1.0，又会发生什么呢？超过 1.0 的颜色分量会被限制在 1.0，原来不同的亮部就可能混成一片，难以分辨。

![上游教学图：hdr_clamped.png](../img/05/07/hdr_clamped.png)

在上图中，很大一片区域里的片段显示出相同的白色。这样损失了很多细节，使场景看起来很不自然。

解决这个问题的一个方案是减小光源的强度，保证场景内没有一个片段的颜色分量超过 1.0。然而，这可能迫使我们使用不切实际的光照参数，调暗光源也会改变场景的其它部分。一个更好的方案是让颜色值暂时超过 1.0，然后再将它们转换到显示所需的范围内。

本例的普通窗口最终只能输出 0.0 到 1.0 范围内的颜色分量，在光照方程中却没有这个限制。通过允许片段的颜色分量超过 1.0，我们有了一个更大的颜色范围，这也被称作**HDR（High Dynamic Range，高动态范围）**。有了 HDR，亮的东西可以变得非常亮，暗的东西可以变得非常暗，而且充满细节。

> **补充（存储与显示）**　**HDR 渲染先保留较大范围的线性光照结果，再通过色调映射得到适合输出的颜色。** 浮点中间缓冲让我们有机会在丢失亮部细节之前决定曝光。

摄影师可以对同一个场景使用不同曝光拍摄多张照片，再把它们合成一张具有较大动态范围的图像。看下面两张照片。左边曝光较低，亮处能看到细节，暗处难以分辨。右边提高曝光，先前看不清的暗部显现出来，部分亮部则变成一片白色。

![上游教学图，照片来自 Colin Smith：hdr_image.png](../img/05/07/hdr_image.png)

这与我们眼睛工作的原理非常相似。当光线很弱的时候，人眼会逐渐适应，从而使过暗的部分变得更清晰，就像人眼有一个能根据场景亮度调整的自动曝光滑块。

HDR 渲染和它很相似。我们允许用更大范围的颜色值渲染，从而获取场景中黑暗与明亮区域的细节，最后将 HDR 值转换到 $[0,1]$ 范围的 **LDR**（Low Dynamic Range，低动态范围）。这个过程叫做**色调映射**（Tone Mapping）。现有的许多色调映射算法都致力于在转换过程中保留尽可能多的 HDR 细节。这些算法经常会包含一个参数，让我们选择偏重于黑暗还是明亮的区域。

在实时渲染中，HDR 不仅允许我们超过 LDR 的范围、保留更多的细节，同时还让我们能够根据光源的相对强度设置光照参数。比如，假如我们想让阳光比闪光灯的光强得多，为什么不直接这样设置呢？比如说把漫反射光的强度设为 10.0。这里用的是示例中的相对数值，没有把它换算成物理单位。

为了在普通窗口中显示，我们得把当前的 HDR 颜色值转换到输出范围内。简单地取平均值并不能很好地解决这个问题，少数特别明亮的地方就可能把平均值拉得很高。我们可以用不同的方程或曲线来把这些 HDR 值转换到 LDR 范围，从而控制场景的明暗，这就是之前说的色调映射。

本篇把浮点存储、色调映射和最终编码三个环节拆开。场景只需计算一次线性光照，显示时就能用曝光参数决定哪一段亮度范围最容易看清。GLFW 创建窗口，OpenGL 定义附件与数值转换，驱动进行浮点渲染，应用选择曝光和映射曲线。

```mermaid
flowchart LR
    A[sRGB 颜色输入解码] --> B[线性 HDR 光照]
    B --> C[RGBA16F 中间附件]
    B --> G[RGBA8 定点对照]
    G --> D
    C --> D[Reinhard 或曝光映射]
    D --> E[最终显示编码]
    E --> F[窗口后缓冲]
```

## 浮点帧缓冲

在实现 HDR 渲染之前，我们首先需要想办法防止颜色值在写入颜色缓冲时就被限制住。当帧缓冲使用无符号归一化定点格式（像 `GL_RGBA8`）作为颜色缓冲的内部格式时，OpenGL 会在将这些值存入帧缓冲前自动将它们限制到 0.0 到 1.0 之间。

当颜色附件的内部格式被设定成 `GL_RGB16F`、`GL_RGBA16F`、`GL_RGB32F` 或者 `GL_RGBA32F` 时，我们把这样的帧缓冲叫做**浮点帧缓冲**（Floating Point Framebuffer）。浮点帧缓冲可以存储超出 0.0 到 1.0 范围的浮点值，所以非常适合 HDR 渲染。

想要创建一个浮点帧缓冲，我们只需要改变颜色缓冲的内部格式参数就行了。外部参数 `GL_FLOAT` 描述上传数据的类型，**单独指定它无法改变 RGBA8 的存储范围**。本例分配空纹理时由内部格式明确规定存储。

下面的代码都取自 [07_hdr/main.cpp](../../apps/05_advanced_lighting/07_hdr/main.cpp)。第 1 页把同一次绘制的结果分别存进两个颜色附件，让我们可以直接比较这两种格式。主循环指定的内部格式如下。

```cpp
        constexpr std::array<GLint, 2> formats{GL_RGBA16F, GL_RGBA8};
        if (!resize_target(resources, hdr, size, size, formats, true))
            return EXIT_FAILURE;
```

再来看 `resize_target` 怎样分配纹理，把它们挂到同一个帧缓冲上，并指定绘制时要写入哪些附件。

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

普通窗口的默认帧缓冲常见的是每个颜色分量占 8 位，具体取决于窗口系统提供的格式。相同分辨率、相同分量数下，32 位浮点相对 8 位定点需要四倍分量存储，16 位浮点需要两倍；RGB 与 RGBA 的实际分配和带宽还受实现影响，不能跨不同布局只按“四倍”估算。浮点也有有限精度与范围，不是任意实数的无损容器。这里用 16 位浮点就足够了。

有了一个带有浮点颜色缓冲的帧缓冲，我们可以放心渲染场景到这个帧缓冲中。在这个教程的例子当中，我们先渲染一个光照的场景到浮点帧缓冲中，之后再在一个铺屏四边形(Screen-filling Quad)上采样这个帧缓冲的颜色纹理。

本例创建带 D24S8 的颜色 FBO，随着单侧视口的像素尺寸更新颜色与深度附件。先将一个拉长的立方体作为隧道，翻转法线从内部照明，再把结果交给铺屏程序。四个点光中，远端白光强度为 (200,200,200)，其余弱色光照亮部分近处区域。本例把三盏弱光各自最亮的分量设为 0.5。

```cpp
    constexpr std::array<glm::vec3, 4> positions{
        {{0.0F, 0.0F, 24.0F}, {-1.0F, -1.0F, 4.0F}, {2.0F, 1.0F, 8.0F}, {-1.0F, 1.0F, 12.0F}}};
    constexpr std::array<glm::vec3, 4> colors{
        {{200.0F, 200.0F, 200.0F}, {0.5F, 0.0F, 0.0F}, {0.0F, 0.0F, 0.5F}, {0.0F, 0.5F, 0.0F}}};
```

隧道由程序生成，颜色贴图用 sRGB 格式采样。光照在世界空间中累加，片段程序把同一份线性 RGB 写到两个输出，不会在这里提前执行 Gamma 编码。

```glsl
#version 330 core
in VertexData { vec3 position; vec3 normal; vec2 tex_coord; } vertex_in;
layout(location=0) out vec4 scene_color;
layout(location=1) out vec4 normalized_color;
uniform sampler2D diffuse_texture;
uniform vec3 camera_pos;
uniform vec3 light_positions[4];
uniform vec3 light_colors[4];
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
    // 两个附件接收相同的线性颜色，只有存储格式不同。
    scene_color = vec4(color,1.0);
    normalized_color = scene_color;
}
```

第一步，按单侧画面大小设置视口，绑定离屏帧缓冲并启用深度测试。从隧道内部看，立方体表面的法线应该朝里，所以我们把 `reverse_normals` 设为 1。

```cpp
        const int size{std::min(width / 2, height)};
        const int left{(width - 2 * size) / 2};
        const int bottom{(height - size) / 2};
        const glm::mat4 view{
            glm::lookAt(camera_position, camera_position + camera_front, camera_up)};
        const glm::mat4 projection{
            glm::perspective(glm::radians(field_of_view), 1.0F, 0.1F, 100.0F)};
        // OpenGL: 离屏纹理和每个方形视口逐像素对应，场景只画一遍。
        glViewport(0, 0, size, size);
        // OpenGL: 先清为黑色，避免残留颜色进入后处理。
        glClearColor(0.0F, 0.0F, 0.0F, 1.0F);
        constexpr std::array<GLint, 2> formats{GL_RGBA16F, GL_RGBA8};
        if (!resize_target(resources, hdr, size, size, formats, true))
            return EXIT_FAILURE;
        glEnable(GL_DEPTH_TEST);
        // OpenGL: 清除当前绘制目标的所选缓冲，仍受写掩码约束。
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        // OpenGL: 后续 uniform 更新和绘制使用当前绑定的程序。
        glUseProgram(program.id);
        set_mat4(program, "view", view);
        set_mat4(program, "projection", projection);
        set_vec3(program, "camera_pos", camera_position);
        set_int(program, "diffuse_texture", 0);
        // OpenGL: 将连续存放的四个光源位置和颜色分别上传到对应数组。
        glUniform3fv(program.uniforms.at("light_positions[0]"), 4, glm::value_ptr(positions[0]));
        glUniform3fv(program.uniforms.at("light_colors[0]"), 4, glm::value_ptr(colors[0]));
        bind_texture(0, wood);
        set_int(program, "reverse_normals", 1);
        draw_object(program, cube, model_matrix({0.0F, 0.0F, 12.0F}, {5.0F, 5.0F, 30.0F}));
```

第二步，切回默认帧缓冲，关闭深度测试，分别在左右视口绘制四边形。第 1 页左侧取附件 1，右侧取附件 0。两边做完全相同的曝光映射。其余页面两边都读附件 0，只改变最后一步的处理。

```cpp
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        // OpenGL: 铺屏四边形不需要深度测试，下一帧绘制场景前重新启用。
        glDisable(GL_DEPTH_TEST);
        // OpenGL: 清除整个默认帧缓冲，不能在两侧绘制之间清屏。
        glClearColor(0.015F, 0.02F, 0.03F, 1.0F);
        glClear(GL_COLOR_BUFFER_BIT);
        glUseProgram(post_program.id);
        set_int(post_program, "scene_texture", 0);
        for (int side{0}; side < 2; ++side) {
            glViewport(left + side * size, bottom, size, size);
            const bool first{side == 0};
            mapping current{first ? page.left : page.right};
            if (current == mapping::clipped && direct_output) {
                current = mapping::direct;
            }
            set_int(post_program, "mode", static_cast<int>(current));
            set_float(post_program, "exposure",
                      exposure * (first ? page.left_scale : page.right_scale));
            bind_texture(0, hdr.colors[first && page.compare_formats ? 1U : 0U]);
            draw_mesh(quad);
        }
```

![本仓库第 1 页实测，左侧 RGBA8，右侧 RGBA16F，曝光相同](../img/05/07/07_hdr.png)

不妨在第 1 页按住 Q。左边尽头的亮斑会一起变暗，右边却能逐渐分辨出木纹。左边在存储时已经把 2 和 20 都变成了 1，后面再怎么调节曝光也分不开它们了。

渲染至浮点帧缓冲和渲染至一个普通的帧缓冲是一样的。新的地方在于最后绘制二维四边形的片段着色器。我们先来看看最简单的直通（Pass-through）分支。在第 2 页按 P，左侧就走这条路径。

```glsl
    vec3 hdr_color = max(texture(scene_texture,tex_coord).rgb,vec3(0.0));
    if (mode == 3) {
        frag_color = vec4(hdr_color,1.0);
        return;
    }
```

这里我们直接采样了浮点颜色缓冲并将非负的光照结果作为片段着色器的输出。然而，这个二维四边形被直接渲染到本例的默认帧缓冲中。尽管浮点颜色纹理中有一些值超过了 1.0，它们写入窗口的无符号归一化颜色缓冲时还是被限制在 0.0 到 1.0 之间。

![上游教学图：hdr_direct.png](../img/05/07/hdr_direct.png)

![本仓库第 2 页实测，按 P 后左侧直通，右侧保持 Reinhard](../img/05/07/hdr_raw.png)

很明显，隧道尽头有一大块区域都是白色的，超过 1.0 的部分损失了细节。虽然我们保存了 HDR 值，直接输出却又把亮部截断了。为了修复这个问题，我们需要在转换到 0.0 到 1.0 的过程中尽量保留这些差别。我们需要用到色调映射。

> **补充（显示设备）**　本仓库使用的是普通窗口的 SDR 输出路径。HDR 显示还涉及输出格式、色域、传递函数和系统的显示链路，仅创建浮点帧缓冲不会自动开启 HDR 显示。

## 色调映射

**色调映射**（Tone Mapping）是将范围较宽的浮点颜色值转换到我们所需的输出范围内的过程。对于这里的 LDR 输出，这个范围是 $[0,1]$。我们希望在这个过程中尽可能保留原来的明暗层次。色调映射仍然是有损的，不同的映射方法会保留不同的细节。

一种很简单的色调映射算法是 Reinhard 色调映射。它将较大范围的非负 HDR 值压缩到 LDR 范围内。Reinhard 的逐通道形式为

$$C_{mapped}=\frac{C_{hdr}}{1+C_{hdr}}.$$

例如，1 映射到 0.5，4 映射到 0.8。输入越亮，输出越接近 1，亮部之间的差别也越小。我们将 Reinhard 色调映射应用到之前的片段着色器上，并且加上 Gamma 校正。颜色贴图采样时按 sRGB 解码，完成线性光照和色调映射后才用 $1/2.2$ 次幂近似编码。

![上游教学图：hdr_reinhard.png](../img/05/07/hdr_reinhard.png)

再按一次 P 或按 R 回到第 2 页的默认对照。左侧这次也做 Gamma 校正，这样比较时两边就只差色调映射这一步。

![本仓库第 2 页实测，左侧截断，右侧 Reinhard，两侧均做 Gamma 校正](../img/05/07/hdr_compare_reinhard.png)

现在你可以看到隧道尽头的木头纹理了。这不是对整个图像求平均，也不必然比其他曲线更“真实”。逐通道处理会改变某些高亮颜色的饱和度；本篇重点是看见原先一片白的远端纹理现在出现层次。

另一个有趣的色调映射应用是曝光（Exposure）参数的使用。你可能还记得我们在介绍里讲到的，HDR 图像包含了不同曝光下能看到的细节。如果我们有一个场景要展示日夜交替，就可以在白天使用较低的曝光，在夜间使用较高的曝光。这样我们就不必为了让所有细节都显示出来而反复修改光源参数了。

另一种是带曝光参数的指数曲线：

$$C_{mapped}=1-\exp(-E\,C_{hdr}).$$

第 3 页左侧用 Reinhard，右侧用这个带曝光参数的算法。下面是铺屏四边形使用的完整片段着色器。这里的 `mode` 选择单侧用的算法，和窗口页码是两回事。

```glsl
#version 330 core
in vec2 tex_coord;
out vec4 frag_color;
uniform sampler2D scene_texture;
uniform int mode;
uniform float exposure;
void main() {
    vec3 hdr_color = max(texture(scene_texture,tex_coord).rgb,vec3(0.0));
    if (mode == 3) {
        frag_color = vec4(hdr_color,1.0);
        return;
    }
    vec3 mapped;
    if (mode == 1) mapped = clamp(hdr_color,0.0,1.0);
    else if (mode == 2) mapped = hdr_color / (hdr_color + vec3(1.0));
    else mapped = vec3(1.0)-exp(-hdr_color * exposure);
    frag_color = vec4(pow(mapped,vec3(1.0/2.2)),1.0);
}
```

![本仓库第 3 页实测，左侧 Reinhard，右侧指数映射，基准曝光为 1](../img/05/07/hdr_curves.png)

在这里我们将 `exposure` 定义为 `uniform`，由应用把基准曝光初值设为 1.0。按住 Q 或 E 可以降低或提高曝光。每帧最多计入 0.1 秒。每累计一秒的调节时间，基准曝光就减半或加倍，直到达到下限或上限。

```cpp
        const comparison& page{pages[page_index]};
        const int direction{glfwGetKey(window, GLFW_KEY_E) - glfwGetKey(window, GLFW_KEY_Q)};
        if (page.left != mapping::clipped && direction != 0) {
            // 每秒一档曝光，减半和加倍所需的时间相同。
            const float next{std::clamp(
                exposure * std::exp2(static_cast<float>(direction) * delta_time), 0.05F, 10.0F)};
            if (next != exposure) {
                exposure = next;
                update_title(window);
            }
        }
```

举例来说，高曝光会使隧道的黑暗部分显示更多的细节，而低曝光会显著减少黑暗区域的细节，但允许我们看到更多明亮区域的细节。下面这组图片展示了在不同曝光值下的隧道。

![上游教学图：hdr_exposure.png](../img/05/07/hdr_exposure.png)

![本仓库第 4 页实测，左侧曝光 0.25，右侧 1](../img/05/07/hdr_low.png)

![本仓库第 5 页实测，左侧曝光 1，右侧 3](../img/05/07/hdr_high.png)

这组图片清晰地展示了HDR渲染的优点。通过改变曝光等级，我们可以看见场景的很多细节，而这些细节可能在LDR渲染中都被丢失了。比如说隧道尽头，在正常曝光下木头结构隐约可见，用低曝光就可以清晰地看见木头的花纹了。对于近处的木头花纹来说，在高曝光下能看得更清楚。

比较时保持灯光、纹理与相机不变，只切换最终映射，才能确认变化来自曝光而非重新调灯。没有 HDR 存储时，被前一阶段钳掉的不同亮值都等于 1，后期降低曝光也不会恢复原来的木纹差异。

你可以在[这里](http://learnopengl.com/code_viewer.php?code=advanced-lighting/hdr "这里")找到这个演示的源码和HDR的[顶点](http://learnopengl.com/code_viewer.php?code=advanced-lighting/hdr&type=vertex "顶点")和[片段](http://learnopengl.com/code_viewer.php?code=advanced-lighting/hdr&type=fragment "片段")着色器。

### HDR 扩展

在这里展示的两个色调映射算法仅仅是大量色调映射算法中的一小部分，这些算法各有长短。一些色调映射算法倾向于特定的颜色或亮度，也有一些算法兼顾低曝光和高曝光下能看到的细节。还有一种技巧被称作自动曝光调整（Automatic Exposure Adjustment），或者叫人眼适应（Eye Adaptation）。它可以检测前一帧场景的亮度，缓慢调整曝光参数，使画面在黑暗区域逐渐变亮，在明亮区域逐渐变暗。

回想一下，当你从一个明亮的地方走进一间很暗的屋子时，眼睛需要一段时间来适应。我们也可以根据场景亮度计算目标曝光，再让当前曝光随时间逐渐接近它。这里输入的是普通颜色贴图，单靠光照计算就能产生 HDR 结果，并不要求先加载 HDR 照片。

HDR 渲染的优点在庞大而复杂的场景中会更明显。但是出于教学目的创建这样复杂的演示场景是很困难的。即使这个隧道很小，也能看出 HDR 渲染的好处。多个光源的贡献可以先叠加起来，光照强度不必受 LDR 上限的限制，最后还可以通过色调映射选择要保留的明暗细节。HDR 渲染也使一些有趣的效果更容易实现，其中一个效果叫做泛光（Bloom），我们将在下一节讨论。

> **本仓库示例**　当前程序用按键和页内倍率控制曝光，没有实现自动曝光。下一篇的泛光可以直接使用保留下来的亮部数值。

> **常见误解：** HDR 不等于泛光，也不等于把画面调得更亮。一个没有光晕的场景仍能通过浮点存储和合适映射保留高亮层次。

> **进阶（存储与输出）：** **浮点缓冲只是颜色链路中的中间表示。** 它避免过早把光照钳在归一化范围，却不会替应用选择曝光、色域和输出编码。调试时先确认附件内部格式及 shader 输出，再看映射曲线，最后检查是否重复编码；如果前一级已经用定点存储丢失信息，后一级再换成浮点纹理也只能保存已经受损的结果，无法逆转截断。

## 附加资源

- [如果不用泛光，HDR 渲染还有好处吗？](http://gamedev.stackexchange.com/questions/62836/does-hdr-rendering-have-any-benefits-if-bloom-wont-be-applied)。一个StackExchange问题，其中有一个答案非常详细地解释HDR渲染的好处。
- [什么是色调映射？它与 HDR 有什么联系？](http://photo.stackexchange.com/questions/7630/what-is-tone-mapping-how-does-it-relate-to-hdr)。另一个非常有趣的答案，用了大量图片解释色调映射。

## 本仓库示例

源码：[main.cpp](../../apps/05_advanced_lighting/07_hdr/main.cpp)，目标 `05_advanced_lighting__07_hdr`。helper 保留在各文件匿名命名空间，不依赖共享源码；GLSL 为内嵌字符串。必需 uniform 在初始化时检查并缓存，资源由上下文有效期内的 RAII 守卫释放。

```powershell
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug --target 05_advanced_lighting__07_hdr
.\build\mingw-gcc-debug\apps\05_advanced_lighting\07_hdr\05_advanced_lighting__07_hdr.exe
```

依赖安装与其他 preset 见[构建指南](../build.md)。直接启动，窗口标题从左到右标明两侧设置。按**空格**循环翻页，WASD 移动，鼠标转向，滚轮调整视野，**Esc** 退出。按住 **Q/E** 调节基准曝光（0.05–10），标题显示的是乘倍率前的值。第 2 页不使用曝光，按 **P** 切换左侧直通与截断。**R** 复位相机、视野和曝光，关闭直通，保留当前页。

| 页 | 左侧 | 右侧 |
| --- | --- | --- |
| 1 | RGBA8，指数映射 | RGBA16F，指数映射 |
| 2 | 截断 + Gamma，P 可改为直通 | Reinhard + Gamma |
| 3 | Reinhard | 指数映射 |
| 4 | 基准曝光 × 0.25 | 基准曝光 |
| 5 | 基准曝光 | 基准曝光 × 3 |

## 本章整体回顾

浮点存储避免过早截断，色调映射负责范围压缩，最终编码负责输出解释；三者不是同一个开关。

图片和示例资源见[图片记录](../img/05/README.md)与[资源来源](../../assets/chapter05_resources.md)。

技术核校：[英文原文](https://learnopengl.com/Advanced-Lighting/HDR)、[OpenGL 3.3 Core 规范](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)、[GLSL 3.30 规范](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)。

下一节：[泛光](08_bloom.md)。
