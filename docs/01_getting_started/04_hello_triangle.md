# 你好，三角形

| 项目 | 内容 |
| --- | --- |
| 原文 | [Hello Triangle](https://learnopengl.com/Getting-started/Hello-Triangle) |
| 作者 | JoeyDeVries |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/01%20Getting%20started/04%20Hello%20Triangle/) |
| 本仓库示例 | [`02_hello_triangle/main.cpp`](../../apps/01_getting_started/02_hello_triangle/main.cpp) |
| 翻译 | [Django](http://bullteacher.com/), Krasjet, Geequlim |
| 校对 | Kang Lin <kl222@126.com>, [AoZhang](https://github.com/SuperAoao) |

> **译注：**
>
> 在学习本节之前，建议先把下面三个单词记下来：
>
> - 顶点数组对象：Vertex Array Object，**VAO**
> - 顶点缓冲对象：Vertex Buffer Object，**VBO**
> - 元素缓冲对象：Element Buffer Object，**EBO**，又称索引缓冲对象（Index Buffer Object，IBO）
>
> 原文在指代这三个对象时，可能使用中文全称，也可能直接使用英文缩写，两者指的是同一个东西。中文全称之间没有英文那样的分词间隔，阅读时请留意。

**一句话核心：** 本节我们要把第一个三角形画到屏幕上，再用两个三角形画出一个矩形。为此我们需要理解 OpenGL 图形渲染管线的完整流程，并亲手配置顶点缓冲对象（VBO）、顶点数组对象（VAO）和着色器程序（Shader Program）这三样最基础的东西。

我们常常用 3D 坐标描述场景，但屏幕和窗口中的图像是 2D 的。要把场景画出来，就要把这些坐标转换成适合屏幕的像素。3D 坐标转为 2D 坐标的处理过程由 OpenGL 的**图形渲染管线**（Graphics Pipeline）管理。图形渲染管线可以被划分为两个主要部分：第一部分把你的 3D 坐标转换为 2D 坐标，第二部分是把 2D 坐标转变为实际的有颜色的像素。本教程会简单讨论图形渲染管线，以及如何利用它创建一些漂亮的像素。

> **重要：**
>
> 2D 坐标精确表示一个点在平面中的位置。窗口图像由有限个像素构成，多个不同的连续坐标可能落在同一个像素范围内。图元覆盖哪些采样位置，要等到光栅化时才能确定。

## 图形渲染管线

**一句话核心：** 图形渲染管线把顶点数据变成帧缓冲中的结果。本节用顶点和片段着色器处理数据，裁剪、光栅化等阶段由 OpenGL 定义。

图形渲染管线接受一组 3D 坐标，然后把它们转变为你屏幕上的有色 2D 像素输出。管线可以划分为几个阶段，各个阶段各有分工，前一个阶段的输出通常就是下一阶段的输入。GPU 可以在同一阶段并行处理许多顶点或片段。在顶点处理、片段处理等可编程阶段，GPU 运行的小程序叫做**着色器**（Shader）。裁剪与光栅化等固定功能阶段按 OpenGL 规定的规则和当前状态执行。[OpenGL 3.3 Core 第 2–4 章](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)

图形渲染管线中的一些阶段可以由开发者编写着色器，从而更细致地控制这些阶段。OpenGL 着色器用**OpenGL 着色器语言**（OpenGL Shading Language，**GLSL**）写成，我们会在下一节花更多时间研究它。

下面，你会看到一个图形渲染管线的每个阶段的抽象展示。要注意蓝色部分代表的是我们可以注入自定义的着色器的部分。

![](../img/01/04/pipeline.png)

> **职责边界：** 这张图很容易让人误以为「整个管线都是 OpenGL 负责的」，实际上各方分工不同：
>
> - **OpenGL 规范**规定管线有哪些阶段、每个阶段何时执行、输入输出是什么；
> - **显卡驱动**把规范翻译成 GPU 上的真实硬件指令，并编译我们写的 GLSL 着色器；
> - **应用程序（我们）** 负责提供顶点数据、编写顶点/片段着色器、调用绘制命令；
> - **GLFW** 为示例创建窗口和上下文，分发输入事件，并提供交换前后缓冲的接口。本例省略可选的几何着色器。

如你所见，图形渲染管线包含很多部分，每个部分都将在转换顶点数据到最终像素这一过程中处理各自特定的阶段。我们会概括性地解释一下渲染管线的每个部分，让你对图形渲染管线的工作方式有个大概了解。

> **补充（管线全景）**　下面用一张全景图把这节内容先立起来，后面的小节会逐个拆解：

```mermaid
flowchart LR
    A["应用程序（CPU）"] --> B["顶点数据"]
    B --> C["顶点着色器"]
    C --> E["图元装配"]
    E --> H0["裁剪、透视除法、视口变换"]
    H0 --> F["光栅化"]
    F --> G["片段着色器"]
    G --> H["逐片段测试与混合"]
    H --> I["屏幕像素"]
```

首先，我们以数组的形式传递 3 个 3D 坐标作为图形渲染管线的输入，用来表示一个三角形。这个数组叫做**顶点数据**（Vertex Data）。顶点数据是一系列顶点的集合。一个**顶点**（Vertex）可以有位置、颜色等数据，这些数据用**顶点属性**（Vertex Attribute）表示。简单起见，本节实际输入的属性只有 3D 位置，下一节会加入颜色。

> **译注 1：** 位置描述一个点在某个坐标空间中的坐标。空间可以由三条轴描述，也可以是二维平面或只有一条轴的直线。

> **重要：**
>
> 为了让 OpenGL 知道怎样把顶点组合起来，绘制命令会指定**图元模式**（Primitive Mode）。是把每个顶点当作一个点，三个一组组成三角形，还是将相邻顶点连成一条折线？分别可以用 `GL_POINTS`、`GL_TRIANGLES`、`GL_LINE_STRIP`。组装得到的点、线段或三角形就是**图元**（Primitive）。

图形渲染管线的第一个可编程着色阶段是**顶点着色器**（Vertex Shader），它把一个单独的顶点作为输入。顶点着色器的主要目的有两个。一个是把顶点的位置变换到裁剪空间，用四个分量表示齐次裁剪坐标。另一个是允许我们对顶点属性进行一些基本处理。

顶点着色器处理后的顶点先装配成图元。使用**几何着色器**（Geometry Shader）时，这些图元会传给它。它可以发出新的顶点，生成零个、一个或多个图元。图中的例子从输入形状生成了第二个三角形。本节程序不使用这个可选阶段。

**图元装配**（Primitive Assembly）把顶点按图元模式组合起来。例如 `GL_POINTS` 每个点使用一个顶点，`GL_TRIANGLES` 每三个顶点组成一个三角形。使用几何着色器时，输入先完成图元装配，着色器发出的顶点再按其声明的输出类型装配。

图元在**裁剪**（Clipping）时切除超出裁剪体积的部分。随后经过透视除法与视口变换，**光栅化**（Rasterization）根据图元在窗口中的覆盖范围生成供片段着色器处理的**片段**（Fragment）。

> **重要：**
>
> 一个片段携带窗口位置、深度以及光栅化生成的插值数据等。它是更新帧缓冲的候选，测试通过后才可能影响对应像素。

在本例里，**片段着色器**的主要目的是计算片段的颜色。通常，片段着色器会使用 3D 场景的数据（比如光照、阴影、光的颜色等等），这些数据可以用来计算片段的颜色。

片段着色器输出后，启用的**模板测试**和**深度测试**可以决定是否保留片段。随后，启用**混合**（Blending）时，OpenGL 按配置将片段输出颜色与帧缓冲里已有的颜色组合。某些混合公式会把 alpha 用作权重。所以，即使片段着色器输出相同的颜色，多个三角形重叠时最终结果也可能不同。OpenGL 3.3 核心配置已移除固定功能 alpha 测试，可在片段着色器里按条件 `discard`。[OpenGL 3.3 Core 第 3、4 章及附录 E](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)

可以看到，图形渲染管线非常复杂，它包含很多可配置的部分。然而，对于大多数场合，我们只需要配置顶点和片段着色器就行了。几何着色器是可选的，这一节绘制三角形时不需要它。

> **常见误解：** 有人以为「现代 OpenGL 自带默认着色器，不写也能画」。实际上在现代 OpenGL 中，我们**必须**定义至少一个顶点着色器和一个片段着色器（GPU 中没有默认的顶点/片段着色器）。这也是为什么刚学现代 OpenGL 时感觉很难——在你能够渲染出自己的第一个三角形之前，已经需要了解一大堆知识了。本节结束时你渲染出三角形的时候，也会了解到非常多的图形编程知识。

## 顶点输入

**一句话核心：** 顶点数据先以 `float` 数组的形式存在 CPU 侧，再批量上传到顶点缓冲对象（VBO），绘制时从这个缓冲读取顶点属性。

开始绘制图形之前，我们需要先给 OpenGL 输入一些顶点数据。本节为每个顶点指定 X、Y、Z 三个位置分量。**标准化设备坐标**（Normalized Device Coordinates，NDC）在三个轴上的可见范围是 $[-1,1]$。本例把输入位置直接写成 `gl_Position = vec4(a_pos, 1.0)`，所以透视除法以后，保留下来的原顶点的前三个分量数值不变。

我们要画一个三角形，所以只需给出三个顶点的位置。虽然要画的是一个平面三角形，这个示例仍给每个顶点提供三维坐标。把三个顶点的 Z 都设为 0.0，绘制时它们便处于同一深度。

> **译注 2：** 深度可以先用 Z 来理解。一般情况下，用于测试的是投影和视口变换得到的窗口深度。启用深度测试后，被前面图元遮挡的片段可能因为深度比较失败而被丢弃。

> **重要：标准化设备坐标（NDC）。**
>
> 顶点着色器给出裁剪坐标。对保留下来的顶点做透视除法以后，才得到 NDC。顶点越界时，整个图元仍可能跨过边界，裁剪后保留其中一部分。下图是我们定义的三角形（忽略 Z 轴）。
>
> ![NDC](../img/01/04/ndc.png "NDC")
>
> NDC 的 Y 轴正方向向上，$(0,0)$ 在空间中心。视口变换使用 `glViewport` 指定的矩形，把保留的图元从 NDC 映射到窗口坐标。
>
> 下一步的光栅化根据窗口坐标和图元覆盖范围产生片段。[OpenGL 3.3 Core §2.13、§2.19 和第 3 章](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)

定义好顶点数据以后，我们要把它作为输入交给顶点着色器。先在缓冲对象中为这些数据分配存储，再告诉 OpenGL 怎样把其中的字节解释成顶点属性。绘制命令指定使用哪些顶点，顶点着色器据此接收位置等属性。

我们通过**顶点缓冲对象**（Vertex Buffer Object，VBO）管理这块存储。它可以一次接收一整批顶点数据，之后多次绘制还能复用这批数据。这样就避免了逐顶点提交的额外开销。缓冲实际放在什么位置由 OpenGL 实现决定，规范没有要求必须放在独立显存里。[OpenGL 3.3 Core §2.9](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)

### 本仓库示例中的 VBO 创建

顶点缓冲对象是本篇用来存储顶点数据的第一个 OpenGL 对象，沿用 [OpenGL](01_opengl.md) 一节介绍的对象绑定方式。和其他 OpenGL 对象一样，这个缓冲有一个独一无二的 ID，用 `glGenBuffers` 函数生成，再用 `glBindBuffer` 绑定到目标上，之后所有针对该目标的缓冲调用都会作用于当前绑定的缓冲。仓库示例 `apps/01_getting_started/02_hello_triangle/main.cpp` 中的做法如下（注意本仓库采用 C++23 风格：`snake_case` 命名、花括号初始化、`F`/`U` 字面量后缀、`nullptr` 代替 `NULL`）：

```c++
    constexpr std::array<float, 9> vertices{
        -0.5F, -0.5F, 0.0F, 0.5F, -0.5F, 0.0F, 0.0F, 0.5F, 0.0F,
    };
```

程序启动后首先显示三角形。`create_mesh` 接收位置数组的视图并将其复制进 VBO。切换到矩形时会使用另一个 VAO 和 VBO。

```c++
    // OpenGL: 向当前绑定的 VBO 上传这一个图形的位置。
    glGenBuffers(1, &geometry.vbo);
    glBindBuffer(GL_ARRAY_BUFFER, geometry.vbo);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(positions.size_bytes()), positions.data(),
                 GL_STATIC_DRAW);
```

这里的 `glBufferData` 是专门用来把用户定义的数据复制到当前绑定缓冲的函数：

- 第一个参数是目标缓冲的类型：顶点缓冲对象当前绑定到 `GL_ARRAY_BUFFER` 目标上。
- 第二个参数指定传输数据的大小（以字节为单位）；`positions.size_bytes()` 给出浮点分量个数乘以 `sizeof(float)` 的总字节数。
- 第三个参数是实际数据：`positions.data()` 取得传入数组的首元素指针。
- 第四个参数指定我们希望显卡如何管理给定的数据，有三种形式：

| 使用类型 | 含义 |
| --- | --- |
| `GL_STREAM_DRAW` | 每次数据存储只写入一次，使用少数几次 |
| `GL_STATIC_DRAW` | 数据只设置一次，之后使用很多次 |
| `GL_DYNAMIC_DRAW` | 数据会被反复修改，使用很多次 |

> **订正：** `GL_STREAM_DRAW` 描述的是每份存储写入一次、使用少数几次的场景。一个应用可以每帧产生新的一份数据供少量绘制使用。这与在同一份存储上反复更新并多次绘制的 `GL_DYNAMIC_DRAW` 用法不同。[OpenGL 3.3 Core §2.9](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)

三角形的位置数据不会改变，每次渲染调用时都保持原样，所以它的使用类型最好是 `GL_STATIC_DRAW`。如果某个缓冲中的数据将被频繁修改，则使用 `GL_DYNAMIC_DRAW`，这样会提示显卡把数据放在适合高速写入的内存区域（注意：这些只是给驱动的性能提示，驱动不保证一定照做）。

> **进阶（缓冲使用提示与重新分配）：** **`GL_STATIC_DRAW` 和 `GL_DYNAMIC_DRAW` 告诉驱动数据预期怎样使用。** 本例只上传一次，所以用 `GL_STATIC_DRAW`。如果数据会反复更新并多次用于绘制，可用 `GL_DYNAMIC_DRAW`。这些提示不限制更新操作，实现自行决定如何管理存储。`glBufferData` 会替换数据存储，只想更新其中一段时可以用 `glBufferSubData`。

现在我们已经把顶点数据储存在 VBO 这个顶点缓冲对象中。下面我们会创建一个顶点着色器和片段着色器来真正处理这些数据。

## 顶点着色器

**一句话核心：** 顶点着色器是管线的第一个可编程阶段，逐顶点执行：读入一个顶点的属性（这里是位置 `a_pos`），输出该顶点变换后的位置 `gl_Position`。

顶点着色器是几个可编程着色器中的一个。如果打算做渲染的话，现代 OpenGL 要求我们至少设置一个顶点着色器和一个片段着色器。我们需要做的第一件事是用 GLSL 编写顶点着色器，然后编译它，这样我们才能在程序中使用它。

仓库示例把两个着色器的源码用 C++ 原始字符串字面量内嵌在 `main.cpp` 顶部的匿名命名空间中，顶点着色器如下（GLSL 属性前缀 `a_` 是仓库约定）：

```c++
constexpr const char* vertex_shader_source{R"glsl(
#version 330 core
layout (location = 0) in vec3 a_pos;

void main()
{
    gl_Position = vec4(a_pos, 1.0);
}
)glsl"};
```

可以看到，GLSL 看起来很像 C 语言。本例的着色器从版本声明开始。`#version 330 core` 选择 OpenGL 3.3 对应的 GLSL 3.30 核心配置，类似地，GLSL 4.20 对应 OpenGL 4.2。若省略 `#version`，按 GLSL 1.10 解释。[GLSL 3.30 §3.3](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)

接下来用 `in` 关键字声明顶点着色器的输入顶点属性。现在只关心位置数据，所以只需要一个顶点属性。GLSL 用 `float` 表示单个浮点数，用 `vec2`、`vec3` 和 `vec4` 表示两个到四个浮点分量。每个顶点有三个坐标分量，所以用 `vec3` 声明 `a_pos`，并用 `layout (location = 0)` 设定位置编号。后面配置 VAO 时会用到这个编号。

> **重要：**
>
> **向量（Vector）**
>
> 图形编程中我们经常使用向量这个数学概念，因为它简明地表达了任意空间中的位置和方向，并且有非常有用的数学属性。GLSL 向量最多有 4 个分量，可以用来表示位置、方向或颜色等数据。对于四分量向量，可以通过 `vec.x`、`vec.y`、`vec.z` 和 `vec.w` 获取。对于本例的齐次位置，前三个分量是空间坐标，`w` 是参与齐次裁剪和透视除法的分量。后面的「坐标系统」会详细讨论。

为了设置顶点着色器的输出，我们必须把位置数据赋值给预定义的 `gl_Position` 变量，它在幕后是 `vec4` 类型。在 `main` 函数最后，`gl_Position` 被设置的值会成为该顶点着色器的输出。由于输入是 3 分量的向量，必须把它转换为 4 分量：把 `vec3` 数据作为 `vec4` 构造器的参数，同时把 `w` 分量设置为 `1.0`（关于 `w` 分量和透视除法，后面的教程会详细讨论）。

这个顶点着色器可能是我们能想到的最简单的顶点着色器了，因为我们对输入数据什么都没处理就把它传到了着色器的输出。在真实的程序里输入数据通常都不是标准化设备坐标，所以我们首先必须把它们转换至 OpenGL 的可视区域内——这正是后面「变换」与「坐标系」两节要解决的事情。

## 编译着色器

**一句话核心：** `compile_shader` 把「创建 → 传源码 → 编译 → 查错」四步封装成一次调用。驱动在运行时处理 GLSL 源码。

为了让 OpenGL 能够使用着色器，我们必须在运行时动态编译它的源码。编译的第一步是创建着色器对象，注意还是用 ID 来引用：用 `glCreateShader` 创建，把着色器类型（`GL_VERTEX_SHADER` 或 `GL_FRAGMENT_SHADER`）作为参数传入；然后用 `glShaderSource` 把源码字符串附加到着色器对象上；最后用 `glCompileShader` 编译它。

在 `glShaderSource` 的四个参数中，第一个是着色器对象名，第二个是字符串数量，本例为 1，第三个指向源码字符串指针的数组。这里用 `&source` 传入一个指针。第四个参数允许给出各字符串的长度，传 `nullptr` 时按空字符确定字符串结尾。

> **重要：** `glCompileShader` 可能失败，要单独查询编译状态。仓库示例在 `compile_shader` 内读取日志、输出诊断并清理失败对象。

```c++
GLuint compile_shader(GLenum shader_type, const char* source) {
    // OpenGL: glCreateShader 只创建一个“着色器对象”句柄，还没有源码和机器码。
    const GLuint shader{glCreateShader(shader_type)};

    // OpenGL: glShaderSource 把 CPU 侧字符串交给驱动；真正编译发生在 glCompileShader。
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint success{GL_FALSE};
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (success == GL_TRUE) {
        return shader;
    }

    std::array<char, 1024> info_log{};
    glGetShaderInfoLog(shader, static_cast<GLsizei>(info_log.size()), nullptr, info_log.data());
    std::cerr << "Failed to compile shader:\n" << info_log.data() << '\n';
    glDeleteShader(shader);
    return 0U;
}
```

> **分层解释：** `glCompileShader` 是驱动处理 GLSL 源码的入口。OpenGL 规范定义编译、链接和状态查询的行为，中间表示及机器指令的生成时机由实现决定。因此同一段 GLSL 在不同驱动上的日志可能不同。

`glGetShaderiv(shader, GL_COMPILE_STATUS, &success)` 查询编译状态：如果 `success` 不是 `GL_TRUE`，就用 `glGetShaderInfoLog` 取回错误消息（存放在栈上的 `std::array<char, 1024> info_log` 中），打印后 `glDeleteShader` 清理对象并返回 `0U`；调用方据此提前退出，避免带着坏着色器继续运行。

## 片段着色器

**一句话核心：** 片段着色器计算片段的输出值，本节只输出一个固定颜色。写入帧缓冲之前，还要经过启用的测试和混合。

片段着色器是这个例子要创建的第二个着色器，它计算片段颜色。为了让事情更简单，我们让它始终输出一种橙红色。

> **重要：** RGBA 由红、绿、蓝和 alpha 四个分量组成。本例用 $[0,1]$ 表示各分量，例如红和绿都为 1、蓝为 0，便得到黄色。如果 RGB 每个分量存 8 位，就可以组合出约 1678 万种颜色。alpha 可以由混合公式用作权重。

仓库示例的片段着色器源码也内嵌在匿名命名空间中。

```c++
constexpr const char* fragment_shader_source{R"glsl(
#version 330 core
out vec4 frag_color;

void main()
{
    frag_color = vec4(1.0, 0.45, 0.20, 1.0);
}
)glsl"};
```

片段着色器只需要一个输出变量，这个变量是一个 4 分量向量，表示最终的输出颜色，我们应该自己计算出来。声明输出变量使用 `out` 关键字，这里命名为 `frag_color`。下面把一个 alpha 值为 1.0（1.0 代表完全不透明）的橙红色 `vec4` 赋值给颜色输出。

编译片段着色器的过程与顶点着色器类似，只不过使用 `GL_FRAGMENT_SHADER` 常量作为着色器类型，`compile_shader` 辅助函数对两个阶段都适用。

### 着色器程序

**一句话核心：** 单独的着色器对象不能直接使用，必须把顶点着色器和片段着色器**链接**成一个着色器程序（Shader Program），绘制时激活程序，两个阶段才会一起执行。

着色器程序对象是多个着色器合并之后、最终链接完成的版本。如果要使用刚才编译的着色器，我们必须把它们**链接**为一个着色器程序对象，然后在渲染对象的时候激活它。已激活着色器程序的着色器将在我们发送渲染调用的时候被使用。链接器还会检查相邻阶段的接口。在本例的 [GLSL 3.30](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf) 中，片段着色器静态使用的自定义输入需要在顶点着色器中找到名称、类型等相匹配的输出，否则链接失败。顶点着色器可以有下一个阶段用不到的输出。

仓库示例把「编译两个阶段 → 创建程序 → 附加 → 链接 → 标记删除着色器对象 → 检查链接状态」封装成 `create_shader_program`：

```c++
GLuint create_shader_program() {
    const GLuint vertex_shader{compile_shader(GL_VERTEX_SHADER, vertex_shader_source)};
    if (vertex_shader == 0U) {
        return 0U;
    }

    const GLuint fragment_shader{compile_shader(GL_FRAGMENT_SHADER, fragment_shader_source)};
    if (fragment_shader == 0U) {
        glDeleteShader(vertex_shader);
        return 0U;
    }

    // OpenGL: Program 是多个 shader stage 链接后的可执行 GPU 程序。
    const GLuint shader_program{glCreateProgram()};
    glAttachShader(shader_program, vertex_shader);
    glAttachShader(shader_program, fragment_shader);
    glLinkProgram(shader_program);

    glDeleteShader(vertex_shader);
    glDeleteShader(fragment_shader);

    GLint success{GL_FALSE};
    glGetProgramiv(shader_program, GL_LINK_STATUS, &success);
    if (success == GL_TRUE) {
        return shader_program;
    }

    std::array<char, 1024> info_log{};
    glGetProgramInfoLog(shader_program, static_cast<GLsizei>(info_log.size()), nullptr,
                        info_log.data());
    std::cerr << "Failed to link shader program:\n" << info_log.data() << '\n';
    glDeleteProgram(shader_program);
    return 0U;
}
```

> **重要：**
>
> 就像着色器的编译一样，链接也可能失败。用 `glGetProgramiv(shader_program, GL_LINK_STATUS, &success)` 查询链接状态，用 `glGetProgramInfoLog` 读取程序日志。

成功链接后，用 `glUseProgram(shader_program)` 将它设为当前程序，之后的绘制就会用到这一组可执行阶段。链接后调用 `glDeleteShader` 会标记单个阶段对象待删除。如果对象还附加在程序上，OpenGL 会等它不再附加到任何程序对象时再释放。程序已经链接出的执行结果可以继续使用。[OpenGL 3.3 Core §2.11](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)

## 链接顶点属性

**一句话核心：** VBO 里的顶点数据只是一串字节，`glVertexAttribPointer` 负责告诉 OpenGL「第 N 个顶点属性从缓冲区哪里开始、每个分量多大、每隔多少字节取下一个」，`glEnableVertexAttribArray` 再启用它。

现在，我们已经把输入顶点数据发送给了 GPU，并指示了 GPU 如何在顶点和片段着色器中处理它。但 OpenGL 还不知道该如何解释内存中的顶点数据，以及如何把顶点数据链接到顶点着色器的属性上。我们需要告诉 OpenGL 怎么做。

我们的顶点缓冲数据会被解析为下面这样子：

![](../img/01/04/vertex_attribute_pointer.png)

- 位置数据被储存为 32 位（4 字节）浮点值。
- 每个位置包含 3 个这样的值。
- 在这 3 个值之间没有空隙（或其他值），几个值在数组中**紧密排列**（Tightly Packed）。
- 数据中第一个值在缓冲开始的位置。

有了这些信息，就可以用 `glVertexAttribPointer` 告诉 OpenGL 该如何解析顶点数据（应用到逐个顶点属性上）。仓库示例中的写法如下（`location = 0` 对应顶点着色器里的 `a_pos`）：

```c++
    constexpr GLsizei vertex_stride{3 * static_cast<GLsizei>(sizeof(float))};

    // OpenGL: location = 0 对应顶点着色器里的 a_pos。
    // 每个顶点由 3 个 float 组成，不需要归一化，数据从当前绑定的 GL_ARRAY_BUFFER 读取。
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, vertex_stride, nullptr);
    glEnableVertexAttribArray(0);
```

`glVertexAttribPointer` 的参数非常多，逐一介绍：

- 第一个参数指定要配置的顶点属性。还记得顶点着色器中 `layout (location = 0)` 定义的 `a_pos` 吗？它把顶点属性的位置值设置为 `0`。因为我们希望把数据传递到这个顶点属性中，所以这里传入 `0`。
- 第二个参数指定顶点属性的大小。顶点属性是一个 `vec3`，由 3 个值组成，所以大小是 3。
- 第三个参数指定数据的类型，这里是 `GL_FLOAT`（GLSL 中 `vec*` 都是由浮点数值组成的）。
- 下个参数定义我们是否希望数据被标准化（Normalize）。如果输入的是整型数据（int、byte 等）且这里设为 `GL_TRUE`，整数在转换为 float 时会被归一化到 0（有符号类型为 -1）到 1 之间；对 float 数据没有影响。我们输入的是 float，所以把它设置为 `GL_FALSE`。
- 第五个参数叫做**步长**（Stride），它告诉 OpenGL 在连续的顶点属性组之间的间隔。由于下一个组的位置数据在 3 个 `float` 之后，步长设置为 `3 * sizeof(float)`。注意，由于我们知道这个数组是紧密排列的（两个顶点属性之间没有空隙），也可以设置为 0 来让 OpenGL 自行决定步长（只有数据紧密排列时才可用）。一旦有更多的顶点属性，就必须更小心地定义每个顶点属性之间的间隔——下一节「着色器」会看到具体例子。
- 最后一个参数的类型是 `void*`，表示位置数据在缓冲中起始位置的**偏移量**（Offset）。由于位置数据在数组开头，这里是 `nullptr`（即 0）。后面章节会有非零偏移的例子。

> **重要：**
>
> 每个顶点属性从一个 VBO 管理的内存中获得数据，而具体是从哪个 VBO（程序中可以有多个 VBO）获取，由调用 `glVertexAttribPointer` 时绑定到 `GL_ARRAY_BUFFER` 的 VBO 决定。由于调用前绑定的是先前定义的 VBO 对象，顶点属性 `0` 现在会链接到它的顶点数据。

配置完解析方式后，用 `glEnableVertexAttribArray`（以顶点属性位置值作为参数）启用顶点属性——顶点属性默认是禁用的。

> **常见误解：** 有人以为 `glVertexAttribPointer` 会把数据「复制」到某个地方，所以之后修改 `vertices` 数组会影响绘制。实际上它只是登记「如何解释」的元数据，数据本体已经在 `glBufferData` 时驻留在 GPU 显存里了。VAO 记录的正是这些解释规则。

### 顶点数组对象

**一句话核心：** VAO 是「顶点属性配置」的收纳盒：把 `glEnableVertexAttribArray`、`glVertexAttribPointer` 以及关联的 VBO 绑定全部存进一个对象，之后每次绘制只需绑定 VAO，一次配置、反复使用。

每次绘制一个物体时都重复「绑定缓冲、配置属性指针」这一过程，看起来不多，但如果有超过 5 个顶点属性、上百个不同物体呢？绑定正确的缓冲对象，为每个物体配置所有顶点属性很快就变成一件麻烦事。有没有一些方法可以使我们把所有这些状态配置储存在一个对象中，并且可以通过绑定这个对象来恢复状态呢？

**顶点数组对象**（Vertex Array Object，VAO）可以像顶点缓冲对象那样被绑定，任何随后的顶点属性调用都会储存在这个 VAO 中。这样的好处就是，当配置顶点属性指针时，你只需要将那些调用执行一次，之后再绘制物体的时候只需要绑定相应的 VAO 就行了。这使在不同顶点数据和属性配置之间切换变得非常简单。

> **注意：**
>
> OpenGL 核心配置要求在设置顶点属性和提交这类绘制时绑定一个有效的 VAO。对象名 0 表示未绑定 VAO。

一个顶点数组对象会储存以下内容：

- 每个位置的顶点属性数组是否启用。
- 通过 `glVertexAttribPointer` 设置的顶点属性配置。
- 调用 `glVertexAttribPointer` 时与各属性关联的顶点缓冲对象。
- 当前的元素缓冲对象绑定，后面绘制索引矩形时会用到。

![](../img/01/04/vertex_array_objects.png)

创建 VAO 要先调用 `glGenVertexArrays`，再用 `glBindVertexArray` 绑定。绑定后设置 VBO 和属性指针，绘制时就能通过绑定同一个 VAO 恢复这些状态。以下是 `02_hello_triangle/main.cpp` 中为三角形与矩形共用的完整初始化。

```c++
mesh create_mesh(std::span<const float> positions, std::span<const unsigned int> indices) {
    mesh geometry{};

    // OpenGL: VAO 记录顶点配置，之后重新绑定就能恢复它。
    glGenVertexArrays(1, &geometry.vao);
    glBindVertexArray(geometry.vao);

    // OpenGL: 向当前绑定的 VBO 上传这一个图形的位置。
    glGenBuffers(1, &geometry.vbo);
    glBindBuffer(GL_ARRAY_BUFFER, geometry.vbo);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(positions.size_bytes()), positions.data(),
                 GL_STATIC_DRAW);

    if (!indices.empty()) {
        glGenBuffers(1, &geometry.ebo);
        // OpenGL: 元素缓冲绑定保存在当前 VAO 中，绘制时随 VAO 一起恢复。
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, geometry.ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(indices.size_bytes()),
                     indices.data(), GL_STATIC_DRAW);
    }

    constexpr GLsizei vertex_stride{3 * static_cast<GLsizei>(sizeof(float))};

    // OpenGL: location = 0 对应顶点着色器里的 a_pos。
    // 每个顶点由 3 个 float 组成，不需要归一化，数据从当前绑定的 GL_ARRAY_BUFFER 读取。
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, vertex_stride, nullptr);
    glEnableVertexAttribArray(0);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    return geometry;
}
```

上面展示的是一段完整初始化。设置顶点属性时，应先绑定 VAO，再绑定 VBO 并调用 `glVertexAttribPointer`。`GL_ARRAY_BUFFER` 的当前绑定本身不属于 VAO 状态，属性配置记录的是调用 `glVertexAttribPointer` 时的缓冲。绘制索引矩形时还有一个 EBO 绑定，下面会说明它与 VAO 的关系。

> **进阶（VAO 到底保存了什么）：** **VAO 记录顶点属性的格式、来源和启用状态，也保存元素缓冲绑定。** `glVertexAttribPointer` 会记下当时绑定的 VBO，此后另绑 `GL_ARRAY_BUFFER` 不会改变属性已记录的来源。在核心模式中，绘制前须绑定 VAO。缓冲对象里依然保存着实际的顶点数据。

本例在初始化时配好 VAO，绘制时绑定它就能选用那套配置。练习第 2 题给两个三角形各配置一套 VAO、VBO，可以借此观察绑定不同 VAO 怎样改变顶点数据的来源。

### 我们一直期待的三角形

**一句话核心：** `glDrawArrays` 是真正的「开火」命令——它读取当前 VAO 记录的顶点配置和 VBO 里的数据，把顶点送入管线，绘出图元。

要想绘制我们想要的物体，OpenGL 提供 `glDrawArrays` 函数，它使用当前激活的着色器、之前定义的顶点属性配置，以及 VBO 的顶点数据（通过 VAO 间接绑定）来绘制图元。仓库示例的渲染循环（渲染循环是每帧都执行的，包括输入处理、清屏、绘制、交换缓冲）：

```c++
    while (glfwWindowShouldClose(window) == GLFW_FALSE) {
        process_input(window);

        int width{};
        int height{};
        // GLFW: 以实际帧缓冲像素划分视口，适应高 DPI 和窗口缩放。
        glfwGetFramebufferSize(window, &width, &height);

        glClearColor(0.10F, 0.12F, 0.16F, 1.0F);
        glClear(GL_COLOR_BUFFER_BIT);

        // OpenGL: 后续绘制共用同一组已链接的着色器。
        glUseProgram(shader_program);

        if (view == TriangleView::wireframe) {
            if (width >= 2 && height >= 2) {
                const int pane_width{width / 2};
                const int pane_height{height / 2};
                const int pane_y{(height - pane_height) / 2};
                // OpenGL: 同一帧缓冲中划出等尺寸的两个视口，左右共用一个矩形 VAO。
                glViewport(0, pane_y, pane_width, pane_height);
                draw_rectangle(rectangle, index_count, GL_FILL);
                glViewport(width - pane_width, pane_y, pane_width, pane_height);
                draw_rectangle(rectangle, index_count, GL_LINE);
            }
        } else if (width > 0 && height > 0) {
            glViewport(0, 0, width, height);
            if (view == TriangleView::triangle) {
                // OpenGL: 从三角形 VAO 顺序读取三个顶点，恢复填充模式。
                glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
                glBindVertexArray(triangle.vao);
                glDrawArrays(GL_TRIANGLES, 0, 3);
            } else {
                draw_rectangle(rectangle, index_count, GL_FILL);
            }
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }
```

`glDrawArrays` 函数第一个参数是我们打算绘制的 OpenGL 图元类型。由于我们希望绘制的是一个三角形，这里传 `GL_TRIANGLES`。第二个参数指定顶点数组的起始索引，这里填 `0`。最后一个参数指定我们打算绘制多少个顶点，这里是 `3`（只从数据中渲染一个三角形，它只有 3 个顶点长）。

> **分层解释：** 请把渲染循环里的两个函数区分开——`glClearColor` 是**状态设置**，它只是把「清屏颜色」写进 OpenGL 的状态机，本身不产生任何像素；`glClear(GL_COLOR_BUFFER_BIT)` 才是**状态使用**，它按照当前状态机里的清屏颜色实际填充帧缓冲。这个「先设置状态、后触发操作」的模式贯穿整个 OpenGL，后面所有的绘制调用都遵循它。

现在尝试编译代码，如果弹出了任何错误，回头检查你的代码。如果编译通过，你应该看到下面的结果：

![](../img/01/04/hellotriangle.png)

如果你的输出和这个看起来不一样，你可能做错了什么，去查看一下源码，检查是否遗漏了什么东西。

底本的默认绘制示例可用于对照。[三角形参考源码](https://learnopengl.com/code_viewer_gh.php?code=src/1.getting_started/2.1.hello_triangle/hello_triangle.cpp)

## 元素缓冲对象

在渲染顶点这一话题上我们还有最后一个需要讨论的东西。它就是**元素缓冲对象**（Element Buffer Object，EBO），也叫索引缓冲对象（Index Buffer Object，IBO）。假设我们想画一个矩形。怎么办呢？把它沿对角线分成两个三角形，就可以用已经学过的办法画出来。如果按顺序提交顶点，就会得到下表的六条位置记录。

| 三角形 | 第一个顶点 | 第二个顶点 | 第三个顶点 |
| --- | --- | --- | --- |
| 第一个 | 右上 | 右下 | 左上 |
| 第二个 | 右下 | 左下 | 左上 |

可以看到，有几个顶点重复了。我们指定了`右下角`和`左上角`两次！一个矩形只有 4 个不同的顶点，按顺序提交 6 条顶点记录就多存了 50% 的顶点数据。当我们要绘制包含上千个三角形的模型时这个问题会更糟糕，这会产生一大堆浪费。更好的解决方案是只储存不同的顶点，并设定绘制这些顶点的顺序。这样子我们只要储存 4 个顶点就能绘制矩形了，之后只要指定绘制的顺序就行了。如果 OpenGL 提供这个功能就好了，对吧？

值得庆幸的是，元素缓冲对象的工作方式正是如此。EBO 和顶点缓冲对象一样，也是一个缓冲对象，它存储 OpenGL 用来决定要绘制哪些顶点的索引。这种**索引绘制**（Indexed Drawing）正是我们问题的解决方案。首先，我们要定义不重复的顶点，和绘制出矩形所需的索引。

> **补充（索引也占空间）**　实际空间还取决于顶点记录和索引各占多少字节。以本例的 32 位索引和三个 32 位位置分量来算，直接提交是 $6\times12=72$ 字节，索引方式是 $4\times12+6\times4=72$ 字节。后续如果顶点还带颜色、纹理坐标，或有更多三角形共用顶点，索引就更容易节省存储。两个顶点的全部属性相同，才适合共用一条记录。

```c++
    constexpr std::array<float, 12> rectangle_vertices{
         0.5F,  0.5F, 0.0F,
         0.5F, -0.5F, 0.0F,
        -0.5F, -0.5F, 0.0F,
        -0.5F,  0.5F, 0.0F,
    };
    constexpr std::array<unsigned int, 6> indices{
        0U, 1U, 3U,
        1U, 2U, 3U,
    };
```

下一步创建 EBO。先绑定用于这个矩形的 VAO，再用 `glGenBuffers` 取得缓冲对象名，将它绑定到 `GL_ELEMENT_ARRAY_BUFFER` 目标上，用 `glBufferData` 把索引复制进去。程序只给矩形传入索引，因此这段配置只作用于矩形的 VAO。

```c++
    if (!indices.empty()) {
        glGenBuffers(1, &geometry.ebo);
        // OpenGL: 元素缓冲绑定保存在当前 VAO 中，绘制时随 VAO 一起恢复。
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, geometry.ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(indices.size_bytes()),
                     indices.data(), GL_STATIC_DRAW);
    }
```

最后用 `glDrawElements` 从索引缓冲绘制。渲染循环先激活着色器程序，再调用下面的 `draw_rectangle`。该函数绑定已经记住 EBO 的矩形 VAO，再执行索引绘制。

```c++
void draw_rectangle(const mesh& rectangle, GLsizei index_count, GLenum polygon_mode) {
    // OpenGL: 仍提交三角形，polygon_mode 只改变光栅化的方式。
    glPolygonMode(GL_FRONT_AND_BACK, polygon_mode);
    glBindVertexArray(rectangle.vao);
    // OpenGL: 从当前 VAO 的 EBO 读取索引，nullptr 表示字节偏移为 0。
    glDrawElements(GL_TRIANGLES, index_count, GL_UNSIGNED_INT, nullptr);
}
```

`glDrawElements` 的第一个参数和 `glDrawArrays` 一样，指定图元类型。第二个参数是要读取的**索引数**，这里为 6。第三个参数是索引元素的类型，本例的 `unsigned int` 索引对应 `GL_UNSIGNED_INT`。最后一个参数是索引在当前 EBO 中的字节偏移，本例用 `nullptr` 表示从第 0 个字节开始。在 OpenGL 3.3 核心配置中，索引来自绑定的缓冲对象。[OpenGL 3.3 Core §2.8、§2.9](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)

如果每次绘制都要单独绑定 EBO，会比较麻烦。VAO 同时记录顶点属性配置和 `GL_ELEMENT_ARRAY_BUFFER` 的绑定。矩形 VAO 第一次配置好之后，再次绑定它也就恢复了对应的 EBO。

![](../img/01/04/vertex_array_objects_ebo.png)

> **注意：** 在矩形 VAO 仍绑定时执行 `glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0)`，会把该 VAO 记录的元素缓冲绑定清空。本例配置完属性和索引后直接解绑 VAO，保留矩形与 EBO 的关联。

> **进阶（索引与顶点属性）：** **一个索引选择一整条顶点记录。** 索引 3 会选中每个已启用的顶点属性中编号为 3 的数据。以后添加纹理坐标或法线时，位置相同的两个角可能带有各自的纹理坐标或法线。这时要用两条顶点记录，再给它们分配不同的索引。共享索引也让实现有机会复用已经计算过的顶点着色结果。

从三角形画面按一次空格，得到填充矩形。再按一次，窗口同时显示填充和线框矩形。下面的原教程图中，左侧是填充结果，右侧可以清楚看到两个三角形的公共边。

![](../img/01/04/hellotriangle2.png)

下面是本仓库从同一个窗口读回的一帧，左边填充、右边线框。

![本仓库实测的填充、线框矩形和两个三角形的公共边](../img/01/04/indexed_rectangle_modes.png)

> **重要：线框模式（Wireframe Mode）。** `glPolygonMode(GL_FRONT_AND_BACK, GL_LINE)` 让 OpenGL 用线绘制多边形的边，同时作用于正面和背面。程序仍然提交 `GL_TRIANGLES`，只是光栅化方式改变了。该模式会保持到下一次调用 `glPolygonMode`，恢复填充时使用 `GL_FILL`。下面是同一帧内切换视口、分别绘制填充和线框的代码。

```c++
            if (width >= 2 && height >= 2) {
                const int pane_width{width / 2};
                const int pane_height{height / 2};
                const int pane_y{(height - pane_height) / 2};
                // OpenGL: 同一帧缓冲中划出等尺寸的两个视口，左右共用一个矩形 VAO。
                glViewport(0, pane_y, pane_width, pane_height);
                draw_rectangle(rectangle, index_count, GL_FILL);
                glViewport(width - pane_width, pane_y, pane_width, pane_height);
                draw_rectangle(rectangle, index_count, GL_LINE);
            }
```

如果结果不符，检查 EBO 是否在矩形 VAO 处于绑定状态时配置，并确认索引类型和数量。[索引矩形参考源码](https://learnopengl.com/code_viewer_gh.php?code=src/1.getting_started/2.2.hello_triangle_indexed/hello_triangle_indexed.cpp)

如果你也成功绘制出了这个三角形或矩形，那么恭喜你，你已经完成了学习现代 OpenGL 最难的部分之一，绘制你自己的第一个三角形。这部分很难，因为在可以绘制第一个三角形之前你需要了解很多知识。幸运的是我们现在已经越过了这个障碍，接下来的教程会比较容易理解一些。

## 附加资源

- [antongerdelan.net/hellotriangle](http://antongerdelan.net/opengl/hellotriangle.html)：Anton Gerdelan 的渲染第一个三角形教程。
- [open.gl/drawing](https://open.gl/drawing)：Alexander Overvoorde 的渲染第一个三角形教程。
- [antongerdelan.net/vertexbuffers](http://antongerdelan.net/opengl/vertexbuffers.html)：顶点缓冲对象的一些深入探讨。
- [调试](https://learnopengl.com/In-Practice/Debugging)：这个教程中涉及到了很多步骤，如果你在哪卡住了，阅读一点调试的教程是非常值得的（只需要阅读到调试输出部分）。

## 练习

为了更好的掌握上述概念，我准备了一些练习。建议在继续下一节的学习之前先做完这些练习，确保你对这些知识有比较好的理解。

1. 添加更多顶点到数据中，使用`glDrawArrays`，尝试绘制两个彼此相连的三角形：[参考解答](https://learnopengl.com/code_viewer_gh.php?code=src/1.getting_started/2.3.hello_triangle_exercise1/hello_triangle_exercise1.cpp)
2. 创建相同的两个三角形，但对它们的数据使用不同的VAO和VBO：[参考解答](https://learnopengl.com/code_viewer_gh.php?code=src/1.getting_started/2.4.hello_triangle_exercise2/hello_triangle_exercise2.cpp)
3. 创建两个着色器程序，第二个程序使用一个不同的片段着色器，输出黄色；再次绘制这两个三角形，让其中一个输出为黄色：[参考解答](https://learnopengl.com/code_viewer_gh.php?code=src/1.getting_started/2.5.hello_triangle_exercise3/hello_triangle_exercise3.cpp)

## 本仓库示例

构建后直接打开 [三角形示例](../../apps/01_getting_started/02_hello_triangle/main.cpp) 对应的可执行文件。[构建指南](../build.md)

```powershell
cmake --build --preset mingw-gcc-debug
.\build\mingw-gcc-debug\apps\01_getting_started\02_hello_triangle\01_getting_started__02_hello_triangle.exe
```

窗口标题会显示当前画面。每次按一次空格，依序切换这三个画面，再回到第一个。

| 顺序 | 画面 |
| --- | --- |
| 1 | 单个填充三角形，顺序读取三个顶点。 |
| 2 | 填充矩形，从 EBO 读取六个索引。 |
| 3 | 左侧填充、右侧线框，两个视口绘制同一矩形。 |

按 Esc 退出。切换代码摘自同一目标的 `key_callback`。回调只处理空格按下事件，渲染循环随后读取更新后的画面状态。

```c++
void key_callback(GLFWwindow* window, int key, int, int action, int) {
    if (key != GLFW_KEY_SPACE || action != GLFW_PRESS) {
        return;
    }

    // GLFW: 窗口借用主函数中模式变量的地址，回调将它取回。
    auto& view{*static_cast<TriangleView*>(glfwGetWindowUserPointer(window))};
    const auto index{(static_cast<std::size_t>(view) + 1U) % view_titles.size()};
    view = static_cast<TriangleView>(index);
    // GLFW: 标题显示当前图形和下一个操作。
    glfwSetWindowTitle(window, view_titles[index]);
}
```

## 本章整体回顾

把本节放在整个「入门」章节的学习路径里看：

```mermaid
flowchart LR
    A["01 窗口与上下文"] --> B["03 你好，窗口"]
    B --> C["04 你好，三角形（本节）"]
    C --> D["05 着色器"]
    D --> E["06 纹理"]
    E --> F["07 变换 / 08 坐标系 / 09 相机"]
```

- 前几节解决了「怎么把窗口和 OpenGL 上下文建起来、怎么画一个纯色窗口」——那是**环境问题**；
- 本节解决「怎么把数据变成图形」——这是**数据与管线问题**：VBO 装数据、VAO 记配置、着色器程序描述怎么处理、`glDrawArrays`/`glDrawElements` 触发绘制；
- 之后的「着色器」节会把注意力从「搭建」转向「编程」：学会用 GLSL 控制颜色、在着色器之间传数据；「纹理」节则给几何体穿上图片的外衣。

本节最关键的心智模型是：**OpenGL 是一个巨大的状态机**。我们做的每一件事（绑定缓冲、绑定 VAO、激活程序、设置清屏颜色）都是在改状态，而 `glDrawArrays`/`glClear` 这类调用才是真正按当前状态「执行」。理解了这一点，后面所有章节都只是在往状态机里加入更多种类的状态（深度测试、纹理单元、变换矩阵……）。

下一节我们将深入 GLSL，学习如何编写更灵活的着色器，并在着色器之间传递数据。

[下一节：着色器](05_shaders.md)
