# 延迟着色法

| 项目 | 信息 |
| --- | --- |
| 原文 | [Deferred-Shading](https://learnopengl.com/Advanced-Lighting/Deferred-Shading) |
| 作者 | Joey de Vries |
| 翻译 | Krasjet |
| 校对 | [KenLee](https://hellokenlee.github.io/) |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/05%20Advanced%20Lighting/08%20Deferred%20Shading/) |
| 本仓库示例 | [main.cpp](../../apps/05_advanced_lighting/09_deferred_shading/main.cpp) |

> **译注**　中文站提示本节暂未完全重写，建议对照[英文原文](https://learnopengl.com/Advanced-Lighting/Deferred-Shading)阅读。中文站也提醒，重写前报告的问题可能会延后处理。

我们一直使用的光照方式叫做**正向渲染**（Forward Rendering），或者**正向着色**（Forward Shading）。它是渲染物体的一种非常直接的方式。在场景中，我们根据光源照亮一个物体，之后再渲染下一个物体，以此类推。

它非常容易理解，也很容易实现。但是想象一下，如果场景里有很多光源，每个片段都要遍历所有光源，这将是非常多的计算！而且，有些已经计算过光照的片段还可能被后面绘制的物体覆盖。当多个物体重叠在同一个像素上时，我们说这里的深度复杂度（Depth Complexity）很高。

**延迟着色**（Deferred Shading），或者说**延迟渲染**（Deferred Rendering），给我们优化拥有大量光源的场景提供了另一种选择。如果再限制每个像素需要考虑的光源数，就有机会在有上百甚至上千盏灯的场景中保持可接受的帧率。下面这张图片包含了 1874 个点光源，它是使用延迟着色完成的（图片来源为 Hannes Nevalainen）。

![上游教学图：deferred_example.png](../img/05/09/deferred_example.png)

延迟着色背后的想法，就是把光照这样计算量较大的操作推迟到后面进行。它包含两个处理阶段（Pass）。在第一个几何处理阶段（Geometry Pass）中，我们先渲染场景一次，获取物体的各种几何和材质信息，并储存在一系列叫做 **G 缓冲**（G-buffer）的纹理中。想想位置向量、颜色向量、法向量和镜面反射强度。下面是一帧中 G 缓冲的内容。

![上游教学图：deferred_g_buffer.png](../img/05/09/deferred_g_buffer.png)

在第二个光照处理阶段（Lighting Pass）中，我们绘制一个覆盖屏幕的四边形。对每个像素，我们从 G 缓冲中获取刚刚储存的几何和材质信息，把它们作为光照算法的输入。我们把几何处理和光照计算分开了。光照计算过程还是和我们以前一样，但是现在我们需要从对应的 G 缓冲纹理中获取逐片段的输入变量。

下面这幅图片很好地展示了延迟着色法的整个过程。

![上游教学图：deferred_overview.png](../img/05/09/deferred_overview.png)

这种渲染方法一个很大的好处就是，在我们这里的不透明场景中，深度测试已经替我们选出了最近的表面。想一想，如果有五个物体重叠在同一个像素上，铺屏光照处理阶段只需要对最后留下来的那个表面计算光照。除此之外，延迟渲染还允许我们做更多的优化，从而渲染更多的光源。

当然这种方法也有几个缺点。由于 G 缓冲要求我们在纹理中储存相对较多的场景数据，这会消耗比较多的显存，尤其是位置向量之类需要高精度的数据。另外，这里只保留了最前面的片段信息，不能直接像之前那样混合多个透明表面。要使用 MSAA，也需要考虑怎样保存和处理同一像素中的多个样本。针对这几个问题我们可以做一些变通，这些我们留到教程的最后讨论。

在几何处理阶段中填充 G 缓冲时，我们直接储存位置、颜色和法线等信息，省去了这一步的光照运算。在此基础上使用多渲染目标（Multiple Render Targets，MRT）技术，我们甚至可以在一次几何处理中完成所有这些工作。

> **本仓库示例**　上图之前的多光源场景用来说明原理。本例使用 32 盏点光源和九个导入的木箱，依次演示几何记录、逐像素光照、正向叠加、半径裁剪与球形光体积。OpenGL 管理多个渲染目标和附件读写，驱动运行着色器，应用定义每个通道的含义和坐标空间，GLFW 提供窗口与上下文。

> **补充（性能）**　提前深度测试、深度预遍和光源剔除也可以减少正向渲染的工作量。图中能显示多少盏灯并不能单独证明哪种方法更快。

```mermaid
flowchart LR
    A[模型与材质] --> B[几何阶段与深度测试]
    B --> C[G 位置/法线/反照率与镜面]
    C --> D[全屏光照或球形光体积]
    B --> E[几何深度]
    D --> F[线性光照目标]
    E --> G[复制到同格式光照深度附件]
    G --> H[正向光源标记]
    F --> H
    H --> I[最后色调映射与输出编码]
```

延迟光照可避免对许多最终不可见的表面重复做昂贵照明，但几何阶段仍可能发生覆盖和写入，G 缓冲也有带宽与显存成本。它不是保证每个屏幕像素在整帧只运行一次片段着色器。

## G 缓冲

**G 缓冲**（G-buffer）是用来储存光照相关数据、供最后的光照处理阶段使用的一组纹理的总称。趁此机会，让我们顺便复习一下在正向渲染中使用 Blinn-Phong 模型照亮一个片段所需要的数据。

- 一个 3D **位置**向量，用来计算指向光源和观察者的方向。
- 一个 RGB 漫反射**颜色**向量，也就是反照率（Albedo）。
- 一个 3D **法向量**，用来确定表面的朝向。
- 一个镜面强度（Specular Intensity）浮点值。
- 所有光源的位置和颜色向量。
- 玩家或者观察者的位置向量。

有了这些数据，我们就能使用前面学到的光照算法了。但是，这些数据都需要写入 G 缓冲吗？前四项会逐片段变化，适合储存在纹理中。光源和观察者的位置等参数可以通过 uniform 提供，不必在每个像素中重复储存。

如果我们能把这些数据传输到最后的延迟光照处理阶段中，我们就能计算熟悉的布林–冯氏光照（Blinn-Phong Lighting），尽管我们只是在渲染一个二维四边形。

纹理除了储存颜色，还可以储存位置、方向等数值。因为 G 缓冲纹理和光照处理阶段中的四边形覆盖的像素区域一样大，我们可以让屏幕上的像素与纹理中的纹素一一对应。整个过程在伪代码中会是这样的。

下面是概念伪代码，假设场景、帧缓冲和着色器已经准备好。

```text
每一帧
    绑定 G 缓冲，清除颜色和深度，启用几何阶段的程序
    对每个不透明物体
        设置变换和材质，绘制物体
    切换到光照目标，清除颜色，启用光照程序
    绑定 G 缓冲中的纹理，设置光源和观察者参数
    绘制铺屏四边形
```

对于每一个片段我们需要储存一个**位置**向量、一个**法向量**、一个**颜色**向量和一个镜面强度值。我们可以再次使用**多渲染目标**在一次几何处理中写入多个颜色缓冲，在之前的[泛光教程](08_bloom.md)中我们也简单地提及了它。

对于几何处理阶段，我们首先需要初始化一个帧缓冲对象，我们很直观地称它为 `g_buffer`。它包含多个颜色缓冲和一个单独的深度/模板渲染缓冲对象。对于位置和法线，我们希望使用高精度的纹理（每分量 16 或 32 位的浮点数），而对于反照率和镜面强度，使用每分量 8 位的无符号归一化定点数就够了。

本例三个颜色附件分别是：

| 附件 | 格式 | 分量含义 |
| --- | --- | --- |
| 0 | RGBA16F | RGB 世界位置，A=1 表示有效几何 |
| 1 | RGBA16F | RGB 世界法线，A 保留 |
| 2 | RGBA8 | RGB 线性反照率，A 为镜面强度 |

原例使用 RGB 浮点位置和法线，本仓库选 RGBA16F 并使用有效性标记，避免背景零向量被当成几何法线归一化。名义颜色存储为每像素 20 字节，另有深度/模板；真实分配、缓存与带宽仍由实现决定。RGBA8 是归一化定点，不是“每分量八位浮点”。

下面的代码都取自 [09_deferred_shading/main.cpp](../../apps/05_advanced_lighting/09_deferred_shading/main.cpp)。主循环按单侧画面的大小准备 G 缓冲和光照目标。

```cpp
        constexpr std::array<GLint, 3> g_formats{GL_RGBA16F, GL_RGBA16F, GL_RGBA8};
        constexpr std::array<GLint, 1> color_format{GL_RGBA16F};
        if (!resize_target(resources, g_buffer, size, size, g_formats, true) ||
            !resize_target(resources, lighting_target, size, size, color_format, true))
            return EXIT_FAILURE;
```

看一看 `resize_target` 是怎样依次附加位置、法线和材质纹理，选择绘制缓冲，再检查完整性的。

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
        }
        if (depth) {
            // OpenGL: 选择随后分配存储或挂接附件的 RBO。
            glBindRenderbuffer(GL_RENDERBUFFER, target.depth_stencil);
            glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, width, height);
            // OpenGL: 将 RBO 存储挂接到当前 FBO 的指定附件点。
            glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER,
                                      target.depth_stencil);
        }
        constexpr std::array<GLenum, 3> attachments{GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1,
                                                    GL_COLOR_ATTACHMENT2};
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

由于我们使用了多渲染目标，需要显式地通过 `glDrawBuffers` 告诉 OpenGL 要向哪些颜色附件写入数据。这里 `location` 是绘制缓冲列表的下标。G 缓冲使用最近过滤，避免在不相关的几何边界之间混合位置或法线。

接下来我们需要把这些数据渲染到 G 缓冲中。假设每个物体都有漫反射贴图、法线和镜面强度贴图，几何阶段的片段着色器如下。

```glsl
#version 330 core
in VertexData { vec3 position; vec3 normal; vec2 tex_coord; } vertex_in;
layout(location=0) out vec4 g_position;
layout(location=1) out vec4 g_normal;
layout(location=2) out vec4 g_albedo_spec;
uniform sampler2D diffuse_texture;
uniform sampler2D specular_texture;
void main() {
    g_position = vec4(vertex_in.position,1.0);
    g_normal = vec4(normalize(vertex_in.normal),1.0);
    g_albedo_spec = vec4(texture(diffuse_texture,vertex_in.tex_coord).rgb,
                         texture(specular_texture,vertex_in.tex_coord).r);
}
```

注意我们并没有把镜面强度储存到一个单独的颜色缓冲纹理中，因为我们可以把这个浮点值放到反照率纹理的 alpha 分量中。随着延迟渲染管线变得越来越复杂，需要更多的数据时，你会发现更多把数据组合到一张纹理中的方法。

> **原空间提醒：** 本篇记录世界位置和世界法线，灯光与相机也在世界空间。下一篇 SSAO 改为观察空间，是整条计算链路的约定变更，不能只把 G 缓冲中其中一张图换空间。

如果我们现在把一组纳米装模型渲染到 G 缓冲，再把各个颜色附件一个一个显示在铺屏四边形上，就会看到下面这样的画面。

![上游教学图：deferred_g_buffer.png](../img/05/09/deferred_g_buffer.png)

试着判断世界空间位置和法线是否正确。比如说，指向右侧的法线会有较大的红色分量。从场景原点向右移动，位置向量的 X 分量也会增大。

本仓库用 Assimp 导入木箱，按 3×3 阵列绘制。`load_geometry` 把节点变换烘焙到顶点中，按图元类型分开网格，只上传三角形。第 2 页右侧显示法线，第 3 页显示材质。可以用这两页分别检查导入的数据。箱子朝向不同的面应当显示不同的法线颜色，镜面遮罩的亮边应当与漫反射图中的箱框对齐。

这也解释了为什么加载时要检查法线和 UV。几何遍把法线写入一个附件，又要用 UV 采样漫反射贴图和镜面贴图，把它们放入另一个附件的 RGB 和 Alpha 通道。若三角形网格缺少这些属性，程序会报告模型路径和网格编号。

```cpp
        glBindFramebuffer(GL_FRAMEBUFFER, g_buffer.framebuffer);
        glEnable(GL_DEPTH_TEST);
        // OpenGL: 位置附件的 alpha 为零表示这里没有几何体。
        glClearColor(0.0F, 0.0F, 0.0F, 0.0F);
        // OpenGL: 清除当前绘制目标的所选缓冲，仍受写掩码约束。
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glUseProgram(geometry_program.id);
        set_mat4(geometry_program, "view", view);
        set_mat4(geometry_program, "projection", projection);
        set_int(geometry_program, "diffuse_texture", 0);
        set_int(geometry_program, "specular_texture", 1);
        bind_texture(0, diffuse);
        bind_texture(1, specular);
        draw_object(
            geometry_program, quad,
            glm::scale(glm::rotate(glm::mat4{1.0F}, glm::radians(-90.0F), {1.0F, 0.0F, 0.0F}),
                       {6.0F, 6.0F, 1.0F}));
        for (int x{-1}; x <= 1; ++x)
            for (int z{-1}; z <= 1; ++z) {
                for (const mesh& part : imported)
                    draw_object(geometry_program, part,
                                model_matrix({static_cast<float>(x) * 2.0F, 0.65F,
                                              static_cast<float>(z) * 2.0F},
                                             glm::vec3{1.3F}, 0.2F));
            }
```

第 2 页左侧显示位置各分量的绝对值乘以 0.15，所以从原点向左走也会增加红色分量。右侧将法线从 $[-1,1]$ 映射到 $[0,1]$，朝上的顶面偏绿。第 3 页把同一张材质纹理拆开来看，注意木箱边框和中心的镜面强度有什么不同。

![本仓库第 2 页实测，左侧世界位置，右侧世界法线](../img/05/09/deferred_geometry.png)

![本仓库第 3 页实测，左侧反照率，右侧镜面强度](../img/05/09/deferred_material.png)

一旦你对 G 缓冲中的内容满意了，我们就该进入下一步，光照处理阶段了。

## 延迟光照处理阶段

现在我们已经有了一大堆的片段数据储存在 G 缓冲中供我们处置。我们可以逐个像素地遍历各个 G 缓冲纹理，并将储存在它们里面的内容作为光照算法的输入，计算场景最终的光照颜色。

对于这个光照处理阶段，我们将会渲染一个全屏四边形（有一点像后期处理效果），在每个像素上运行光照计算。想一想，如果在几何处理阶段一个像素上先后画了三个互相遮挡的物体，到了这个阶段我们需要计算几次光照？对于这里的单层 G 缓冲，我们只需要对最后留下的那一个表面计算一次。

> **本仓库示例**　绑定三张 G 缓冲纹理，在铺屏片段中读取世界位置 P、法线 N、反照率与镜面强度，仍按上一章的方法构造 L、V、H，计算每盏灯的贡献。变化的是光照输入的来源，并非反射方程本身。

我们在渲染之前绑定 G 缓冲中所有相关的纹理，并且把光照相关的 `uniform` 变量传给着色器。这个局部函数供铺屏和球体两条路径使用。

```cpp
        const auto configure_lighting = [&](const shader_program& program) {
            glUseProgram(program.id);
            set_int(program, "g_position", 0);
            set_int(program, "g_normal", 1);
            set_int(program, "g_albedo_spec", 2);
            set_vec3(program, "camera_pos", camera_position);
            bind_texture(0, g_buffer.colors[0]);
            bind_texture(1, g_buffer.colors[1]);
            bind_texture(2, g_buffer.colors[2]);
        };
```

在左右两侧各自的绘制循环里，我们先用下面的代码渲染铺屏四边形。第 1 页右侧走普通的 32 灯光照分支。

```cpp
            glViewport(0, 0, size, size);
            glBindFramebuffer(GL_FRAMEBUFFER, lighting_target.framebuffer);
            glDisable(GL_DEPTH_TEST);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            configure_lighting(lighting_program);
            // OpenGL: 铺屏路径一次传入 32 盏灯，球体路径先画一次环境光。
            glUniform3fv(lighting_program.uniforms.at("light_positions[0]"), 32,
                         glm::value_ptr(positions[0]));
            glUniform3fv(lighting_program.uniforms.at("light_colors[0]"), 32,
                         glm::value_ptr(colors[0]));
            glUniform1fv(lighting_program.uniforms.at("light_radii[0]"), 32, radii.data());
            const stage base{volumes ? stage::ambient
                                     : (current == stage::no_depth || current == stage::markers
                                            ? stage::lit
                                            : current)};
            set_int(lighting_program, "mode", static_cast<int>(base));
            draw_mesh(quad);
```

光照处理阶段的片段着色器和我们之前在光照教程中用的非常相似。先看 `mode` 为 0 的情形。其他分支用来单独查看各张纹理、绘制环境光和演示后面的半径测试。

```glsl
#version 330 core
in vec2 tex_coord;
out vec4 frag_color;
uniform sampler2D g_position;
uniform sampler2D g_normal;
uniform sampler2D g_albedo_spec;
uniform vec3 camera_pos;
uniform vec3 light_positions[32];
uniform vec3 light_colors[32];
uniform float light_radii[32];
uniform int mode;

void main() {
    vec2 uv = tex_coord;
    vec4 position_data = texture(g_position,uv);
    if (position_data.a == 0.0) { frag_color = vec4(0.01,0.015,0.02,1.0); return; }
    vec3 position = position_data.xyz;
    vec3 normal = normalize(texture(g_normal,uv).xyz);
    vec4 material = texture(g_albedo_spec,uv);
    if (mode == 1) { frag_color = vec4(abs(position) * 0.15,1.0); return; }
    if (mode == 2) { frag_color = vec4(normal * 0.5 + 0.5,1.0); return; }
    if (mode == 3) { frag_color = vec4(material.rgb,1.0); return; }
    if (mode == 4) { frag_color = vec4(vec3(material.a),1.0); return; }
    vec3 color = material.rgb * 0.06;
    if (mode == 5) { frag_color = vec4(color,1.0); return; }
    vec3 view_dir = normalize(camera_pos-position);
    for (int i=0; i<32; ++i) {

        vec3 delta = light_positions[i]-position;
        float distance_to_light = length(delta);
        if (mode == 6 && distance_to_light > light_radii[i]) continue;
        vec3 light_dir = normalize(delta);
        float diffuse = max(dot(normal,light_dir),0.0);
        float specular = diffuse > 0.0 ? pow(max(dot(normal,normalize(light_dir+view_dir)),0.0),32.0) : 0.0;
        float attenuation = 1.0 / (1.0 + 0.7 * distance_to_light + 1.8 * distance_to_light * distance_to_light);
        color += (material.rgb * diffuse + vec3(material.a * specular)) * light_colors[i] * attenuation;
    }
    frag_color = vec4(color,1.0);
}
```

光照处理阶段的着色器接受三个代表 G 缓冲的采样器。使用当前片段的纹理坐标采样这些纹理，我们就能读出几何阶段存下来的数据。注意我们从 `g_albedo_spec` 纹理中同时获取了反照率和镜面强度。背景由位置附件的 A=0 区分，在归一化法线之前就返回了。

因为我们现在已经有了计算 Blinn-Phong 光照所必需的逐片段变量和相关的 `uniform`，我们可以沿用之前的光照公式。运行一个包含 32 个小光源的简单演示，结果会像下面这样。

![上游教学图：deferred_shading.png](../img/05/09/deferred_shading.png)

![本仓库第 1 页实测，左侧反照率，右侧 32 盏灯照亮的木箱](../img/05/09/09_deferred_shading.png)

你可以在以下位置找到原演示的完整[源代码](http://learnopengl.com/code_viewer.php?code=advanced-lighting/deferred)，和几何渲染阶段的[顶点](http://learnopengl.com/code_viewer.php?code=advanced-lighting/deferred_geometry&type=vertex)和[片段](http://learnopengl.com/code_viewer.php?code=advanced-lighting/deferred_geometry&type=fragment)着色器，还有光照渲染阶段的[顶点](http://learnopengl.com/code_viewer.php?code=advanced-lighting/deferred&type=vertex)和[片段](http://learnopengl.com/code_viewer.php?code=advanced-lighting/deferred&type=fragment)着色器。

这种单层 G 缓冲只记录最近表面，不能直接表达一般透明[混合](../04_advanced_opengl/03_blending.md)所需要的多个深度层；也难以用少量固定通道表达任意材质模型。可将材质编号或额外参数打包进去，但会改变存储与程序组织。常见做法是延迟处理适合的物体，再正向处理透明、特殊材质或光源标记。

为了克服这些缺点，特别是混合的问题，我们通常把渲染器分成两个部分。一个是延迟渲染的部分，另一个是专门为了混合或其他不适合这条延迟渲染管线的着色效果而设计的正向渲染部分。为了展示这是如何工作的，我们将用一个特殊的着色器把光源画成输出灯光颜色的小立方体。

## 结合延迟渲染与正向渲染

现在我们想把每个光源画成一个 3D 立方体，放在光源的位置上，发出光源的颜色。我们只需要在完成延迟光照之后，像往常一样正向渲染这些小立方体就行了，对吧？

```cpp
                glEnable(GL_DEPTH_TEST);
                glUseProgram(marker_program.id);
                set_mat4(marker_program, "view", view);
                set_mat4(marker_program, "projection", projection);
                for (std::size_t index{0U}; index < positions.size(); ++index) {
                    set_vec3(marker_program, "light_color", colors[index]);
                    draw_object(marker_program, cube,
                                model_matrix(positions[index], glm::vec3{0.12F}));
                }
```

![本仓库第 4 页实测，左侧延迟光照，右侧再正向绘制光源标记](../img/05/09/deferred_markers.png)

试试第 5 页左侧。仔细看看那些本应藏在箱子后面的小立方体，为什么它们会显示在箱子前面呢？

![上游教学图：deferred_lights_no_depth.png](../img/05/09/deferred_lights_no_depth.png)

几何阶段的深度保存在 G 缓冲所用的帧缓冲中。绘制光源标记时，我们已经切换到了另一个绘制目标。如果那里还保留着刚清除过的深度值，深度测试就不知道场景中的箱子在哪里了。

解决方法是把几何遍留下的深度复制到正向绘制所在的目标，再启用深度测试。本仓库在两个自建目标间复制，它们都显式使用相同 D24S8 和尺寸；这样避免假设窗口默认深度格式恰好匹配。

我们可以使用 `glBlitFramebuffer` 把一个帧缓冲中指定区域的内容复制到另一个帧缓冲的指定区域。还记得我们在[抗锯齿](../04_advanced_opengl/11_anti_aliasing.md)教程中用它解析多重采样帧缓冲吗？这里也是一样，我们要指定一个读帧缓冲（Read Framebuffer）和一个绘制帧缓冲（Draw Framebuffer）。下面这段代码在刚才绘制立方体的代码之前执行。

```cpp
                if (current != stage::no_depth) {
                    // OpenGL: 两个自建目标使用相同 D24S8 格式和尺寸，保证深度 blit 兼容。
                    glBindFramebuffer(GL_READ_FRAMEBUFFER, g_buffer.framebuffer);
                    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, lighting_target.framebuffer);
                    // OpenGL: 在显式读/写 FBO 之间复制指定区域，过滤与格式须兼容。
                    glBlitFramebuffer(0, 0, size, size, 0, 0, size, size, GL_DEPTH_BUFFER_BIT,
                                      GL_NEAREST);
                    glBindFramebuffer(GL_FRAMEBUFFER, lighting_target.framebuffer);
                }
```

在这里我们复制整个读帧缓冲的深度信息。`GL_DEPTH_BUFFER_BIT` 选择深度，过滤方式必须用 `GL_NEAREST`。同一个函数也可以复制颜色或模板，需选择相应的掩码并满足格式和过滤限制。

若直接复制到默认窗口，也必须检查源/目标深度格式、尺寸和采样数的兼容性，不能把任意两张深度附件 blit 看作总是合法。随后再绘制光源标记，它们就能被场景遮挡。

![上游教学图：deferred_lights_depth.png](../img/05/09/deferred_lights_depth.png)

![本仓库第 5 页实测，左侧未复制深度，右侧已复制，注意前排中间箱子上的粉色方块](../img/05/09/deferred_depth_copy.png)

你可以在[这里](http://learnopengl.com/code_viewer.php?code=advanced-lighting/deferred_light_cube)找到原演示的源代码，还有光立方体的[顶点](http://learnopengl.com/code_viewer.php?code=advanced-lighting/deferred_light_cube&type=vertex)和[片段](http://learnopengl.com/code_viewer.php?code=advanced-lighting/deferred_light_cube&type=fragment)着色器。

有了这种方法，我们就能够结合延迟着色法和正向着色法了。本例标记仍画到线性浮点光照目标，最后统一色调映射和编码；不是先把延迟场景编码，再叠加一批未编码颜色。透明物体还需要自己的排序、深度写入和混合策略，复制深度只解决其中的可见性输入。

## 更多的光源

到目前为止，我们仍然在为每个可见像素遍历所有的灯。想象一下场景中有一盏很小的灯，房间另一头的片段还需要为它做完整的光照计算吗？

假设有 10 000 个片段需要着色，每个片段都遍历本例的 32 盏灯，一共要检查 320 000 对片段与光源。即使几何阶段已经排除了被遮挡的表面，这个循环仍然会处理远处的灯。若先算距离再跳过远处的灯，可以省下后续的光照运算，但还要逐灯检查距离。能不能在调用片段着色器之前，就把这盏小灯的工作范围缩小到屏幕上的一小片区域？

**光体积**（Light Volume）背后的想法就是计算光源的有效影响范围。大部分局部光源都使用了某种形式的衰减。我们可以选定一个足够小的阈值，算出贡献降到这个阈值时的距离。对于向各个方向均匀发光的点光源，这个距离就是球形光体积的半径。接下来只对这个体积内的片段计算这盏灯的光照。

这个方法的难点基本上就是找出一个光源的光体积有多大，或者说它的半径是多少。

### 计算一个光源的体积或半径

为了得到光体积的半径，我们要选一个可以认为已经足够暗的亮度，比如 0.03。回想一下在[投光物](../02_lighting/05_light_casters.md)这一节中介绍的衰减方程。把它乘上光源强度 $I$，就得到距离 $d$ 处的强度估计。

$$F(d)=\frac{I}{K_c+K_ld+K_qd^2}.$$

对于正的强度与正常系数，它一般不会在有限距离严格等于 0，所以先指定可忽略阈值 $\epsilon>0$。令最强颜色通道为 $I_{max}$，本例沿用 $\epsilon=5/256$：

$$\epsilon=\frac{I_{max}}{K_c+K_ld+K_qd^2}.$$

这里选择最亮的颜色分量，是因为在相同的衰减下，这个分量最晚降到阈值。取 256 是借用每个 8 位分量有 256 种取值的直觉。

> **原阈值提示与修订：** 阈值较低时半径扩大、工作增加，较高时裁剪更积极也更易出现边界截断。5/256 是教学阈值，不是由八位输出自动推导出的精确线性亮度步长；最终 Gamma 与色调映射还会改变其可见程度，多个微弱灯的累积也可能变得明显。

先把分母记作 $A(d)=K_c+K_ld+K_qd^2$。代入选定的阈值，在等式两边同乘正数 $A(d)$，再同乘 256，就能消去两个分母：

$$
\begin{aligned}
\frac{5}{256} &= \frac{I_{max}}{A(d)} \\
\frac{5}{256}A(d) &= I_{max} \\
5A(d) &= 256I_{max} \\
A(d) &= \frac{256}{5}I_{max}.
\end{aligned}
$$

这里的 $256/5$ 正是阈值的倒数。换回一般的 $\epsilon$，展开 $A(d)$，再把右边的常数项移到左边，依次得到

$$K_c+K_ld+K_qd^2=I_{max}/\epsilon,$$

$$K_qd^2+K_ld+K_c-I_{max}/\epsilon=0.$$

最后的方程具有 $ax^2+bx+c=0$ 的形式。我们可以用求根公式来解这个二次方程。当 $K_q>0$ 且存在正根时，取

$$r=\frac{-K_l+\sqrt{K_l^2-4K_q(K_c-I_{max}/\epsilon)}}{2K_q}.$$

本例固定 $K_c=1,K_l=0.7,K_q=1.8$ 并计算每个光源的半径。比如最亮通道的强度为 1 时，要解的就是 $1.8d^2+0.7d-50.2=0$，正根约为 $5.09$。把它代回衰减公式，得到约 $0.0195$，与 $5/256$ 相符。一般实现还应处理零二次项、负判别式和阈值高于源强度等情况。

```cpp
    std::array<glm::vec3, 32> positions{};
    std::array<glm::vec3, 32> colors{};
    std::array<float, 32> radii{};
    std::mt19937 generator{42U};
    std::uniform_real_distribution<float> random{0.0F, 1.0F};
    for (std::size_t index{0U}; index < positions.size(); ++index) {
        positions[index] = {random(generator) * 8.0F - 4.0F, random(generator) * 2.5F + 0.5F,
                            random(generator) * 8.0F - 4.0F};
        colors[index] = {random(generator) * 2.0F + 0.5F, random(generator) * 2.0F + 0.5F,
                         random(generator) * 2.0F + 0.5F};
        const float intensity{std::max({colors[index].r, colors[index].g, colors[index].b})};
        constexpr float linear{0.7F};
        constexpr float quadratic{1.8F};
        const float discriminant{linear * linear -
                                 4.0F * quadratic * (1.0F - intensity * 256.0F / 5.0F)};
        radii[index] = (-linear + std::sqrt(std::max(discriminant, 0.0F))) / (2.0F * quadratic);
    }
    static_assert(sizeof(glm::vec3) == 3U * sizeof(float));
```

半径取决于光源的最大强度和衰减系数。换一组参数，就不能指望半径总会落在 1 到 5 之间。

对于场景中的每个光源，我们都计算它的半径，并仅在片段位于光体积内部时才计算该光源的光照。回到上面的铺屏着色器，看看第 6 页右侧启用的分支。

```glsl
        vec3 delta = light_positions[i]-position;
        float distance_to_light = length(delta);
        if (mode == 6 && distance_to_light > light_radii[i]) continue;
```

这一次物体只对所在光体积的光源计算光照。对比近处的地板，很多盏灯被省略的小贡献加在一起也能看出差别。

![本仓库第 6 页实测，左侧完整光照，右侧按半径跳过远处的光源](../img/05/09/deferred_radius.png)

你可以在[这里](http://learnopengl.com/code_viewer.php?code=advanced-lighting/deferred_final)找到原演示最终的源码，并且还有更新的光照渲染阶段的[片段着色器](http://learnopengl.com/code_viewer.php?code=advanced-lighting/deferred_final&type=fragment)。

### 真正使用光体积

上面的着色器仍然需要对每个像素遍历所有光源。GPU 通常会并行处理一组片段。如果相邻片段进入不同的分支，有些执行单元可能要等待另一条路径完成。如果整组都可以跳过计算，分支就可能很有效。因此不能说 GPU 一定会执行所有分支，半径测试能否加速还得测量。

使用光体积的另一种方法是渲染一个实际的球体，并根据光体积的半径缩放。球心放在光源的位置，我们使用与之前大体相同的延迟光照算法来渲染球体。这样就可以跳过球体投影之外的像素。下面这幅图展示了这一技巧。

![上游教学图：deferred_light_volume_rendered.png](../img/05/09/deferred_light_volume_rendered.png)

球的投影能告诉我们哪些视线可能穿过它。可是一条视线穿过球，看到的物体就一定在球里吗？第 7 页用半径为 2.5 的示意球来回答这个问题。右侧再从 G 缓冲取出可见表面的位置，检查它到球心的距离。

![本仓库第 7 页实测，左侧球体投影，右侧只标出球内可见表面](../img/05/09/deferred_volume_mask.png)

看一看球体的片段着色器。左右两侧都先在原点为零的离屏视口绘制，所以用 `gl_FragCoord.xy` 除以单侧尺寸就能取得 G 缓冲的纹理坐标。`mask` 为 1 和 2 时分别画出上面两张示意图，为 0 时只计算当前这一盏灯的贡献。

```glsl
#version 330 core
uniform vec2 frame_size;
out vec4 frag_color;
uniform sampler2D g_position;
uniform sampler2D g_normal;
uniform sampler2D g_albedo_spec;
uniform vec3 camera_pos;
uniform vec3 light_position;
uniform vec3 light_color;
uniform float light_radius;
uniform int mask;
void main() {
    vec2 uv = gl_FragCoord.xy / frame_size;
    vec4 position_data = texture(g_position,uv);
    if (mask == 1) { frag_color = vec4(0.1,0.6,1.0,1.0); return; }
    if (position_data.a == 0.0) discard;
    vec3 position = position_data.xyz;
    vec3 delta = light_position-position;
    float distance_to_light = length(delta);
    if (distance_to_light > light_radius) discard;
    if (mask == 2) { frag_color = vec4(0.1,0.6,1.0,1.0); return; }
    vec3 normal = normalize(texture(g_normal,uv).xyz);
    vec4 material = texture(g_albedo_spec,uv);
    vec3 view_dir = normalize(camera_pos-position);
    vec3 light_dir = normalize(delta);
    float diffuse = max(dot(normal,light_dir),0.0);
    float specular = diffuse > 0.0 ? pow(max(dot(normal,normalize(light_dir+view_dir)),0.0),32.0) : 0.0;
    float attenuation = 1.0 / (1.0 + 0.7 * distance_to_light + 1.8 * distance_to_light * distance_to_light);
    vec3 color = (material.rgb * diffuse + vec3(material.a * specular)) * light_color * attenuation;
    frag_color = vec4(color,1.0);
}
```

第 8 页右侧先绘制一次环境光，再把这个方法应用到场景中的每个光源上，所得的片段用加法混合在一起。球面用三角形近似，绘制时半径放大 2%，距离检查仍使用原来的半径。

```cpp
            if (volumes) {
                configure_lighting(volume_program);
                set_mat4(volume_program, "view", view);
                set_mat4(volume_program, "projection", projection);
                set_int(volume_program, "mask", mask ? (current == stage::projection ? 1 : 2) : 0);
                // OpenGL: gl_FragCoord 相对于原点为零的离屏视口。
                glUniform2f(volume_program.uniforms.at("frame_size"), static_cast<float>(size),
                            static_cast<float>(size));
                // OpenGL: 保留退出面，相机在球内时也能覆盖视线穿过的区域。
                glEnable(GL_CULL_FACE);
                glCullFace(GL_FRONT);
                // OpenGL: 在线性浮点目标中逐灯相加。
                glEnable(GL_BLEND);
                glBlendEquation(GL_FUNC_ADD);
                glBlendFunc(GL_ONE, GL_ONE);
                const auto draw_light = [&](glm::vec3 position, glm::vec3 color, float radius) {
                    set_vec3(volume_program, "light_position", position);
                    set_vec3(volume_program, "light_color", color);
                    set_float(volume_program, "light_radius", radius);
                    // 略微外扩三角网格，避免内接多面体遗漏球面边缘，实际半径仍由片段判断。
                    draw_object(volume_program, sphere,
                                model_matrix(position, glm::vec3{radius * 1.02F}));
                };
                if (mask) {
                    // 固定示意球便于观察投影覆盖与三维距离测试的区别。
                    draw_light({0.0F, 1.4F, 0.0F}, glm::vec3{1.0F}, 2.5F);
                } else {
                    for (std::size_t index{0U}; index < positions.size(); ++index)
                        draw_light(positions[index], colors[index], radii[index]);
                }
                glDisable(GL_BLEND);
                glDisable(GL_CULL_FACE);
                glCullFace(GL_BACK);
            }
```

![本仓库第 8 页实测，左侧铺屏半径判断，右侧逐球累加，比较两侧照明是否一致](../img/05/09/deferred_volumes.png)

球体减少的是与光源不相关的像素调用，不能把全部复杂度笼统写成“对象数乘光源数变为二者相加”：真实成本还包括几何遍、各光体积投影面积、重叠、带宽和混合。若球覆盖整屏，收益可能很小。

本例关闭深度测试，只画球体背面，使用 G 缓冲位置判断是否位于球内；相机进入球体仍可看到退出面。球面需在视锥内，远裁剪等情况仍要处理。更一般的引擎也可使用模板体积技巧。剔除或深度策略若不正确，可能把同一盏灯加两次，或在相机入球时让它消失。

还有两个值得了解的方向。deferred lighting/light pre-pass 可先聚合照明再结合材质；tile-based deferred shading 按屏幕小块组织相关灯光，降低每个像素的候选集合。这些是进一步架构，不是本例的球体路径已经实现的功能。

## 延迟渲染 vs 正向渲染

小场景、灯光少或材质复杂时，G 缓冲成本可能超过省下的照明工作；大规模可见几何与灯光分配则可能更适合延迟管线。不能仅由“正向/延迟”标签判断性能。透明通常仍与正向管线配合，材质表达需要提前设计通道预算。

基础单采样 G 缓冲不直接提供普通正向 MSAA 的处理方式，但“延迟渲染不能使用 MSAA”不准确：可用多采样附件与按样本处理/边缘选择等方式实现，代价和复杂度更高。本仓库仍使用单采样，不宣称已经实现这些扩展。

法线贴图可在几何遍先通过 TBN 把采样法线变到统一空间，写入法线附件；视差映射则先得到新 UV，再采样材质各项。之后的照明程序可保持相同输入约定。这个例子说明延迟的是照明，不是限制所有表面必须只有一根未扰动的法线。

> **常见误解：** G 缓冲存的是可见表面的数据，不是完整场景模型，也不等同于所有图层的材质列表。把它用于后处理时必须尊重背景、边界、遮挡和坐标空间。

> **进阶（数据布局）：** **G 缓冲的每个通道都应有明确单位和有效性约定。** 浮点位置、单位法线、线性颜色和经验镜面强度虽然都能放在纹理里，却不能以同一种方式过滤或编码。压缩通道可以省带宽，但同时会引入重建成本和误差。先建立可显示、可检查的完整布局，再有依据地尝试法线编码或由深度重建位置，比分不清数据意义时先压缩更容易验证。

## 附加资源

- [Tutorial 35: Deferred Shading - Part 1](http://ogldev.atspace.co.uk/www/tutorial35/tutorial35.html)。OGLDev的一个分成三部分的延迟着色法教程。在Part 2和3中介绍了渲染光体积
- [Deferred Rendering for Current and Future Rendering Pipelines](https://software.intel.com/sites/default/files/m/d/4/1/d/8/lauritzen_deferred_shading_siggraph_2010.pdf)。Andrew Lauritzen的幻灯片，讨论了高级切片式延迟着色法和延迟光照

## 本仓库示例

源码：[main.cpp](../../apps/05_advanced_lighting/09_deferred_shading/main.cpp)，目标 `05_advanced_lighting__09_deferred_shading`。helper 保留在各文件匿名命名空间，不依赖共享源码；GLSL 为内嵌字符串。必需 uniform 在初始化时检查并缓存，资源由上下文有效期内的 RAII 守卫释放。

```powershell
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug --target 05_advanced_lighting__09_deferred_shading
.\build\mingw-gcc-debug\apps\05_advanced_lighting\09_deferred_shading\05_advanced_lighting__09_deferred_shading.exe
```

依赖安装与其他 preset 见[构建指南](../build.md)。直接启动，窗口标题从左到右标明两侧设置。按**空格**循环翻页，WASD 移动，鼠标转向，滚轮调整视野，**Esc** 退出。**R** 复位相机和视野，保留当前页。第 6、8 页两侧都绘制经过深度测试的光源标记。

| 页 | 左侧 | 右侧 |
| --- | --- | --- |
| 1 | 反照率 | 32 灯光照 |
| 2 | 世界位置 | 世界法线 |
| 3 | 反照率 | 镜面强度 |
| 4 | 延迟光照 | 加上正向绘制的光源标记 |
| 5 | 不复制几何深度 | 复制几何深度 |
| 6 | 遍历全部光源 | 按半径跳过远处光源 |
| 7 | 示意球投影 | 半径内的可见表面 |
| 8 | 铺屏半径测试 | 球形光体积累加 |

## 本章整体回顾

几何、照明与正向补充阶段通过明确的数据布局和深度传递连接；光体积限制相关像素但不保证性能。

图片和示例资源见[图片记录](../img/05/README.md)与[资源来源](../../assets/chapter05_resources.md)。

技术核校：[英文原文](https://learnopengl.com/Advanced-Lighting/Deferred-Shading)、[OpenGL 3.3 Core 规范](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)、[GLSL 3.30 规范](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)。

下一节：[SSAO](10_ssao.md)。
