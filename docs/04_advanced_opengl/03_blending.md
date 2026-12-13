# 混合

| 项目 | 信息 |
| --- | --- |
| 原文 | [Blending](https://learnopengl.com/Advanced-OpenGL/Blending) |
| 作者 | Joey de Vries |
| 翻译 | Krasjet, [Django](http://bullteacher.com/) |
| 校对 | 暂无校对 |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/04%20Advanced%20OpenGL/03%20Blending/) |
| 本仓库示例 | [`apps/04_advanced_opengl/03_blending/main.cpp`](../../apps/04_advanced_opengl/03_blending/main.cpp) |

OpenGL中，**混合**(Blending)通常是实现物体**透明度**(Transparency)的一种技术。透明就是说一个物体（或者其中的一部分）并不完全遮住背景，它的颜色是物体本身的颜色和它背后其它物体的颜色按不同比例组合的结果。一个有色玻璃窗是一个透明的物体，玻璃有它自己的颜色，但它最终的颜色还包含了玻璃之后所有物体的颜色。这也是混合这一名字的出处，我们**混合**(Blend)（不同物体的）多种颜色为一种颜色。所以透明度能让我们看穿物体。

> **补充（透明度与混合）**　**alpha 表示覆盖或透明程度的数据；只有应用选择的丢弃、混合和深度策略，才能把它变成预期的图像。** 窗口、草叶、烟雾等都可能使用 alpha，但草叶的空白背景与玻璃的连续透光需要不同处理。

![上游教学图：blending_transparency.png](../img/04/03/blending_transparency.png)

透明的物体可以是完全透明的，也可以是半透明的。你可能已经看到过很多遍了，**alpha** 是颜色向量的第四个分量。在本节采用的普通透明混合方式下，alpha 为 1.0 时物体完全不透明，为 0.0 时完全透明。为 0.5 时，最终的 RGB 有一半来自物体自身，另一半来自它背后的颜色。

有些纹理只有三个颜色分量，红、绿、蓝。但一些材质的纹理会有一个内嵌的 alpha 通道，对每个纹素（Texel）都包含了一个 **alpha** 值。比如说，下面这个[窗户纹理](../img/04/03/blending_transparent_window.png)中的玻璃部分的 alpha 值约为 0.25。它原来是红色的，但由于有约 75% 的透明度，能让很大一部分的背景颜色透过来，让它看起来不那么红了。角落的 alpha 值是 0.0。

![上游教学图：blending_transparent_window.png](../img/04/03/blending_transparent_window.png)

我们很快就会将这个窗户纹理添加到场景中，但是首先我们需要讨论一个更简单的技术，来实现只有完全透明和完全不透明的纹理的透明度。

PNG 等格式可保存 alpha，JPEG 一般没有这个通道。本例由 stb_image 解码为 RGBA 并上传 `GL_RGBA8`，保留每个纹素的透明信息；不把整张图乘同一个固定透明度来替代贴图。GLFW 创建窗口，OpenGL 定义采样、片段和混合状态，驱动执行，应用决定绘制顺序。

```mermaid
flowchart LR
    A[RGBA 纹理采样] --> B{材质语义}
    B -->|二值草叶| C[alpha 阈值 discard]
    B -->|连续玻璃| D[先不透明 后排序透明]
    C --> E[深度比较及写入]
    D --> F[保留深度比较 关闭透明深度写入]
    F --> G[源目标颜色混合]
```

## 丢弃片段

有些图片并不需要半透明，只需要根据纹理颜色值，显示一部分，或者不显示一部分，没有中间情况。比如说草，如果想不太费劲地创建草这种东西，你需要将一张草的纹理贴在一个 2D 四边形（Quad）上，然后将这个四边形放到场景中。然而，草的形状和 2D 四边形的形状并不完全相同，所以你只想显示草纹理的某些部分，而忽略剩下的部分。

下面[这个纹理](../img/04/03/grass.png)正是这样的例子。我们想让草完全不透明，让其余部分完全透明。注意这里说的是想得到的效果，图片边缘的 alpha 可以包含中间值。

![上游教学图：grass.png](../img/04/03/grass.png)

所以当添加像草这样的植被到场景中时，我们不希望看到草的方形图像，而是只显示草的部分，并能看透图像其余的部分。我们想要**丢弃**(Discard)显示纹理中透明部分的片段，不将这些片段存储到颜色缓冲中。

在此之前，我们还要学习如何加载一个透明的纹理。要想加载有 alpha 值的纹理，我们并不需要改很多东西。这里让 `stb_image` 输出四个通道，在纹理生成过程中告诉 OpenGL，我们的纹理现在使用 alpha 通道了。以下摘录均来自 `03_blending/main.cpp`。

```cpp
    // OpenGL: 定义纹理图像存储；空指针仅分配空间。
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE,
                 pixels.get());
```

同样，保证你在片段着色器中获取了纹理的全部4个颜色分量，而不仅仅是RGB分量：

```glsl
        vec4 sampled = texture(surface_texture, vec2(local_pos.x + 0.5, 0.5 - local_pos.y));
```

既然我们已经知道该如何加载带透明通道的纹理了，是时候将它带入实战了。我们将在[深度测试](01_depth_testing.md)小节的场景中加入几棵草。

我们会创建一个数组，向里面添加几个 `glm::vec3` 变量来代表草的位置。

```cpp
    constexpr std::array<glm::vec3, 5> positions{{{-1.5F, 0.0F, -0.48F},
                                                  {1.5F, 0.0F, 0.51F},
                                                  {0.0F, 0.0F, 0.7F},
                                                  {-0.3F, 0.0F, -2.3F},
                                                  {0.5F, 0.0F, -0.6F}}};
```

每棵草都被渲染到了一个四边形上，贴上草的纹理。这并不能完美地表示3D的草，但这比加载复杂的模型要简单得多。使用一些小技巧，比如在同一个位置加入一些旋转后的草四边形，你仍然能获得比较好的结果的。

因为草的纹理是添加到四边形对象上的，我们还需要创建另外一个VAO，填充VBO，设置正确的顶点属性指针。

```cpp
    constexpr std::array<float, 18> quad_vertices{-0.5F, -0.5F, 0.0F, 0.5F,  -0.5F, 0.0F,
                                                  0.5F,  0.5F,  0.0F, -0.5F, -0.5F, 0.0F,
                                                  0.5F,  0.5F,  0.0F, -0.5F, 0.5F,  0.0F};
    const GLuint quad{create_vertex_array(resources, quad_vertices.data(), sizeof(quad_vertices))};
```

接下来，在绘制完地板和两个立方体后，我们将会绘制草。第 1 页两边都用 `grass`，`sorted` 此时是五个位置的原始副本。左边直接输出采样值，右边多做一次判断。

```cpp
            glBindVertexArray(quad);
            // OpenGL: 选择纹理单元，采样器使用对应的整数编号。
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, draw_grass ? grass : glass);
            glUniform1i(surface_texture, 0);
```

```cpp
            for (const auto& position : sorted) {
                // OpenGL: 颜色由固定的世界位置决定，排序不会改变同一扇窗的颜色。
                const int glass_mode{position.z < 0.0F ? 3 : 1};
                glUniform1i(surface_mode, draw_grass ? side + 1 : glass_mode);
                const glm::mat4 model{glm::translate(glm::mat4{1.0F}, position)};
                glUniformMatrix4fv(uniforms.model, 1, GL_FALSE, glm::value_ptr(model));
                glDrawArrays(GL_TRIANGLES, 0, 6);
            }
```

先看不丢弃片段的效果。

![上游教学图：blending_no_discard.png](../img/04/03/blending_no_discard.png)

草的轮廓之外怎么还有一个矩形？虽然我们读到了纹理的 alpha 值，OpenGL 并不会自动丢弃这些片段。我们需要自己检查它，决定哪些片段应该保留。

幸运的是，有了着色器，这还是非常容易的。GLSL 给了我们 `discard` 命令。一旦被调用，这个片段就不会写入颜色缓冲。有了这个指令，我们就能够在片段着色器中检测一个片段的 alpha 值是否低于某个阈值。如果是的话，则丢弃这个片段，就好像它不存在一样。

```glsl
#version 330 core
in vec3 local_pos;
out vec4 frag_color;
uniform vec4 object_color;
uniform sampler2D surface_texture;
uniform int surface_mode;
void main()
{
    if (surface_mode != 0) {
        vec4 sampled = texture(surface_texture, vec2(local_pos.x + 0.5, 0.5 - local_pos.y));
        if (surface_mode == 2 && sampled.a < 0.1) discard;
        // 同一张玻璃纹理交换红蓝通道，保留原来的 alpha，便于识别重叠顺序。
        frag_color = surface_mode == 3 ? sampled.bgra : sampled;
        return;
    }
    float pattern = mod(floor((local_pos.x + 0.5) * 8.0) +
                        floor((local_pos.z + 0.5) * 8.0), 2.0);
    frag_color = vec4(object_color.rgb * mix(0.72, 1.0, pattern), object_color.a);
}
```

这里，我们检测被采样的纹理颜色的alpha值是否低于0.1的阈值，如果是的话，则丢弃这个片段。在第 1 页右侧，留下的片段像不透明物体一样写入颜色和深度。现在它看起来就正常了：

![上游教学图：blending_discard.png](../img/04/03/blending_discard.png)

![本仓库第 1 页实测，直接绘制草纹理和丢弃透明片段](../img/04/03/grass_discard.png)

阈值可调，线性过滤会使边缘 alpha 连续变化。此法适合只有“有 / 无”的覆盖，不适合需要保留多级透明度的玻璃。UV 本例由局部矩形坐标得到，并在 y 方向匹配图像行顺序；图片加载不依赖全局垂直翻转。

> **重要：** 注意，当使用线性过滤采样纹理的边缘时，如果将环绕方式设置为 `GL_REPEAT`，OpenGL 可能会对边缘的值和纹理下一次重复的值进行插值。通常这没有问题，但是在这里，纹理图像顶部的透明区域可能与底部的纯色边缘插值。结果是一个半透明的有色边框，你可能会看见它环绕着纹理四边形。要想避免跨边插值，可以将这张纹理的环绕方式设置为 `GL_CLAMP_TO_EDGE`。

> **译注与修订（边缘采样）：** 草图边界外应使用边缘纹素，避免默认 `GL_REPEAT` 把另一侧颜色混进来。本例两轴设为 `GL_CLAMP_TO_EDGE`。纹理自身透明像素的 RGB 仍可能影响过滤，资源制作和预乘处理也是消除边缘色晕的因素。

对应加载函数检查失败路径，用 RAII 释放 CPU 图像，上传后设置过滤与环绕：

```cpp
/** @brief 统一上传 RGBA，保留草叶和玻璃的 alpha；失败不创建可用纹理。 */
GLuint load_texture(gpu_resources& resources, const char* relative) {
    const auto path{asset_path(relative)};
    int width{0};
    int height{0};
    int channels{0};
    const std::unique_ptr<unsigned char, stbi_image_deleter> pixels{
        stbi_load(path.string().c_str(), &width, &height, &channels, STBI_rgb_alpha)};
    if (!pixels) {
        std::cerr << "Texture load failed: " << path << '\n';
        return 0U;
    }
    GLuint texture{0U};
    // OpenGL: 创建纹理对象名称。
    glGenTextures(1, &texture);
    resources.textures.push_back(texture);
    // OpenGL: 绑定纹理到当前活动纹理单元的指定目标。
    glBindTexture(GL_TEXTURE_2D, texture);
    // OpenGL: 定义纹理图像存储；空指针仅分配空间。
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE,
                 pixels.get());
    // OpenGL: 配置纹理过滤与环绕状态。
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    return texture;
}
```

你可以在[这里](https://learnopengl.com/code_viewer_gh.php?code=src/4.advanced_opengl/3.1.blending_discard/blending_discard.cpp)找到源码。

## 混合

虽然直接丢弃片段很容易实现，但我们只能完全渲染一个片段，或者完全不渲染它。如果我们想渲染一扇有色的玻璃窗呢？我们既想看见窗户后面的物体，又想看见玻璃本身的颜色。要想渲染有多个透明度级别的图像，我们需要启用**混合**（Blending）。和 OpenGL 大多数的功能一样，我们可以用 `GL_BLEND` 来启用混合。

```cpp
                glEnable(GL_BLEND);
```

启用了混合之后，我们需要告诉OpenGL它该**如何**混合。

半透明表面需要把新片段颜色（**源** $C_s$）与当前颜色附件已有值（**目标** $C_d$）组合。混合默认禁用，启用 `GL_BLEND` 后由方程和系数控制，默认方程为加法：

$$C_{out}=C_sF_s+C_dF_d.$$

- $C_s$ 是源颜色向量。本例中它来自片段着色器输出的纹理颜色。
- $C_d$ 是目标颜色向量。这是当前储存在颜色缓冲中的颜色向量。
- $F_s$ 是源因子，指定源颜色各分量的权重。
- $F_d$ 是目标因子，指定目标颜色各分量的权重。

片段着色器运行完成后，并且所有的测试都通过之后，这个**混合方程**(Blend Equation)才会应用到片段颜色输出与当前颜色缓冲中的值（先前储存的颜色）上。源颜色和目标颜色将会由OpenGL自动设定，但源因子和目标因子的值可以由我们来决定。我们先来看一个简单的例子：

![上游教学图：blending_equation.png](../img/04/03/blending_equation.png)

我们有两个方形，我们希望将这个半透明的绿色方形绘制在红色方形之上。红色的方形将会是目标颜色（所以它应该先在颜色缓冲中），我们将要在这个红色方形之上绘制这个绿色方形。

问题来了，我们将因子值设置为什么？对于这里的非预乘颜色，我们想让绿色方形的 RGB 乘以它的 alpha 值，所以我们将 $F_s$ 设置为源颜色向量的 alpha 值，也就是 0.6。接下来就应该清楚了，如果绿色方形对最终颜色贡献了 60%，那么红色方形应该贡献 40%，即 `1.0 - 0.6`。所以我们将 $F_d$ 设置为 1 减去源颜色向量的 alpha 值。对 RGB 分量，这个方程变成了

$$C_{out}=(0,1,0)\times 0.6+(1,0,0)\times(1-0.6)=(0.4,0.6,0).$$

结果就是重叠方形的片段包含了 60% 的绿色和 40% 的红色。

![上游教学图：blending_equation_mixed.png](../img/04/03/blending_equation_mixed.png)

最终的颜色将会被储存到颜色缓冲中，替代之前的颜色。

这样子很不错，但我们该如何让OpenGL使用这样的因子呢？正好有一个专门的函数，叫做`glBlendFunc`。

`glBlendFunc(GLenum sfactor, GLenum dfactor)`函数接受两个参数，来设置**源**和**目标因子**。OpenGL为我们定义了很多个选项，我们将在下面列出大部分最常用的选项。`glBlendFunc` 给 RGB 和 alpha 选同一对系数；`glBlendFuncSeparate` 分开指定。下表记常量颜色为 $C_c$，常量 alpha 为 $\alpha_c$，常量由 `glBlendColor` 设置。颜色因子按分量计算，alpha 分量有相应规则。

| 因子 | RGB 因子含义 |
| --- | --- |
| `GL_ZERO` / `GL_ONE` | 0 / 1 |
| `GL_SRC_COLOR` / `GL_ONE_MINUS_SRC_COLOR` | $C_s$ / $1-C_s$ |
| `GL_DST_COLOR` / `GL_ONE_MINUS_DST_COLOR` | $C_d$ / $1-C_d$ |
| `GL_SRC_ALPHA` / `GL_ONE_MINUS_SRC_ALPHA` | $\alpha_s$ / $1-\alpha_s$ |
| `GL_DST_ALPHA` / `GL_ONE_MINUS_DST_ALPHA` | $\alpha_d$ / $1-\alpha_d$ |
| `GL_CONSTANT_COLOR` / `GL_ONE_MINUS_CONSTANT_COLOR` | $C_c$ / $1-C_c$ |
| `GL_CONSTANT_ALPHA` / `GL_ONE_MINUS_CONSTANT_ALPHA` | $\alpha_c$ / $1-\alpha_c$ |
| `GL_SRC_ALPHA_SATURATE` | RGB 用 $\min(\alpha_s,1-\alpha_d)$，alpha 因子为 1；用于源因子 |

为了获得之前两个方形的混合结果，我们需要使用源颜色向量的 $\alpha_s$ 作为源因子，使用 $1-\alpha_s$ 作为目标因子。对应的调用是 `glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA)`。

也可以使用 `glBlendFuncSeparate` 为 RGB 和 alpha 通道分别设置不同的选项。前两个参数决定 RGB 的源、目标因子，后两个参数决定 alpha 的源、目标因子。

```cpp
                glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE,
                                    GL_ONE_MINUS_SRC_ALPHA);
```

例如普通 `glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA)` 会让输出 alpha 也按 $\alpha_s^2+\alpha_d(1-\alpha_s)$ 计算。若希望保留通常的 source-over 覆盖 alpha，应分开用 `GL_ONE, GL_ONE_MINUS_SRC_ALPHA`，得到 $\alpha_s+\alpha_d(1-\alpha_s)$。如果后两个参数选用 `GL_ONE, GL_ZERO` ，则直接把 alpha 改成源 alpha，是另一种目标，不能称为通用透明合成。

OpenGL甚至给了我们更多的灵活性，允许我们改变方程中源和目标部分的运算符。当前源和目标是相加的，但如果愿意的话，我们也可以让它们相减。`glBlendEquation(GLenum mode)`允许我们设置运算符，它提供了五个选项：

| 方程 | 结果 |
| --- | --- |
| `GL_FUNC_ADD` | $C_sF_s+C_dF_d$ |
| `GL_FUNC_SUBTRACT` | $C_sF_s-C_dF_d$ |
| `GL_FUNC_REVERSE_SUBTRACT` | $C_dF_d-C_sF_s$ |
| `GL_MIN` / `GL_MAX` | 逐分量最小 / 最大，忽略混合系数 |

通常我们都可以省略调用`glBlendEquation`，因为`GL_FUNC_ADD`对大部分的操作来说都是我们希望的混合方程，但如果你真的想打破主流，其它的方程也可能符合你的要求。

## 渲染半透明纹理

既然我们已经知道OpenGL是如何处理混合的了，是时候将我们的知识运用到实战中了，我们将会在场景中添加几个半透明的窗户。我们将使用本节开始的那个场景，但是这次不再是渲染草的纹理了，我们现在将使用本节开始时的那个[透明的窗户](../img/04/03/blending_transparent_window.png)纹理。

首先，在绘制半透明窗户之前启用混合，并设定相应的混合函数。由于启用了混合，我们不再像画草那样丢弃片段，直接输出采样颜色，包括它的 alpha 分量。现在，每当窗户的片段通过测试时，OpenGL 都会将当前片段的颜色和颜色缓冲中已有的颜色根据 alpha 值进行混合。由于玻璃部分是半透明的，我们应该能透过窗户看到背后的场景了。

> **本仓库示例**　第 2 页两边都按数组原顺序绘制玻璃。左边保留深度写入，右边关闭深度写入。为了让你分清前后两层，世界坐标 z 小于零的玻璃交换红蓝通道，alpha 保持不变。第 3 页也使用相同的配色。

![上游教学图：blending_incorrect_order.png](../img/04/03/blending_incorrect_order.png)

如果你仔细看的话，你可能会注意到有些不对劲。最前面窗户的透明部分遮蔽了背后的窗户？这为什么会发生呢？

即便窗户的某个片段完全透明，它也可能通过深度测试，写入自己的深度。后面再画一扇更远的窗户时，对应片段会在深度测试中失败，甚至没有机会参与混合。

深度测试不知道“看起来透明”，它仍按片段深度比较。只开混合不会取消深度写入。反过来，完全关闭深度测试又会使玻璃覆盖本应挡住它的不透明物体，因此需要同时安排比较、写入与顺序。

![本仓库第 2 页实测，未排序时只改变深度写入](../img/04/03/glass_depth.png)

所以我们不能随意地决定如何渲染窗户，让深度缓冲解决所有的问题了。要想保证窗户中能够显示它们背后的窗户，我们需要首先绘制背后的那扇窗户。也就是说，绘制前要先将窗户按照从远到近的顺序排列。

> **重要：** 对于草这种只需要完全透明或完全不透明两种结果的物体，我们可以选择丢弃透明的片段，保留下来的部分就可以像普通不透明物体那样使用深度缓冲。

## 不要打乱顺序

要想让这里的普通透明混合在多个物体上工作，我们需要最先绘制最远的物体，最后绘制最近的物体。普通不需要混合的物体仍然可以使用深度缓冲正常绘制，所以它们不需要排序。但我们仍要保证它们在绘制（排序的）透明物体之前已经绘制完毕了。当绘制一个有不透明和透明物体的场景的时候，大体的原则如下：

1. 先绘制所有不透明的物体。
2. 对所有透明的物体排序。
3. 按顺序绘制所有透明的物体。

排序透明物体的一种方法是，从观察者视角获取物体的距离。这可以通过计算摄像机位置向量和物体的位置向量之间的距离所获得。原例接下来把距离和它对应的位置向量存储到一个STL库的`map`数据结构中。`map`会自动根据键值(Key)对它的值排序，所以只要我们添加了所有的位置，并以它的距离作为键，它们就会按距离排序，但键相同时需要特别处理。

结果就是一个排序后的容器对象，它根据`distance`键值从低到高储存了每个窗户的位置。

接下来，在渲染的时候，我们以逆序（从远到近）从 `map` 中获取值，按这个顺序绘制对应的窗户。

我们使用了`map`的一个反向迭代器(Reverse Iterator)，反向遍历其中的条目，并将每个窗户四边形位移到对应的窗户位置上。

> **本仓库示例**　如果直接用距离作为 `std::map` 的唯一键，两扇距离相等的窗户可能相互覆盖。这里保留所有位置，每帧按距离平方从大到小稳定排序，再正向遍历。平方距离与距离的顺序相同，还省去了开方。第 3 页左右都保留深度测试并关闭玻璃的深度写入，只有右侧排序。

```cpp
            // OpenGL: 不透明场景先绘制，写入两个视口各自的深度。
            glUniform1i(surface_mode, 0);
            draw_scene(uniforms);
            const bool draw_grass{page_index == 0U};
            std::array<glm::vec3, 5> sorted{positions};
            if (page_index == 2U && side == 1) {
                std::stable_sort(
                    sorted.begin(), sorted.end(), [](const auto& left, const auto& right) {
                        return glm::dot(camera_position - left, camera_position - left) >
                               glm::dot(camera_position - right, camera_position - right);
                    });
            }
            glBindVertexArray(quad);
            // OpenGL: 选择纹理单元，采样器使用对应的整数编号。
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, draw_grass ? grass : glass);
            glUniform1i(surface_texture, 0);
            if (!draw_grass) {
                glEnable(GL_BLEND);
                // OpenGL: 分别设置 RGB 与 alpha 的源/目标系数。
                glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE,
                                    GL_ONE_MINUS_SRC_ALPHA);
                // OpenGL: 第二页仅左侧写入玻璃深度，第三页两侧均只读深度。
                glDepthMask(page_index == 1U && side == 0 ? GL_TRUE : GL_FALSE);
            }
            for (const auto& position : sorted) {
                // OpenGL: 颜色由固定的世界位置决定，排序不会改变同一扇窗的颜色。
                const int glass_mode{position.z < 0.0F ? 3 : 1};
                glUniform1i(surface_mode, draw_grass ? side + 1 : glass_mode);
                const glm::mat4 model{glm::translate(glm::mat4{1.0F}, position)};
                glUniformMatrix4fv(uniforms.model, 1, GL_FALSE, glm::value_ptr(model));
                glDrawArrays(GL_TRIANGLES, 0, 6);
            }
            glDepthMask(GL_TRUE);
            // OpenGL: 恢复不透明阶段的条件，下一侧从同一状态开始。
            glDisable(GL_BLEND);
```

这是排序透明物体的一个比较简单的实现，它能够修复之前的问题，现在场景看起来是这样的。

![上游教学图：blending_sorted.png](../img/04/03/blending_sorted.png)

你可以在[这里](https://learnopengl.com/code_viewer_gh.php?code=src/4.advanced_opengl/3.2.blending_sort/blending_sorted.cpp)找到带有排序的完整源代码。

![本仓库第 3 页实测，相同的只读深度，比较数组顺序与从远到近](../img/04/03/03_blending.png)

虽然按照距离排序物体这种方法对我们这个场景在默认视角下能够正常工作，但它并没有考虑旋转、缩放或者其它的变换，奇怪形状的物体需要不同的衡量方法，而不是仅仅一个位置向量。

在场景中排序物体是一件很困难的事，很大程度上由你场景的类型所决定，更别说它额外需要消耗的处理能力了。完整渲染一个包含不透明和透明物体的场景并不是那么容易。更高级的技术还有**次序无关透明度**(Order Independent Transparency, OIT)，但这超出本教程的范围了。现在，你还是必须要使用普通的混合方式，但如果你很小心，并且知道目前方法的限制的话，你仍然能够获得一个比较不错的混合实现。

> **补充（排序的限制）**　相交表面可能互相穿插，细长表面的中心距离也不能代表每个像素的前后关系。可考虑拆分图元或深度剥离等技术。透明粒子、玻璃和植被也可能需要不同材质策略。

> **常见误解：** alpha 等于 0 不会自动执行 discard，也不会自动禁止深度写入；片段着色器、固定功能混合和深度附件是三个独立环节。

> **进阶（预乘 alpha）：** **纹理与混合系数必须采用同一约定。** 本例的 RGB 尚未乘 alpha，使用源 RGB 因子 `GL_SRC_ALPHA`。预乘纹理已保存 $C\alpha$，通常改用 `GL_ONE` 与 `GL_ONE_MINUS_SRC_ALPHA`，避免再乘一次。预乘还能改善某些过滤边缘，但不能消除绘制顺序问题；颜色空间和离屏目标 alpha 的含义也应一起约定。

## 上游源码与附加资源

- [Django](http://bullteacher.com/)
- [上游源码或资源对照](https://learnopengl.com/code_viewer_gh.php?code=src/4.advanced_opengl/3.1.blending_discard/blending_discard.cpp)
- [上游源码或资源对照](https://learnopengl.com/code_viewer_gh.php?code=src/4.advanced_opengl/3.2.blending_sort/blending_sorted.cpp)

## 本仓库示例

源码：[`main.cpp`](../../apps/04_advanced_opengl/03_blending/main.cpp)，目标：`04_advanced_opengl__03_blending`。正文标为源码的 C++/GLSL 均直接摘取此文件；标为概念说明的独立片段用于说明规范或未启用的更高版本功能。

```powershell
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug --target 04_advanced_opengl__03_blending
.\build\mingw-gcc-debug\apps\04_advanced_opengl\03_blending\04_advanced_opengl__03_blending.exe
```

依赖准备、多配置生成器与其他工具链见[构建指南](../build.md)。直接启动，按 **空格** 翻页，按 **R** 恢复本页预置视角。用 WASD 移动、鼠标转向、滚轮调整视野角，按 **Esc** 退出。两个视口共用相机，标题按从左到右的顺序标出对照条件。以下页码从 1 开始，源码中的 `page_index` 从 0 开始。

| 页 | 左侧 | 右侧 |
| --- | --- | --- |
| 1 | 草纹理直接输出 | 丢弃 alpha 小于 0.1 的片段 |
| 2 | 未排序玻璃，写入深度 | 未排序玻璃，只读深度 |
| 3 | 只读深度，原顺序 | 只读深度，从远到近 |

## 本章整体回顾

透明贴图需要先区分二值覆盖与连续半透明。前者用 discard，后者用混合；混合系数、绘制顺序、深度比较与深度写入共同决定结果，alpha 不会自动解决遮挡。

图片出处见[资源记录](../img/04/README.md)，对应关系与验证边界见[覆盖清单](coverage.md)。

技术核校：[英文原文](https://learnopengl.com/Advanced-OpenGL/Blending)、[OpenGL 3.3 Core 规范](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)、[GLSL 3.30 规范](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)。

下一节：[面剔除](04_face_culling.md)。
