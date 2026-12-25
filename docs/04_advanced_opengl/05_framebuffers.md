# 帧缓冲

| 项目 | 信息 |
| --- | --- |
| 原文 | [Framebuffers](https://learnopengl.com/Advanced-OpenGL/Framebuffers) |
| 作者 | Joey de Vries |
| 翻译 | Krasjet |
| 校对 | [AoZhang](https://github.com/SuperAoao) |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/04%20Advanced%20OpenGL/05%20Framebuffers/) |
| 本仓库示例 | [`apps/04_advanced_opengl/05_framebuffers/main.cpp`](../../apps/04_advanced_opengl/05_framebuffers/main.cpp) |

到目前为止，我们已经使用了很多屏幕缓冲了：用于写入颜色值的颜色缓冲、用于写入深度信息的深度缓冲和允许我们根据一些条件丢弃特定片段的模板缓冲。这些缓冲结合起来叫做**帧缓冲**(Framebuffer)，缓冲的实际存储位置由实现管理。OpenGL允许我们定义我们自己的帧缓冲，也就是说我们能够定义我们自己的颜色缓冲，甚至是深度缓冲和模板缓冲。

此前我们一直在使用**默认帧缓冲**。创建窗口的时候，GLFW 帮我们请求了相应的缓冲。通过创建我们自己的帧缓冲对象，我们可以获得额外的渲染目标（Render Target）。

你可能还不能很快理解帧缓冲的应用，但将场景渲染到不同的帧缓冲能够让我们在场景中加入类似镜子的东西，或者做出很酷的后期处理效果。首先我们会讨论它是如何工作的，之后我们就来实现这些炫酷的后期处理效果。

> **补充（对象和附件）**　**帧缓冲对象（FBO）组织绘制结果写到哪里，附件才提供颜色、深度和模板的存储。** 此前绘制到编号 0 的默认帧缓冲，由窗口系统管理；现在由应用创建离屏附件，把场景先保存成纹理，再将纹理画回窗口。

OpenGL 规定附件和完整性规则，驱动分配并使用存储；GLFW 负责默认窗口附件与交换缓冲，应用负责自建 FBO 的尺寸、格式和绘制阶段。FBO 不是一张自动包含全部缓冲的图像，创建名称也不会自动分配颜色和深度。

```mermaid
flowchart LR
    A[场景顶点与着色器] --> B[离屏 FBO]
    B --> C[颜色纹理]
    B --> D[深度模板纹理或 RBO]
    C --> E[屏幕四边形与后处理]
    E --> F[默认帧缓冲与窗口]
```

## 创建一个帧缓冲

和 OpenGL 中的其它对象一样，我们先使用 `glGenFramebuffers` 取得一个帧缓冲对象（Framebuffer Object，FBO）的名称。这种创建和使用对象的方式我们已经见过很多次了。首先我们使用 `glBindFramebuffer` 绑定帧缓冲，做一些操作，之后再解绑帧缓冲。

这种创建和使用对象的方式我们已经见过很多次了。首先我们取得一个名称，用 `glBindFramebuffer` 第一次绑定时创建帧缓冲对象，做一些操作，之后解绑帧缓冲。下面的摘录都来自 `05_framebuffers/main.cpp`，创建和绑定的步骤在 `resize_target` 中。

```cpp
    if (target.framebuffer == 0U) {
        // OpenGL: 创建用于组织离屏附件的帧缓冲对象。
        glGenFramebuffers(1, &target.framebuffer);
        // OpenGL: 创建纹理对象名称。
        glGenTextures(1, &target.color);
        glGenTextures(1, &target.packed_texture);
        resources.textures.push_back(target.packed_texture);
        // OpenGL: 创建不需要普通纹理采样的附件存储对象。
        glGenRenderbuffers(1, &target.depth_stencil);
        resources.framebuffers.push_back(target.framebuffer);
        resources.textures.push_back(target.color);
        resources.renderbuffers.push_back(target.depth_stencil);
    }
    // OpenGL: GL_FRAMEBUFFER 同时设置读目标与写目标。
    glBindFramebuffer(GL_FRAMEBUFFER, target.framebuffer);
```

在绑定到 `GL_FRAMEBUFFER` 目标之后，所有的**读取**和**写入**帧缓冲的操作将会影响当前绑定的帧缓冲。我们也可以使用 `GL_READ_FRAMEBUFFER` 或 `GL_DRAW_FRAMEBUFFER`，将一个帧缓冲分别绑定到读取目标或写入目标。绑定到 `GL_READ_FRAMEBUFFER` 的帧缓冲将会使用在所有像是 `glReadPixels` 的读取操作中，而绑定到 `GL_DRAW_FRAMEBUFFER` 的帧缓冲将会被用作渲染、清除等写入操作的目标。大部分情况你都不需要区分它们，通常都会使用 `GL_FRAMEBUFFER`，同时绑定到两个目标上。

不幸的是，我们现在还不能使用我们的帧缓冲，因为它还不完整。我们需要给它附加一些图像。本例的帧缓冲需要满足以下条件。

- 至少附加一幅图像。每个使用的附件都必须完整，图像已经分配存储，格式适用于相应的附着点。
- 读、写缓冲选择必须与颜色附件相符。
- 各附件的样本数必须相同，多重采样图像的固定样本位置设置也要相容。

如果你不知道什么是样本，不要担心，我们将在[之后的](11_anti_aliasing.md)教程中讲到。

完成这些操作之后，我们可以以 `GL_FRAMEBUFFER` 为参数调用 `glCheckFramebufferStatus`，检查帧缓冲是否完整。如果它返回的是 `GL_FRAMEBUFFER_COMPLETE`，帧缓冲就是完整的了。

> **补充（只绘制深度）**　并非每个帧缓冲都必须有颜色附件。后面的阴影映射只需要深度贴图，在 OpenGL 3.3 中会把颜色读写缓冲都设为 `GL_NONE`。

之后绘制结果会写入当前绘制帧缓冲的相应附件。由于我们的帧缓冲不是默认帧缓冲，渲染指令将不会对窗口的视觉输出有任何影响。出于这个原因，渲染到一个不同的帧缓冲被叫做**离屏渲染**(Off-screen Rendering)。要把结果显示到窗口中，我们需要再次激活默认帧缓冲，将它绑定到`0`。

在完成所有的帧缓冲操作之后，不要忘记删除这个帧缓冲对象。本例在 `gpu_resources` 的析构函数中调用 `glDeleteFramebuffers`。

> **补充（资源的生命周期）**　绑定 0 回到默认帧缓冲。删除 FBO 不会替应用删除其纹理和渲染缓冲对象，因此本例分别管理它们。

在完整性检查执行之前，我们需要给帧缓冲附加图像。创建**附件**的时候我们有两个选项，纹理图像或渲染缓冲对象（Renderbuffer Object）提供的图像。

### 纹理附件

当把一个纹理图像附加到帧缓冲，并选择它作为颜色输出的目标时，我们就可以像往常一样进行渲染。使用纹理的优点是，渲染的结果将会储存在一个纹理图像中，之后我们可以在着色器中很方便地使用它。

为帧缓冲创建一个纹理和创建一个普通的纹理差不多。

```cpp
        // OpenGL: 绑定纹理到当前活动纹理单元的指定目标。
        glBindTexture(GL_TEXTURE_2D, target.color);
        // OpenGL: 定义纹理图像存储；空指针仅分配空间。
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE,
                     nullptr);
        // OpenGL: 配置纹理过滤与环绕状态。
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
```

主要的区别就是，我们将宽高设置为一个视口的大小（尽管这不是必须的），并且给纹理的 `data` 参数传递了 `nullptr`。没有绑定像素解包缓冲时，这样只分配存储而不提供初始像素。渲染到帧缓冲时才会填充这个纹理。这里使用 `GL_LINEAR`，不需要生成多级渐远纹理。

> **重要：** 如果你想将场景渲染到一个更小或更大的纹理上，需要在渲染之前用新尺寸设置 `glViewport`。否则可能只画到纹理的一部分，或者只能看到场景的一部分。

现在我们已经创建好一个纹理了，要做的最后一件事就是将它附加到帧缓冲上了。

```cpp
        // OpenGL: 将纹理的一个图像层接到当前 FBO。
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, target.color,
                               0);
```

`glFramebufferTexture2D` 有以下五个参数。

- `target` 选择要修改的帧缓冲。这个函数把 `GL_FRAMEBUFFER` 视作 `GL_DRAW_FRAMEBUFFER`。若要修改读目标绑定的对象，可用 `GL_READ_FRAMEBUFFER`。
- `attachment` 指定附件点。这里用 `GL_COLOR_ATTACHMENT0`，末尾的 0 表示第一个颜色附件。我们还可以附加多个颜色附件，后面会用到。
- `textarget` 指定纹理目标，这里是 `GL_TEXTURE_2D`。
- `texture` 是要附加的纹理对象名称。
- `level` 是多级渐远纹理的级别。我们将它保留为 0。

除了颜色附件之外，我们还可以给帧缓冲对象附加深度和模板缓冲。要附加深度纹理，我们将附件点设为 `GL_DEPTH_ATTACHMENT`，纹理可选用 `GL_DEPTH_COMPONENT24` 内部格式与 `GL_DEPTH_COMPONENT` 外部格式。单独的模板附件点是 `GL_STENCIL_ATTACHMENT`。OpenGL 3.3 核心可用模板渲染缓冲对象，独立模板纹理则需要 [ARB_texture_stencil8](https://registry.khronos.org/OpenGL/extensions/ARB/ARB_texture_stencil8.txt) 等支持。

也可以将深度和模板放在同一张纹理中。第 1、2 页选用 `GL_DEPTH24_STENCIL8`，每个纹素包含 24 位深度信息和 8 位模板信息。使用 `GL_DEPTH_STENCIL_ATTACHMENT` 就能一次附到两个附件点上。

```cpp
            // OpenGL: 同一幅 24+8 图像同时提供深度和模板，空数据仅分配存储。
            glBindTexture(GL_TEXTURE_2D, target.packed_texture);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH24_STENCIL8, width, height, 0, GL_DEPTH_STENCIL,
                         GL_UNSIGNED_INT_24_8, nullptr);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_TEXTURE_2D,
                                   target.packed_texture, 0);
```

窗口改变尺寸时，附件不会自动变大。重新分配颜色纹理和深度/模板存储、重新核验完整性，并在每次绑定绘制目标后设置正确视口。OpenGL 3.3 的 FBO 完整性不笼统要求所有附件尺寸相同，但可用区域受到附件尺寸约束；本例主动保持同尺寸，避免渲染被较小附件限制。

### 渲染缓冲对象附件

**渲染缓冲对象**（Renderbuffer Object，RBO）和纹理图像一样，能为帧缓冲提供图像存储。它专门用作渲染目标，驱动可以为这种用途选择合适的存储布局。

渲染缓冲对象不能像纹理一样直接交给着色器采样。当然，你仍然可以使用 `glReadPixels` 来读取它。比如，把带有单采样颜色 RBO 的帧缓冲绑定到 `GL_READ_FRAMEBUFFER`，选择相应的颜色附件，再读取指定区域的像素。这里读取的是当前读帧缓冲的内容，函数不直接接收 RBO 的名称。

如果只想把颜色复制到另一个缓冲，可以让 OpenGL 直接在两个帧缓冲之间传送像素。假设两个完整的 FBO 各有一个同尺寸、单采样的 `GL_RGBA8` 颜色附件，源和目标使用不同的存储。

1. 把源 FBO 绑定到 `GL_READ_FRAMEBUFFER`，用 `glReadBuffer` 选中 `GL_COLOR_ATTACHMENT0`。
2. 把目标 FBO 绑定到 `GL_DRAW_FRAMEBUFFER`，用 `glDrawBuffer` 选中它的 `GL_COLOR_ATTACHMENT0`。两个附件编号相同，归属的 FBO 不同。
3. 调用 `glBlitFramebuffer`，源和目标矩形都覆盖整幅图，掩码选 `GL_COLOR_BUFFER_BIT`，过滤选 `GL_NEAREST`。这样只传送颜色，不用先把像素读回 CPU。后面的[离屏抗锯齿](11_anti_aliasing.md)会用到同一组读写目标。

窗口双缓冲也有一个正在显示的前缓冲和一个供绘制的后缓冲。`glfwSwapBuffers` 交换的是窗口的缓冲，应用创建的两个 RBO 不会因此互换，OpenGL 也不保证写入或复制 RBO 一定更快。要像本节后半段那样对邻近纹素做卷积，就需要让片段着色器能够采样源图像，因此我们把颜色存到纹理里。

创建一个渲染缓冲对象的代码和创建帧缓冲对象的代码很类似。前面已经用 `glGenRenderbuffers` 取得了名称。现在把它绑定到 `GL_RENDERBUFFER`，让后续的存储分配作用到这个对象。

我们**需要**深度和模板值用于测试，但不需要对它们进行**采样**，所以渲染缓冲对象非常适合它们。调用 `glRenderbufferStorage` 时指定内部格式和宽高，最后用 `glFramebufferRenderbuffer` 将它附加到帧缓冲。第 3–7 页走这条路径。

```cpp
            // OpenGL: 选择后续存储分配使用的 RBO。
            glBindRenderbuffer(GL_RENDERBUFFER, target.depth_stencil);
            // OpenGL: 分配单采样深度/模板附件。
            glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, width, height);
            // OpenGL: 将渲染缓冲接到 FBO 的指定附件点。
            glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER,
                                      target.depth_stencil);
```

那么，什么时候使用渲染缓冲对象，什么时候使用纹理呢？通常的规则是，如果你不需要从一个缓冲中采样数据，那么对这个缓冲使用渲染缓冲对象会是明智的选择。如果你需要从缓冲中采样颜色或深度值等数据，那么你应该选择纹理附件。

## 渲染到纹理

既然我们已经知道帧缓冲（大概）是怎么工作的了，是时候实践它们了。我们会把场景渲染到一个附加到帧缓冲对象上的颜色纹理中，之后将在一个横跨整个屏幕的四边形上绘制这个纹理。这样视觉输出和没使用帧缓冲时是基本一样的，但这次是绘制到了一个四边形上。这为什么很有用呢？我们会在下一部分中知道原因。

首先要创建一个帧缓冲对象，并绑定它，这些都很直观。本例首次调用 `resize_target` 时取得三类对象的名称，此后复用。

接下来我们需要创建一个纹理图像，我们将它作为一个颜色附件附加到帧缓冲上。单视口时可以直接使用窗口帧缓冲的宽高。这里取单个视口的宽高，不初始化纹理数据。

我们还希望OpenGL能够进行深度测试（如果你需要的话还有模板测试），所以我们还需要添加一个深度（和模板）附件到帧缓冲中。由于我们只希望采样颜色缓冲，而不是其它的缓冲，我们可以为它们创建一个渲染缓冲对象。

创建一个渲染缓冲对象不是非常复杂。我们需要记住的唯一事情是，我们将它创建为一个深度**和**模板附件渲染缓冲对象。我们将它的**内部**格式设置为`GL_DEPTH24_STENCIL8`，对我们来说这个精度已经足够了。

当我们为渲染缓冲对象分配了足够的内存之后，我们可以解绑这个渲染缓冲。解绑 `GL_RENDERBUFFER` 不会移除已经接好的附件。本例保留绑定，用前面的代码完成附加。

最后，我们希望检查帧缓冲是否是完整的，如果不是，我们将打印错误信息。

```cpp
    // OpenGL: 渲染前检查附件格式、采样数和读写目标等完整性条件。
    const GLenum status{glCheckFramebufferStatus(GL_FRAMEBUFFER)};
    if (status != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "Framebuffer incomplete: " << status << '\n';
        return false;
    }
    return true;
```

失败时打印状态并终止该例，不能继续使用不完整目标。没有深度附件时深度比较不会按场景期望产生遮挡，不能指望仅仅启用 `GL_DEPTH_TEST` 就获得可用深度存储。

记得要解绑帧缓冲，保证我们不会不小心渲染到错误的帧缓冲上。这里要先用它绘制场景，等第一遍画完再绑定 0。

现在这个帧缓冲就完整了。我们只需要把它绑定为绘制帧缓冲，之后的渲染指令就会影响它的附件。如果我们忘记切回默认帧缓冲会怎么样？场景虽然已经画好了，但我们在窗口里看不到它。所以，要想把这幅图像显示出来，还需要再绘制一次。

1. 将新的帧缓冲绑定为激活的帧缓冲，和往常一样渲染场景。
2. 绑定默认的帧缓冲。
3. 绘制一个横跨整个屏幕的四边形，将帧缓冲的颜色缓冲作为它的纹理。

> **本仓库示例**　在离屏路径中，第一遍启用深度测试，清除颜色与深度，画正常场景。第二遍停用深度测试，将颜色纹理贴到覆盖视口的两个三角形上。清除针对当前绑定目标，所以要在绑定之后调用。第二遍不需要相机矩阵，因为四边形直接覆盖裁剪空间。

我们将会绘制[深度测试](01_depth_testing.md)小节中的场景。原图用了旧的[箱子照片](../img/04/05/container.jpg)，本仓库的地面和两个箱子由片段着色器根据局部坐标生成格纹。

为了绘制这个四边形，我们将会新创建一套简单的着色器。我们提供的[顶点坐标](https://learnopengl.com/code_viewer.php?code=advanced/framebuffers_quad_vertices)已经在标准化设备坐标的范围内，令 $w=1$，就能直接作为裁剪空间位置输出。顶点着色器还把位置的 xy 分量从 $[-1,1]$ 映射到 $[0,1]$，作为纹理坐标。

```glsl
#version 330 core
layout (location = 0) in vec3 a_pos;
out vec2 tex_coord;
void main()
{
    tex_coord = a_pos.xy * 0.5 + 0.5;
    gl_Position = vec4(a_pos, 1.0);
}
```

片段着色器更加基础。第 1 页右侧的 `effect` 为 0，只从颜色纹理中采样。后面会给出完整的片段着色器。

```glsl
    vec3 color = texture(screen_texture, tex_coord).rgb;
```

接着就靠你来为屏幕四边形创建并配置一个 VAO 了。本例用两个三角形组成四边形，`screen_vao` 单独保存它的位置属性。下面是 `run` 中两遍绘制的完整顺序，`direct_left` 表示前两页左边要直接画场景。

```cpp
        const bool direct_left{page_index < 2U};
        if (!resize_target(resources, target, size, size, direct_left)) {
            return EXIT_FAILURE;
        }
        // OpenGL: 场景阶段不读取正在写入的附件。
        glBindTexture(GL_TEXTURE_2D, 0);
        glEnable(GL_DEPTH_TEST);
        // OpenGL: 清除已绑定绘制帧缓冲；清除受相关写掩码限制。
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        draw_scene(uniforms);

        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        // OpenGL: 清除整个窗口，避免缩放后留边区域残留上一帧。
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        const bool wireframe{page_index == 1U};
        if (wireframe) {
            // OpenGL: 线框只影响默认帧缓冲中的几何，离屏场景始终填充。
            glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        }
        if (direct_left) {
            glViewport(left, bottom, size, size);
            draw_scene(uniforms);
        }
        // OpenGL: 屏幕四边形不需要场景深度。
        glDisable(GL_DEPTH_TEST);
        glUseProgram(screen_program);
        // OpenGL: 写入标量整型或布尔 uniform；sampler 接收纹理单元索引。
        glUniform1i(screen_texture_uniform, 0);

        // OpenGL: 选择纹理单元；sampler uniform 中填写相应的零起始索引。
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, target.color);
        glBindVertexArray(screen_vao);
        for (int side{direct_left ? 1 : 0}; side < 2; ++side) {
            glViewport(left + side * size, bottom, size, size);
            const int left_effect{page_index == 3U ? 6 : 0};
            glUniform1i(effect_uniform, side == 0 ? left_effect : right_effects[page_index]);
            glDrawArrays(GL_TRIANGLES, 0, 6);
        }
        if (wireframe) {
            glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        }
```

要注意一些事情。第一，由于我们使用的每个帧缓冲都有它自己一套缓冲，我们希望设置合适的位，调用`glClear`，清除这些缓冲。第二，当绘制四边形时，我们将禁用深度测试，因为我们是在绘制一个简单的四边形，并不需要关心深度测试。在绘制普通场景的时候我们将会重新启用深度测试。

有很多步骤都可能会出错，所以如果你没有得到输出的话，尝试调试程序，并重新阅读本节的相关部分。如果所有的东西都能够正常工作，你将会得到下面这样的视觉输出。

![上游教学图：framebuffers_screen_texture.png](../img/04/05/framebuffers_screen_texture.png)

左边展示的是视觉输出，它和[深度测试](01_depth_testing.md)中是基本一样的，但这次是渲染在一个简单的四边形上。如果我们使用线框模式渲染场景，就会变得很明显，我们在默认的帧缓冲中只绘制了一个简单的四边形。

你可以在[这里](https://learnopengl.com/code_viewer_gh.php?code=src/4.advanced_opengl/5.1.framebuffers/framebuffers.cpp)找到程序的源代码。

![本仓库第 1 页实测，直接绘制与纹理回贴](../img/04/05/05_framebuffers.png)

> **本仓库示例**　按一次空格。左边仍然能看到箱子的边和地板的三角形，右边只剩四边形的边框和一条对角线。程序只在绘制到默认帧缓冲时打开线框，右边用黄色标出线条。检查两遍绘制时，分别确认帧缓冲绑定、视口、深度状态和采样器。

![本仓库第 2 页实测，场景与屏幕四边形的线框](../img/04/05/frame_wire.png)

所以这个有什么用处呢？因为我们能够以一个纹理图像的方式访问已渲染场景中的每个像素，我们可以在片段着色器中创建出非常有趣的效果。这些有趣的效果统称为**后期处理**（Post-processing）效果。

## 后期处理

既然整个场景都被渲染到了一个纹理上，我们就可以通过改变对纹理采样结果的处理来创建一些有意思的效果。让我们先从最简单的后期处理效果开始。

> **本仓库示例**　页码表示一组左右对照，`effect` 表示屏幕着色器中某一种处理方法。第 3–7 页共用同一张离屏颜色纹理。

### 反相

我们现在能够访问渲染输出的每个颜色，所以在屏幕四边形的片段着色器中返回这些颜色的反相(Inversion)并不是很难。我们将会从屏幕纹理中取颜色值，然后用 1.0 减去它，对它进行反相。

```glsl
    if (effect == 1) color = vec3(1.0) - color;
```

尽管反相是一个相对简单的后期处理效果，它已经能创造一些奇怪的效果了。

![上游教学图：framebuffers_inverse.png](../img/04/05/framebuffers_inverse.png)

在片段着色器中仅仅使用一行代码，就能让整个场景的颜色都反相了。很酷吧？

![本仓库第 3 页实测，原色与反相](../img/04/05/frame_invert.png)

### 灰度

另外一个很有趣的效果是，移除场景中除了黑白灰以外所有的颜色，让整个图像灰度化(Grayscale)。很简单的实现方式是，取所有的颜色分量，求它们的平均值。

```glsl
    if (effect == 6) color = vec3((color.r + color.g + color.b) / 3.0);
```

人眼会对绿色更加敏感一些，而对蓝色不那么敏感，所以我们还可以使用加权的（Weighted）通道。第 4 页左边取平均，右边使用下面的加权和。

```glsl
    if (effect == 2) color = vec3(dot(color, vec3(0.2126, 0.7152, 0.0722)));
```

![上游教学图：framebuffers_grayscale.png](../img/04/05/framebuffers_grayscale.png)

你可能不会立刻发现有什么差别，但在更复杂的场景中，这样的加权灰度效果会更真实一点。

加权公式不是对任意编码 RGB 都自动“物理准确”。这些系数对应线性 sRGB 的相对亮度组合；若采样的是经过非线性编码的 sRGB，应先考虑解码和输出编码。本例的离屏 `RGB8` 不启用额外 sRGB 转换，目的是比较算法，不把它当作完整的颜色管理方案。

![本仓库第 4 页实测，等权与加权灰度](../img/04/05/frame_gray.png)

### 核效果

在一个纹理图像上做后期处理的另外一个好处是，我们可以从纹理的其它地方采样颜色值。比如说我们可以在当前纹理坐标的周围取一小块区域，对当前纹理值周围的多个纹理值进行采样。我们可以结合它们创建出很有意思的效果。

核是邻域样本的权重表。以当前位置 $p$ 为中心，3×3 核计算 $C'(p)=\sum_{i=-1}^{1}\sum_{j=-1}^{1}K_{ij}C(p+(i,j))$。本例实际采样步长为 `(1/width, 1/height)`，由 `textureSize` 得到；不像固定 `1/300` 那样随分辨率改变滤波跨度。

先来看一个**核**（Kernel）的例子。把周围八个像素和中心像素分别乘以矩阵中对应的权重，再把结果加起来，得到的就是新的颜色。

$$
K_a=\begin{bmatrix}2&2&2\\2&-15&2\\2&2&2\end{bmatrix},\qquad
K_{sharp}=\begin{bmatrix}-1&-1&-1\\-1&9&-1\\-1&-1&-1\end{bmatrix}.
$$

第一个核取了 8 个周围像素值，将它们乘以 2，而把当前的像素乘以 −15。这个核的例子将周围的像素乘上了一个权重，并将当前像素乘以一个比较大的负权重来平衡结果。

> **重要：** 核权重和为 1，意味着常量输入保持常量，不表示每个像素都不会变亮或变暗。边缘检测核通常权重和为 0，故“所有正确的核都必须和为 1”是错误要求。负值和超过 1 的输出还会受到目标格式的范围限制。

核是后期处理一个非常有用的工具，它们使用和实验起来都很简单。我们需要稍微修改一下片段着色器，让它能够支持核。这里我们假设使用的都是 3×3 核。

```glsl
#version 330 core
in vec2 tex_coord;
out vec4 frag_color;
uniform sampler2D screen_texture;
uniform int effect;
void main()
{
    vec3 color = texture(screen_texture, tex_coord).rgb;
    if (effect == 1) color = vec3(1.0) - color;
    if (effect == 2) color = vec3(dot(color, vec3(0.2126, 0.7152, 0.0722)));
    if (effect == 6) color = vec3((color.r + color.g + color.b) / 3.0);
    if (effect >= 3 && effect <= 5) {
        vec2 step_size = 1.0 / vec2(textureSize(screen_texture, 0));
        float blur[9] = float[](1.0,2.0,1.0,2.0,4.0,2.0,1.0,2.0,1.0);
        color = vec3(0.0);
        for (int y = -1; y <= 1; ++y) {
            for (int x = -1; x <= 1; ++x) {
                bool center = x == 0 && y == 0;
                float weight = effect == 3 ? (center ? 9.0 : -1.0) :
                    effect == 4 ? blur[(y+1)*3+x+1] / 16.0 : (center ? -8.0 : 1.0);
                color += texture(screen_texture, tex_coord + vec2(x,y)*step_size).rgb * weight;
            }
        }
    }
    frag_color = effect == 7 ? vec4(1.0, 0.8, 0.25, 1.0) : vec4(color, 1.0);
}
```

在片段着色器中，我们首先要确定周围的 9 个采样位置。原例把偏移量放进一个 `vec2` 数组，用一个可调整的常量表示步长。本例通过 `textureSize` 得到实际尺寸，分别取宽和高的倒数。双循环中 x 和 y 各取 −1、0、1，就能依次访问相邻的九个纹素。每次将偏移加到当前纹理坐标上，取回颜色，乘以对应的核权重，再把结果加起来。

第 5 页使用的是上面第二个矩阵，中心乘 9，周围八个颜色各减去一次。这个**锐化**（Sharpen）核看起来是这样的。

![上游教学图：framebuffers_sharpen.png](../img/04/05/framebuffers_sharpen.png)

![本仓库第 5 页实测，格纹交界处的锐化效果](../img/04/05/frame_sharpen.png)

这能创建一些很有趣的效果，比如说你的玩家打了麻醉剂所感受到的效果。

#### 模糊

创建**模糊**(Blur)效果的核是这样的。

$$K_{blur}=\frac1{16}\begin{bmatrix}1&2&1\\2&4&2\\1&2&1\end{bmatrix}.$$

由于所有权重的和是 16，直接返回加权求和的结果会让画面过亮，所以我们需要将每个权重都除以 16。本例把整数权重放在 `blur` 数组里，取出每个权重时再除以 16。

未除以 16 时，常量图像也会整体放大 16 倍。归一化后中心权重大、邻居权重小，局部颜色被平滑。较大的模糊范围可以扩大步长或核，但这是两种不同滤波；重复模糊也不等同于任意放大采样距离。

通过在片段着色器中改变核的`float`数组，我们完全改变了后期处理效果。它现在看起来是这样子的。

![上游教学图：framebuffers_blur.png](../img/04/05/framebuffers_blur.png)

这样的模糊效果创造了很多的可能性。我们可以随着时间修改模糊的量，创造出玩家醉酒时的效果，或者在主角没戴眼镜的时候增加模糊。模糊也能够让我们来平滑颜色值，我们将在之后的教程中使用到。

> **补充（景深）**　这个 3×3 核对整张图像使用相同的权重。要模拟镜头景深，还需要考虑物体与焦平面的距离。

![本仓库第 6 页实测，模糊前后的箱子边缘](../img/04/05/frame_blur.png)

你可以看到，只要我们有了这个核的实现，创建炫酷的后期处理特效是非常容易的事。我们再来看最后一个很流行的效果来结束本节的讨论。

#### 边缘检测

下面的**边缘检测**(Edge-detection)核和锐化核非常相似。

$$K_{edge}=\begin{bmatrix}1&1&1\\1&-8&1\\1&1&1\end{bmatrix}.$$

常量区域相互抵消，颜色突变处保留较大响应，得到边缘。该核有正负响应，本例直接写普通颜色附件会截去负值；若只关心边缘强弱，可取绝对值。若要区分正负，可先缩放再加偏置，但那会改变显示方式。

![上游教学图：framebuffers_edge_detection.png](../img/04/05/framebuffers_edge_detection.png)

![本仓库第 7 页实测，边缘检测](../img/04/05/frame_edges.png)

你可能不会感到奇怪，像 Photoshop 这样的图像编辑工具也能用类似的核实现滤镜。因为显卡可以并行处理大量片段，图像编辑工具也常常利用显卡加速这些逐像素的操作。

> **译注（屏幕边界）：** 注意，核在对屏幕纹理的边缘进行采样的时候，由于还会对中心像素周围的8个像素进行采样，其实会访问纹理范围之外的坐标。由于环绕方式默认是`GL_REPEAT`，所以在没有设置的情况下取到的是屏幕另一边的像素，而另一边的像素本不应该对中心像素产生影响，这就可能会在屏幕边缘产生很奇怪的条纹。为了消除这一问题，我们可以将屏幕纹理的环绕方式都设置为`GL_CLAMP_TO_EDGE`。这样子在取到纹理外的像素时，就能够重复边缘的像素来更精确地估计最终的值了。

### 练习

1. 你能使用帧缓冲创建一个后视镜吗？为此，你必须绘制两次场景，一次将摄像机旋转 180°，另一次保持摄像机的正常朝向。试着在屏幕顶部创建一个小的四边形来应用镜像纹理，效果如下图所示。[参考解答](https://learnopengl.com/code_viewer_gh.php?code=src/4.advanced_opengl/5.2.framebuffers_exercise1/framebuffers_exercise1.cpp)

   ![上游后视镜练习效果，屏幕顶部的小四边形显示身后的木箱](../img/04/05/framebuffers_mirror.png)

2. 摆弄一下核的值，创建你自己感兴趣的后期处理效果。尝试在互联网上搜索其它有趣的核。

> **补充（练习提示）**　第一题先把后方视野画到离屏颜色纹理，再回到默认帧缓冲绘制正前方。绘制上方的小四边形时暂时关闭深度测试，把离屏纹理贴上去，画完后恢复深度测试。用一个偏左的物体检查方向，需要水平镜像时对调左右两端的纹理坐标。第二题可以记录权重之和与边界条件，比较同一个核对纯色区域、尖锐边缘和噪声的影响。

> **常见误解：** 绑定 FBO 不会自动设置 viewport，也不会自动关闭深度或切换 sampler。FBO 完整与最终画面对不对是两层验收。

> **进阶（读写反馈）：** **同一绘制中读取正在写入的纹理图像会形成反馈风险。** 常见解决方法是交替使用两个离屏目标：从 A 读、向 B 写，再交换角色。FBO 本身不是同步屏障；安全性来自明确的输入输出关系和规范允许的访问方式。多次模糊、颜色分级等后处理链应先画出这条资源流，再安排绑定与绘制。

## 上游源码与附加资源

- [AoZhang](https://github.com/SuperAoao)
- [帧缓冲完整性检查的返回值](https://www.khronos.org/registry/OpenGL-Refpages/gl4/html/glCheckFramebufferStatus.xhtml)
- [顶点坐标](https://learnopengl.com/code_viewer.php?code=advanced/framebuffers_quad_vertices)
- [帧缓冲示例源码](https://learnopengl.com/code_viewer_gh.php?code=src/4.advanced_opengl/5.1.framebuffers/framebuffers.cpp)
- [后视镜练习效果图](../img/04/05/framebuffers_mirror.png)
- [后视镜练习参考解答](https://learnopengl.com/code_viewer_gh.php?code=src/4.advanced_opengl/5.2.framebuffers_exercise1/framebuffers_exercise1.cpp)

## 本仓库示例

源码：[`main.cpp`](../../apps/04_advanced_opengl/05_framebuffers/main.cpp)，目标：`04_advanced_opengl__05_framebuffers`。正文标为源码的 C++/GLSL 均直接摘取此文件；标为概念说明的独立片段用于说明规范或未启用的更高版本功能。

```powershell
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug --target 04_advanced_opengl__05_framebuffers
.\build\mingw-gcc-debug\apps\04_advanced_opengl\05_framebuffers\04_advanced_opengl__05_framebuffers.exe
```

依赖准备、多配置生成器与其他工具链见[构建指南](../build.md)。直接启动，按 **空格** 翻页，按 **Esc** 退出。两个视口共用相机，WASD 移动、鼠标转向、滚轮缩放，按 **R** 复位。

| 页 | 左侧 | 右侧 |
| --- | --- | --- |
| 1 | 直接绘制场景 | 离屏颜色纹理回贴 |
| 2 | 场景线框 | 屏幕四边形线框 |
| 3 | 原色 | 反相 |
| 4 | 平均灰度 | 加权灰度 |
| 5 | 原色 | 锐化 |
| 6 | 原色 | 模糊 |
| 7 | 原色 | 边缘检测 |

## 本章整体回顾

FBO 组织附件，纹理与 RBO 提供存储。场景先写颜色纹理，再由屏幕四边形采样；逐像素变换和邻域卷积由此共享同一条后处理链。

图片出处见[资源记录](../img/04/README.md)，对应关系与验证边界见[覆盖清单](coverage.md)。

技术核校：[英文原文](https://learnopengl.com/Advanced-OpenGL/Framebuffers)、[OpenGL 3.3 Core 规范](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)、[GLSL 3.30 规范](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)。

下一节：[立方体贴图](06_cubemaps.md)。
