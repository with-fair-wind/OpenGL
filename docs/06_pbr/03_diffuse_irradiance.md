# 漫反射辐照度

| 项目 | 信息 |
| --- | --- |
| 原文 | [IBL/Diffuse-irradiance](https://learnopengl.com/PBR/IBL/Diffuse-irradiance) |
| 作者 | Joey de Vries |
| 翻译 | [flyingSnow](https://github.com/flyingSnow-hu) |
| 校对 | 上游未署名 |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/07%20PBR/03%20IBL/01%20Diffuse%20irradiance/) |
| 本仓库示例 | [`06_pbr__03_diffuse_irradiance`](../../apps/06_pbr/03_diffuse_irradiance/main.cpp) |

**漫反射 IBL 把环境的余弦加权半球积分预先存到立方体贴图，运行时按表面法线采样。** 应用负责 HDR 解码、六个观察矩阵和积分权重；OpenGL 规范定义浮点纹理、FBO 和采样，驱动执行卷积。GLFW 的窗口尺寸与离屏捕获尺寸分开管理，每个阶段都重新设置视口。

```mermaid
flowchart LR
    A[RGBE HDR 全景] --> B[stbi_loadf 线性浮点]
    B --> C[六面 512² 环境立方体]
    C --> D[余弦加权积分除以 pi]
    D --> E[32² 每面 E除以pi]
    E --> F[按 N 采样并乘 albedo 与 kD]
    F --> G[加直接光并输出]
```

> **常见误解：** 「采样辐照度贴图以后总要再除一次 $\pi$。」本例名为 `irradiance` 的纹理实际存储 $E/\pi$。计算漫反射项时还要乘反照率和漫反射权重。如果换用存储辐照度 $E$ 的贴图，才需要在着色时再除以 $\pi$。

**基于图像的光照**(Image based lighting, IBL)是一类光照技术的集合。其光源不是如[前一节教程](02_lighting.md)中描述的解析光源，而是将周围环境整体视为一个大光源。IBL 通常使用（取自现实世界或从3D场景生成的）环境立方体贴图 (Cubemap) ，我们可以将立方体贴图的每个纹素视为来自一小片方向的光源，在渲染方程中直接使用它。这种方式可以有效地捕捉环境的全局光照和氛围，使物体**更好地融入**其环境。

由于基于图像的光照算法会捕捉部分甚至全部的环境光照，通常认为它是一种更精确的环境光照输入格式，甚至也可以说是一种全局光照的粗略近似。基于此特性，IBL 对 PBR 很有意义，因为当我们将环境光纳入计算之后，物体在物理方面看起来会更加准确。

要开始将 IBL 引入我们的 PBR 系统，让我们再次快速看一下反射方程：

$$
L_o(p,\omega_o) = \int\limits_{\Omega}
        (k_d\frac{c}{\pi} + \frac{DFG}{4(\omega_o \cdot n)(\omega_i \cdot n)})
        L_i(p,\omega_i) n \cdot \omega_i  d\omega_i
$$

如前所述，我们的主要目标是计算半球 $\Omega$ 上所有入射光方向 $\omega_i$ 的积分。解决上一节教程中的积分非常简单，因为我们事先已经知道了对积分有贡献的那几个光线方向 $\omega_i$ 。然而这次，来自周围环境的**每个**方向 $\omega_i$ 的入射光都可能有非零的辐亮度，使得解决积分变得不那么简单。这为解决积分提出了两个要求：

 * 给定任何方向向量 $\omega_i$ ，我们需要一些方法来获取这个方向上场景的辐亮度。
 * 积分的计算要足够快，以便实时渲染。

现在看，第一个要求相对容易些。我们已经有了一些思路：表示环境或场景辐亮度的一种方式是环境立方体贴图。给定这样的立方体贴图，我们可以将立方体贴图的每个纹素视为来自一小片方向的光源。使用一个方向向量 $\omega_i$ 对此立方体贴图进行采样，我们就可以获取该方向上的场景辐亮度。要算出这一小片方向对表面光照的贡献，稍后还得考虑它所占的立体角和入射角。

如此，给定方向向量 $\omega_i$ ，获取此方向上场景辐亮度的方法就简化为一次纹理查询。

源码摘录：[`apps/06_pbr/03_diffuse_irradiance/main.cpp`](../../apps/06_pbr/03_diffuse_irradiance/main.cpp)。下文摘录均来自这个目标。先看第 2 页左侧的天空盒片段着色器，`local_pos` 给出采样方向，`lod` 取 0。这一行读取的是线性颜色。

```glsl
    vec3 color = textureLod(environment_map, normalize(local_pos), lod).rgb;
```

为了以更有效的方式解决积分，我们需要对其大部分结果进行预处理——或称**预计算**。为此，我们必须深入研究反射方程：

$$
L_o(p,\omega_o) = \int\limits_{\Omega}
        (k_d\frac{c}{\pi} + \frac{DFG}{4(\omega_o \cdot n)(\omega_i \cdot n)})
        L_i(p,\omega_i) n \cdot \omega_i  d\omega_i
$$

仔细研究反射方程，我们发现 BRDF 中的漫反射项和镜面反射项是相加的。利用积分的线性性质，我们可以将积分分成两部分。和上一节一样，镜面项中已经有菲涅尔因子 $F$，不再另外乘一次 $k_s$。

$$
L_o(p,\omega_o) =
        \int\limits_{\Omega} (k_d\frac{c}{\pi}) L_i(p,\omega_i) n \cdot \omega_i  d\omega_i
        +
        \int\limits_{\Omega} (\frac{DFG}{4(\omega_o \cdot n)(\omega_i \cdot n)})
            L_i(p,\omega_i) n \cdot \omega_i  d\omega_i
$$

通过将积分分成两部分，我们可以分开研究漫反射和镜面反射部分，本教程的重点是漫反射积分部分。

仔细观察漫反射积分，我们发现朗伯项 $c/\pi$ 是一个常数项，不依赖于任何积分变量。那 $k_d$ 呢？在上一节的直接光照中，$k_d$ 会随入射方向改变，因为不同光源对应不同的半程向量。本节用表面法线、观察方向、粗糙度和金属度等来近似估算漫反射权重。这样，在给定的片段和观察方向上，$k_d$ 就不再依赖于入射方向了。基于此，我们可以将它和朗伯项一起移出漫反射积分：

$$
L_{o,d}(p,\omega_o) \approx
        k_d\frac{c}{\pi} \int\limits_{\Omega} L_i(p,\omega_i) n \cdot \omega_i  d\omega_i
$$

这给了我们一个关于入射方向 $\omega_i$ 的积分。假设 $p$ 位于环境贴图的中心，环境不变，转动表面法线 $n$，参与积分的半球也就跟着转动。有了这些知识，我们就可以预计算一个新的立方体贴图，它在每个纹素中存储对应法线方向的漫反射积分结果。这些结果是通过**卷积**计算出来的。

对数据集中的一个条目做卷积时，其他条目也会按各自的权重参与计算。这里的数据集就是场景的辐亮度或环境贴图。对于一个朝向 $n$ 的表面，来自正面的光权重大，来自侧面的光权重小，来自背面的光权重为零。

为了对环境贴图进行卷积，我们通过对半球 $\Omega$ 上的大量方向进行离散采样并对其辐亮度加权求和，来计算每个输出纹素的积分。用来采样方向 $\omega_i$ 的半球，要朝向输出纹素所代表的法线方向 $n$。

![](../img/06/03/ibl_hemisphere_sample.png)

这个预计算的立方体贴图，在每个法线方向 $n$ 上存储其积分结果。我们可以把它理解为一个朝向 $n$ 的小平面能从周围环境接收到多少光。这样的立方体贴图被称为**辐照度图**（Irradiance Map）。严格地说，积分给出的是辐照度 $E(n)$，我们还会把朗伯项中的 $1/\pi$ 一起算进去，存下 $E(n)/\pi$。

> **重要：**
>
> 反射方程也依赖于位置 $p$ ，不过这里我们假设它位于辐照度图的中心。这就意味着所有漫反射间接光只能来自同一个环境贴图，这样可能会破坏现实感（特别是在室内）。渲染引擎通过在场景中放置多个**反射探针**来缓解此问题，每个反射探针单独预计算其周围环境的辐照度图。这样，位置 $p$ 处的辐照度（以及辐亮度）可以由附近几个探针的结果插值得到。目前，我们假设总是从中心采样环境贴图，把反射探针的讨论留给后面的教程。
>

下面是一个环境立方体贴图及其生成的辐照度图的示例（由 [Wave 引擎](http://www.indiedb.com/features/using-image-based-lighting-ibl)提供）。右图中的每个方向都综合了朝向该方向的整个半球的光照。

![](../img/06/03/ibl_irradiance.png)

由于立方体贴图的每个纹素中都存储了卷积结果，辐照度图看起来有点像环境的平均颜色或光照图。使用表面法线对这张立方体贴图进行采样，就可以获取这个朝向的光照。即使我们绕着物体走，只要表面和环境没有变化，同一点上的法线仍然会查到相同的值。

## PBR 和 HDR

我们在[光照教程](02_lighting.md)中简单提到过：在 PBR 渲染管线中考虑高动态范围(High Dynamic Range, HDR)的场景光照非常重要。由于 PBR 的大部分输入基于实际物理属性和测量，因此我们希望尽可能保留各个光源的相对强度。无论是估算还是实测，一个普通灯泡和太阳之间的亮度差异都很重要。如果在进入 [HDR](../05_advanced_lighting/07_hdr.md) 渲染管线之前就把两者都截为白色，我们便无法从这两个白色像素中恢复它们的差异。[流明](https://zh.wikipedia.org/wiki/%E6%B5%81%E6%98%8E)是光通量单位，带有人眼的光谱响应权重。本例只使用环境图中的相对线性 RGB 值。

因此，PBR 和 HDR 需要密切合作，但这些与基于图像的光照有什么关系？我们在之前的教程中已经看到，让 PBR 在 HDR 下工作还比较容易。然而，回想一下基于图像的光照，我们将环境的间接光强度建立在环境立方体贴图的颜色值上，我们需要某种方式将光照的高动态范围存储到环境贴图中。

我们之前使用的环境贴图以立方体贴图的形式存储，就像[天空盒](../04_advanced_opengl/06_cubemaps.md)那样。那组照片属于低动态范围（Low Dynamic Range，LDR）图像。我们直接使用各个面的颜色值，其范围介于 0.0 和 1.0 之间。这样虽然适合显示背景，解码后也能粗略地照亮场景，却无法找回拍摄和曝光时已经丢掉的高光细节。

### Radiance HDR 文件格式

谈到 Radiance 的 HDR 文件格式（扩展名为 `.hdr`），它允许我们存储 0.0 到 1.0 范围之外的颜色值。这个文件格式使用了一个聪明的技巧来存储这些数值。本例的 RGBE 图像用三个字节分别存储红、绿、蓝的尾数，再用一个字节存储三个通道共用的指数。这个 E 表示指数，不表示透明度。与每通道直接存储 32 位浮点数相比，这样做虽然会损失一些精度，却很节省空间。读取时需要把它们转换为相应的浮点数。

[sIBL 档案](http://www.hdrlabs.com/sibl/archive.html) 中有很多可以免费获取的Radiance HDR 环境贴图，下面是一个示例：

![](../img/06/03/ibl_hdr_radiance.png)

可能与您期望的完全不同，因为图像非常扭曲，并且没有我们之前看到的环境贴图的六个立方体贴图面。这张环境贴图是从球面投影到平面上，以使我们可以轻松地将环境信息存储到一张**等距柱状投影图**（Equirectangular Map）中。横向覆盖 $360^\circ$ 经度，纵向覆盖 $180^\circ$ 纬度。请看天花板，越接近顶部，物体在水平方向上被拉得越宽。每行都有同样多的像素，但靠近两极的一圈更短，所以每个像素代表的立体角反而更小。

### HDR 和 stb_image.h

直接加载 Radiance HDR 图像需要一些[文件格式](https://radsite.lbl.gov/radiance/refer/Notes/picture_format.html)的知识，虽然不是很困难，但仍然很麻烦。幸运的是，一个常用的头文件库 `stb_image.h` 支持将 Radiance HDR 图像直接加载为一个浮点数数组，完全符合我们的需要。将 stb_image 添加到项目中之后，加载 HDR 图像非常简单，如下：

源码摘录：[`apps/06_pbr/03_diffuse_irradiance/main.cpp`](../../apps/06_pbr/03_diffuse_irradiance/main.cpp)。

```cpp
/** @brief stbi_loadf 的 HDR 像素同样由 stbi_image_free 释放。 */
struct hdr_deleter {
    void operator()(float* pixels) const {
        stbi_image_free(pixels);
    }
};

/** @brief RGBE 解码为线性浮点数据；翻转只作用于本次 HDR 读取。 */
GLuint load_hdr(gpu_resources& resources, const char* relative) {
    const auto path{asset_path(relative)};
    const auto filename{path.string()};
    // stb_image: stbi_loadf 也会把普通图片转为浮点数，先确认文件有 Radiance HDR 签名。
    if (stbi_is_hdr(filename.c_str()) == 0) {
        std::cerr << "Cannot open or identify Radiance HDR image: " << path << '\n';
        return 0U;
    }
    int width{0};
    int height{0};
    int channels{0};
    stbi_set_flip_vertically_on_load(1);
    const std::unique_ptr<float, hdr_deleter> pixels{
        stbi_loadf(filename.c_str(), &width, &height, &channels, STBI_rgb)};
    stbi_set_flip_vertically_on_load(0);
    if (!pixels) {
        std::cerr << "HDR load failed: " << path << '\n';
        return 0U;
    }
    GLuint texture{0U};
    // OpenGL: 记录句柄，后续由资源守卫在上下文销毁前释放。
    glGenTextures(1, &texture);
    resources.textures.push_back(texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    // OpenGL: 浮点内部格式保留超过 1 的辐亮度，不使用 sRGB 解码。
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB16F, width, height, 0, GL_RGB, GL_FLOAT, pixels.get());
    // OpenGL: 经度首尾相连，纬度在南北两极各自截止。
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    return texture;
}
```

**浮点返回值只能说明输出类型。** `stbi_loadf` 也能读取普通 PNG，并把像素转换成浮点数。例如，把一张 PNG 的扩展名改成 `.hdr`，转换后的数据仍然缺少原场景中已经丢失的高光层次。因此这里先用 `stbi_is_hdr` 检查文件签名。签名正确的文件也可能损坏，随后仍要检查解码结果。

通过 `stbi_loadf` 读取 HDR 图像后，得到的是一组浮点数。本例显式请求 `STBI_rgb`，所以每个像素有三个浮点分量。上传时，`GL_FLOAT` 描述 CPU 数据的类型，`GL_RGB16F` 则给 OpenGL 纹理选择每通道 16 位的浮点存储。到这一步，我们已将等距柱状投影的 HDR 环境图保存为一张二维浮点纹理。[stb_image 的浮点加载接口](https://github.com/nothings/stb/blob/master/stb_image.h)

本例在加载之前打开垂直翻转，使纹理的上方对应天空，下方对应地面。读取之后立即关闭翻转，即使读取失败也不会把这个设置带到下一次加载。经度首尾相接，所以 S 方向用 `GL_REPEAT`。南北两极不相接，T 方向用 `GL_CLAMP_TO_EDGE`。上传完成后，`unique_ptr` 通过 `hdr_deleter` 释放 CPU 上的像素数组。

### 从等距柱状投影到立方体贴图

当然也可以直接使用等距柱状投影图获取环境信息，但每次查询都要把方向转换为经纬度。预先转成立方体贴图，后续就可以直接用三维方向采样。因此，在本教程中，我们首先将等距柱状投影图转换为立方体贴图以备进一步处理。请注意，在此过程中，我们还将展示如何对等距柱状格式的投影图采样，如同采样 3D 环境贴图一样，您可以自由选择您喜欢的任何解决方案。

要将等距柱状投影图转换为立方体贴图，我们需要渲染一个（单位）立方体，并从内部将等距柱状图投影到立方体的每个面，并将立方体的六个面的图像构造成立方体贴图。此立方体的顶点着色器只是按原样渲染立方体，并将其局部坐标作为 3D 采样向量传递给片段着色器：

源码摘录：[`apps/06_pbr/03_diffuse_irradiance/main.cpp`](../../apps/06_pbr/03_diffuse_irradiance/main.cpp)。

```glsl
#version 330 core
layout(location=0) in vec3 a_pos;
out vec3 local_pos;
uniform mat4 projection;
uniform mat4 view;
void main() { local_pos = a_pos; gl_Position = projection * view * vec4(a_pos, 1.0); }
```

而在片段着色器中，我们为立方体的每个部分着色，方法类似于将等距柱状投影图整齐地折叠到立方体的每个面一样。为了实现这一点，我们先获取片段的采样方向，这个方向是从立方体的局部坐标进行插值得到的，然后使用此方向向量和一些三角学魔法对等距柱状投影图进行采样，如同立方体图本身一样。我们直接将结果存储到立方体每个面的片段中，以下就是我们需要做的：

源码摘录：[`apps/06_pbr/03_diffuse_irradiance/main.cpp`](../../apps/06_pbr/03_diffuse_irradiance/main.cpp)。

```glsl
#version 330 core
in vec3 local_pos;
out vec4 frag_color;
uniform sampler2D panorama;
void main() {
    vec3 direction = normalize(local_pos);
    // GLSL: 两极没有唯一的经度，避免计算 atan(0, 0)。
    float longitude = dot(direction.xz, direction.xz) > 0.0 ? atan(direction.z, direction.x) : 0.0;
    vec2 uv = vec2(longitude / (2.0 * 3.141592653589793),
                   asin(clamp(direction.y, -1.0, 1.0)) / 3.141592653589793) + 0.5;
    frag_color = vec4(texture(panorama, uv).rgb, 1.0);
}
```

> **进阶（从方向找到纹素）：** **经度决定横坐标，纬度决定纵坐标。** 归一化后，`atan(z, x)` 给出经度，`asin(y)` 给出纬度。把它们分别除以 $2\pi$ 和 $\pi$，再加 0.5，就落到了纹理坐标范围内。比如 $+X$ 在图中央，$+Z$ 在横向四分之三处，$-X$ 落在左右相接的位置。正对两极时经度没有唯一值，代码选取零，避免调用未定义的 `atan(0, 0)`。

如果给定HDR等距柱状投影图，在场景的中心渲染一个立方体，将得到如下所示的内容：

![](../img/06/03/ibl_equirectangular_projection.png)

这表明我们有效地将等距柱状投影图映射到了立方体，但我们还需要将源HDR图像转换为立方体贴图纹理。为了实现这一点，我们必须对同一个立方体渲染六次，每次面对立方体的一个面，并用[帧缓冲](../04_advanced_opengl/05_framebuffers.md)对象记录其结果：

源码摘录：[`apps/06_pbr/03_diffuse_irradiance/main.cpp`](../../apps/06_pbr/03_diffuse_irradiance/main.cpp)。

```cpp
/** @brief 转换和卷积共用一个 FBO，分别为 512 和 32 像素的面分配深度存储。 */
struct capture_target {
    GLuint framebuffer{0U};
    GLuint depth{0U};
};

/** @brief 不拥有资源；实际对象在 gpu_resources 析构时集中释放。 */
capture_target make_capture(gpu_resources& resources) {
    capture_target result{};
    // OpenGL: FBO 持有附件引用；RBO 提供深度存储。
    glGenFramebuffers(1, &result.framebuffer);
    // OpenGL: 深度只参加测试，无需读作纹理。
    glGenRenderbuffers(1, &result.depth);
    resources.framebuffers.push_back(result.framebuffer);
    resources.renderbuffers.push_back(result.depth);
    // OpenGL: 后续附件操作作用于这个离屏帧缓冲。
    glBindFramebuffer(GL_FRAMEBUFFER, result.framebuffer);
    // OpenGL: 选择随后需要重新分配存储的深度附件。
    glBindRenderbuffer(GL_RENDERBUFFER, result.depth);
    // OpenGL: 先关联深度附件，在每轮捕获时按目标尺寸分配存储。
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, result.depth);
    return result;
}
```

当然，我们此时就可以生成相应的立方体贴图了，首先为其六个面预先分配内存：

源码摘录：[`apps/06_pbr/03_diffuse_irradiance/main.cpp`](../../apps/06_pbr/03_diffuse_irradiance/main.cpp)。

```cpp
/** @brief 为每一层和每个面明确分配存储；仅允许采样已渲染的层级。 */
GLuint make_float_cube(gpu_resources& resources, int size, int levels) {
    GLuint texture{0U};
    glGenTextures(1, &texture);
    resources.textures.push_back(texture);
    glBindTexture(GL_TEXTURE_CUBE_MAP, texture);
    for (int level{0}; level < levels; ++level) {
        for (GLuint face{0U}; face < 6U; ++face) {
            glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, level, GL_RGB16F,
                         std::max(size >> level, 1), std::max(size >> level, 1), 0, GL_RGB,
                         GL_FLOAT, nullptr);
        }
    }
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAX_LEVEL, levels - 1);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER,
                    levels > 1 ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    return texture;
}
```

那剩下要做的就是将等距柱状 2D 纹理捕捉到立方体贴图的面上。

之前在[帧缓冲](../04_advanced_opengl/05_framebuffers.md)和[点阴影](https://learnopengl-cn.github.io/05%20Advanced%20Lighting/03%20Shadows/02%20Point%20Shadows/)教程中讨论过的代码细节，这里就不再详细说明，实际过程可以概括为：面向立方体的六个面设置六个不同的视图矩阵，将投影矩阵的垂直视野设为 90 度、宽高比设为 1，以捕捉整个面。我们渲染立方体六次，将结果依次写入同一颜色附件所绑定的六个纹理面。也可以回顾本仓库的[点阴影示例](../05_advanced_lighting/04_point_shadows.md)。

源码摘录：[`apps/06_pbr/03_diffuse_irradiance/main.cpp`](../../apps/06_pbr/03_diffuse_irradiance/main.cpp)。

```cpp
/** @brief 每次更换颜色面/mip 后检查完整性，失败时停止后续绘制。 */
bool check_capture() {
    // OpenGL: 此查询针对当前绑定的 FBO，而不是纹理本身。
    const GLenum status{glCheckFramebufferStatus(GL_FRAMEBUFFER)};
    if (status != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "Incomplete capture framebuffer: " << status << '\n';
        return false;
    }
    return true;
}

/** @brief 六面顺序与 OpenGL +X/-X/+Y/-Y/+Z/-Z 的朝向约定一致。 */
bool capture_cube(const capture_target& target, const shader_program& program, const mesh& cube,
                  GLuint texture, int size, int level) {
    const glm::mat4 projection{glm::perspective(glm::radians(90.0F), 1.0F, 0.1F, 10.0F)};
    const std::array<glm::mat4, 6> views{
        glm::lookAt(glm::vec3{0.0F}, {1.0F, 0.0F, 0.0F}, {0.0F, -1.0F, 0.0F}),
        glm::lookAt(glm::vec3{0.0F}, {-1.0F, 0.0F, 0.0F}, {0.0F, -1.0F, 0.0F}),
        glm::lookAt(glm::vec3{0.0F}, {0.0F, 1.0F, 0.0F}, {0.0F, 0.0F, 1.0F}),
        glm::lookAt(glm::vec3{0.0F}, {0.0F, -1.0F, 0.0F}, {0.0F, 0.0F, -1.0F}),
        glm::lookAt(glm::vec3{0.0F}, {0.0F, 0.0F, 1.0F}, {0.0F, -1.0F, 0.0F}),
        glm::lookAt(glm::vec3{0.0F}, {0.0F, 0.0F, -1.0F}, {0.0F, -1.0F, 0.0F})};
    // OpenGL: 六个面共用同一程序和投影，只有观察矩阵和输出面不同。
    glUseProgram(program.id);
    set_mat4(program, "projection", projection);
    glBindFramebuffer(GL_FRAMEBUFFER, target.framebuffer);
    glBindRenderbuffer(GL_RENDERBUFFER, target.depth);
    // OpenGL: 按当前捕获层级的像素尺寸分配深度存储。
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, size, size);
    glViewport(0, 0, size, size);
    for (GLuint face{0U}; face < views.size(); ++face) {
        set_mat4(program, "view", views[face]);
        // OpenGL: 把对应面的指定 mip 设为颜色输出；采样输入必须是另一张纹理。
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                               GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, texture, level);
        if (!check_capture())
            return false;
        // OpenGL: 切换到新面后，复用的深度附件也必须清除。
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        draw_mesh(cube);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return true;
}
```

我们在每次绘制前更换帧缓冲的颜色附件，直接将场景渲染到立方体贴图的一个面上。六次绘制依次对应 +X、−X、+Y、−Y、+Z、−Z。向上和向下看时，视线已经沿着 Y 轴，因此要换用 +Z 和 −Z 作为上向量。每换一个面都检查帧缓冲是否完整，同时清除复用的深度缓冲。

下面是 `bake_diffuse` 中调用这段代码的地方。把全景图交给 `convert`，以 512×512 的分辨率捕获每个面。一旦这个流程完毕（我们只需做一次），`result.environment` 就是原 HDR 图的环境立方体贴图版。

```cpp
    result.environment = make_float_cube(resources, 512, 10);
    glUseProgram(convert.id);
    set_int(convert, "panorama", 0);
    bind_texture(0, result.panorama);
    if (!capture_cube(target, convert, cube, result.environment, 512, 0))
        return {};
    glBindTexture(GL_TEXTURE_CUBE_MAP, result.environment);
    // OpenGL: 这是源环境的普通缩小 mip；输出预过滤图则必须逐层做 GGX 卷积。
    glGenerateMipmap(GL_TEXTURE_CUBE_MAP);
```

第 1 页左侧按 2:1 显示全景原图，右侧从外面看转换后的立方体。试着沿着窗户和天花板找一找相邻的面如何接上。两侧只在显示时做色调映射，供后面卷积的纹理仍然存放线性 HDR 值。

![本仓库第 1 页实测，等距柱状全景与转换后的环境立方体](../img/06/03/local_default.png)

让我们编写一个非常简单的天空盒着色器来测试立方体贴图，用来显示周围的立方体贴图：

源码摘录：[`apps/06_pbr/03_diffuse_irradiance/main.cpp`](../../apps/06_pbr/03_diffuse_irradiance/main.cpp)。

```glsl
#version 330 core
layout(location=0) in vec3 a_pos;
out vec3 local_pos;
uniform mat4 projection;
uniform mat4 view;
void main() { local_pos = a_pos; vec4 clip = projection * view * vec4(a_pos, 1.0); gl_Position = clip.xyww; }
```

注意这里的小技巧 `xyww` 让可见顶点透视除法后的 z 为 1，在默认深度范围内窗口深度就是 1.0，即最大深度，如[立方体贴图](../04_advanced_opengl/06_cubemaps.md)教程中所述。深度缓冲默认也清成 1.0，所以绘制天空盒时我们需要将深度比较函数更改为 `GL_LEQUAL`，允许深度相等的片段通过：

源码摘录：[`apps/06_pbr/03_diffuse_irradiance/main.cpp`](../../apps/06_pbr/03_diffuse_irradiance/main.cpp)。

```cpp
void draw_sky(const shader_program& sky, const mesh& cube, const glm::mat4& view,
              const glm::mat4& projection, GLuint texture, float lod) {
    // OpenGL: xyww 写入最远深度，允许等于清除深度，且不改写深度缓冲。
    glDepthFunc(GL_LEQUAL);
    // OpenGL: 控制深度写入；天空盒之后恢复写入。
    glDepthMask(GL_FALSE);
    glUseProgram(sky.id);
    set_mat4(sky, "view", glm::mat4{glm::mat3{view}});
    set_mat4(sky, "projection", projection);
    set_int(sky, "environment_map", 7);
    set_float(sky, "lod", lod);
    bind_texture(7, texture, GL_TEXTURE_CUBE_MAP);
    draw_mesh(cube);
    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LESS);
}
```

这个片段着色器直接使用立方体的片段局部坐标，对环境立方体贴图采样：

源码摘录：[`apps/06_pbr/03_diffuse_irradiance/main.cpp`](../../apps/06_pbr/03_diffuse_irradiance/main.cpp)。

```glsl
#version 330 core
in vec3 local_pos;
out vec4 frag_color;
uniform samplerCube environment_map;
uniform float lod;
void main() {
    vec3 color = textureLod(environment_map, normalize(local_pos), lod).rgb;
    color = color / (color + vec3(1.0));
    frag_color = vec4(pow(max(color, vec3(0.0)), vec3(1.0 / 2.2)), 1.0);
}
```

我们使用插值的立方体顶点坐标对环境贴图进行采样，这些坐标直接对应于采样方向。注意，相机的平移分量被忽略掉了，所以转动相机时看到的背景会变，平移相机却不会让远景产生视差。画完天空盒后，我们恢复深度写入和 `GL_LESS`。另外还请注意，当我们将环境贴图的 HDR 值输出到默认的 LDR 帧缓冲时，需要对颜色值进行色调映射。本例使用的 HDR 数据在线性空间中，因此在写入默认帧缓冲之前还要应用 [Gamma 校正](../05_advanced_lighting/02_gamma_correction.md)。

现在，在之前渲染的球体背后绘制环境贴图，效果应该如下图。可以切到第 4 页左侧，此时已经看得到天空盒，球体还只受四盏点光源照亮。

![](../img/06/03/ibl_hdr_environment_mapped.png)

好的...我们用了相当多的设置终于来到了这里，我们设法成功地读取了 HDR 环境贴图，将它从等距柱状投影图转换为立方体贴图，并将 HDR 立方体贴图作为天空盒渲染到了场景中。此外，我们设置了一个小系统来渲染立方体贴图的所有六个面，我们在计算环境贴图卷积时还会需要它。您可以在[此处](https://learnopengl.com/code_viewer_gh.php?code=src/6.pbr/2.1.1.ibl_irradiance_conversion/ibl_irradiance_conversion.cpp)找到整个转化过程的源代码。

## 立方体贴图的卷积

如本节教程开头所述，我们的主要目标是计算间接漫反射光的积分。我们已经知道，在方向 $\omega_i$ 上采样 HDR 环境贴图，可以得到场景在此方向上的辐亮度 $L_i(p,\omega_i)$。然而，要计算辐照度，仅从一个方向对环境贴图采样还不够，我们需要考虑半球 $\Omega$ 上所有可能的入射方向。

理论上可能的方向有无穷多个，逐一采样是不可能的。不过，我们可以选取有限数量的方向，给每个样本分配合适的权重，来近似计算这个积分。如果每一帧都对每个片段这样做，开销就太大了。还记得我们为什么能把这一步提前做好吗？

既然半球的朝向决定了我们捕捉哪些方向的光，我们就可以预先计算一组不同朝向的半球所接收的辐照度。立方体贴图的六个面覆盖了所有法线朝向，落在纹素之间的方向可以在采样时插值得到。再来看一下漫反射积分：

$$
L_{o,d}(p,\omega_o) \approx
        k_d\frac{c}{\pi} \int\limits_{\Omega} L_i(p,\omega_i) n \cdot \omega_i  d\omega_i
$$

给定一条表面法线 $n$，我们可以对预计算的辐照度图采样，获取以这条法线为中心的半球的光照。本例存储的是 $E(n)/\pi$，所以乘上反照率 `albedo`，就得到了还没有乘上漫反射权重 $k_d$ 的结果。获取这个结果的方法就简化为：

源码摘录：[`apps/06_pbr/03_diffuse_irradiance/main.cpp`](../../apps/06_pbr/03_diffuse_irradiance/main.cpp)。

```glsl
    vec3 diffuse = texture(irradiance_map, n).rgb * albedo;
```

现在，为了生成辐照度图，我们需要对环境立方体贴图求卷积。假设表面法线朝向 $n$，我们要计算的就是朝向 $n$ 的半球 $\Omega$ 中，来自每个方向 $\omega_i$ 的辐亮度的余弦加权积分。请留意图中的两类箭头，一条法线决定了半球的朝向，许多入射方向共同决定这个纹素要存下的值。

![](../img/06/03/ibl_hemisphere_sample_normal.png)

值得庆幸的是，本节教程中所有繁琐的设置并非毫无用处，因为我们现在可以直接获取转换后的立方体贴图，在片段着色器中对其进行卷积，渲染所有六个面，将其结果用帧缓冲捕捉到新的立方体贴图中。之前已经将等距柱状投影图转换为立方体贴图，这次我们可以采用完全相同的方法，但使用不同的片段着色器：

源码摘录：[`apps/06_pbr/03_diffuse_irradiance/main.cpp`](../../apps/06_pbr/03_diffuse_irradiance/main.cpp)。

```glsl
#version 330 core
in vec3 local_pos;
out vec4 frag_color;
uniform samplerCube environment_map;
const float pi = 3.141592653589793;
void main() {
    vec3 n = normalize(local_pos);
    vec3 up = abs(n.z) < 0.999 ? vec3(0.0, 0.0, 1.0) : vec3(1.0, 0.0, 0.0);
    vec3 tangent = normalize(cross(up, n));
    vec3 bitangent = cross(n, tangent);
    const int phi_count = 128;
    const int theta_count = 64;
    float delta_phi = 2.0 * pi / float(phi_count);
    float delta_theta = 0.5 * pi / float(theta_count);
    vec3 integral = vec3(0.0);
    for (int p = 0; p < phi_count; ++p) {
        float phi = (float(p) + 0.5) * delta_phi;
        for (int t = 0; t < theta_count; ++t) {
            float theta = (float(t) + 0.5) * delta_theta;
            vec3 local_sample = vec3(sin(theta) * cos(phi), sin(theta) * sin(phi), cos(theta));
            vec3 direction = tangent * local_sample.x + bitangent * local_sample.y + n * local_sample.z;
            integral += textureLod(environment_map, direction, 0.0).rgb * cos(theta) * sin(theta);
        }
    }
    // GLSL: 中点求积的角步长与 sin(theta) 一起给出立体角权重，除以 pi 后存储 E/pi。
    frag_color = vec4(integral * delta_phi * delta_theta / pi, 1.0);
}
```

`environment_map` 是从等距柱状投影图转换而来的 HDR 立方体贴图。

有很多方法可以对环境贴图进行卷积。在本教程中，对于立方体贴图的每个纹素，我们在以该纹素所代表的方向为轴的半球 $\Omega$ 上生成固定数量的采样向量，然后将采样结果加权求和。采样向量的数量有限，所以这样得到的只是积分的近似值。要弄清楚每个样本应该占多大的权重，我们先来看看这些向量是怎样分布的。

反射方程中我们对立体角 $\mathrm{d}\omega$ 积分。为了便于逐步采样，我们使用球坐标中的两个角度 $\theta$ 和 $\phi$ 来表示方向。在单位球面上，一小块区域沿这两个方向的边长分别约为 $\mathrm{d}\theta$ 和 $\sin\theta\,\mathrm{d}\phi$，因此 $\mathrm{d}\omega=\sin\theta\,\mathrm{d}\theta\,\mathrm{d}\phi$。

![](../img/06/03/ibl_spherical_integrate.png)

对于绕法线旋转的方位角 $\phi$，我们在 $0$ 到 $2\pi$ 内采样。对于从法线开始量起的极角 $\theta$，采样范围是 $0$ 到 $\pi/2$。于是我们可以把漫反射积分写成下面的形式。这里沿用本例把 $k_d$ 作为积分外系数的近似。

$$
L_{o,d}(p,\omega_o) \approx
        k_d\frac{c}{\pi} \int_{0}^{2\pi} \int_{0}^{\pi/2} L_i(p,\phi,\theta) \cos\theta \sin\theta \,d\theta\,d\phi
$$

在 $\phi$ 和 $\theta$ 上分别取 $n_\phi$、$n_\theta$ 个区间的中点，两个方向的步长分别是 $\Delta\phi=2\pi/n_\phi$ 和 $\Delta\theta=(\pi/2)/n_\theta$。把积分写成[黎曼和](https://en.wikipedia.org/wiki/Riemann_sum)，就得到了下面的结果。

$$
L_{o,d}(p,\omega_o) \approx k_d\frac{c}{\pi} \sum_{j=0}^{n_\phi-1}\sum_{k=0}^{n_\theta-1} L_i(p,\phi_j,\theta_k)\cos\theta_k\sin\theta_k\Delta\phi\Delta\theta
$$

注意，角度的步长相同，并不意味着每个样本覆盖的立体角相同。越靠近半球顶点，一圈采样点围成的圆就越小。因此，$\sin\theta$ 用来衡量每个样本代表的立体角，而 $\cos\theta$ 表示入射方向对表面的投影。两者的来历不同，都要计算。

给定每个片段的积分球坐标，对半球进行离散采样，过程代码如下：

源码摘录：[`apps/06_pbr/03_diffuse_irradiance/main.cpp`](../../apps/06_pbr/03_diffuse_irradiance/main.cpp)。

```glsl
    vec3 n = normalize(local_pos);
    vec3 up = abs(n.z) < 0.999 ? vec3(0.0, 0.0, 1.0) : vec3(1.0, 0.0, 0.0);
    vec3 tangent = normalize(cross(up, n));
    vec3 bitangent = cross(n, tangent);
    const int phi_count = 128;
    const int theta_count = 64;
    float delta_phi = 2.0 * pi / float(phi_count);
    float delta_theta = 0.5 * pi / float(theta_count);
    vec3 integral = vec3(0.0);
    for (int p = 0; p < phi_count; ++p) {
        float phi = (float(p) + 0.5) * delta_phi;
        for (int t = 0; t < theta_count; ++t) {
            float theta = (float(t) + 0.5) * delta_theta;
            vec3 local_sample = vec3(sin(theta) * cos(phi), sin(theta) * sin(phi), cos(theta));
            vec3 direction = tangent * local_sample.x + bitangent * local_sample.y + n * local_sample.z;
            integral += textureLod(environment_map, direction, 0.0).rgb * cos(theta) * sin(theta);
        }
    }
    // GLSL: 中点求积的角步长与 sin(theta) 一起给出立体角权重，除以 pi 后存储 E/pi。
    frag_color = vec4(integral * delta_phi * delta_theta / pi, 1.0);
```

> **本仓库示例**　这里使用 $128\times64$ 个角度中点样本。循环中每次累加 $L_i\cos\theta\sin\theta$，循环结束后再乘 $\Delta\phi\,\Delta\theta/\pi$，得到 $E/\pi$。代入两个步长可得 $\Delta\phi\,\Delta\theta/\pi=\pi/(n_\phi n_\theta)$，这也解释了为什么等角度网格的求和结果可以乘以 $\pi$ 再除以样本总数。

我们以固定的角度步长遍历半球。保持角度范围不变，减小步长就会增加样本数，通常能提高精度，但也会增加预计算的开销。这里每个输出纹素需要采样 8192 次，整张图的六个面一共需要大约 5033 万次采样。

在两层循环内，我们获取一个球面坐标并将它转换为三维直角坐标向量，再将向量从切线空间转换为世界空间，并使用这个方向直接采样 HDR 环境贴图。如果辅助向量 `up` 和法线平行，它们的叉积会是零，因此当法线接近 ±Z 时，我们改选 X 轴作辅助向量。`textureLod` 显式读取第 0 级，随后用前面推导的两个权重累加每次采样。

现在剩下要做的就是设置 OpenGL 渲染代码，以便我们可以对之前捕捉的 `result.environment` 求卷积。首先我们创建一个辐照度立方体贴图（重复一遍，我们只需要在渲染循环之前执行一次）：

源码摘录：[`apps/06_pbr/03_diffuse_irradiance/main.cpp`](../../apps/06_pbr/03_diffuse_irradiance/main.cpp)。

```cpp
    result.irradiance = make_float_cube(resources, 32, 1);
```

由于辐照度图的每个纹素都综合了整个半球的光照，大部分高频细节已经被平滑掉了。所以我们可以用较低的分辨率（每面 32×32）存储它，再用 OpenGL 的线性过滤在纹素之间插值。接下来，把捕获用的深度缓冲和视口调整到新的分辨率。

源码摘录：[`apps/06_pbr/03_diffuse_irradiance/main.cpp`](../../apps/06_pbr/03_diffuse_irradiance/main.cpp)。

```cpp
    glBindFramebuffer(GL_FRAMEBUFFER, target.framebuffer);
    glBindRenderbuffer(GL_RENDERBUFFER, target.depth);
    // OpenGL: 按当前捕获层级的像素尺寸分配深度存储。
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, size, size);
    glViewport(0, 0, size, size);
```

我们使用卷积着色器——和捕捉环境立方体贴图类似的方式——来对环境贴图求卷积：

源码摘录：[`apps/06_pbr/03_diffuse_irradiance/main.cpp`](../../apps/06_pbr/03_diffuse_irradiance/main.cpp)。

```cpp
/** @brief 转换一次后生成源图 mip，再对归一化漫反射积分进行卷积。 */
environment_maps bake_diffuse(gpu_resources& resources, const capture_target& target,
                              const mesh& cube, const shader_program& convert,
                              const shader_program& convolution, const char* path) {
    environment_maps result{};
    result.panorama = load_hdr(resources, path);
    if (result.panorama == 0U)
        return {};
    result.environment = make_float_cube(resources, 512, 10);
    glUseProgram(convert.id);
    set_int(convert, "panorama", 0);
    bind_texture(0, result.panorama);
    if (!capture_cube(target, convert, cube, result.environment, 512, 0))
        return {};
    glBindTexture(GL_TEXTURE_CUBE_MAP, result.environment);
    // OpenGL: 这是源环境的普通缩小 mip；输出预过滤图则必须逐层做 GGX 卷积。
    glGenerateMipmap(GL_TEXTURE_CUBE_MAP);
    result.irradiance = make_float_cube(resources, 32, 1);
    glUseProgram(convolution.id);
    set_int(convolution, "environment_map", 0);
    bind_texture(0, result.environment, GL_TEXTURE_CUBE_MAP);
    if (!capture_cube(target, convolution, cube, result.irradiance, 32, 0))
        return {};
    return result;
}
```

现在，完成这个流程之后，我们应该得到了一个预计算好的辐照度图，可以直接将其用于IBL 计算。为了查看我们是否成功地对环境贴图进行了卷积，让我们将天空盒的环境采样贴图替换为辐照度贴图：

![](../img/06/03/ibl_irradiance_map_background.png)

如果它看起来像一张模糊的环境贴图，说明细节已被平滑掉了。不过，单凭画面变模糊还不能确定积分的权重和亮度是否正确。

第 2 页两边的球体都使用相同的点光源和漫反射 IBL。我们只更换天空盒采样的纹理。注意左侧能看清墙上的画和窗户投下的光，右侧只剩缓慢变化的颜色，球体本身的明暗却没有随背景改变。

```cpp
    const bool show_irradiance{subject == comparison::background && !left_side};
    draw_sky(sky, cube, view, projection,
             show_irradiance ? environment.irradiance : environment.environment, 0.0F);
```

![本仓库第 2 页实测，原环境与归一化辐照度图作为背景](../img/06/03/local_background.png)

> **进阶（恒定环境校验）：** **输入所有方向均为 $C$ 时，$E/\pi$ 应仍为 $C$。** 因为半球上的余弦积分为 $\pi$，常量图可以检查角度步长、立体角权重和朗伯归一化。比如输入线性 RGB 值 (0.25, 1, 4)，卷积后也应读回这三个值。检查时要读取浮点纹理，屏幕截图已经做过色调映射。有限采样和半精度存储会带来小量误差，应使用容差判断。

> **补充（再检查方向）**　恒定环境无法区分上下左右。试着把单位方向 $\omega$ 的三个分量分别编码成 $L_i(\omega)=1+0.5\omega$ 的 RGB 三个通道。以法线为轴，横向分量对称抵消，轴向分量的加权平均是 $2\int_0^{\pi/2}\cos^2\theta\sin\theta\,d\theta=2/3$。所以卷积结果应为 $1+n/3$。例如，朝上看时，绿色分量应比红色和蓝色各高约 1/3。

## PBR 和间接辐照度光照

辐照度图存储了周围环境的光对漫反射积分的贡献。在这里，我们把环境光照与前面单独计算的四盏点光源分开处理。我们将间接漫反射和间接镜面反射视为环境光，取代之前设定的常量环境项。本节先加入间接漫反射，间接镜面反射留到下一节。

首先，务必将预计算的辐照度图添加为一个立方体采样器：

源码摘录：[`apps/06_pbr/03_diffuse_irradiance/main.cpp`](../../apps/06_pbr/03_diffuse_irradiance/main.cpp)。

```glsl
uniform samplerCube irradiance_map;
```

在 C++ 的 `draw_scene` 里，给这个采样器指定纹理单元 5，再把卷积结果绑定到这个单元的立方体贴图目标。

```cpp
    set_int(program, "irradiance_map", 5);
    bind_texture(5, environment.irradiance, GL_TEXTURE_CUBE_MAP);
```

给定一张预计算的辐照度图，获取片段所需的漫反射环境光就简化为给定法线的一次纹理采样。我们仍然使用世界空间中的单位法线，别把它换成观察方向或反射向量。

源码摘录：[`apps/06_pbr/03_diffuse_irradiance/main.cpp`](../../apps/06_pbr/03_diffuse_irradiance/main.cpp)。

```glsl
    // GLSL: 预计算贴图已存入 E/pi，不能在这里再除以 pi。
    vec3 diffuse = texture(irradiance_map, n).rgb * albedo;
```

然而，由于间接光照包括漫反射和镜面反射两部分，正如我们从分拆后的反射方程中看到的那样，我们需要对漫反射部分进行相应的加权。与前一节教程中所做的类似，我们使用菲涅尔近似来估算镜面反射所占的份额，再从中得出漫反射权重。下面先看第 3 页左侧使用的普通 Schlick 近似。

源码摘录：[`apps/06_pbr/03_diffuse_irradiance/main.cpp`](../../apps/06_pbr/03_diffuse_irradiance/main.cpp)。

```glsl
vec3 fresnel_schlick(float cos_theta, vec3 f0) {
    return f0 + (1.0 - f0) * pow(clamp(1.0 - cos_theta, 0.0, 1.0), 5.0);
}
```

由于环境光来自半球内围绕法线 $n$ 的所有方向，因此没有一个确定的半程向量来计算菲涅尔效应。为了模拟菲涅尔效应，我们用法线和视线之间的夹角计算菲涅尔系数。可是，如果直接把 $n\cdot v$ 代进上面的函数，视线接近表面边缘时，无论表面多么粗糙，反射权重都会趋近于 1。这样，分给漫反射的份额就会接近零。对粗糙的非金属表面来说，这个边缘效应往往显得过强（下图为了演示效果略有夸张）：

![](../img/06/03/lighting_fresnel_no_roughness.png)

我们可以参考 [Sébastien Lagarde](https://seblagarde.wordpress.com/2011/08/17/hello-world/) 的做法，在 Fresnel-Schlick 近似中加入粗糙度项来缓解这个问题：

源码摘录：[`apps/06_pbr/03_diffuse_irradiance/main.cpp`](../../apps/06_pbr/03_diffuse_irradiance/main.cpp)。

```glsl
vec3 fresnel_schlick_roughness(float nv, vec3 f0, float r) {
    return f0 + (max(vec3(1.0 - r), f0) - f0) * pow(clamp(1.0 - nv, 0.0, 1.0), 5.0);
}
```

正对表面看时，两种近似都给出 $F_0$。视线接近掠射时，右侧把原来趋近的 1 换成了 $\max(1-r,F_0)$。这是环境光权重的经验近似。第 3 页的灰球是粗糙度为 1 的非金属，只受漫反射 IBL 照亮。左侧边缘因漫反射份额变小而发暗，右侧减弱了这种暗边。

![本仓库第 3 页实测，普通 Schlick 与引入粗糙度的环境近似](../img/06/03/local_fresnel.png)

在计算菲涅尔效应时纳入表面粗糙度，环境光代码最终确定为下面这样。除了第 3 页左侧，其余情况都使用带粗糙度的分支。纯金属的漫反射权重为零。

源码摘录：[`apps/06_pbr/03_diffuse_irradiance/main.cpp`](../../apps/06_pbr/03_diffuse_irradiance/main.cpp)。

```glsl
    // GLSL: 只有第 3 页左侧忽略粗糙度，便于观察掠射角处剩余的漫反射。
    float nv = max(dot(n, v), 0.0);
    vec3 f_ambient = roughness_fresnel != 0 ? fresnel_schlick_roughness(nv, f0, r)
                                            : fresnel_schlick(nv, f0);
    vec3 kd_ambient = (1.0 - f_ambient) * (1.0 - metallic);
    // GLSL: 预计算贴图已存入 E/pi，不能在这里再除以 pi。
    vec3 diffuse = texture(irradiance_map, n).rgb * albedo;
    vec3 ambient = ambient_enabled != 0 ? kd_ambient * diffuse * ao : vec3(0.0);
    vec3 color = emissive != 0 ? albedo : ambient + outgoing;
    color = color / (color + vec3(1.0));
    frag_color = vec4(pow(max(color, vec3(0.0)), vec3(1.0 / 2.2)), 1.0);
```

如您所见，这里的漫反射 IBL计算非常简单，只需要采样一次立方体贴图，大部分的工作量在于将环境贴图预计算或卷积成辐照度图。

回到我们在[光照教程](02_lighting.md)中建立的初始场景，场景中排列的球体金属度沿垂直方向递增，粗糙度沿水平方向递增。向场景中添加基于图像的漫反射光照之后，它看起来像这样：

![](../img/06/03/ibl_irradiance_result.png)

第 4 页左右两边都能看到同一个天空盒。左侧只有直接光，右侧再加上漫反射 IBL。对照下排红球的暗部，再看看顶排的纯金属球。顶排两侧几乎一样，正好说明了材质的作用。

![本仓库第 4 页实测，仅直接光与加入漫反射 IBL](../img/06/03/local_add_ibl.png)

第 5 页换一个顺序，先单独看漫反射 IBL，再加上四盏点光源。球体的金属度从下往上由 0 增至 1，粗糙度从左往右由 0.05 增至 1。左侧最上面一排是黑色，右侧则能看见点光源的高光。

![本仓库第 5 页实测，仅漫反射 IBL 与加入四盏点光源](../img/06/03/local_add_direct.png)

现在看起来仍然有点奇怪，因为金属度较高的球体**需要**某种形式的环境反射以便看起来更像金属表面（本模型忽略了金属的漫反射），不过目前只有来自点光源的镜面反射。尽管如此，您也可以看出，球体在环境中的感觉更加和谐了，因为表面会随环境光照改变而改变。下一节切换环境贴图时，这一点会更加明显。

您可以在[此处](https://learnopengl.com/code_viewer_gh.php?code=src/6.pbr/2.1.2.ibl_irradiance/ibl_irradiance.cpp)找到以上讨论过的整套源代码。在[下一节教程](04_specular_ibl.md)中，我们将添加反射积分的间接镜面反射部分，此时我们将真正看到 PBR 的力量。

## 进阶阅读

 * [Coding Labs: Physically based rendering](http://www.codinglabs.net/article_physically_based_rendering.aspx)：介绍 PBR ，如何以及为何要生成辐照度图。
 * [The Mathematics of Shading](http://www.scratchapixel.com/lessons/mathematics-physics-for-computer-graphics/mathematics-of-shading)：借助 ScratchAPixel，对本教程中涉及的一些数学知识的简要介绍，特别是关于极坐标和积分。

## 本仓库示例

源码：[`apps/06_pbr/03_diffuse_irradiance/main.cpp`](../../apps/06_pbr/03_diffuse_irradiance/main.cpp)，目标 `06_pbr__03_diffuse_irradiance`。直接启动进入第 1 页，空格循环翻页。标题栏按左右顺序显示对照条件。WASD 移动，鼠标转向，滚轮调整视野，R 恢复初始相机和视野并保留当前页，Esc 退出。第 1 页左侧是固定的全景图，其余三维画面随相机变化。

| 页 | 左侧 | 右侧 |
| --- | --- | --- |
| 1 · 方向转换 | HDR 等距柱状全景 | 从外部看环境立方体 |
| 2 · 天空盒 | 原环境 | 卷积结果 $E/\pi$ |
| 3 · 粗糙非金属 | 普通 Schlick | 考虑粗糙度的近似 |
| 4 · 加入环境光 | 仅点光源 | 点光源与漫反射 IBL |
| 5 · 加入直接光 | 仅漫反射 IBL | 漫反射 IBL 与点光源 |

```powershell
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug --target 06_pbr__03_diffuse_irradiance
.\build\mingw-gcc-debug\apps\06_pbr\03_diffuse_irradiance\06_pbr__03_diffuse_irradiance.exe
```

依赖尚未安装时先按[构建指南](../build.md)执行 Conan；资源路径基于编译期资源根。IBL 目标在首帧前会预计算环境贴图，启动时可能需要等待。

## 本章整体回顾

HDR 解码、六面捕获、角度求积与 E/π 归一化构成漫反射 IBL。它改善环境一致性，但金属仍需要下一篇的镜面环境反射。

图片、资源和逐项验证边界见[覆盖清单](coverage.md)、[图片记录](../img/06/README.md)及[运行资源来源](../../assets/chapter06_resources.md)。

技术核校：[英文原文](https://learnopengl.com/PBR/IBL/Diffuse-irradiance)、[OpenGL 3.3 Core 规范](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)、[GLSL 3.30 规范](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)、[PBRT 微表面理论](https://pbr-book.org/4ed/Reflection_Models/Roughness_Using_Microfacet_Theory)、[PBRT 积分与重要性采样](https://pbr-book.org/4ed/Monte_Carlo_Integration/Improving_Efficiency)。

下一节：[镜面反射 IBL](04_specular_ibl.md)
