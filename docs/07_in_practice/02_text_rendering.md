# 文本渲染

| 项目 | 信息 |
| --- | --- |
| 原文 | [Text Rendering](https://learnopengl.com/In-Practice/Text-Rendering) |
| 作者 | Joey de Vries |
| 翻译 | [Geequlim](http://geequlim.com) |
| 校对 | gjy_1992、[BLumia](https://github.com/blumia/) |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/06%20In%20Practice/02%20Text%20Rendering/) |
| 本仓库示例 | [`07_in_practice__02_text_rendering`](../../apps/07_in_practice/02_text_rendering/main.cpp) |

当你在图形计算领域冒险到了一定阶段以后，你可能会想使用OpenGL来绘制文本。然而，可能与你想象的并不一样，使用像OpenGL这样的底层库来把文本渲染到屏幕上并不是一件简单的事情。如果你只需要绘制128种不同的字符(Character)，那么事情可能会简单一些。但是如果你要绘制的字符有着不同的宽、高和边距，事情马上就复杂了。根据你使用语言的不同，你可能会需要多于128个字符。再者，如果你要绘制音符、数学符号这些特殊的符号，或者渲染竖排文本呢？一旦你把文本这些复杂的情况考虑进来，你就不会奇怪为什么OpenGL这样的底层API没有包含文本处理了。

由于OpenGL本身并没有包含任何的文本处理能力，我们必须自己定义一套全新的系统让OpenGL绘制文本到屏幕上。由于OpenGL没有专门表示文本字符的图元，我们必须要有点创造力才行。需要使用的一些技术可以是：通过`GL_LINES`来绘制字形，创建文本的3D网格(Mesh)，或在3D环境中将字符纹理渲染到2D四边形上。

开发者最常用的一种方式是将字符纹理绘制到四边形上。绘制这些纹理四边形本身其实并不是很复杂，然而检索要绘制文本的纹理却变成了一项有挑战性的工作。本教程将探索多种文本渲染的实现方法，并且使用FreeType库实现一种更加高级也更灵活的文本渲染技术。

**把字形画到四边形上，先要知道四边形放在哪里，再要知道它的每个像素有多少被笔画覆盖。** 前一个问题用字形的度量值来回答，后一个问题用字形位图来回答。

```mermaid
flowchart LR
    A[字体文件] --> B[FreeType 加载字形]
    B --> C[度量值]
    B --> D[灰度位图]
    C --> E[应用计算四边形和下一个笔尖位置]
    D --> F[单通道纹理]
    E --> G[顶点着色器投影]
    G --> H[片段着色器]
    F --> H
    H --> I[混合到帧缓冲]
```

GLFW 创建窗口和上下文，GLAD 加载 OpenGL 函数。应用选择字体、排版并提交顶点。驱动按 OpenGL 规范执行绘制，处理纹理采样和混合。下面的代码都摘自同一个 [`main.cpp`](../../apps/07_in_practice/02_text_rendering/main.cpp)，三页案例共用初始化和着色器。

## 经典文本渲染：位图字体

早期的时候，渲染文本是通过选择一个需要的字体(Font)（或者自己创建一个），并提取这个字体中所有相关的字符，将它们放到一个单独的大纹理中来实现的。这样一张纹理叫做**位图字体**(Bitmap Font)，它在纹理的预定义区域中包含了我们想要使用的所有字符。字符在字体中的具体图形被称为**字形**(Glyph)。每个字形都关联着一个特定的纹理坐标区域。当你想要渲染一个字符的时候，你只需要通过渲染这一块特定的位图字体区域到2D四边形上即可。

![选择位图字体中六个区域，拼出 OpenGL](../img/07/02/bitmapfont.png)

你可以看到，我们取一张位图字体，通过仔细选择纹理坐标，从纹理中采样对应的字形，并渲染它们到多个2D四边形上，最终渲染出“OpenGL”文本。通过启用[混合](../04_advanced_opengl/03_blending.md)，让背景保持透明，最终就能渲染一个字符串到屏幕上。这个位图字体是通过Codehead的位图[字体生成器](http://www.codehead.co.uk/cbfg/)生成的。

窗口第 1 页上方是整张图集，下方的六个字母从同一张纹理中取出。例如，`O` 的 ASCII 码是 79。第一个格子留给空格（32），每行 16 格，所以 `O` 在第 47 号格子里，按从零开始的行列号算是第 2 行、第 15 列。我们只取格子里包住字形的那一小块，再按字形的前进量摆放下一个字母。

```cpp
        glBindTexture(GL_TEXTURE_2D, gpu.atlas);
        glUniform3fv(gpu.color_location, 1, glm::value_ptr(white));
        draw_quad(48.0F, 240.0F, 704.0F, 264.0F, {0.0F, 0.0F, 1.0F, 1.0F});
        render_text(gpu, "OpenGL", 48.0F, 74.0F, 2.5F, cyan, layout_mode::atlas);
```

使用这种方式绘制文本有许多优势也有很多缺点。首先，它相对来说很容易实现，并且因为位图字体已经预光栅化了，它的效率也很高。然而，这种方式不够灵活。当你想要使用不同的字体时，你需要重新生成一套全新的位图字体，而且字形位图的分辨率也固定了。如果你对这些文本进行缩放的话你会看到文本的像素边缘或模糊的笔画。此外，这种方式通常会局限于非常小的字符集，如果你想让它来用一张纹理预先容纳扩展字符集乃至全部Unicode字符，就很不现实了。

这种绘制文本的方式曾经得益于它的高速和可移植性而非常流行，然而现在已经出现更加灵活的方式了。其中一个是我们即将讨论的使用FreeType库来加载TrueType字体的方式。

## 现代文本渲染：FreeType

FreeType是一个能够加载字体、将字形渲染到位图并提供多种字体相关操作的软件开发库。它是一个非常受欢迎的跨平台字体库，它被用于Mac OS X、Java、PlayStation主机、Linux、Android等平台。FreeType的真正吸引力在于它能够加载TrueType字体。

TrueType字体中的可缩放轮廓是通过数学公式（曲线的组合）来定义的。类似于矢量图像，光栅化后的字形图像可以根据需要的字体高度来生成。通过使用TrueType字体，你可以在需要的大小重新光栅化字形，避免把小位图直接放大造成的质量损失。

FreeType可以在[官方网站](https://freetype.org/)中下载到。你可以选择自己用源码编译这个库，如果支持你的平台的话，你也可以使用他们预编译好的库。请确认你将FreeType添加到项目的链接库中，并且确认编译器知道头文件的位置。手工配置时，MSVC 下的库文件名可能是 `freetype.lib`。本例通过 Conan 安装 FreeType，在 CMake 中链接 `Freetype::Freetype`，由这个目标提供头文件和库的位置。

然后请确认包含合适的头文件：

```cpp
#include <ft2build.h>
#include FT_FREETYPE_H
```

> **注意：** 请保留 FreeType 头文件的相对目录结构，把包含 `ft2build.h` 的目录加入头文件搜索路径。只把第一行改成 `#include <FreeType/ft2build.h>` 可能导致随后包含的 `freetype/...` 头文件找不到。安装目录可以自行选择，关键是[包含路径](https://freetype.org/freetype2/docs/tutorial/step1.html)要匹配。

FreeType所做的事就是加载TrueType字体并为每一个字形生成位图以及计算几个度量值(Metric)。我们可以提取出它生成的位图作为字形的纹理，并使用这些度量值定位字符的字形。

要加载一个字体，我们只需要初始化FreeType库，并且将这个字体加载为FreeType所说的**字体面**(Face)。原例从 **Windows/Fonts** 目录中拷贝并加载 TrueType 字体文件 **arial.ttf**。本例加载随仓库分发的 [Lato-Regular.ttf](../../assets/fonts/lato/README.md)。`FT_New_Face` 的第三个参数为 0，选择文件中的第一个字体面。

其中 `font` 保存 `FT_Library` 和 `FT_Face` 两个句柄。它们起初都为空，释放步骤稍后再看。

```cpp
    font ft;
    const auto path{std::filesystem::path{OPENGL_LAB_ASSET_ROOT} / "fonts/lato/Lato-Regular.ttf"};
    if (FT_Init_FreeType(&ft.library) != 0) {
        throw std::runtime_error{"Cannot initialize FreeType"};
    }
    if (FT_New_Face(ft.library, path.string().c_str(), 0, &ft.face) != 0) {
        throw std::runtime_error{"Cannot load font: " + path.string()};
    }
```

这些FreeType函数在出现错误时将返回一个非零的整数值。

当字体面加载完成之后，我们需要定义字体大小，这表示着我们要从字体面中生成多大的字形：

```cpp
    if (FT_Set_Pixel_Sizes(ft.face, 0U, 48U) != 0) {
        throw std::runtime_error{"Cannot set font size"};
    }
```

此函数设置字体面的名义像素宽度和高度。将宽度值设为 0，FreeType 会[采用与高度相同的名义尺寸](https://github.com/freetype/freetype/blob/VER-2-14-3/src/base/ftobjs.c#L3328-L3329)。这里请求的是 48 像素的字号。每个字形的实际宽高由轮廓和光栅化结果决定，连高度也不一定等于 48。参见 [`FT_Set_Pixel_Sizes`](https://freetype.org/freetype2/docs/reference/ft2-sizing_and_scaling.html#ft_set_pixel_sizes)。

一个FreeType字体面中包含了一个字形的集合。我们可以调用`FT_Load_Char`函数来将对应的字形加载到字体面的字形槽中。这里我们选择加载字符'X'的字形：

```cpp
    if (FT_Load_Char(ft.face, 'X', FT_LOAD_RENDER) != 0) {
        throw std::runtime_error{"Cannot rasterize X"};
    }
    std::cout << "X: " << ft.face->glyph->bitmap.width << " x " << ft.face->glyph->bitmap.rows
              << ", advance " << ft.face->glyph->advance.x << "/64 px\n";
```

通过将`FT_LOAD_RENDER`设为加载标记之一，我们告诉FreeType在加载后立即渲染字形。本例的TrueType轮廓用默认的正常模式生成8位灰度位图，我们可以通过`ft.face->glyph->bitmap`来访问这个位图。

使用FreeType加载的字形不一定有相同的大小（不像上面位图字体的固定格子那样）。FreeType生成的位图通常只需包住这个字符的可见区域。例如生成用于表示'.'的位图的大小要比表示'X'的小得多。因此，FreeType同样也加载了一些度量值来指定每个字符的大小和位置。下面这张图展示了FreeType对每一个字符字形计算的几个主要度量值。

![字形位图相对原点和基准线的位置、宽高及前进量](../img/07/02/glyph.png)

每一个字形都相对于一条水平的**基准线**(Baseline)摆放（即上图中水平箭头指示的那条线）。一些字形恰好位于基准线上（如'X'），而另一些则会稍微延伸到基准线以下（如'g'或'p'）（译注：即这些带有下伸部的字母，可以见[这里](https://www.supremo.tv/typeterms/)）。这些度量值精确定义了摆放字形所需的每个字形距离基准线的偏移量，每个字形的大小，以及需要预留多少空间来渲染下一个字形。下面这个表列出了我们需要的所有属性。

| 属性|获取方式|含义 |
| ---|---|--- |
| **width**   | `face->glyph->bitmap.width` | 位图宽度（像素） |
| **height**  | `face->glyph->bitmap.rows`  | 位图高度（像素） |
| **bearingX** | `face->glyph->bitmap_left` | 水平距离，即从笔尖原点到位图左边缘的有符号距离（像素） |
| **bearingY** | `face->glyph->bitmap_top` | 垂直距离，即从基准线到位图上边缘的有符号距离，向上为正（像素） |
| **advance** | `face->glyph->advance.x`  | 水平前进量，即原点到下一个字形原点的水平距离（单位：1/64像素） |

表中的 `face` 对应程序里的 `ft.face`。试着把笔尖放在纸上，画完一个字，再把笔尖向右挪。`width` 告诉你这一次画了多宽，`advance.x` 告诉你下一次从哪里起笔。空格正好能说明两者的区别。它没有可见笔画，在本例的 48 像素字号下，笔尖却会向右移动 $768/64=12$ 个像素。

在需要渲染字符时，我们可以加载一个字形，获取它的度量值，并生成一个纹理，但每一帧都这样做会非常没有效率。我们应将这些生成的数据储存在程序的某一个地方，在需要渲染字符的时候再去调用。我们会定义一个非常方便的结构体，并将这些结构体存储在一个`map`中。

```cpp
struct character {
    GLuint texture{};
    glm::ivec2 size{};
    glm::ivec2 bearing{};
    FT_Pos advance{};  // 26.6 定点数，单位是 1/64 像素
    glm::vec4 uv{};    // 左、上、右、下
};
using character_map = std::map<unsigned char, character>;
```

对于这个教程来说，本着让一切简单的目的，我们只遍历ASCII字符集的128个码位。我们跳过控制字符，保留空格的前进量。对每一个有可见位图的字符，我们生成一个纹理并保存相关数据至`character`结构体中，之后再添加至`gpu.characters`这个映射表中。这样子，渲染一个字符所需的所有数据就都被储存下来备用了。

```cpp
    const unpack_scope unpack;
    std::vector<unsigned char> atlas(atlas_width * atlas_height, 0U);
    for (unsigned char code{0U}; code < 128U; ++code) {
        if (code < 32U || code == 127U)
            continue;
        if (FT_Get_Char_Index(ft.face, code) == 0U ||
            FT_Load_Char(ft.face, code, FT_LOAD_RENDER) != 0) {
            throw std::runtime_error{"Cannot load ASCII " + std::to_string(code)};
        }
        cache_glyph(gpu.characters[code], code, ft.face->glyph, atlas);
    }
    upload(gpu.atlas, atlas_width, atlas_height, atlas.data());
    glBindTexture(GL_TEXTURE_2D, 0U);
```

在 `cache_glyph` 中，我们先把字形槽里的度量值存下来，再逐行复制位图。同一份数据一份用于第 2、3 页的单个字形纹理，另一份放进第 1 页的图集。图集宽 1024、高 384，每格 64 × 64 像素。把字形左右边界除以图集宽度，上下边界除以图集高度，就得到了纹理坐标。

```cpp
/** @brief 把可打印 ASCII 排成 16 列，每格边缘至少留一个透明 texel。 */
constexpr int cell_size{64};
constexpr int atlas_width{16 * cell_size};
constexpr int atlas_height{6 * cell_size};

/** @brief 复制字形槽内容，下一次 FT_Load_Char 会覆盖该槽。 */
void cache_glyph(character& ch, unsigned char code, FT_GlyphSlot slot,
                 std::vector<unsigned char>& atlas) {
    const FT_Bitmap& bitmap{slot->bitmap};
    ch.bearing = {slot->bitmap_left, slot->bitmap_top};
    ch.advance = slot->advance.x;
    if (bitmap.width == 0U || bitmap.rows == 0U)
        return;  // 空格只推进笔尖
    if (!bitmap.buffer || bitmap.pixel_mode != FT_PIXEL_MODE_GRAY || bitmap.num_grays != 256U ||
        bitmap.width > cell_size - 2U || bitmap.rows > cell_size - 2U ||
        bitmap.pitch < static_cast<int>(bitmap.width)) {
        throw std::runtime_error{"Expected a top-down grayscale glyph that fits the atlas"};
    }
    const int width{static_cast<int>(bitmap.width)};
    const int height{static_cast<int>(bitmap.rows)};
    ch.size = {width, height};
    const int x{(code - 32) % 16 * cell_size + (cell_size - width) / 2};
    const int y{(code - 32) / 16 * cell_size + (cell_size - height) / 2};
    std::vector<unsigned char> pixels(static_cast<std::size_t>(width * height));
    for (int row{0}; row < height; ++row) {
        // FreeType: pitch 含行末填充，上传前把每行有效字节紧密排好。
        const auto* src{bitmap.buffer + static_cast<std::ptrdiff_t>(row) * bitmap.pitch};
        std::copy_n(src, width, pixels.data() + row * width);
        std::copy_n(src, width, atlas.data() + (y + row) * atlas_width + x);
    }
    ch.uv = {static_cast<float>(x) / atlas_width, static_cast<float>(y) / atlas_height,
             static_cast<float>(x + width) / atlas_width,
             static_cast<float>(y + height) / atlas_height};
    upload(ch.texture, width, height, pixels.data());
}
```

下面的 `upload` 生成纹理并设置它的选项。`GL_CLAMP_TO_EDGE` 防止采样越过整张纹理的边界时绕回另一端。缩小和放大都用线性过滤，缩小时不要求额外的多级渐远纹理。

```cpp
void upload(GLuint& texture, int width, int height, const unsigned char* pixels) {
    // OpenGL: 分配名称并绑定为二维纹理。
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    // OpenGL: 输入的单字节红色通道存入 R8，行对齐由调用方设置。
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, width, height, 0, GL_RED, GL_UNSIGNED_BYTE, pixels);
    // OpenGL: 边缘不重复，缩小时只用第 0 级。
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    // OpenGL: 上传出错时停止构建缓存，避免把不完整纹理交给绘制阶段。
    if (glGetError() != GL_NO_ERROR || !texture) {
        throw std::runtime_error{"Cannot upload glyph coverage"};
    }
}
```

在这个for循环中我们遍历了ASCII集中的全部128个字符，并获取可打印字符对应的字形。对每一个非空字形，我们生成了一个纹理，设置了它的选项，并储存了它的度量值。有趣的是我们这里将纹理的`internalFormat`和`format`分别设置为`GL_R8`和`GL_RED`。通过字形生成的位图是一个8位灰度图，它的每一个颜色都由一个字节来表示。因此我们需要将位图缓冲的每一字节都作为纹理的颜色值。这是通过创建一个特殊的纹理实现的，每个传入的字节都对应一个纹素的红色分量。使用普通采样器读取 `GL_R8` 时，0 到 255 的值会映射到 0 到 1。如果我们使用一个字节来表示纹理的颜色，我们需要注意OpenGL的一个默认设置：

```cpp
struct unpack_scope {
    GLint previous{};
    unpack_scope() {
        // OpenGL: 保存调用前的解包状态，不能假定调用方一定使用默认值。
        glGetIntegerv(GL_UNPACK_ALIGNMENT, &previous);
        // OpenGL: 下一行从紧挨上一行的字节开始。
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    }
    ~unpack_scope() {
        glPixelStorei(GL_UNPACK_ALIGNMENT, previous);
    }
};
```

OpenGL 默认以 4 字节对齐来确定读取下一行数据的位置。通常这并不会出现什么问题，因为大部分纹理的宽度为 4 的倍数或每像素使用 4 个字节，但是现在我们每个像素只用了一个字节，位图可以是任意宽度。以本例的 `X` 为例，一行紧密排列的 31 个像素占 31 字节。默认设置会从偏移 32 字节处读第二行，逐行错位，还可能读到缓冲区之外。将 `GL_UNPACK_ALIGNMENT` 设为 1，下一行就从偏移 31 开始。上传结束后恢复先前的设置。

> **进阶（行距与解包）：** **先看源位图的行距，再决定如何上传。** [`FT_Bitmap::pitch`](https://freetype.org/freetype2/docs/reference/ft2-basic_types.html#ft_bitmap) 包含行尾填充，符号还表示行的方向。本例检查灰度模式和正行距，逐行取出有效字节，遇到不支持的布局会报错。仅修改 OpenGL 的行对齐，既不会替你去掉源数据中的填充，也不会把倒序的行翻过来。

当你处理完字形后不要忘记清理FreeType的资源。

```cpp
    ~font() {
        if (face)
            FT_Done_Face(face);
        if (library)
            FT_Done_FreeType(library);
    }
```

这是 `font` 的析构函数。离开 `load_font` 时，先释放字体面，再释放库。缓存里只留下已经复制的度量值、纹理坐标和 OpenGL 纹理句柄。下一次加载字形就可能覆盖原来的[字形槽](https://freetype.org/freetype2/docs/reference/ft2-glyph_retrieval.html#ft_glyphslotrec)，所以不能在映射表里只存指向它的指针。

### 着色器

我们将使用下面的顶点着色器来渲染字形：

```glsl
#version 330 core
layout (location = 0) in vec4 a_vertex;
out vec2 tex_coord;
uniform mat4 projection;

void main() {
    gl_Position = projection * vec4(a_vertex.xy, 0.0, 1.0);
    tex_coord = a_vertex.zw;
}
```

我们将位置和纹理坐标的数据合起来存在一个`vec4`中。这个顶点着色器将位置坐标与一个投影矩阵相乘，并将纹理坐标传递给片段着色器：

```glsl
#version 330 core
in vec2 tex_coord;
out vec4 frag_color;
uniform sampler2D text;
uniform vec3 text_color;

void main() {
    float coverage = texture(text, tex_coord).r;
    frag_color = vec4(text_color, coverage);
}
```

片段着色器有两个uniform变量：一个是指向字形纹理所在纹理单元的采样器，另一个是颜色uniform，它可以用来调整文本的最终颜色。我们首先从位图纹理中采样颜色值，由于纹理数据中仅存储着红色分量，我们就采样纹理的**r**分量来作为取样的alpha值。字形外部的覆盖率为0，笔画完全覆盖的地方为1，边缘还有介于两者之间的值。把白色的RGB分量与颜色uniform相乘就得到了文本颜色，所以这里直接用`text_color`作为RGB分量。

当然我们需要启用[混合](../04_advanced_opengl/03_blending.md)才能让这一切行之有效：

```cpp
    // OpenGL: 用片段的覆盖率在文字和现有背景之间插值。
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
```

> **常见误解：** 输出的 alpha 为 0，片段就会被丢弃吗？这里没有 `discard`。开启上述混合时，写入的 RGB 是 $C_{文字}\,\alpha+C_{背景}(1-\alpha)$。关闭混合以后，即使纹理里读到的覆盖率是 0，片段着色器输出的 RGB 也会写进颜色缓冲。第 3 页按 B 就能看到区别。

对于投影矩阵，我们将使用一个正射投影矩阵(Orthographic Projection Matrix)。对于文本渲染我们（通常）都不需要透视，使用正射投影同样允许我们在屏幕坐标系中设定所有的顶点坐标。我们使用如下方式配置：

```cpp
    // GLM/OpenGL: 左下角为原点，画布上一个单位在初始视口中对应一个像素。
    const glm::mat4 projection{glm::ortho(0.0F, 800.0F, 0.0F, 600.0F)};
    glUniformMatrix4fv(location(gpu.program, "projection"), 1, GL_FALSE,
                       glm::value_ptr(projection));
    // OpenGL: 采样器保存纹理单元编号，实际纹理随绘制切换。
    glActiveTexture(GL_TEXTURE0);
    glUniform1i(location(gpu.program, "text"), 0);
```

我们设置投影矩阵的底部参数为`0.0F`，并将顶部参数设置为初始窗口的高度。这样做的结果是我们指定了y坐标的范围为画布底部(0.0)至画布顶部(600.0)。这意味着现在点(0.0, 0.0)对应左下角（译注：而不再是窗口正中间）。

初始化时用 `glUseProgram` 选中程序，再设置投影矩阵和采样器。窗口缩放时保持 [`glm::ortho`](https://github.com/g-truc/glm/blob/1.0.1/glm/ext/matrix_clip_space.inl) 的范围不变，按实际帧缓冲尺寸居中放置 4∶3 视口。这样圆形的笔画不会随窗口变成椭圆。

最后要做的事是创建一个VBO和VAO用来渲染四边形。现在我们在初始化VBO时分配足够的内存，这样我们可以在渲染字符的时候再来更新VBO的内存。

```cpp
/** @brief 两个三角形，每个顶点打包位置和纹理坐标。 */
using quad = std::array<float, 6 * 4>;
```

```cpp
    // OpenGL: VAO 记录属性格式和提供数据的缓冲。
    glGenVertexArrays(1, &gpu.vao);
    glBindVertexArray(gpu.vao);
    // OpenGL: 预留一个四边形的动态存储，首次绘制时再填入数据。
    glGenBuffers(1, &gpu.vbo);
    glBindBuffer(GL_ARRAY_BUFFER, gpu.vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quad), nullptr, GL_DYNAMIC_DRAW);
    // OpenGL: 位置与纹理坐标连续存放，属性 0 一次读取四个 float。
    glEnableVertexAttribArray(0U);
    glVertexAttribPointer(0U, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), nullptr);
```

每个2D四边形需要6个顶点，每个顶点又是由一个含4个float的向量（译注：一个二维顶点坐标和一个二维纹理坐标）组成，因此我们将VBO的内存分配为`6 * 4`个float的大小。由于我们会在绘制字符时经常更新VBO的内存，所以我们将缓冲区的使用提示设置为`GL_DYNAMIC_DRAW`。

### 渲染一行文本

要渲染一个字符，我们从之前创建的`gpu.characters`映射表中取出对应的`character`结构体，并根据字符的度量值来计算四边形的维度。根据四边形的维度我们就能动态计算出6个描述四边形的顶点，并使用`glBufferSubData`函数更新VBO所管理内存的内容。

先把绘制一个四边形的步骤单独放在 `draw_quad` 里。位图的第一行是字形顶部，上传后对应较小的纹理坐标 `v`。因此上边两个顶点用 `uv.y`，下边两个顶点用 `uv.w`。如果把它们对调，字母就会倒过来。

```cpp
/** @brief 纹理第一行是位图顶部，因而上边两个顶点使用较小的 v。 */
void draw_quad(float x, float y, float w, float h, glm::vec4 uv) {
    const quad vertices{
        x, y + h, uv.x, uv.y, x,     y, uv.x, uv.w, x + w, y,     uv.z, uv.w,
        x, y + h, uv.x, uv.y, x + w, y, uv.z, uv.w, x + w, y + h, uv.z, uv.y,
    };
    // OpenGL: 更新已绑定的 VBO，沿用初始化时指定的布局。
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices.data());
    // OpenGL: 两个三角形共用当前纹理和颜色。
    glDrawArrays(GL_TRIANGLES, 0, 6);
}
```

我们创建一个叫做`render_text`的函数渲染一个字符串：

```cpp
enum class layout_mode { baseline, bottom, atlas };

/** @brief 从笔尖 (x, y) 开始排版。底边对齐仅用于演示错误效果。
 *  @pre 当前程序、VAO、VBO 和纹理单元由 setup 绑定，输入为可打印 ASCII。
 */
void render_text(const renderer& gpu, std::string_view text, float x, float y, float scale,
                 glm::vec3 color, layout_mode mode = layout_mode::baseline) {
    // OpenGL: 颜色属于整行文本，逐字形只需改变位置和采样区域。
    glUniform3fv(gpu.color_location, 1, glm::value_ptr(color));
    if (mode == layout_mode::atlas)
        glBindTexture(GL_TEXTURE_2D, gpu.atlas);
    for (const unsigned char code : text) {
        const character& ch{gpu.characters.at(code)};
        if (ch.texture) {
            const float xpos{x + ch.bearing.x * scale};
            const float ypos{y - (ch.size.y - ch.bearing.y) * scale};
            const float w{ch.size.x * scale};
            const float h{ch.size.y * scale};
            if (mode == layout_mode::atlas) {
                draw_quad(xpos, ypos, w, h, ch.uv);
            } else {
                glBindTexture(GL_TEXTURE_2D, ch.texture);
                draw_quad(xpos, mode == layout_mode::bottom ? y : ypos, w, h,
                          {0.0F, 0.0F, 1.0F, 1.0F});
            }
        }
        // FreeType: 先换算为像素再缩放，空格同样要推进笔尖。
        x += static_cast<float>(ch.advance) / 64.0F * scale;
    }
}
```

我们首先计算出四边形的原点坐标（为`xpos`和`ypos`）和它的大小（为`w`和`h`），并生成6个顶点形成这个2D四边形。注意我们将每个度量值都使用`scale`进行缩放。接下来我们更新了VBO的内容，并渲染了这个四边形。

第 1 页只需在循环外绑定图集，逐字形使用 `ch.uv`。第 2、3 页每次绑定一个字形纹理，使用整张纹理的坐标范围。两条路径都沿用 `setup` 绑定的程序、VAO 和 VBO。最后将 `advance.x` 除以 $2^6=64$ 再乘以缩放倍数，得到笔尖应当移动的距离。原例将前进量右移 6 位，在非负且恰好为整像素时结果相同。这里先转换为浮点数，避免丢掉小数部分。

其中这行代码需要加倍留意：

```cpp
            const float ypos{y - (ch.size.y - ch.bearing.y) * scale};
```

一些字符（如'p'或'q'）需要被渲染到基准线以下，因此字形四边形的底边也应该被摆放在`render_text`的`y`值以下。`ypos`的偏移量可以从字形的度量值中得出：

![红色箭头表示位图底边低于基准线的距离](../img/07/02/glyph_offset.png)

要计算这段距离，即偏移量，我们需要找出字形在基准线之下延展出去的距离。在上图中这段距离用红色箭头标出。从度量值中可以看到，我们可以通过用字形的高度减去`bearingY`来计算这段向量的长度。对于那些正好位于基准线上的字符（如'X'），这个值正好是0.0。而对于那些超出基准线的字符（如'g'或'j'），这个值则是正的。

以窗口第 2 页的 `p` 为例，实测位图高 33 像素，顶部比基准线高 25 像素，下面就要留出 $33-25=8$ 像素。把它放大 2.6 倍后，底边应在 $265-8\times2.6=244.2$。左图把每个字形的底边都放在 265，右图按这个计算结果放置。比较两边的 `X` 和 `p`，就能看出为什么单独写出 `ypos` 时也要保留 `scale`。

![本仓库第 2 页实测，左侧底边对齐，右侧按基准线排版](../img/07/02/lab_baseline.png)

如果你每件事都做对了，那么你现在已经可以使用下面的语句成功渲染字符串了：

```cpp
        render_text(gpu, "This is sample text", 25.0F, 25.0F, 1.0F, {0.5F, 0.8F, 0.2F});
        render_text(gpu, "(C) LearnOpenGL.com", 540.0F, 570.0F, 0.5F, {0.3F, 0.7F, 0.9F});
```

渲染效果看上去像这样：

![开启混合后左下角为绿色示例文本，右上角为蓝色署名](../img/07/02/text_rendering.png)

你可以从[这里](https://github.com/JoeyDeVries/LearnOpenGL/blob/master/src/7.in_practice/2.text_rendering/text_rendering.cpp)获取这个例子的源代码。

为了让你更好理解我们是怎么计算四边形顶点的，我们可以关闭混合来看看真正渲染出来的四边形是什么样子的：

```cpp
        // OpenGL: 禁用混合后，覆盖率为零的片段也直接写入 RGB。
        if (!input.blend)
            glDisable(GL_BLEND);
```

![关闭混合后显出逐字形的彩色四边形](../img/07/02/text_rendering_quads.png)

可以看到，大部分的四边形都位于一条（想象中的）基准线上，而对应'p'或'('字形的四边形则稍微向下偏移了一些。

第 3 页按 B 反复切换，只改变混合状态。两行文字的内容、位置、颜色和缩放倍数都不变。由于本例使用 Lato，各个四边形的宽度和间距与上图略有不同。空格不产生四边形，两种状态下都会在单词之间留下间隔。

## 更进一步

本教程演示了如何使用FreeType库绘制TrueType文本。FreeType可以加载不同大小的字形，也支持多种字符映射。然而，你的应用程序可能并不需要这么强大的功能，而我们还要为每一个可见字形生成并绑定纹理。在这种情况下，位图字体也许是更可取的，因为对所有的字形我们只需要一个纹理。当然，也可以结合这两种方式，用FreeType加载字形，再动态生成包含所需字形的位图字体纹理。这可以为渲染器节省大量纹理切换的开销，并且紧密排列字形还可以减少图集中的空白区域。

第 1 页在初始化时就做了这件事。它减少了纹理切换，每个可见字形仍然要调用一次 `glDrawArrays`。如果还想减少绘制调用，可以把使用同一图集的多个四边形一起写入更大的 VBO，再一起绘制。

> **进阶（从字符到字形）：** **一个字节、一个字符和一个字形并不总是一一对应。** 本例的可打印 ASCII 可以直接逐字节查表。换成 UTF-8 后，要先解码，再考虑文字方向、组合附标和连字等排版规则。实际排版可能把多个字符合成一个字形，也可能给一个字符分配多个字形。此时可以按排版结果中的字形索引加载字形，并使用排版给出的偏移和前进量。

缓存字形位图时的另一个问题是，字形纹理以固定的字号储存，直接对其放大就可能出现锯齿边缘。此外，对字形进行旋转还会使它们看上去变得模糊。这个问题可以通过储存每个像素距最近的字形轮廓的距离，而不是光栅化后的覆盖率，来缓解。这项技术被称为**有符号距离场**(Signed Distance Fields)，Valve在2007年发表过一篇[论文](https://steamcdn-a.akamaihd.net/apps/valve/2007/SIGGRAPH2007_AlphaTestedMagnification.pdf)，讨论了他们通过这项技术来获得非常棒的3D渲染效果。

符号区分轮廓内外。绘制时在距离为零的轮廓附近做平滑过渡，可以从距离恢复边缘的覆盖效果。这里的三页仍直接采样灰度位图，放大第 1 页的字母就能看出固定分辨率的局限。

## 本仓库示例

[`apps/07_in_practice/02_text_rendering/main.cpp`](../../apps/07_in_practice/02_text_rendering/main.cpp) 使用 OpenGL 3.3 Core、GLSL 330 和 FreeType。第一次加入 FreeType 后，已有构建目录也要重新安装依赖。以下命令在仓库根目录运行，其他预设见[构建指南](../build.md)。

```powershell
conan install . -of build/mingw-gcc-debug -pr:h conan/profiles/mingw-gcc -pr:b conan/profiles/mingw-gcc -s build_type=Debug --build=missing
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug --target 07_in_practice__02_text_rendering
.\build\mingw-gcc-debug\apps\07_in_practice\02_text_rendering\07_in_practice__02_text_rendering.exe
```

按空格循环翻页，按 Esc 退出。窗口标题显示当前页和可用按键。

| 页 | 观察方法 |
| --- | --- |
| 1 · [位图字体](../img/07/02/lab_atlas.png) | 对照上方图集和下方放大的 `OpenGL`，在图集中找到六个字母 |
| 2 · [字形度量](../img/07/02/lab_baseline.png) | 比较左右两侧 `Xgpq` 的底边和下伸部 |
| 3 · [开启混合](../img/07/02/lab_blend.png) | 按 B 查看[关闭混合的结果](../img/07/02/lab_quads.png)，再按一次恢复。重新进入这一页时默认开启混合 |

## 本章整体回顾

画一个字，先用度量值从基准线找到四边形，再用灰度位图决定每个片段的覆盖率。画一行字，还要在画完每个字形后移动笔尖，遇到空格也不能停下来。如果文字上下跳动，先核对基准线和缩放倍数。如果看到一排实心矩形，就检查采样的通道和混合状态。

下一节：[二维游戏 · Breakout](03_breakout.md)。
