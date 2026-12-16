# 纹理

| 项目 | 内容 |
| --- | --- |
| 原文 | [Textures](https://learnopengl.com/Getting-started/Textures) |
| 作者 | JoeyDeVries |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/01%20Getting%20started/06%20Textures/) |
| 本仓库示例 | [`04_textures/main.cpp`](../../apps/01_getting_started/04_textures/main.cpp) |
| 翻译 | [Django](http://bullteacher.com/), Krasjet, Geequlim, [BLumia](https://github.com/blumia/) |
| 校对 | AoZhang |

> **译注：** 原教程早期使用 SOIL，现在已改用 `stb_image.h`。需要了解早期配置时，可以查阅历史存档。[SOIL 配置与用法](https://learnopengl-cn.github.io/legacy/#soil)

我们已经了解到，我们可以为每个顶点添加颜色来增加图形的细节，从而创建出有趣的图像。但是，如果想让图形看起来更真实，只靠顶点颜色就可能需要更多顶点和相应的颜色属性，增加数据量。

艺术家和程序员更喜欢使用**纹理**（Texture）。这里用一张 2D 图片给物体添加细节。OpenGL 也支持 1D 和 3D 等纹理。你可以把二维纹理想象成一张绘有砖块的纸，无缝折叠贴合到 3D 的房子上，房子看上去就有了砖墙外表。因为一张图片里可以塞进非常多的细节，物体可以做到非常精细，却不必指定任何额外的顶点。

> **重要：** 除了图像，纹理也可以储存供着色器访问的数据。本节先用它来获取表面颜色。

下面是之前教程的三角形贴上一张[砖墙图片](../img/01/06/wall.jpg)后的样子。打开本仓库的纹理示例即可看到它，也可以按数字键 `1` 回到这一页。

![](../img/01/06/textures.png)

要把纹理映射（Map）到三角形上，需要指定每个顶点对应纹理图片的哪个部分。每个顶点因此关联一个**纹理坐标**（Texture Coordinate），它标明该从纹理图像的什么位置**采样**（Sample）。对光栅化产生的片段，OpenGL 会用顶点着色器传出的纹理坐标做插值，再由片段着色器采样。这与上一节颜色属性的插值机制完全相同。

**一句话核心：** 纹理坐标说明去哪里取样，**采样**（Sampling）按环绕和过滤规则从纹理得到一个值。对于本节的二维纹理，两个分量通常记为 $s$ 和 $t$，用 $[0,1]$ 覆盖整张图。这里约定 $(0,0)$ 对应图片左下角，$(1,1)$ 对应右上角。

![](../img/01/06/tex_coords.png)

我们为三角形指定了 3 个纹理坐标点。左下角对应 $(0,0)$，右下角对应 $(1,0)$，上面的顶点在图片上边的中点，坐标为 $(0.5,1.0)$。下面是 `04_textures/main.cpp` 在纹理坐标组的砖墙三角形案例中实际上传的交错数据，最后两列是纹理坐标。

```c++
    constexpr std::array<float, 24> triangle_vertices{
        // 位置坐标          // 顶点颜色        // 纹理坐标
        -0.5F, -0.5F, 0.0F,   1.0F, 1.0F, 1.0F,   0.0F, 0.0F,
         0.5F, -0.5F, 0.0F,   1.0F, 1.0F, 1.0F,   1.0F, 0.0F,
         0.0F,  0.5F, 0.0F,   1.0F, 1.0F, 1.0F,   0.5F, 1.0F,
    };
```

纹理采样有几种不同的取色方法。坐标可能落在纹素之间，也可能超出 $[0,1]$。接下来我们就要告诉 OpenGL 遇到这两种情况时怎样取样。

## 纹理环绕方式

纹理坐标通常落在 $(0,0)$ 到 $(1,1)$ 之间，那超出范围会怎样？OpenGL 默认重复整个纹理图像（沿每个坐标轴每隔一个单位重复一次），但规范还提供了更多选择：

| 环绕方式 | 描述 |
| --- | --- |
| `GL_REPEAT` | 默认方式，重复纹理图像。 |
| `GL_MIRRORED_REPEAT` | 与重复类似，每隔一份就镜像放置。 |
| `GL_CLAMP_TO_EDGE` | 将取样限制到纹理边缘，超出部分延用边缘纹素。 |
| `GL_CLAMP_TO_BORDER` | 对纹理之外的取样使用设定的边框颜色，线性过滤可能在边界附近混合边框色和纹素。 |

当纹理坐标超出通常的范围时，这几种选择会产生不同的效果。下图展示了它们的区别。按 `2`，左、右分别显示重复、镜像重复。按一次空格，左、右改为边缘拉伸、黄色边框。四个案例使用同一张木箱图，两个坐标轴都覆盖 $[0,2.5]$。

![](../img/01/06/texture_wrapping.png)

> **常见误解：** 「纹理坐标超出 $[0,1]$，矩形也会跟着变大。」设置 `GL_CLAMP_TO_BORDER` 后，超出范围的纹理坐标仍可参与采样。环绕只改变片段着色器从哪里取颜色。对照窗口中四块矩形的几何边缘相同，黄色来自边框颜色。

每个轴可以分别用 `glTexParameteri` 设置。第一个参数为纹理目标，这里是 `GL_TEXTURE_2D`。第二个参数指定要设置的选项和对应坐标轴，二维纹理使用 S、T，三维纹理还有 R。第三个参数是环绕方式。这些设置写进**当前活动纹理单元上绑定的纹理对象**。

若选择 `GL_CLAMP_TO_BORDER`，可以用 `glTexParameterfv` 和 `GL_TEXTURE_BORDER_COLOR` 设置 RGBA 边框颜色。后缀 `fv` 表示以数组传入浮点数，这里依次传入红、绿、蓝和 alpha 四个分量。下面是纹理上传阶段的实际代码，边框对照采用不透明的黄色。[OpenGL 3.3 Core §3.8.8、§3.8.11](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)

```c++
    // OpenGL: wrap 参数决定纹理坐标超出 0..1 时如何取样。
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, sampling.wrap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, sampling.wrap);
    if (sampling.wrap == GL_CLAMP_TO_BORDER) {
        constexpr std::array<float, 4> border_color{1.0F, 1.0F, 0.0F, 1.0F};
        // OpenGL: 当过滤需要纹理范围外的样本时，使用这组 RGBA 值。
        glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, border_color.data());
    }
```

## 纹理过滤

本例的归一化纹理坐标不依赖于图片的分辨率（Resolution），可以取连续的浮点值，所以 OpenGL 需要知道怎样根据纹理坐标取出纹理像素（Texture Pixel，也叫 Texel，译注 1）的颜色。当你有一个很大的物体但是纹理的分辨率很低的时候这就变得很重要了。你可能已经猜到了，OpenGL 也有对于**纹理过滤**（Texture Filtering）的选项。纹理过滤有很多个选项，但是现在我们只讨论最重要的两种：`GL_NEAREST` 和 `GL_LINEAR`。

> **译注 1：** 纹理图像的像素也叫 **纹素**（Texel）。放大一张 JPEG 可以看到一个个图像像素，纹素就是这样的图像单元。纹理坐标则是用来查找图像位置的数值，通常先从顶点插值得到，再用它读取附近的纹素。

`GL_NEAREST`（**邻近过滤**，Nearest Neighbor Filtering）选择最接近采样位置的纹素。下图的加号代表采样位置，左上角的纹素中心离它最近，因此使用该纹素的颜色。

![](../img/01/06/filter_nearest.png)

`GL_LINEAR`（**线性过滤**）根据采样位置对附近纹素进行插值。对于二维纹理，它在两个方向上做线性插值，因此也叫双线性过滤。图中加号离左上的纹素中心最近，它的权重最大，右下角的权重最小。先沿一条轴在每对纹素之间插值，再沿另一条轴在两个结果之间插值，就得到采样颜色。

![](../img/01/06/filter_linear.png)

那么这两种纹理过滤方式有怎样的视觉效果呢？让我们看看在一个很大的物体上应用一张低分辨率的纹理会发生什么吧。纹理被放大了，每个纹素都能看到。

> **本仓库示例**　按 `3`，左侧用邻近过滤，右侧用线性过滤。两边用同一张棋盘图和同一套坐标。

![](../img/01/06/texture_filtering.png)

`GL_NEAREST` 产生了颗粒状的图案，我们能够清晰地看到组成纹理的纹素，而 `GL_LINEAR` 能够产生更平滑的图案，很难看出单个的纹素。有些开发者更喜欢 8-bit 风格，所以他们会用 `GL_NEAREST` 选项。

> **补充**　**纹素与屏幕像素是两套网格。** 例如，把一张 $64\times64$ 的图片完整贴到约 $256\times256$ 像素的正面矩形上，每个纹素在屏幕上大约占 $4\times4$ 像素。这是放大，邻近过滤会把同一个颜色铺成一小块。若同一矩形只占约 $16\times16$ 像素，每个屏幕像素就约覆盖 $4\times4$ 个纹素。这是缩小。两种情况下，储存在纹理中的原图都是 $64\times64$。

纹理**放大**（Magnification）和**缩小**（Minification）可以设置不同的过滤方式。例如用 `GL_NEAREST` 处理缩小，用 `GL_LINEAR` 处理放大。按 `3` 后再按一次空格，可以同时观察这两种采样行为。两侧共用 `04_textures/main.cpp` 的这一组配置。

```c++
constexpr TextureSampling independent_filters{.min_filter = GL_NEAREST, .mag_filter = GL_LINEAR};
```

这两个值通过 `create_texture` 写入同一个纹理对象。`GL_TEXTURE_MIN_FILTER` 指定缩小时的规则，`GL_TEXTURE_MAG_FILTER` 指定放大时的规则。OpenGL 3.3 的初始放大过滤值为 `GL_LINEAR`，初始缩小过滤值为 `GL_NEAREST_MIPMAP_LINEAR`。示例为每个入口显式设置二者。[OpenGL 3.3 Core §3.8.11、§3.8.12](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)

```c++
    // OpenGL: filter 参数决定纹理放大/缩小时如何从相邻像素插值。
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, sampling.min_filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, sampling.mag_filter);
```

左侧把 $4\times4$ 的棋盘图铺满矩形，放大过滤使颜色平滑过渡。右侧使用同样大小的矩形，将 UV 从 $[0,1]$ 改为 $[0,137.5]$。每轴覆盖约 550 个纹素，默认窗口里的每个矩形约为 $200\times150$ 像素，于是右侧使用缩小过滤，从第 0 级读取邻近纹素。

### 多级渐远纹理

**一句话核心：** **纹理缩小时，一个屏幕像素可能对应原图的一大片纹素。** 邻近过滤只取其中一个，基础级的双线性过滤也只混合采样点附近最多四个。Mipmap 先把纹理细节过滤到更小的图里，让少量采样就能取得那片区域的代表颜色。

想象一个摆满上千个物体的大房间，每个物体都有纹理。远处的物体与近处物体使用同样高的分辨率，问题就出在上一节定义的「缩小」情形：物体离得越远，覆盖它的屏幕片段越少，而纹理还是那张大图——**一个片段要对应纹理上越来越大的一片 texel**。这带来两个具体的坏处：

- **走样（闪烁或摩尔纹）。** 假设一个屏幕像素覆盖黑白相间的一小片棋盘。用邻近过滤时，取样位置落在黑格就得到黑色，稍微移动相机，落到白格就变成白色。相邻像素反复跳过许多格子，也可能把细棋盘误画成并不存在的粗条纹。屏幕像素的采样密度跟不上纹理细节的变化，这种现象叫**走样**（Aliasing，也叫混叠）。回到上一小节的第二个过滤案例（按 `3` 再按一次空格），就能在右侧的棋盘上观察缩小时的走样。
- **缓存与带宽。** 两个相邻的屏幕像素，采样位置在高分辨率原图中可能隔着几十个纹素。访问越分散，就越难复用纹理缓存已经读进来的数据。采样分辨率更合适的 mip 级别时，相邻访问通常更集中，可能减少实际从显存读取的数据。具体收益取决于显卡、过滤方式和场景。[NVIDIA 纹理带宽与缓存说明](https://developer.nvidia.com/gpugems/gpugems/part-v-performance-and-practicalities/chapter-28-graphics-pipeline-performance)

**多级渐远纹理**（Mipmap）为原图准备一系列逐级缩小的图像。这个例子的第 0 级是原图，每一级的宽、高按上一级减半并向下取整，各自至少为 1，直到 $1\times1$。生成较小的图像时先过滤，再缩小。比如用方框平均，一块 $2\times2$ 黑白棋盘可以缩成一个灰色纹素。下次采样这个灰色纹素，就能用一个值代表原来的整块区域，减少黑白跳变。规范建议使用方框过滤，具体生成算法由实现选择。[OpenGL 3.3 Core §3.8.11](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)

![](../img/01/06/mipmaps.png)

把屏幕上的一个像素反过来投到纹理上，可以想象它在原图中盖住一小块区域。普通片段着色器调用 `texture` 时，OpenGL 根据相邻屏幕位置的纹理坐标变化估计这块区域的大小。若两个方向覆盖范围相近，每个方向约盖住 $\rho$ 个基础级纹素，就可以用 $\log_2\rho$ 理解基础细节级别（LOD）的估算。

| 一个屏幕像素约覆盖的原图区域 | 基础 LOD 约为 | 怎样理解 |
| --- | --- | --- |
| $1\times1$ 个纹素 | 0 | 第 0 级已有合适的细节尺度。 |
| $2\times2$ 个纹素 | 1 | 第 1 级的宽、高减半，一个纹素约代表原图的 $2\times2$ 区域。 |
| $8\times8$ 个纹素 | 3 | 第 3 级的宽、高是原图的 $1/8$，一个纹素约代表原图的 $8\times8$ 区域。 |

实际选择还取决于过滤方式、LOD 偏移和可用级别。物体远去通常会缩小画面，但物体不动、只增加纹理重复次数，也会加大每像素的覆盖范围。这样选出的级别贴合纹理在画面中的实际大小。

较小的级别能减少缩小时需要访问的数据范围，纹理对象仍须储存原图和后续级别。对各级每纹素字节数相同、边长为 2 的幂的正方形纹理，后续各级的纹素数依次是基础级的 $1/4$、$1/16$、$1/64$，$1 + 1/4 + 1/16 + \cdots$ 的和趋近 $4/3$。所以整条链的图像数据比原图多约三分之一。

手工为每个纹理图像创建一系列多级渐远纹理很麻烦，幸好 OpenGL 有一个 `glGenerateMipmap` 函数。在本例中，上传第 0 级后调用一次，就能生成其余级别。后面创建纹理时你会看到该如何使用它。

在渲染中切换多级渐远纹理级别（Level）时，如果只选取一个级别，两个不同级别之间可能会出现生硬的边界。就像普通的纹理过滤一样，我们也可以在两个相邻级别之间选择邻近过滤或线性过滤。为了指定缩小时的过滤方式，你可以使用下面四个选项中的一个。

> **补充（读懂过滤方式的名称）**　第一个 `NEAREST` 或 `LINEAR` 决定每一级内部如何取色。最后一个决定从一个级别取色，还是在相邻两个级别分别取色再混合。

例如，用于采样的 LOD 为 2.7，且第 2、3 级都可用。级间采用 `NEAREST` 时只采样第 3 级，从第 2 级切到第 3 级时可能出现一条过渡带。级间采用 `LINEAR` 时，第 2 级取色结果占 30%，第 3 级占 70%，权重随 LOD 连续变化。若两个级别内部也分别做双线性过滤，就叫**三线性过滤**。[OpenGL 3.3 Core §3.8.11](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)

| 缩小过滤方式 | 级别之间 | 每一级内部 |
| --- | --- | --- |
| `GL_NEAREST_MIPMAP_NEAREST` | 选最接近的级别 | 邻近过滤 |
| `GL_LINEAR_MIPMAP_NEAREST` | 选最接近的级别 | 线性过滤 |
| `GL_NEAREST_MIPMAP_LINEAR` | 在相邻级别间插值 | 邻近过滤 |
| `GL_LINEAR_MIPMAP_LINEAR` | 在相邻级别间插值 | 线性过滤 |

同样用 `glTexParameteri` 为 `GL_TEXTURE_MIN_FILTER` 选择其中一种。放大过滤只接受 `GL_NEAREST` 或 `GL_LINEAR`，给 `GL_TEXTURE_MAG_FILTER` 传 mipmap 选项会得到 `GL_INVALID_ENUM`。

> **常见误解：** 调用 `glGenerateMipmap` 就一定会使用 mipmap。是否读取 mip 级别由缩小过滤参数决定。按 `3` 后再按两次空格。左右都生成完整 mip 链，都用 $[0,17.5]$ 的纹理坐标密集铺满同样大小的矩形。左侧用 `GL_LINEAR` 只在第 0 级采样，右侧用 `GL_LINEAR_MIPMAP_LINEAR` 在相邻级别之间插值。对照可看到细小木纹的走样与平滑差异。[OpenGL 3.3 Core §3.8.11–§3.8.12](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)

> **进阶（各向异性过滤）：** **斜看地板时，一个像素在纹理上可能盖住一条又窄又长的区域。** 如果两个方向都用适合长边的低分辨率级别，短边方向的细节容易模糊。即使在两个级别之间做线性插值，这种几何差异仍然存在。各向异性过滤能按覆盖区域的方向取样，保留更多短边细节。本例对照普通 mip 过滤。OpenGL 3.3 可在实现支持相应扩展时另行设置各向异性程度。[Khronos 各向异性过滤扩展](https://registry.khronos.org/OpenGL/extensions/EXT/EXT_texture_filter_anisotropic.txt)

使用 `GL_EXT_texture_filter_anisotropic` 时，先确认当前上下文支持该扩展，再用 `glGetFloatv` 查询 `GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT`。对当前绑定的纹理对象，用 `glTexParameterf` 设置 `GL_TEXTURE_MAX_ANISOTROPY_EXT`，取值可选在 1 和查询上限之间。具体的取样方法由驱动决定。[Khronos 各向异性过滤扩展](https://registry.khronos.org/OpenGL/extensions/EXT/EXT_texture_filter_anisotropic.txt)

## 加载与创建纹理

使用纹理之前要做的第一件事是把它们加载到我们的应用中。纹理图像可能被储存为各种各样的格式，每种都有自己的数据结构和排列，所以我们如何才能把这些图像加载到应用中呢？一个解决方案是选一个需要的文件格式，比如 `.png`，然后自己写一个图像加载器，把图像转化为字节序列。自己写图像加载器挺麻烦的，而且如果要支持更多文件格式呢？你就不得不为每种你希望支持的格式写加载器了。

另一个解决方案也许是一种更好的选择。我们可以使用一个支持多种流行格式的图像加载库来解决这个问题，比如说我们要用的 `stb_image.h`。

> **职责边界：** 应用调用 `stbi_load` 在 CPU 上解码 PNG 或 JPEG，再把内存中的像素及其格式描述交给 `glTexImage2D`。OpenGL 规定如何解释这些字节，驱动管理纹理存储。环绕和过滤参数在上传阶段设置，在着色器调用 `texture()` 时使用。

### stb_image.h

`stb_image.h` 是 [Sean Barrett](https://github.com/nothings) 编写的非常流行的单头文件图像加载库，能加载大多数流行格式。在一个 `.cpp` 文件中定义 `STB_IMAGE_IMPLEMENTATION` 再包含头文件，这个翻译单元就会编译库的实现。本例在 `main.cpp` 开头这样做，由 Conan 提供 `stb::stb`。

```c++
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>
```

同一可执行目标中，其他只需要函数声明的文件可以直接包含头文件。下面用 `stbi_load` 读取一张[木箱](../img/01/06/container.jpg)图片，运行资源位于 `assets/textures/getting_started/`。

```c++
    const std::string path{texture_path(image)};

    int width{0};
    int height{0};
    int channel_count{0};

    // stb_image: 本例约定 t=0 对应图片底边，混合案例可对照未翻转的笑脸。
    stbi_set_flip_vertically_on_load(flip_image ? 1 : 0);
    stbi_image_ptr image_data{
        stbi_load(path.c_str(), &width, &height, &channel_count, 0),
    };
```

第一个参数是文件路径。接下来传入三个 `int` 的地址，接收图像的宽度、高度和通道数量。最后一个参数设为 0，要求保留原始通道数量。成功时得到解码后的字节数组，失败时返回空指针。图片内存由 `stbi_image_free` 释放，本例通过自定义删除器交给 `std::unique_ptr` 管理。[stb_image.h](https://github.com/nothings/stb/blob/master/stb_image.h)

### 生成纹理

和之前的 OpenGL 对象一样，用名字引用纹理。`glGenTextures` 第一个参数是要取得的名字数量，第二个参数接收这些名字，本例每次取一个。第一次将该名字绑定到 `GL_TEXTURE_2D`，就建立了二维纹理对象，此后针对这一目标的参数设置和像素上传作用到当前绑定的对象。

```c++
    GLuint texture{0};
    // OpenGL: 生成一个对象名，第一次绑定确定它的纹理目标。
    glGenTextures(1, &texture);
    if (texture == 0U) {
        std::cerr << "Failed to create texture: " << path << '\n';
        return 0U;
    }

    // OpenGL: 纹理对象的参数和像素数据都写入当前绑定到 GL_TEXTURE_2D 的对象。
    glBindTexture(GL_TEXTURE_2D, texture);
```

纹理绑定以后，就可以调用 `glTexImage2D` 来定义纹理图像。这个函数的参数比较多，可以顺着实际调用来读。

```c++
    // OpenGL: glTexImage2D 把 CPU 内存中的像素上传到 GPU 纹理存储。
    glTexImage2D(GL_TEXTURE_2D, 0, internal_formats[format_index], width, height, 0,
                 source_formats[format_index], GL_UNSIGNED_BYTE, image_data.get());
    glPixelStorei(GL_UNPACK_ALIGNMENT, previous_unpack_alignment);

    // OpenGL: 从第 0 级生成 mip 链，缩小过滤设置决定采样是否访问这些级别。
    glGenerateMipmap(GL_TEXTURE_2D);
```

1. 纹理目标为 `GL_TEXTURE_2D`，指定当前活动单元上绑定的二维纹理。
2. 级别为 0，也就是基础图像。手工提供 mip 图像时可以指定其他级别。
3. **内部格式**决定 OpenGL 如何存储各分量。本例木箱使用 `GL_RGB8`，笑脸 PNG 使用 `GL_RGBA8`。
4. 第四、第五个参数是纹理的宽度和高度，使用加载图片时得到的值。
5. 边框宽度在核心配置中必须为 0。环绕方式的边框颜色由纹理参数指定。
6. 第七个参数是**源格式**，第八个是**源数据类型**。它们分别描述传入数据的分量排列和表示方式，例如 `GL_RGB` 或 `GL_RGBA`，以及表示每分量一个无符号字节的 `GL_UNSIGNED_BYTE`。
7. 第九个参数给出像素字节的地址。本例没有绑定像素解包缓冲，因此这个参数是 CPU 内存指针。

`glTexImage2D` 调用定义了第 0 级。需要其他级别时，可以逐级提供图片，或像这里一样调用 `glGenerateMipmap`。本例直接从 CPU 内存上传，调用返回后可以释放解码数据。下面是 `04_textures/main.cpp` 各入口共用的上传函数。它在上传前把行对齐设为 1，让 OpenGL 按 stb 解码后的紧密排列读取像素，上传完再恢复原设置。若上传或生成 mip 链失败，就释放当前纹理并让调用者结束初始化。[OpenGL 3.3 Core §3.7.4、§3.8](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)

```c++
GLuint create_texture(std::string_view image, TextureSampling sampling, bool flip_image) {
    const std::string path{texture_path(image)};

    int width{0};
    int height{0};
    int channel_count{0};

    // stb_image: 本例约定 t=0 对应图片底边，混合案例可对照未翻转的笑脸。
    stbi_set_flip_vertically_on_load(flip_image ? 1 : 0);
    stbi_image_ptr image_data{
        stbi_load(path.c_str(), &width, &height, &channel_count, 0),
    };

    if (image_data == nullptr) {
        std::cerr << "Failed to load texture: " << path << '\n';
        return 0U;
    }

    if (channel_count < 1 || channel_count > 4) {
        std::cerr << "Unsupported channel count for texture: " << path << '\n';
        return 0U;
    }
    constexpr std::array<GLenum, 4> source_formats{GL_RED, GL_RG, GL_RGB, GL_RGBA};
    constexpr std::array<GLint, 4> internal_formats{GL_R8, GL_RG8, GL_RGB8, GL_RGBA8};
    const auto format_index{static_cast<std::size_t>(channel_count - 1)};

    GLuint texture{0};
    // OpenGL: 生成一个对象名，第一次绑定确定它的纹理目标。
    glGenTextures(1, &texture);
    if (texture == 0U) {
        std::cerr << "Failed to create texture: " << path << '\n';
        return 0U;
    }

    // OpenGL: 纹理对象的参数和像素数据都写入当前绑定到 GL_TEXTURE_2D 的对象。
    glBindTexture(GL_TEXTURE_2D, texture);

    // OpenGL: wrap 参数决定纹理坐标超出 0..1 时如何取样。
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, sampling.wrap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, sampling.wrap);
    if (sampling.wrap == GL_CLAMP_TO_BORDER) {
        constexpr std::array<float, 4> border_color{1.0F, 1.0F, 0.0F, 1.0F};
        // OpenGL: 当过滤需要纹理范围外的样本时，使用这组 RGBA 值。
        glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, border_color.data());
    }

    // OpenGL: filter 参数决定纹理放大/缩小时如何从相邻像素插值。
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, sampling.min_filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, sampling.mag_filter);

    GLint previous_unpack_alignment{};
    // OpenGL: 保存对齐状态，再按 stb_image 紧密排列的行读取像素数据。
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &previous_unpack_alignment);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    // OpenGL: glTexImage2D 把 CPU 内存中的像素上传到 GPU 纹理存储。
    glTexImage2D(GL_TEXTURE_2D, 0, internal_formats[format_index], width, height, 0,
                 source_formats[format_index], GL_UNSIGNED_BYTE, image_data.get());
    glPixelStorei(GL_UNPACK_ALIGNMENT, previous_unpack_alignment);

    // OpenGL: 从第 0 级生成 mip 链，缩小过滤设置决定采样是否访问这些级别。
    glGenerateMipmap(GL_TEXTURE_2D);

    // OpenGL: 调试回调已取走错误，改用它保留的状态。
#ifdef GLAD_DEBUG
    const GLenum error{api_error};
#else
    const GLenum error{glGetError()};
#endif
    // OpenGL: 上传或生成 mip 链失败时删除未完成的纹理，阻止继续绘制。
    if (error != GL_NO_ERROR) {
        std::cerr << "Failed to upload texture: " << path << " (OpenGL error " << error << ")\n";
        glDeleteTextures(1, &texture);
        return 0U;
    }

    return texture;
}
```

启用 GLAD 调试包装时，程序在加载 GLAD 后注册 `after_gl_call`。该回调读取并记录首个 OpenGL 错误，上传函数随后检查它留下的状态。普通构建直接查询 `glGetError`。因此即使调试回调先读走错误，上传函数仍会按失败处理。

### 应用纹理

接下来用 `glDrawElements` 绘制[「你好，三角形」](04_hello_triangle.md#元素缓冲对象)最后的矩形。为了告诉 OpenGL 从哪里采样，需要给矩形顶点增加纹理坐标。按 `4` 可观察第一个木箱案例，其 `uv_max` 为 1。下面的顶点数组按位置、颜色、纹理坐标的顺序交错存储三个属性。

```c++
    const float uv_max{demo.texcoord_max};
    const std::array<float, 32> vertices{
        // 位置坐标          // 顶点颜色        // 纹理坐标
         0.5F,  0.5F, 0.0F,   1.0F, 0.0F, 0.0F,   uv_max, uv_max,
         0.5F, -0.5F, 0.0F,   0.0F, 1.0F, 0.0F,   uv_max, 0.0F,
        -0.5F, -0.5F, 0.0F,   0.0F, 0.0F, 1.0F,    0.0F, 0.0F,
        -0.5F,  0.5F, 0.0F,   1.0F, 1.0F, 0.0F,    0.0F, uv_max,
    };
```

增加一个顶点属性后，要重新告诉 OpenGL 顶点格式。每条记录有 8 个浮点分量，三个属性的步长都为 `8 * sizeof(float)`，纹理坐标在前六个分量之后。

![](../img/01/06/vertex_attribute_pointer_interleaved_textures.png)

```c++
    constexpr GLsizei vertex_stride{8 * static_cast<GLsizei>(sizeof(float))};
    constexpr auto color_offset{3 * sizeof(float)};
    constexpr auto texture_coord_offset{6 * sizeof(float)};

    // OpenGL: 三个属性交错保存在 VBO 中，跨过完整的一条记录才是下一个顶点。
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, vertex_stride, nullptr);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, vertex_stride,
                          reinterpret_cast<const void*>(color_offset));
    glEnableVertexAttribArray(1);

    // OpenGL: attribute 2 提供两个纹理坐标分量，光栅化时插值后交给片段着色器。
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, vertex_stride,
                          reinterpret_cast<const void*>(texture_coord_offset));
    glEnableVertexAttribArray(2);
```

接着调整顶点着色器，使它接收纹理坐标并传给片段着色器。位置、颜色和纹理坐标对应位置编号 0、1 和 2。

```c++
constexpr const char* vertex_shader_source{R"glsl(
#version 330 core
layout (location = 0) in vec3 a_pos;
layout (location = 1) in vec3 a_color;
layout (location = 2) in vec2 a_tex_coord;

out vec3 vertex_color;
out vec2 tex_coord;

void main()
{
    gl_Position = vec4(a_pos, 1.0);
    vertex_color = a_color;
    tex_coord = a_tex_coord;
}
)glsl"};
```

片段着色器会接收插值后的 `tex_coord`。为了让它访问纹理，GLSL 提供**采样器**（Sampler）类型，例如 `sampler1D`、`sampler3D`，这个例子使用 `sampler2D`。先声明一个 `uniform sampler2D`，再为它设置纹理单元编号。

```c++
constexpr const char* single_fragment_shader_source{R"glsl(
#version 330 core
in vec2 tex_coord;
out vec4 frag_color;

uniform sampler2D texture1;

void main()
{
    frag_color = texture(texture1, tex_coord);
}
)glsl"};
```

GLSL 内建函数 `texture` 用采样器和纹理坐标取得颜色，具体如何取样由前面设置的参数决定。单纹理模式让采样器使用 0 号单元，绘制前绑定纹理和 VAO，再提交矩形的六个索引。下面是 `04_textures/main.cpp` 中所有场景共用的绘制方法。单纹理木箱只执行 0 号单元绑定和矩形分支。

```c++
void texture_scene::draw() const {
    glUseProgram(shader_program);
    // OpenGL: 在当前视口绘制前恢复该案例的纹理单元绑定。
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textures[0]);
    if (textures[1] != 0U) {
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, textures[1]);
    }

    glBindVertexArray(vertex_array_object);

    if (triangle) {
        // OpenGL: 砖墙三角形直接按顺序读取三个顶点。
        glDrawArrays(GL_TRIANGLES, 0, 3);
    } else {
        // OpenGL: 索引绘制会读取当前 VAO 记录的 GL_ELEMENT_ARRAY_BUFFER。
        glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indices.size()), GL_UNSIGNED_INT,
                       nullptr);
    }
}
```

按 `4`，先看到这张单纹理木箱矩形。

![](../img/01/06/textures2.png)

> **排查显示异常：** 如果矩形有形状却没有正确贴图，先看着色器和图片加载日志，再检查 VAO 中纹理坐标属性的步长、偏移是否和顶点数据一致。随后沿着 `sampler2D` 的编号找到该单元的二维纹理绑定。如果缩小过滤需要 mip 级别，还要确认纹理的级别定义满足完整性要求。[OpenGL 3.3 Core §3.8.14](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)

如果矩形全黑或全白，可以检查着色器日志，再看图片是否加载成功、采样器指向的纹理单元是否绑定了完整的纹理。[单纹理参考源码](https://learnopengl.com/code_viewer_gh.php?code=src/1.getting_started/4.1.textures/textures.cpp)

> **注意：** 成功链接后，未提供初值的 sampler uniform 初始值为 0，当前活动纹理单元在上下文创建时也默认为 0。示例显式设置采样器与活动单元，便于看到两者怎样对应。使用 mipmap 缩小过滤时，缺少需要的级别会导致纹理不完整。

还可以把纹理颜色与顶点颜色组合，获得更有趣的效果。再按一次空格，可以用同一个窗口比较两种结果。左侧显示原木箱，右侧使用同一张图片与顶点数据，将采样结果与插值后的顶点颜色相乘。

```c++
constexpr const char* color_fragment_shader_source{R"glsl(
#version 330 core
in vec3 vertex_color;
in vec2 tex_coord;
out vec4 frag_color;

uniform sampler2D texture1;

void main()
{
    frag_color = texture(texture1, tex_coord) * vec4(vertex_color, 1.0);
}
)glsl"};
```

结果同时带有木箱的纹理和顶点的颜色。 我猜你会说我们的箱子喜欢跳 70 年代的迪斯科。

![](../img/01/06/textures_funky.png)

### 纹理单元

你可能会奇怪，为什么 `sampler2D` 变量是个 uniform，只用一张纹理的时候，即使不调用 `glUniform` 给它赋值，也可能正确显示纹理呢？使用 `glUniform1i`，我们可以给纹理采样器指定一个**纹理单元**（Texture Unit）的编号。纹理单元的主要目的是让我们在着色器中可以使用多张纹理。我们可以使用 `glActiveTexture` 激活纹理单元，再用 `glBindTexture` 把纹理对象绑定到这个单元的指定目标。

这也解释了单纹理例子里为何能使用 0 号单元。当前活动单元是上下文状态，采样器编号是程序状态，两者的初始值恰好都是 0。要加入第二张图，就让第二个采样器保存 1，再把第二张图绑定到 1 号单元。

> **重要：** OpenGL 3.3 核心配置保证片段着色器至少可以使用 16 个纹理图像单元。激活单元时使用 `GL_TEXTURE0 + i` 形式的枚举，给采样器写入时用整数编号 `i`。用 `glGetIntegerv` 查询 `GL_MAX_TEXTURE_IMAGE_UNITS` 和 `GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS`，可分别得到片段阶段和所有阶段合计的限制。单元编号必须小于后一个上限，否则 `glActiveTexture` 会产生 `GL_INVALID_ENUM`。[OpenGL 3.3 Core §2.11、§3.8 及实现限制表](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)

为了在同一片段里访问另一张纹理，先给片段着色器再声明一个采样器。

```c++
constexpr const char* blend_fragment_shader_source{R"glsl(
#version 330 core
in vec2 tex_coord;
out vec4 frag_color;

uniform sampler2D texture1;
uniform sampler2D texture2;

void main()
{
    frag_color = mix(texture(texture1, tex_coord), texture(texture2, tex_coord), 0.2);
}
)glsl"};
```

`mix` 按第三个参数在两个值之间线性插值。第三个参数是 0.0 时返回第一个值，是 1.0 时返回第二个值。0.2 对应 80% 的第一张纹理和 20% 的第二张纹理。这里的组合发生在片段着色器内。它与将片段颜色和帧缓冲颜色组合的固定功能混合机制各有用途。

> **进阶（sRGB 与线性空间）：** **对颜色做插值、调色或光照时，应在线性空间计算。** sRGB 编码值 0.5 解码后约是 0.214。本例用普通 RGB/RGBA 格式直接混合存储的分量。要让 sRGB 图片在采样时解码，可用 `GL_SRGB8` 或 `GL_SRGB8_ALPHA8` 存储。向 sRGB 颜色附件写入时，开启 `GL_FRAMEBUFFER_SRGB` 可重新编码 RGB。两次转换都保留 alpha。[Gamma 校正](../05_advanced_lighting/02_gamma_correction.md)

第二张纹理使用[笑脸 PNG](../img/01/06/awesomeface.png)。按照前面的过程，再创建一个纹理对象、加载图片并上传。下面是 `04_textures/main.cpp` 装配双纹理场景时的代码。注意 PNG 的源像素有 RGBA 四个分量，上传使用 `GL_RGBA` 并以 `GL_RGBA8` 存储，像素的行对齐仍按紧密排列处理。

```c++
    // OpenGL: 上传先选择单元 0，避免沿用上一画面留下的活动单元。
    glActiveTexture(GL_TEXTURE0);
    textures[0] = create_texture(demo.image, demo.sampling, true);
    if (textures[0] != 0U && use_overlay) {
        textures[1] = create_texture(demo.overlay, demo.sampling, demo.flip_overlay);
    }
```

需要在绘制前把第一张纹理绑定到 0 号单元，第二张绑定到 1 号。可以对照上文同一段绘制代码中启用 `use_overlay` 后的两个绑定。采样器编号只需在程序链接后、开始绘制前设置一次。在更新 uniform 之前先激活这个程序。

同一个纹理对象可以绑定到多个单元。在同一程序中，类型相同的多个采样器也可以指向一个单元。本例要同时读取两张不同的二维图，所以用两个单元。后续的漫反射贴图与镜面光贴图也沿用这套绑定流程，由着色器分别使用各自读到的值。[光照贴图](../02_lighting/04_lighting_maps.md)

```c++
    // OpenGL: uniform 位置属于已链接程序，更新时该程序必须是当前程序。
    glUseProgram(shader_program);
    const GLint texture_uniform{glGetUniformLocation(shader_program, "texture1")};
    const GLint overlay_uniform{use_overlay ? glGetUniformLocation(shader_program, "texture2")
                                            : -1};
    if (texture_uniform == -1 || (use_overlay && overlay_uniform == -1)) {
        std::cerr << "Failed to find required sampler uniforms\n";
        return false;
    }

    // OpenGL: sampler2D uniform 保存的是纹理单元编号，不是 texture object handle。
    glUniform1i(texture_uniform, 0);
    if (use_overlay) {
        glUniform1i(overlay_uniform, 1);
    }
```

按 `5`，左侧为第一张图翻转行顺序，却按原行顺序加载笑脸。可以看到类似下图的结果。

![](../img/01/06/textures_combined.png)

笑脸上下颠倒了。我们为几何顶点约定了 $t=0$ 对应图片底部，而 PNG 解码时默认先给出顶行。若直接上传，顶行就会成为 $t=0$ 一侧的数据。可以在加载图片前让 `stb_image.h` 翻转行序。本例通过 `flip_image` 对每次加载单独设置。

```c++
    // stb_image: 本例约定 t=0 对应图片底边，混合案例可对照未翻转的笑脸。
    stbi_set_flip_vertically_on_load(flip_image ? 1 : 0);
```

右侧按这套 UV 约定反转两张图片的行顺序，笑脸恢复正向。按空格可放大全窗口观察，按 `5` 返回左右对照。

![](../img/01/06/textures_combined2.png)

如果看到一个开心的箱子，就完成了纹理混合的例子。[双纹理参考源码](https://learnopengl.com/code_viewer_gh.php?code=src/1.getting_started/4.2.textures_combined/textures_combined.cpp)

> **进阶（纹理对象、单元和采样器）：** **画面最终读取哪张图，由采样器的编号和对应单元的绑定共同决定。** 比如 `texture2` 保存 1，就读取 1 号单元上的二维绑定。绑定纹理和更新 uniform 都是在设置状态，绘制时着色器才取样。OpenGL 规范定义这些状态与查找行为，由驱动和 GPU 执行。GLFW 提供窗口和上下文，应用负责解码图片、上传纹理并连接这些状态。[OpenGL 3.3 Core §3.8](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)

### 练习

为了更熟练地使用纹理，建议先做完这些练习，再继续学习。

- 修改片段着色器，**仅**让笑脸图案朝另一个方向看，[参考解答](https://learnopengl.com/code_viewer_gh.php?code=src/1.getting_started/4.3.textures_exercise1/textures_exercise1.cpp)
- 尝试用不同的纹理环绕方式，设定一个从`0.0f`到`2.0f`范围内的（而不是原来的`0.0f`到`1.0f`）纹理坐标。试试看能不能在箱子的角落放置4个笑脸：[参考解答](https://learnopengl.com/code_viewer_gh.php?code=src/1.getting_started/4.4.textures_exercise2/textures_exercise2.cpp)，[结果](../img/01/06/textures_exercise2.png)。记得一定要试试其它的环绕方式。
- 修改纹理坐标，尝试在矩形上只显示纹理图像的中间一部分，让单个纹素变得可见。再试用 `GL_NEAREST` 过滤，让纹素之间的边缘更清楚。[参考解答](https://learnopengl.com/code_viewer_gh.php?code=src/1.getting_started/4.5.textures_exercise3/textures_exercise3.cpp)
- 使用一个uniform变量作为`mix`函数的第三个参数来改变两个纹理可见度，使用上和下键来改变箱子或笑脸的可见度：[参考解答](https://learnopengl.com/code_viewer_gh.php?code=src/1.getting_started/4.6.textures_exercise4/textures_exercise4.cpp)。

## 本仓库示例

从仓库根目录构建后，直接打开可执行文件。[构建指南](../build.md)

```powershell
cmake --build --preset mingw-gcc-debug
.\build\mingw-gcc-debug\apps\01_getting_started\04_textures\01_getting_started__04_textures.exe
```

按数字键进入该类别的第一项。按一次空格切到下一项，最后一项之后回到第一项。标题显示当前画面，`(L)`、`(R)` 分别指左、右画面。按 Esc 退出。

| 数字键 | 类别 | 组内画面顺序 |
| --- | --- | --- |
| `1` | 纹理坐标 | 砖墙三角形 → 棋盘纹理矩形 |
| `2` | 环绕 | 重复／镜像重复 → 边缘拉伸／黄色边框 |
| `3` | 过滤与 mipmap | 邻近放大／线性放大 → 同配置下的放大／缩小 → 第 0 级缩小／mip 链缩小 |
| `4` | 应用纹理 | 单纹理木箱 → 单纹理木箱／顶点颜色调制 |
| `5` | 纹理单元 | 笑脸未翻转／已翻转 → 全窗口显示翻转后的混合结果 |

对照页每帧使用两个等尺寸的视口。两个场景各自恢复需要的程序、纹理和 VAO，窗口大小改变后重新计算视口。以下摘自 `04_textures/main.cpp` 的渲染循环。

```c++
        if (right) {
            if (width >= 2 && height >= 2) {
                const int pane_width{width / 2};
                const int pane_height{height / 2};
                const int pane_y{(height - pane_height) / 2};
                // OpenGL: 用等尺寸视口绘制对照，缩放两个轴以维持画面比例。
                glViewport(0, pane_y, pane_width, pane_height);
                left->draw();
                glViewport(width - pane_width, pane_y, pane_width, pane_height);
                right->draw();
            }
        } else if (width > 0 && height > 0) {
            glViewport(0, 0, width, height);
            left->draw();
        }
```

下图每一行来自该对照页的同一个窗口，按上表顺序显示两组环绕、三组过滤、颜色调制和笑脸翻转。图中只裁去窗口上下多余的背景。

![七组同窗口纹理对照的实际帧图](../img/01/06/texture_comparisons.png)

## 本章整体回顾

```mermaid
flowchart LR
    A["图片文件"] --> B["stb_image 解码"]
    B --> C["上传第 0 级并生成 mip 链"]
    C --> D["纹理对象绑定到纹理单元"]
    E["采样器 uniform"] --> D
    F["顶点纹理坐标"] --> G["光栅化插值"]
    G --> H["片段着色器 texture()"]
    D --> H
    H --> I["片段颜色 → 帧缓冲"]
```

应用决定模型怎样对应图像、图片如何加载以及取样规则。着色器用插值后的坐标读取指定单元上的纹理。下一节会用矩阵变换这块带纹理的矩形。

下一节：[变换](07_transformations.md)
