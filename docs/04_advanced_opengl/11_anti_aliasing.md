# 抗锯齿

| 项目 | 信息 |
| --- | --- |
| 原文 | [Anti-Aliasing](https://learnopengl.com/Advanced-OpenGL/Anti-Aliasing) |
| 作者 | Joey de Vries |
| 翻译 | Krasjet, [Django](http://bullteacher.com/) |
| 校对 | 暂未校对 |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/04%20Advanced%20OpenGL/11%20Anti%20Aliasing/) |
| 本仓库示例 | [`apps/04_advanced_opengl/11_anti_aliasing/main.cpp`](../../apps/04_advanced_opengl/11_anti_aliasing/main.cpp) |

在学习渲染的旅途中，你可能会时不时遇到模型边缘有锯齿的情况。这些**锯齿边缘**（Jagged Edges）的产生和光栅器将图元转化为片段的方式有关。在下面的例子中，我们只是绘制了一个简单的立方体，你就能注意到它存在锯齿边缘了。

![上游教学图：anti_aliasing_aliasing.png](../img/04/11/anti_aliasing_aliasing.png)

可能不是非常明显，但如果你靠近一点，仔细观察立方体的边缘，就应该能够看到锯齿状的图案。如果放大的话，你会看到下面的图案。

![上游教学图：anti_aliasing_zoomed.png](../img/04/11/anti_aliasing_zoomed.png)

你能够清楚地看见形成边缘的像素。这种现象被称为**走样**（Aliasing）。有很多种抗锯齿（Anti-aliasing，也称反走样）技术能够帮助我们缓解这种现象，从而产生更**平滑**的边缘。

一种直观的办法叫做**超采样抗锯齿**（Super Sampling Anti-aliasing，SSAA）。它会使用比正常分辨率更高的分辨率来渲染场景，当图像输出时再下采样（Downsample）到正常的分辨率。虽然它确实能够缓解走样，但由于要比平时着色更多的样本，也会带来很大的性能开销。

**多重采样抗锯齿**（Multisample Anti-aliasing，MSAA）借鉴了 SSAA 背后的理念。我们在这一节中会深入讨论 OpenGL 中内建的 MSAA 技术。

> **补充（覆盖和着色）**　**MSAA 在一个像素内保留多个覆盖和深度/模板样本，以更细的几何覆盖信息平滑图元边缘。** 模型边缘连续变化，最终图像却只能用有限像素表示，单个覆盖判定容易形成阶梯，这种取样失真称为走样（aliasing）。

OpenGL 规定多采样光栅化、附件和解析操作，驱动实现样本与着色调度；GLFW 只为默认窗口请求多采样格式，应用必须自行配置离屏 FBO。`GL_MULTISAMPLE` 状态不会把一个单采样附件变成多采样附件。

```mermaid
flowchart LR
    A[图元与多个覆盖样本] --> B[多采样颜色 深度 模板]
    B --> C{后续读取方式}
    C -->|固定功能解析| D[blit 到单采样纹理]
    D --> E[sampler2D 后处理]
    C -->|逐样本读取| F[sampler2DMS + texelFetch]
    E --> G[默认窗口]
    F --> G
```

## 多重采样

为了理解什么是多重采样（Multisampling），以及它是如何解决锯齿问题的，我们有必要更加深入地了解 OpenGL 光栅器的工作方式。

先用单采样像素网格理解光栅化：图元覆盖测试点才产生相应贡献，边缘经过像素但没有盖住测试点时，该像素不显示该图元。顶点坐标和像素不是一对一关系，光栅化也不是“决定顶点对应哪个片段”这么简单，而是把整个图元转换为片段及覆盖信息。

![上游教学图：anti_aliasing_rasterization.png](../img/04/11/anti_aliasing_rasterization.png)

这里我们可以看到一个屏幕像素的网格，每个像素的中心包含有一个**采样点**(Sample Point)，它会被用来决定这个三角形是否遮盖了某个像素。图中红色的采样点被三角形所遮盖，在每一个遮住的像素处都会生成一个片段。虽然三角形边缘的一些部分也遮住了某些屏幕像素，但是这些像素的采样点并没有被三角形**内部**所遮盖，所以它们不会受到片段着色器的影响。

你现在可能已经清楚走样的原因了。完整渲染后的三角形在屏幕上会是这样的。

![上游教学图：anti_aliasing_rasterization_filled.png](../img/04/11/anti_aliasing_rasterization_filled.png)

由于屏幕像素总量的限制，有些边缘的像素能够被渲染出来，而有些则不会。结果就是我们使用了不光滑的边缘来渲染图元，导致之前讨论到的锯齿边缘。

多重采样所做的正是将单一的采样点变为多个采样点（这也是它名称的由来）。我们不再使用像素中心的单一采样点，取而代之的是以特定图案排列的多个子采样点(Subsample)。这里以 4 个为例，我们将用这些子采样点来决定像素的遮盖度。

![上游教学图：anti_aliasing_sample_points.png](../img/04/11/anti_aliasing_sample_points.png)

上图的左侧展示了正常情况下判定三角形是否遮盖的方式。在例子中的这个像素上，三角形并未覆盖中心采样点，所以它会保持空白。上图的右侧展示的是实施多重采样之后的版本，每个像素包含有4个采样点。这里，只有两个采样点被三角形覆盖。

> **提示**　样本位置由实现提供，并非固定是图里的规则四角。采样数也不是任意整数都支持，要查询限制并检查实际分配；更多样本通常提高几何覆盖分辨能力，同时增加存储、带宽和测试成本。

从这里开始多重采样就变得有趣起来了。我们知道三角形只遮盖了2个子采样点，所以下一步是决定这个像素的颜色。你的猜想可能是，我们对每个被遮盖住的子采样点运行一次片段着色器，最后将每个像素所有子采样点的颜色平均一下。在这个例子中，我们需要在两个子采样点上对被插值的顶点数据运行两次片段着色器，并将结果的颜色储存在这些采样点中。

通常的 MSAA 路径不要求每个样本都完整运行一次片段着色器：一次片段着色结果可广播到该图元覆盖且通过测试的样本，深度/模板测试则按样本进行。实现可能因辅助调用、着色策略等执行不同数量的 shader，不能把“每像素永远严格一次”写成规范保证，也不能把 MSAA 等同每样本完整着色的 SSAA。

![上游教学图：anti_aliasing_rasterization_samples.png](../img/04/11/anti_aliasing_rasterization_samples.png)

蓝点表示图元覆盖，灰点保留之前的颜色。若背景为黑、图元为蓝，四样本中两个蓝、两个黑，按等权平均解析时蓝色通道的数值减半，视觉上近似半覆盖；它不是自动启用了 alpha 混合，也没有把所有未覆盖样本变成透明。

简单来说，一个像素中如果有更多的采样点被三角形遮盖，那么这个像素的颜色就会更接近于三角形的颜色。如果我们给上面的三角形填充颜色，就能得到以下的效果。

![上游教学图：anti_aliasing_rasterization_samples_filled.png](../img/04/11/anti_aliasing_rasterization_samples_filled.png)

三角形的不平滑边缘被稍浅的颜色所包围后，从远处观察时就会显得更加平滑了。

深度和模板也按样本保存，两个图元在同一像素不同位置相交时，仍可保留各自覆盖信息。普通插值可能在像素中心求值；使用 centroid 等限定可以对边缘采样作出更合适的约束，不能假设插值位置总在图元内部。

例如三角形只盖住像素的一角，像素中心落在三角形外。对纹理坐标使用 `centroid` 插值时，求值位置需要同时落在像素和所覆盖的图元内，可以避免在三角形外推算纹理坐标。

我们到目前为止讨论的都是多重采样抗锯齿的背后原理，光栅器背后的实际逻辑比目前讨论的要复杂，但你现在应该已经可以理解多重采样抗锯齿的大体概念和逻辑了。

> **译者附加阅读：** 原教程推荐的[抗锯齿图解](https://www.zhihu.com/question/20236638/answer/14438218)作为直观补充保留；具体 OpenGL 行为仍按规范解释。

## OpenGL 中的 MSAA

要在一个像素中保留多个覆盖样本各自的颜色，就需要**多重采样缓冲**（Multisample Buffer）。先从窗口的默认帧缓冲开始。在创建窗口之前，给 GLFW 一个提示，请它选择每个像素有 4 个样本的格式。

```cpp
    glfwWindowHint(GLFW_SAMPLES, 4);
```

现在再调用 `glfwCreateWindow`，GLFW 会尽量选择符合提示的默认帧缓冲格式。创建上下文并加载函数后，在默认帧缓冲仍绑定时查询 `GL_SAMPLES`。

```cpp
    glGetIntegerv(GL_SAMPLES, &default_samples);
    std::cout << "Default framebuffer samples: " << default_samples << '\n';
    update_title(window);
    if (default_samples < 2) {
        // GLFW: 样本数只是窗口格式偏好，不能把单采样窗口标为 MSAA。
        std::cerr << "Window MSAA unavailable. Use offscreen pages.\n";
    }
    glEnable(GL_MULTISAMPLE);
```

如果查询结果是 4，每个像素就有 4 份颜色样本，配套的深度和模板缓冲（若存在）也各有 4 份样本。以 800×600 的帧缓冲为例，每个颜色缓冲要表示 1 920 000 个颜色样本。样本数是单采样时的四倍，实际显存开销还取决于存储格式和实现。

`GL_MULTISAMPLE` 在 OpenGL 3.3 中默认开启。本例显式切换这个状态，让你观察光栅器怎样处理同一条边，不必改写立方体的着色器。第 1 页两侧使用相同的默认帧缓冲。左侧关闭多重采样光栅化，右侧开启。切换这个开关不会重新分配窗口附件。如果实际样本数小于 2，标题栏会给出提示。

```cpp
            if (page_index == 0U) {
                glViewport(x, bottom, size, size);
                // OpenGL: 两侧共用窗口样本存储，左侧关闭多重采样光栅化。
                if (side == 0) {
                    glDisable(GL_MULTISAMPLE);
                } else {
                    glEnable(GL_MULTISAMPLE);
                }
                draw_scene(uniforms);
                continue;
            }
```

如果现在再来渲染本节一开始的那个绿色的立方体，我们应该能看到更平滑的边缘。

![上游教学图：anti_aliasing_multisampled.png](../img/04/11/anti_aliasing_multisampled.png)

![本仓库第 1 页实测，窗口多重采样关闭与开启](../img/04/11/11_anti_aliasing.png)

默认窗口附件和自建 FBO 是两套存储。窗口有四个样本，也不会改变普通 `GL_TEXTURE_2D` 附件的样本数。第 2 页左侧就把场景画到单采样纹理上。

## 离屏 MSAA

创建窗口时，我们可以让 GLFW 帮我们请求多重采样缓冲。然而，如果我们想要使用我们自己的帧缓冲来进行离屏渲染，那么我们就必须要自己动手生成多重采样缓冲了。

有两种方式可以创建多重采样缓冲，将其作为帧缓冲的附件。一种是纹理附件，另一种是渲染缓冲附件，这和在[帧缓冲](05_framebuffers.md)教程中所讨论的普通附件很相似。两种颜色附件都能用于渲染，但后续读取方式不同；同一 FBO 的相关附件必须满足匹配的样本数和固定样本位置等完整性要求。颜色多采样而深度单采样不能直接当作本例的完整配置。

### 多重采样纹理附件

纹理目标正确拼写是 `GL_TEXTURE_2D_MULTISAMPLE`，修正底本漏字拼写。调用 `glTexImage2DMultisample` 取代普通 `glTexImage2D`，参数给样本数、内部格式、尺寸和 fixed-sample-locations。

本例固定位置设为 `GL_TRUE`，同一图像内使用固定样本布局，便于与 RBO 深度/模板配套。多采样纹理没有普通 mipmap/过滤用法，不要照搬 `GL_TEXTURE_2D` 的 min/mag 配置；后续以像素整数坐标和样本编号读取。

第 3 页右侧的创建函数同时创建多重采样颜色纹理和匹配的深度/模板渲染缓冲。用 `glFramebufferTexture2D` 将纹理的第 0 级附到 `GL_COLOR_ATTACHMENT0`，纹理目标也要改成 `GL_TEXTURE_2D_MULTISAMPLE`。

```cpp
bool resize_multisample_texture(gpu_resources& resources, multisample_texture_target& target,
                                int width, int height, GLsizei samples) {
    if (target.framebuffer == 0U) {
        glGenFramebuffers(1, &target.framebuffer);
        glGenTextures(1, &target.color);
        glGenRenderbuffers(1, &target.depth_stencil);
        resources.framebuffers.push_back(target.framebuffer);
        resources.textures.push_back(target.color);
        resources.renderbuffers.push_back(target.depth_stencil);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, target.framebuffer);
    if (target.width != width || target.height != height) {
        glBindTexture(GL_TEXTURE_2D_MULTISAMPLE, target.color);
        // OpenGL: 分配固定样本位置的多采样纹理，不使用常规过滤和 mipmap。
        glTexImage2DMultisample(GL_TEXTURE_2D_MULTISAMPLE, samples, GL_RGB8, width, height,
                                GL_TRUE);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D_MULTISAMPLE,
                               target.color, 0);
        glBindRenderbuffer(GL_RENDERBUFFER, target.depth_stencil);
        glRenderbufferStorageMultisample(GL_RENDERBUFFER, samples, GL_DEPTH24_STENCIL8, width,
                                         height);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER,
                                  target.depth_stencil);
        target.width = width;
        target.height = height;
    }
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "Multisample framebuffer incomplete\n";
        return false;
    }
    return true;
}
```

### 多重采样渲染缓冲对象

RBO 路径使用 `glRenderbufferStorageMultisample`。第 2 页右侧、第 3 页左侧、第 4 页两侧和第 5 页右侧的颜色 `RGB8` 和深度/模板 `DEPTH24_STENCIL8` 都分配相同样本数，再分别附到颜色与深度模板附件。RBO 不能直接绑定给 `sampler2DMS`，需要后续解析或其他允许的帧缓冲操作。

```cpp
bool resize_multisample(gpu_resources& resources, multisample_target& target, int width, int height,
                        GLsizei samples) {
    if (target.framebuffer == 0U) {
        glGenFramebuffers(1, &target.framebuffer);
        glGenRenderbuffers(1, &target.color);
        glGenRenderbuffers(1, &target.depth_stencil);
        resources.framebuffers.push_back(target.framebuffer);
        resources.renderbuffers.push_back(target.color);
        resources.renderbuffers.push_back(target.depth_stencil);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, target.framebuffer);
    if (target.width != width || target.height != height) {
        glBindRenderbuffer(GL_RENDERBUFFER, target.color);
        // OpenGL: 分配多采样存储；同一 FBO 的附件须有相同采样数。
        glRenderbufferStorageMultisample(GL_RENDERBUFFER, samples, GL_RGB8, width, height);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER,
                                  target.color);
        glBindRenderbuffer(GL_RENDERBUFFER, target.depth_stencil);
        glRenderbufferStorageMultisample(GL_RENDERBUFFER, samples, GL_DEPTH24_STENCIL8, width,
                                         height);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER,
                                  target.depth_stencil);
        target.width = width;
        target.height = height;
    }
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "Multisample framebuffer incomplete\n";
        return false;
    }
    return true;
}
```

本例查询 `GL_MAX_SAMPLES` 和 `GL_MAX_COLOR_TEXTURE_SAMPLES`，以最多四样本为目标。这个上限不是所有内部格式任意样本数都支持的保证，最终仍检查 `GL_FRAMEBUFFER_COMPLETE`，不满足就报错退出。窗口调整时更新所有相关附件和视口。

### 渲染到多重采样帧缓冲

绑定完整 MSAA FBO 后，正常清除和画场景，覆盖与测试按多采样规则执行。结果中每个像素有多个样本，不能直接当作普通单采样纹理交给 `sampler2D`；但下一小节的 `sampler2DMS` 可以直接读取，因此“多采样纹理完全不能在 shader 采样”也是错误表述。

最常见的解析（Resolve）方式是用 `glBlitFramebuffer` 进行位块传送（Blit）。你可能记得在[帧缓冲](05_framebuffers.md)教程中，当我们绑定到 `GL_FRAMEBUFFER` 时，我们同时绑定了读取和绘制的帧缓冲目标。我们也可以将帧缓冲分开绑定至 `GL_READ_FRAMEBUFFER` 与 `GL_DRAW_FRAMEBUFFER`。`glBlitFramebuffer` 会从前者读取，向后者写入。调用时还要指定源矩形、目标矩形、缓冲位和过滤参数。本例从多采样 FBO 解析到同尺寸的**单采样颜色纹理 FBO**，只复制颜色，使用 `GL_NEAREST`。这与任意缩放或深度/模板 blit 的规则不同，不能把尺寸和格式限制一概省掉。

和普通的帧缓冲复制一样，前四个坐标指定读取矩形的两个对角，后四个指定写入矩形。这里源和目标都是 `RGB8`，大小相同。`GL_NEAREST` 是复制操作的过滤参数，并不表示从多个样本中只挑一个最近的颜色。

```cpp
            const bool single{(page_index == 1U || page_index == 4U) && side == 0};
            const bool custom{page_index == 2U && side == 1};
            glBindTexture(GL_TEXTURE_2D, 0);
            glBindTexture(GL_TEXTURE_2D_MULTISAMPLE, 0);
            glBindFramebuffer(GL_FRAMEBUFFER, single   ? target.framebuffer
                                              : custom ? texture_target.framebuffer
                                                       : multisample.framebuffer);
            glViewport(0, 0, size, size);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            draw_scene(uniforms);
            if (!single && !custom) {
                glBindFramebuffer(GL_READ_FRAMEBUFFER, multisample.framebuffer);
                glBindFramebuffer(GL_DRAW_FRAMEBUFFER, target.framebuffer);
                // OpenGL: 同尺寸、同颜色格式，从多采样 RBO 解析到单采样纹理。
                glBlitFramebuffer(0, 0, size, size, 0, 0, size, size, GL_COLOR_BUFFER_BIT,
                                  GL_NEAREST);
            }
```

第 2 页右侧解析后的轮廓与前面直接使用窗口 MSAA 时类似。

![上游教学图：anti_aliasing_multisampled.png](../img/04/11/anti_aliasing_multisampled.png)

![本仓库第 2 页实测，单采样纹理与渲染缓冲解析](../img/04/11/offscreen.png)

也可以在兼容条件下 blit 到默认窗口，但不能无视源/目标样本数与格式。用明确的单采样中间 FBO 使后处理输入更清楚，也避免把默认窗口的样本配置误作应用可控的离屏格式。

但如果我们想要使用多重采样帧缓冲的纹理输出来做像是后期处理这样的事情呢？之前的后期处理着色器需要一张普通的 2D 纹理。我们可以再生成一个帧缓冲对象，给它附加一张单采样的颜色纹理，把多重采样的颜色缓冲解析到这张纹理中，然后就可以像之前那样使用它了。

解析后再绑定默认帧缓冲，画屏幕四边形，以 `sampler2D` 读取这张单采样纹理。第 4 页右侧把[帧缓冲](05_framebuffers.md)一节的加权灰度应用到解析后的颜色，离屏深度和模板不参与这一步。

```glsl
#version 330 core
in vec2 tex_coord;
out vec4 frag_color;
uniform sampler2D screen_texture;
uniform int effect;
void main()
{
    vec2 uv = effect == 1 ? (tex_coord - 0.5) / 5.0 + vec2(0.40, 0.49) : tex_coord;
    vec3 color = texture(screen_texture, uv).rgb;
    if (effect == 2) color = vec3(dot(color, vec3(0.2126, 0.7152, 0.0722)));
    frag_color = vec4(color, 1.0);
}
```

![上游教学图：anti_aliasing_post_processing_grayscale.png](../img/04/11/anti_aliasing_post_processing_grayscale.png)

![本仓库第 4 页实测，解析后的原色与灰度](../img/04/11/grayscale.png)

> **原提示与修订：** 解析后的图像只有单个颜色值，后续锐化、边缘检测等滤镜可能重新增强锯齿。模糊或专用后处理抗锯齿可继续处理，但会引入其他取舍；MSAA 不能保证后面的任意滤镜输出仍无走样。较高样本数也会增加成本，四样本是本例请求的教学设置，不是所有平台的最佳配置。

第 5 页把两张纹理中以 $(0.40,0.49)$ 为中心的局部放大 5 倍。屏幕着色器取 `effect == 1` 分支，纹理使用最近邻过滤，便于逐个比较轮廓上保留下来的过渡色。

![本仓库第 5 页实测，单采样与多重采样的局部放大](../img/04/11/zoom.png)

## 自定义抗锯齿算法

将一个多重采样的纹理图像不进行解析直接传入着色器也是可行的。GLSL提供了这样的选项，让我们能够对纹理图像的每个子样本进行采样，所以我们可以创建我们自己的抗锯齿算法。

多采样纹理可以用 `uniform sampler2DMS` 直接读取。`texelFetch` 的第二参数是 **ivec2 像素坐标**，第三参数是零起始样本索引，不是 mip level，也不是归一化 UV。取第 4 个样本使用编号 3，前提是纹理至少四样本。

第 3 页右侧直接读取多重采样颜色纹理。每次调整附件大小后，从绑定的完整纹理帧缓冲查询实际样本数，再把它作为循环上限传入着色器。

```cpp
        if (page_index != 0U) {
            const bool resized{target.width != size || target.height != size};
            if (!resize_target(resources, target, size, size) ||
                !resize_multisample(resources, multisample, size, size, samples) ||
                !resize_multisample_texture(resources, texture_target, size, size, samples)) {
                return EXIT_FAILURE;
            }
            if (resized) {
                // OpenGL: 多采样纹理目标仍绑定，从完整的 FBO 查询实际样本数。
                glGetIntegerv(GL_SAMPLES, &texture_samples);
                if (texture_samples < 2) {
                    std::cerr << "Invalid multisample texture sample count\n";
                    return EXIT_FAILURE;
                }
                std::cout << "Texture samples: " << texture_samples << '\n';
            }
        }
```

```cpp
            if (custom) {
                glUseProgram(resolve_program);
                glBindTexture(GL_TEXTURE_2D_MULTISAMPLE, texture_target.color);
                // OpenGL: sampler 指向单元 0，循环上限取实际样本数。
                glUniform1i(multisample_texture_uniform, 0);
                glUniform1i(sample_count_uniform, texture_samples);
            } else {
                const int effect{page_index == 4U ? 1 : page_index == 3U && side == 1 ? 2 : 0};
                glUseProgram(screen_program);
                glUniform1i(screen_texture_uniform, 0);
                glUniform1i(effect_uniform, effect);
                glBindTexture(GL_TEXTURE_2D, target.color);
            }
```

```glsl
#version 330 core
in vec2 tex_coord;
out vec4 frag_color;
uniform sampler2DMS multisample_texture;
uniform int sample_count;
void main() {
    ivec2 size = textureSize(multisample_texture);
    ivec2 pixel = clamp(ivec2(tex_coord * vec2(size)), ivec2(0), size - 1);
    vec3 color = vec3(0.0);
    for (int sample_index = 0; sample_index < sample_count; ++sample_index)
        color += texelFetch(multisample_texture, pixel, sample_index).rgb;
    frag_color = vec4(color / float(sample_count), 1.0);
}
```

为什么先用 `textureSize` 取尺寸，再把它乘以 `tex_coord`？右侧的 `gl_FragCoord.xy` 包含视口在窗口中的偏移，而纹理的左下角仍然是 $(0,0)$。两个屏幕四边形各自的纹理坐标都从 0 到 1，换算成像素并限制在有效范围内，窗口缩放后仍能找到对应的样本。把它们的 RGB 相加再除以实际样本数，就得到等权平均的颜色。

![本仓库第 3 页实测，硬件解析与逐样本等权平均](../img/04/11/resolve.png)

我们不会深入探究自定义抗锯齿技术的细节，这里仅仅是给你一点启发。

在此基础上可以根据颜色/深度差异选择更复杂的重建方案，或与其他抗锯齿技术结合。上游本小节只给读取样本的入口，本仓库增加平均解析作为可运行对照，并不将研究性算法写成已完成案例。

> **常见误解：** MSAA 主要改善几何边缘覆盖，透明贴图里的高频 alpha、纹理闪烁和 shader 内部高光走样还需要各自的过滤或抗锯齿方法，增加样本数不是通用修复。

> **进阶（覆盖与着色频率）：** **多样本存储和逐样本着色是不同能力。** 本例在 OpenGL 3.3 中采用普通 MSAA，部分扩展或更高核心版本可控制 sample shading，以更高频率计算片段颜色。那会改变性能与插值需求，不能仅因已有四样本附件就宣称 shader 每像素执行四次。诊断画面时先分清覆盖不足还是着色采样不足，再选择方案。

## 上游源码与附加资源

- [Django](http://bullteacher.com/)
- [@文刀秋二](https://www.zhihu.com/people/edliu/answers)
- [精彩介绍](https://www.zhihu.com/question/20236638/answer/14438218)
- [上游源码或资源对照](https://learnopengl.com/code_viewer_gh.php?code=src/4.advanced_opengl/11.1.anti_aliasing_msaa/anti_aliasing_msaa.cpp)
- [上游源码或资源对照](https://learnopengl.com/code_viewer_gh.php?code=src/4.advanced_opengl/11.2.anti_aliasing_offscreen/anti_aliasing_offscreen.cpp)

## 本仓库示例

源码：[`main.cpp`](../../apps/04_advanced_opengl/11_anti_aliasing/main.cpp)，目标：`04_advanced_opengl__11_anti_aliasing`。正文标为源码的 C++/GLSL 均直接摘取此文件；标为概念说明的独立片段用于说明规范或未启用的更高版本功能。

初始化时按各 program 查询并缓存必需 uniform，任一位置为 -1 就报告失败并返回非零；渲染循环只使用已经检查的位置。位置属于具体 program，不能跨程序复用；也不能仅等待帧末 OpenGL 错误检查，因为 `glUniform*` 对位置 -1 会静默忽略更新。

```powershell
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug --target 04_advanced_opengl__11_anti_aliasing
.\build\mingw-gcc-debug\apps\04_advanced_opengl\11_anti_aliasing\04_advanced_opengl__11_anti_aliasing.exe
```

依赖准备、多配置生成器与其他工具链见[构建指南](../build.md)。直接启动，按 **空格** 翻页，按 **Esc** 退出。三维场景用 WASD 移动、鼠标转向、滚轮缩放，按 **R** 复位。第 1 页若标题提示窗口不支持 MSAA，请继续查看离屏页。

| 页 | 左侧 | 右侧 |
| --- | --- | --- |
| 1 | 窗口关闭多重采样 | 窗口开启多重采样 |
| 2 | 单采样 FBO | 多采样 RBO 解析 |
| 3 | RBO 硬件解析 | 多采样纹理逐样本平均 |
| 4 | 解析后原色 | 解析后灰度 |
| 5 | 单采样局部放大 | 多重采样局部放大 |

## 本章整体回顾

MSAA 在一个像素内保留多个覆盖、颜色和深度/模板样本。窗口默认附件由 GLFW 请求，离屏附件由应用创建；后处理通常先解析到单采样纹理，也可以用 sampler2DMS 自行读取样本。

图片出处见[资源记录](../img/04/README.md)，对应关系与验证边界见[覆盖清单](coverage.md)。

技术核校：[英文原文](https://learnopengl.com/Advanced-OpenGL/Anti-Aliasing)、[OpenGL 3.3 Core 规范](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)、[GLSL 3.30 规范](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)。[GLFW 帧缓冲提示](https://www.glfw.org/docs/3.4/window_guide.html#window_hints_fb)。

下一节：[高级光照](../05_advanced_lighting/01_advanced_lighting.md)。
