# Gamma 校正

| 项目 | 信息 |
| --- | --- |
| 原文 | [Gamma-Correction](https://learnopengl.com/Advanced-Lighting/Gamma-Correction) |
| 作者 | Joey de Vries |
| 翻译 | [Django](http://bullteacher.com/) |
| 校对 | [AoZhang](https://github.com/SuperAoao) |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/05%20Advanced%20Lighting/02%20Gamma%20Correction/) |
| 本仓库示例 | [main.cpp](../../apps/05_advanced_lighting/02_gamma_correction/main.cpp) |

> **译注**　中文站提示本节暂未完全重写，建议对照[英文原文](https://learnopengl.com/Advanced-Lighting/Gamma-Correction)阅读。

当我们计算出场景中所有像素的最终颜色以后，我们就必须把它们显示在显示器上。过去，大多数显示器是阴极射线管显示器（CRT）。这些显示器有一个物理特性就是两倍的输入电压并不能产生两倍的亮度。用归一化的输入 $C$ 和亮度 $L$ 描述这种简化的关系，可以写成 $L\approx C^{2.2}$。这里的指数就是我们常说的显示器 Gamma。

> **译注（显示器 Gamma）**　Gamma 也叫灰度系数。在这个简化模型中，输入和亮度都归一化到 0 到 1。Gamma 为 1 时，输入多少就得到多少亮度。看一看本节第二张图，Gamma 为 2.2 时，中间调比直线上的值暗，Gamma 为 0.45 时则更亮。如果先应用指数约为 0.45 的曲线，再经过指数为 2.2 的显示响应，就能大致抵消原来的偏暗。

人眼感知到的明暗变化与光的物理强度并不成正比。为了更好地理解这意味着什么，请看下面的图片。

![上游教学图：gamma_correction_brightness.png](../img/05/02/gamma_correction_brightness.png)

比较一下这两行灰阶。哪一行看起来从黑到白变化得更均匀？再看看靠近黑色的几格，同样大小的数值变化，在暗部和亮部看起来一样明显吗？

第一行从黑到白的变化看起来比较均匀。第二行每一格增加相同的线性光强，靠近黑色的几格看起来差别却更大。这样一来，如果我们只有有限个数值可以用来存储亮度，就可以把更多的数值留给暗部，表示人眼容易分辨的差别。

> **译注（物理亮度与感知亮度）**　从 0.1 到 0.2 和从 0.4 到 0.8，两个数值都翻了一倍，但这并不保证人眼感觉到的亮度恰好也翻倍。人眼对暗部的变化往往更敏感。显示器的发光亮度、图像里存储的数值和人眼感受到的明暗是三个不同的量。在光谱、观察时间和面积等条件相同时，可以把第二行中 0.1 和 0.2 的差别想象成接收到的光子数相差一倍。可参考译者给出的[解释](https://www.zhihu.com/question/27467127/answer/37602200)。

显示器的这种非线性映射，在渲染图像时会产生一个问题。如果我们在应用中配置的亮度和颜色是根据显示器上看到的效果调出来的，那么直接拿这些数值计算光照，会得到什么结果呢？请看下图。

> **补充（线性光照）**　**把颜色解码到线性空间进行光照，再对最终结果编码一次；不要对法线、深度等数据贴图应用颜色传递函数。** 本篇把图片中的数值、线性光照量与显示编码分开。

![上游教学图：gamma_correction_gamma_curves.png](../img/05/02/gamma_correction_gamma_curves.png)

图中的直线代表线性颜色或亮度值（Gamma 为 1）。比如，光的颜色向量 $\mathbf L=(0.5,0.0,0.0)$ 表示红色通道的线性强度为一半。如果我们在线性空间中把它翻倍，就会变成 $(1.0,0.0,0.0)$。然而，如果把原来的 0.5 直接交给图中 Gamma 为 2.2 的显示器，显示出的相对亮度就只有 $0.5^{2.2}\approx0.218$。在这儿问题就出现了。当我们把数值从 0.5 增加到 1.0 时，显示出的亮度会变成原来的约 4.59 倍！

直到现在，我们还一直假设所有的工作都是在线性空间中进行的。可是，如果把图片里已经编码的颜色直接代入光照公式，或者把算出的线性光照直接送给显示器，结果就偏离了预期。出于这个原因，我们（以及艺术家）往往会把光照值设置得更亮一些。同时，还要记住，图中两条曲线最小的亮度相同，最大的亮度也相同，只有中间的亮度被压暗了。

> **补充（显示设备）**　这里用 CRT 的近似幂函数帮助理解曲线。现代显示链路还涉及色彩管理、显示器特性和系统合成，不能把这个模型当作所有设备的精确响应。

随着更多先进的光照算法的引入，这一点变得更加明显。

![上游教学图：gamma_correction_example.png](../img/05/02/gamma_correction_example.png)

比较一下两幅图中较暗的区域。通过 Gamma 校正，我们又能分辨出许多原来挤在一起的暗部细节。接下来看看这是怎么做到的。

如果没有正确地处理显示器的 Gamma，光照看起来就会不对劲，艺术家将很难获得逼真和好看的结果。解决方案正是应用 **Gamma 校正**。

OpenGL 规范定义纹理的 sRGB 解码和帧缓冲的 sRGB 编码；驱动执行转换，应用给材质指定正确格式并安排只编码一次。GLFW 只能请求窗口系统提供 sRGB 能力，不能保证结果。本例因此使用格式明确的自建 sRGB 输出附件，再把已编码结果复制到窗口。

```mermaid
flowchart LR
    A[sRGB 颜色贴图] --> B[采样解码为线性 RGB]
    B --> C[光照相加与衰减]
    D[法线/高度等线性数据] --> C
    C --> E[最后一次输出编码]
    E --> F[窗口中的显示码值]
```

## Gamma 校正

Gamma 校正（Gamma Correction）的思路是在最终的颜色输出到显示器之前，先对颜色应用显示响应的逆变换。回顾前面的曲线图，我们可以看到另一条曲线，它与显示器的 Gamma 曲线互为反函数。在这个简化模型里，我们先对线性值取 $1/2.2$ 次幂，显示器再对它取 $2.2$ 次幂，两个操作就会相互抵消。

我们来看另一个例子。还是那个暗红色 $(0.5,0.0,0.0)$。在将颜色发送给显示器之前，我们先对红色通道应用 Gamma 校正曲线，得到 $0.5^{1/2.2}\approx0.73$。校正后的颜色 $(0.73,0.0,0.0)$ 接着被发送给显示器，最终显示出来的红色通道亮度约为 $0.73^{2.2}\approx0.5$。这正是我们在应用中设置的线性值。

> **补充（算一算）**　在纯幂模型中，编码为 $C=L^{1/2.2}$，随后设备响应 $C^{2.2}$ 恢复到线性亮度。线性 0.5 先编码约为 0.73，经过响应后仍约为 0.5。这里的操作是取幂，不是“乘上一条曲线”；0 和 1 之外的中间值才会变化。

> **原提示与修订：** 2.2 是常用近似，**sRGB 不是纯 Gamma 2.2**。它包含接近黑色处的线性段和其他区间的 2.4 次幂段。每台显示器的响应有所不同，所以游戏经常会提供调整 Gamma 的选项。游戏的亮度滑块也不能替代对附件格式、输入颜色空间和最终编码次数的检查。

> **译注**　前面说非线性编码适合存储人眼能分辨的明暗变化，那为什么还需要校正呢？因为我们希望在计算光照时，1.0 的光强是 0.5 的两倍。编码用来保存或传递结果，光照相加则要在线性空间中做。

对 $0\le L\le1$，sRGB 编码可以写为

$$
C=\begin{cases}12.92L,& L\le0.0031308\\1.055L^{1/2.4}-0.055,& L>0.0031308.\end{cases}
$$

有两种在场景中应用 Gamma 校正的方式。

- 使用 OpenGL 内建的 sRGB 帧缓冲转换。
- 自己在片段着色器中进行 Gamma 校正。

两种实现路径都应掌握。第一种由硬件完成：给输出颜色附件选择 `GL_SRGB8_ALPHA8`，再开启 `GL_FRAMEBUFFER_SRGB`，片段程序输出线性 RGB，写附件时由 OpenGL 编码。若附件是线性格式，仅启用状态不会把它变成 sRGB。对默认窗口需请求能力并查询实际编码；本例的第 4 页右侧使用自建附件，从而不依赖窗口系统选择。

本例先分配与单个视口等大的颜色附件，再确认绑定的绘制帧缓冲确实使用 sRGB 编码。

```cpp
        constexpr std::array<GLint, 1> output_format{GL_SRGB8_ALPHA8};
        if (!resize_target(resources, output_target, size, size, output_format, true)) {
            return EXIT_FAILURE;
        }
        GLint encoding{0};
        // OpenGL: 只有 sRGB 附件才会受 FRAMEBUFFER_SRGB 状态控制。
        glGetFramebufferAttachmentParameteriv(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                                              GL_FRAMEBUFFER_ATTACHMENT_COLOR_ENCODING, &encoding);
        if (encoding != GL_SRGB) {
            std::cerr << "Expected an sRGB color attachment\n";
            return EXIT_FAILURE;
        }
```

开启 `GL_FRAMEBUFFER_SRGB` 只需要调用 `glEnable`。本例在绘制每一侧之前选择相应的状态。

```cpp
            if (path.output == output_path::srgb || path.output == output_path::twice) {
                // OpenGL: 在线性片段输出写入 sRGB 附件时编码，twice 额外保留着色器编码。
                glEnable(GL_FRAMEBUFFER_SRGB);
            } else {
                glDisable(GL_FRAMEBUFFER_SRGB);
            }
```

自此，只要片段着色器输出的是线性值，写到这个 sRGB 颜色附件时，硬件就会帮我们完成编码。使用这种方法（和其他方法）应该记住的重点是，只在最终输出时进行一次显示编码。若提前编码，后面的操作又把这些数值当成线性颜色，就会出错。

若场景包含多级帧缓冲，光照、泛光合成和其他需要线性运算的中间附件应保持线性。把编码安排到最后一个输出阶段，通常比在每个物体程序结尾各自编码更容易检查。硬件 sRGB 写入还对混合有相应的线性化语义；不要先编码源颜色再让固定功能混合把它当成线性量。

第二种方法需要更多的工作，但也让我们完全控制 Gamma 操作。我们在输出最终颜色的片段着色器末尾，对每个 RGB 分量取 $1/2.2$ 次幂。

```glsl
    if (encode_output) color = pow(max(color, vec3(0.0)), vec3(1.0 / 2.2));
    frag_color = vec4(color, 1.0);
```

这种方法的一个问题是，为了保持一致性，如果你有十几个直接绘制到窗口的片段着色器，就必须为每个着色器添加校正代码。一个更简单的解决方案是在渲染循环中引入一个后处理阶段，在最后绘制屏幕四边形时进行 Gamma 校正，这样就只需要做一次。

第 4 页两侧都由硬件解码同一张木纹贴图，左边在着色器里取幂，右边在写入颜色附件时使用 sRGB 分段函数。看看地板远端较暗的木纹，两个结果相近，却不会处处相等。

![本仓库第 4 页实测，幂函数近似与 sRGB 输出编码](../img/05/02/output.png)

如果既在着色器中取幂，又打开帧缓冲编码呢？第 5 页左边只编码一次，右边有意编码两次。中央箱子的木纹明显发白。

![本仓库第 5 页实测，编码一次与重复编码](../img/05/02/twice.png)

### sRGB 纹理

当你在计算机上绘制或编辑一张图片时，你所选择的颜色通常是根据显示器上看到的效果决定的。假如把图片里暗红色的数值翻一倍，显示出来的红光强度也一定会翻一倍吗？我们已经看到，这取决于图像的编码方式。

照片、绘画和为显示而制作的颜色贴图经常采用 sRGB 编码，但不是所有图片都如此，应以资源约定为准。若把编码值直接当作线性反照率参与光照，随后又执行最终编码，就会得到错误的亮度关系。

![上游教学图：gamma_correction_srgbtextures.png](../img/05/02/gamma_correction_srgbtextures.png)

纹理图像太亮了。想想看，当我们根据显示器上看到的颜色创建图像时，保存的 RGB 数值可能就已经经过了编码。如果把这些数值当成线性颜色使用，渲染器又在最后做了一次编码，图像就会偏亮。第 2 页只改变纹理输入，注意左侧箱子的亮度。

![本仓库第 2 页实测，遗漏输入解码与正确解码](../img/05/02/missing_decode.png)

为了解决这个问题，可以让纹理美工直接提供线性颜色。不过，很多颜色贴图已经以 sRGB 格式保存。另一个解决方案是在对其颜色值进行光照计算之前，把这些 sRGB 纹理转换到线性空间。第 3 页左侧把纹理当作普通 RGBA 数据，采样后用幂函数近似解码。

```glsl
    vec3 albedo = texture(diffuse_texture, vertex_in.tex_coord * 4.0).rgb;
    if (decode_input) albedo = pow(albedo, vec3(2.2));
```

为每个 sRGB 纹理做这件事非常烦人。幸好，OpenGL 给我们提供了另一个方案，这就是 `GL_SRGB` 和 `GL_SRGB_ALPHA` 内部纹理格式。本例要求 stb_image 输出四个分量，在上传时明确使用带位数的 `GL_SRGB8_ALPHA8` 或 `GL_RGBA8`。

```cpp
GLuint load_texture(gpu_resources& resources, const std::filesystem::path& path, bool srgb) {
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
    // OpenGL: 创建纹理名称，实际存储由后续图像分配建立。
    glGenTextures(1, &texture);
    resources.textures.push_back(texture);
    // OpenGL: 将纹理绑定到当前活动单元的指定目标。
    glBindTexture(GL_TEXTURE_2D, texture);
    // OpenGL: 相同的 RGBA 字节按内部格式决定采样时是否解码 RGB。
    glTexImage2D(GL_TEXTURE_2D, 0, srgb ? GL_SRGB8_ALPHA8 : GL_RGBA8, width, height, 0, GL_RGBA,
                 GL_UNSIGNED_BYTE, pixels.get());
    // OpenGL: 设置当前目标纹理的过滤或环绕参数。
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    return texture;
}
```

`GL_SRGB8_ALPHA8` 的 RGB 在采样时解码，alpha 不按 sRGB 曲线变换。上传参数中的外部 `GL_RGBA` 描述 CPU 字节排列；内部格式才决定 GPU 存储与颜色解释。法线图、粗糙度图、深度/高度图和本仓库的镜面强度遮罩是数值数据，保持线性格式。镜面颜色贴图是否需要解码取决于它存的是颜色还是参数，不能仅凭文件名判断。

下面两次加载使用同一份文件。第 3 页右侧用 `wood`，硬件对 sRGB 纹理采样时自动解码 RGB，不再手动取幂。左侧用 `raw_wood`，硬件按普通纹理读取。

```cpp
    const GLuint wood{
        load_texture(resources, asset_path("textures/advanced_lighting/wood.png"), true)};
    if (program.id == 0U || wood == 0U)
        return EXIT_FAILURE;
    const GLuint raw_wood{
        load_texture(resources, asset_path("textures/advanced_lighting/wood.png"), false)};
    if (raw_wood == 0U)
        return EXIT_FAILURE;
```

![本仓库第 3 页实测，采样后取幂与 sRGB 纹理解码](../img/05/02/input.png)

> **进阶（过滤与解码）：** **先对两个数值取平均，再解码，通常和先解码再取平均不同。** 以黑白相邻的两个纹素为例，平均码值 0.5 按 2.2 次幂解码只得到约 0.218，线性值的平均却是 0.5。OpenGL 3.3 允许实现选择 sRGB 转换与过滤的先后顺序。两侧画面还会受到幂函数近似和采样精度的影响。

> **常见误解：** sRGB 解码与最终编码相互配合，不是“同一份颜色校正两次”。前者把输入码值变成线性量，后者把计算结果变成输出码值。错误是遗漏其中一步，或对同一方向重复执行。

## 衰减

Gamma 校正的另一个影响体现在光照衰减上。回想一下我们之前讨论过的点光源。把物体移到离光源两倍远的地方，我们希望它接收到的直接光照变为原来的多少呢？

理想点光源在自由空间、固定接收方向等条件下满足距离平方反比，即 $a(d)=1/d^2$。实际局部光照还需考虑接收面的余弦项、材质与光源模型，不能将这个公式称为适用于所有光源的完整规律。

所以距离翻倍时，只看衰减这一项，剩下的是原来的四分之一。下面的代码同时保留了平方反比和一次反比两个分支。

```glsl
        float attenuation = inverse_distance ? 1.0 / distance_to_light :
            1.0 / (distance_to_light * distance_to_light);
```

然而，当我们使用平方反比衰减公式，却没有在输出时做 Gamma 校正，衰减效果常常过于强烈，光只能照亮一小圈。出于这个原因，我们曾使用[光源](../02_lighting/05_light_casters.md)一节中讨论的经验方程，此外还可以使用双曲线函数 $1/d$。

一次反比在没有 Gamma 校正的时候可能看起来更自然。不过，当我们开启 Gamma 校正以后，一次反比又显得太弱了，平方反比突然有了更好的效果。下图显示了其中的不同。

![上游教学图：gamma_correction_attenuation.png](../img/05/02/gamma_correction_attenuation.png)

若把线性 $1/d^2$ 直接交给幂响应显示设备，简化模型下可见响应变为 $(1/d^2)^{2.2}=1/d^{4.4}$，显得下降过快。同样，$(1/d)^{2.2}=1/d^{2.2}$，指数接近 2。以前用 $1/d$ 调出的外观，可能相当于在抵消错误的显示响应；接入正确编码后，它又会衰减过慢。这解释了原文的对照图，而不是证明一次反比在物理上更准确。

> **原提示：** 第二章的 $1/(K_c+K_ld+K_qd^2)$ 仍可作为可控的经验衰减。线性流程并不禁止艺术调整，但应在统一的空间中重新选择参数，不能把旧场景经过错误编码“刚好好看”的值当作物理标定。

把这些步骤合在一起，就得到本例的片段着色器。四盏灯位于地板上方。先取得颜色，逐灯计算漫反射、高光和衰减，累加完毕再按所选路径处理最终输出。

```glsl
#version 330 core
in VertexData { vec3 position; vec3 normal; vec2 tex_coord; } vertex_in;
out vec4 frag_color;
uniform sampler2D diffuse_texture;
uniform vec3 camera_pos;
uniform bool decode_input;
uniform bool encode_output;
uniform bool inverse_distance;
void main() {
    vec3 albedo = texture(diffuse_texture, vertex_in.tex_coord * 4.0).rgb;
    if (decode_input) albedo = pow(albedo, vec3(2.2));
    vec3 normal = normalize(vertex_in.normal);
    vec3 view_dir = normalize(camera_pos - vertex_in.position);
    vec3 color = vec3(0.0);
    for (int i = 0; i < 4; ++i) {
        vec3 light_pos = vec3(-3.0 + 2.0 * float(i), 2.3, 1.6);
        vec3 delta = light_pos - vertex_in.position;
        float distance_to_light = max(length(delta), 0.1);
        if (dot(delta, delta) < 0.000001) continue;
        vec3 light_dir = normalize(delta);
        vec3 halfway = light_dir + view_dir;
        float diffuse = max(dot(normal, light_dir), 0.0);
        float specular = 0.0;
        if (diffuse > 0.0 && dot(normal, view_dir) > 0.0 && dot(halfway, halfway) > 0.000001)
            specular = pow(max(dot(normal, normalize(halfway)), 0.0), 32.0);
        float attenuation = inverse_distance ? 1.0 / distance_to_light :
            1.0 / (distance_to_light * distance_to_light);
        color += (albedo * diffuse + vec3(specular * 0.2)) *
                 (0.5 + float(i) * 0.8) * attenuation;
    }
    if (encode_output) color = pow(max(color, vec3(0.0)), vec3(1.0 / 2.2));
    frag_color = vec4(color, 1.0);
}
```

第 6 页左右两侧只改变衰减方式，分别使用一次反比和平方反比，颜色纹理都由硬件解码，最后都近似编码。程序将过小距离钳到 0.1，避免在理想点源位置除零。这是数值上的保护，也意味着极近区域不再严格遵循理想公式。

![本仓库第 6 页实测，一次反比与平方反比](../img/05/02/attenuation.png)

你可以在[这里](https://learnopengl.com/code_viewer_gh.php?code=src/5.advanced_lighting/2.gamma_correction/gamma_correction.cpp)找到原示例源码。原示例用空格切换有无 Gamma 校正，本仓库第 1 页把这两种情况并排画出来，使用同一份木纹图片和相同的平方反比衰减。从第 2 页起再逐项比较。

![本仓库第 1 页实测，未校正与输入解码、线性计算、输出编码](../img/05/02/02_gamma_correction.png)

每一页都按下面的顺序绘制两次，分别选取输入纹理、手动解码开关、手动编码开关、硬件编码开关和衰减方式。复制前关闭 sRGB 转换，保持附件中已有的数值。`glBlitFramebuffer` 的目标矩形决定结果落在窗口的哪一侧。

```cpp
        const comparison& page{pages[page_index]};
        glViewport(0, 0, size, size);
        for (int side{0}; side < 2; ++side) {
            const lighting_path& path{side == 0 ? page.left : page.right};
            glBindFramebuffer(GL_FRAMEBUFFER, output_target.framebuffer);
            if (path.output == output_path::srgb || path.output == output_path::twice) {
                // OpenGL: 在线性片段输出写入 sRGB 附件时编码，twice 额外保留着色器编码。
                glEnable(GL_FRAMEBUFFER_SRGB);
            } else {
                glDisable(GL_FRAMEBUFFER_SRGB);
            }
            // OpenGL: 复用同一个离屏目标，每侧都要重置颜色和深度。
            glClearColor(0.0F, 0.0F, 0.0F, 1.0F);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            bind_texture(0, path.input == input_path::srgb ? wood : raw_wood);
            set_int(program, "decode_input", path.input == input_path::power);
            set_int(program, "encode_output",
                    path.output == output_path::power || path.output == output_path::twice);
            set_int(program, "inverse_distance", path.inverse_distance);
            draw_scene(program, cube, quad);

            // OpenGL: 关闭转换，按原值复制到窗口对应的半边；blit 使用矩形坐标而非视口。
            glDisable(GL_FRAMEBUFFER_SRGB);
            glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
            const int x{left + side * size};
            glBlitFramebuffer(0, 0, size, size, x, bottom, x + size, bottom + size,
                              GL_COLOR_BUFFER_BIT, GL_NEAREST);
        }
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
```

总而言之，Gamma 校正使你可以在线性空间中进行光照计算。现在，像点光源平方反比衰减这样的公式就能按预期工作了。引入 Gamma 校正后，先确认贴图的颜色空间和输出方式，再重新调整之前为了补亮而改过的光照参数。

> **进阶（一次编码）：** **检查颜色管线时先检查数据含义，再看开关。** 同一个 RGBA 字节数组可以被当作显示颜色，也可以是四个无关参数。硬件只按格式执行解码，不知道美术资源的真实含义。调试可固定光源和几何，分别比较原始字节、采样后的线性值和最终输出，避免同时改灯光、衰减、贴图和 Gamma 后失去可定位的对照。

## 附加资源

- [What every coder should know about gamma](https://blog.johnnovak.net/2016/09/21/what-every-coder-should-know-about-gamma/) John Novak 写的一篇关于伽马校正的深度文章。
- [cambridgeincolour.com](http://www.cambridgeincolour.com/tutorials/gamma-correction.htm)　更多关于 Gamma 和 Gamma 校正的内容。
- [blog.wolfire.com](http://blog.wolfire.com/2010/02/Gamma-correct-lighting)　David Rosen 介绍 Gamma 校正对图形渲染的好处。
- [renderwonk.com](http://renderwonk.com/blog/index.php/archive/adventures-with-gamma-correct-rendering/)　在渲染中应用 Gamma 校正的实践经验。

## 本仓库示例

源码：[main.cpp](../../apps/05_advanced_lighting/02_gamma_correction/main.cpp)，目标 `05_advanced_lighting__02_gamma_correction`。helper 保留在各文件匿名命名空间，不依赖共享源码；GLSL 为内嵌字符串。必需 uniform 在初始化时检查并缓存，资源由上下文有效期内的 RAII 守卫释放。

```powershell
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug --target 05_advanced_lighting__02_gamma_correction
.\build\mingw-gcc-debug\apps\05_advanced_lighting\02_gamma_correction\05_advanced_lighting__02_gamma_correction.exe
```

依赖安装与其他 preset 见[构建指南](../build.md)。直接启动，第 1 页开始左右对照，窗口标题列出两侧设置。按 **空格** 翻页，最后一页回到首页。WASD 移动，鼠标转向，滚轮调整视野，**R** 恢复初始视角和视野，**Esc** 退出。

| 页 | 左侧 | 右侧 |
| --- | --- | --- |
| 1 | 不解码、不编码 | sRGB 纹理解码、幂函数编码 |
| 2 | 遗漏输入解码 | sRGB 纹理解码 |
| 3 | 幂函数近似解码 | sRGB 纹理解码 |
| 4 | 幂函数近似编码 | sRGB 附件编码 |
| 5 | sRGB 附件编码 | 先取幂、再由附件编码 |
| 6 | 一次反比 | 平方反比 |

## 本章整体回顾

输入解码、线性计算和最终编码是三个环节；颜色格式与数值数据格式必须分别选择。

图片和示例资源见[图片记录](../img/05/README.md)与[资源来源](../../assets/chapter05_resources.md)。

技术核校：[英文原文](https://learnopengl.com/Advanced-Lighting/Gamma-Correction)、[OpenGL 3.3 Core 规范](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)、[GLSL 3.30 规范](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)。

下一节：[阴影映射](03_shadow_mapping.md)。
