# 着色器

| 项目 | 内容 |
| --- | --- |
| 原文 | [Shaders](https://learnopengl.com/Getting-started/Shaders) |
| 作者 | JoeyDeVries |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/01%20Getting%20started/05%20Shaders/) |
| 本仓库示例 | `apps/01_getting_started/03_shaders/` |
| 翻译 | [Django](http://bullteacher.com/), Krasjet, Geequlim |
| 校对 | 暂未校对 |

**一句话核心：** 颜色可以作为顶点着色器的输出，也可以作为应用程序为着色器设置的参数。

在[你好，三角形](04_hello_triangle.md)教程中提到，着色器（Shader）是运行在 GPU 上的小程序。这些小程序为图形渲染管线的某个特定部分而运行。从基本意义上来说，着色器只是一种把输入转化为输出的程序。着色器各自运行，各阶段有自己的入口函数。在本节的示例中，着色器通过匹配的输入和输出传递颜色。

前面的教程里我们简要地触及了一点着色器的皮毛，并了解了如何恰当地使用它们。现在我们会用一种更加广泛的形式详细解释着色器，特别是 OpenGL 着色器语言（GLSL）。

## GLSL

着色器是使用一种叫 GLSL 的类 C 语言写成的。GLSL 是为图形计算量身定制的，它包含一些针对向量和矩阵操作的有用特性。

本例的着色器在开头用 `#version 330 core` 声明版本，接着按需声明输入和输出变量、uniform，并定义 `main` 函数。每个着色器的入口点都是 `main` 函数，在这个函数中我们处理所需的输入变量，并将结果输出到输出变量中。如果你不知道什么是 uniform 也不用担心，我们后面会进行讲解。

按桌面 GLSL 的规则，省略 `#version` 时按 1.10 处理。要使用本例的 3.30 语法，就应显式声明版本。版本指令之前可以有空白和注释。[GLSL 3.30 §3.3](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf#page=14)

一个典型的着色器有下面的结构。这里的版本和类型都是占位，代码仅用于说明结构。

```glsl
#version version_number
in type in_variable_name;
in type in_variable_name;

out type out_variable_name;

uniform type uniform_name;

void main()
{
  // 处理输入并进行一些图形操作
  ...
  // 输出处理过的结果到输出变量
  out_variable_name = weird_stuff_we_processed;
}
```

当我们特别谈论到顶点着色器的时候，用户定义的输入变量也叫**顶点属性**（Vertex Attribute）。我们可用的属性位置有上限。OpenGL 3.3 保证至少有 16 个通用顶点属性位置可用，每个位置最多接收 4 个分量。如果当前实现提供更多位置，你可以查询 `GL_MAX_VERTEX_ATTRIBS` 来获取具体的上限。矩阵属性会占用多个位置，例如 `mat4` 的四列占四个位置。

如果想知道当前实现到底提供了多少个属性位置，可以用下面的独立查询示例。调用前先将有效的 OpenGL 上下文设为当前上下文，并让 GLAD 完成加载。应用使用 `<iostream>` 输出查询结果。

```c++
GLint max_vertex_attributes{};
glGetIntegerv(GL_MAX_VERTEX_ATTRIBS, &max_vertex_attributes);
std::cout << "Maximum vertex attributes supported: " << max_vertex_attributes << '\n';
```

查询的结果至少是 16 个，对本例需要的两个属性位置来说足够了。

> **职责边界：** OpenGL 规范规定最低能力，驱动通过 `glGetIntegerv` 报告当前实现的上限。应用通过 GLFW 创建上下文并调用 `glfwMakeContextCurrent`，再用 GLAD 加载函数入口。[OpenGL 3.3 Core §2.7–2.8](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) · [GLFW 上下文指南](https://www.glfw.org/docs/3.4/context_guide.html#context_current)

### 数据类型

和其他编程语言一样，GLSL 有数据类型可以来指定变量的种类。本例采用的 GLSL 3.30 提供 `int`、`float`、`uint` 和 `bool` 等基础数据类型。GLSL 还有两种常用的复合数值类型，分别是向量（Vector）和矩阵（Matrix），其中矩阵我们会在之后的教程里再讨论。

> **版本说明：** 中英文教程都列出了 `double` 和双精度向量。`double`、`dvec2`、`dvec3` 和 `dvec4` 在 GLSL 3.30 核心语言中是保留字。双精度可使用支持它的更高版本，或在实现支持时启用 `GL_ARB_gpu_shader_fp64`。[GLSL 3.30 §3.6](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf#page=18) · [双精度扩展规范](https://registry.khronos.org/OpenGL/extensions/ARB/ARB_gpu_shader_fp64.txt)

#### 向量

GLSL 中的向量是一个可以包含 2、3 或 4 个分量的容器，各分量使用同一种基础类型。它们可以是下面的形式（`n` 代表分量的数量）：

| 类型 | 含义 |
| --- | --- |
| `vecn` | 包含 `n` 个 `float` 分量的向量 |
| `bvecn` | 包含 `n` 个 `bool` 分量的向量 |
| `ivecn` | 包含 `n` 个 `int` 分量的向量 |
| `uvecn` | 包含 `n` 个 `uint` 分量的向量 |

大多数时候我们使用 `vecn`，因为 `float` 足够满足大多数要求。

一个向量的分量可以通过 `vec.x` 这种方式获取，`x` 指这个向量的第一个分量。你可以分别使用 `.x`、`.y`、`.z` 和 `.w` 来获取第 1、2、3、4 个分量。GLSL 也允许你对颜色使用 `rgba`，或是对纹理坐标使用 `stpq` 访问相同的分量。

向量这一数据类型也允许一些有趣而灵活的分量选择方式，叫做**重组**（Swizzling）。重组允许下面这些写法。这里的代码是放在着色器 `main` 中的概念示例。

```glsl
vec2 some_vec = vec2(0.5, 0.7);
vec4 different_vec = some_vec.xyxx;
vec3 another_vec = different_vec.zyw;
vec4 other_vec = some_vec.xxxx + another_vec.yxzy;
```

你可以用同一组分量名中的字母任意组合，创建包含 1 至 4 个分量的结果，只要原向量具有这些分量即可。只读取一个分量时得到的是标量。比如，你可以用 `some_vec.xyxx` 从 `vec2` 读出 `vec4`，但不能在 `vec2` 中获取 `.z` 分量。我们也可以把一个向量作为参数传给向量构造函数，以减少逐个传入的参数。下面的概念示例也可以放在 `main` 中。[GLSL 3.30 §5.4.2、§5.5](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)

```glsl
vec2 vect = vec2(0.5, 0.7);
vec4 result = vec4(vect, 0.0, 0.0);
vec4 other_result = vec4(result.xyz, 1.0);
```

向量是一种灵活的数据类型，我们可以把它用在各种输入和输出上。学完教程你会看到很多新颖的管理向量的例子。

### 输入与输出

虽然着色器是各自独立的小程序，但是它们都是一个整体的一部分，出于这样的原因，我们希望每个着色器都有输入和输出，这样才能进行数据交流和传递。GLSL 定义了 `in` 和 `out` 关键字专门来实现这个目的。每个着色器使用这两个关键字设定输入和输出，只要一个输出变量与下一个着色器阶段的输入匹配，它就会传递下去。但在顶点和片段着色器中会有点不同。

顶点着色器的输入特殊在它可以从顶点数据中直接接收输入。为了指定输入变量与 CPU 端顶点属性配置的对应关系，我们可以用 `layout` 中的 `location` 指定属性位置。我们已经在前面的教程中看过 `layout (location = 0)`，它把这个输入变量分配到了属性位置 0。

> **重要：** 你也可以省略 `layout (location = 0)`，在成功链接程序后，通过在 OpenGL 代码中使用 `glGetAttribLocation` 查询属性位置。在着色器中直接设置它们，更容易与应用中的顶点属性配置对照。

另一个不同之处是片段着色器。在这个例子中，它用一个 `vec4` 输出 RGBA 颜色。只进行深度绘制时可以省略颜色输出。若这次绘制需要颜色却没有写入相应输出，输出值未定义。[GLSL 3.30 §4.3.6](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)

所以，如果我们打算从一个着色阶段向下一个阶段发送数据，必须在发送方着色器中声明一个输出，在接收方着色器中声明一个对应的输入。对于本例的 GLSL 3.30，阶段接口的类型、名字和插值限定相匹配时，OpenGL 就会把两个变量链接到一起，它们之间就能发送数据了（这是在链接程序对象时完成的）。为了展示这是如何工作的，我们会稍微改动一下之前教程里的那个着色器，让顶点着色器为片段着色器决定颜色。[GLSL 3.30 §4.3.4](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf#page=36)

**顶点着色器**

下面是暗红色的教学变体。复制文件版的 [triangle.vs](../../apps/01_getting_started/03_shaders/files/triangle.vs)，将副本换成以下内容，保存后拖入文件版窗口。`vec4(a_pos, 1.0)` 接收一个 `vec3` 并补上第四个分量；`vertex_color` 则给三个顶点写出相同的暗红色。

```glsl
#version 330 core
layout (location = 0) in vec3 a_pos;
out vec3 vertex_color;

void main()
{
    gl_Position = vec4(a_pos, 1.0);
    vertex_color = vec3(0.5, 0.0, 0.0);
}
```

**片段着色器**

下面摘自 `01_getting_started__03_shaders_files` 实际加载的 [triangle.fs](../../apps/01_getting_started/03_shaders/files/triangle.fs)。该 GLSL 文件由同目录的 `main.cpp` 读取。

```glsl
#version 330 core
in vec3 vertex_color;
out vec4 frag_color;
uniform float brightness;

void main()
{
    frag_color = vec4(vertex_color * brightness, 1.0);
}
```

你可以看到，我们在顶点着色器中将 `vertex_color` 声明为 `vec3` 输出，并在片段着色器中声明了相应的输入。由于它们的名字、类型和插值限定相同，片段着色器中的 `vertex_color` 就和顶点着色器中的输出对应了。由于我们在顶点着色器中将颜色设置为暗红色，最终的片段也是暗红色。文件版会把颜色乘以亮度 `brightness`，这里的亮度为 1。

假设将顶点着色器副本保存为仓库根目录下的 `build/solid_red.vs`。使用“本仓库示例”中的构建方式生成文件版目标，再在仓库根目录运行下面的命令。

```powershell
.\build\mingw-gcc-debug\apps\01_getting_started\03_shaders\01_getting_started__03_shaders_files.exe
```

刚启动时，三角形的颜色在三个顶点之间渐变。从文件资源管理器把 `solid_red.vs` 拖入窗口，片段着色器仍使用默认的 `triangle.fs`。加载成功后，三个顶点输出同一种颜色，整个三角形就变成了暗红色。

![原教程的暗红色三角形](../img/01/05/shaders.png)

完成了！我们成功地从顶点着色器向片段着色器发送数据。让我们更上一层楼，看看能否从应用程序中直接给片段着色器发送一个颜色！

### Uniform

**一句话核心：** Uniform 让一次绘制中的各次着色器调用共用一个值，应用可以在下一次绘制前改变它。

**Uniform** 是另一种从我们的应用程序在 CPU 上传递数据到 GPU 上的着色器的方式，但 uniform 和顶点属性有些不同。首先，uniform 是**全局的**（Global）。这里的全局指单个着色器程序对象内。程序各阶段可以声明并访问同名的 uniform，这些声明必须匹配，并共享同一个值。第二，无论你把 uniform 值设置成什么，uniform 会一直保存它们的数据，直到它们被更新，或在程序成功重新链接时重新初始化。[GLSL 3.30 §4.3.5](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf#page=36)

要在 GLSL 中声明 uniform，我们只需在着色器中使用 `uniform` 关键字，并带上类型和名称。从那时起，我们就可以在着色器中使用新声明的 uniform。我们来看看这次是否能通过 uniform 设置三角形的颜色。

下面摘自 `03_shaders/main.cpp` 中动态 uniform 模式所用的 `uniform_fragment_source`。

```glsl
#version 330 core
out vec4 frag_color;
uniform vec4 triangle_color;

void main()
{
    frag_color = triangle_color;
}
```

我们在片段着色器中声明了一个 `vec4` 类型的 uniform `triangle_color`，并把片段着色器的输出颜色设置为 uniform 的值。我们可以直接从应用程序设置它，无需通过顶点着色器作为中介。顶点着色器中不需要这个 uniform，所以我们不用在那里声明它。

> **注意：** 如果你声明了一个 uniform，却在 GLSL 代码中没用到它，链接后的程序可能不会有这个活动变量。即使名字拼写正确，查询它的位置也会返回 `-1`。

我们还没有给这个 uniform 传入颜色。这里没有在 GLSL 声明中指定初值，成功链接后四个分量都是 0。设置颜色之前，我们要找到 uniform 的位置，并准备一个要传入的值。这次让三角形的颜色随着时间改变。

首先我们通过 `glfwGetTime()` 获取以秒为单位的时间。然后对时间取正弦，将结果乘以 0.5 再加 0.5，让绿色分量在 0 到 1 之间改变，最后把结果存到 `green` 里。

接着，我们用 `glGetUniformLocation` 查询 uniform `triangle_color` 的位置。我们为查询函数提供着色器程序句柄和 uniform 的名字。若它返回 `-1`，就表示没有找到这个位置，本例会报错并退出。本例在初始化时就查询并保存位置，循环中可以反复使用。以下是 `03_shaders/main.cpp` 的初始化查询。

```c++
    // OpenGL: 位置属于已链接的程序，可以在首次激活前查询。
    const GLint color_location{glGetUniformLocation(uniform_program, "triangle_color")};
    if (color_location == -1) {
        std::cerr << "Missing active uniform: triangle_color\n";
        glDeleteProgram(vertex_color_program);
        glDeleteProgram(uniform_program);
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_FAILURE;
    }
```

最后，我们通过 `glUniform4f` 设置 uniform 的值，依次传入位置和 RGBA 四个分量。查询位置可以在激活程序之前进行，但更新 uniform 前必须先调用 `glUseProgram` 激活对应程序，因为 `glUniform4f` 写入的是当前程序。[OpenGL 3.3 Core §2.11.4](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)

先看一次写入要做什么。下面摘出 `03_shaders/main.cpp` 中激活程序、计算并写入颜色的几行，所用的 `color_location` 已在初始化时查好。

```c++
        glUseProgram(animate_color ? uniform_program : vertex_color_program);
        if (animate_color) {
            // GLFW: 时间单位为秒，正弦值映射到绿色分量的 [0, 1] 区间。
            const float green{static_cast<float>(0.5 * std::sin(glfwGetTime()) + 0.5)};
            // OpenGL: 更新当前程序的 vec4，本次绘制的所有片段共用此颜色。
            glUniform4f(color_location, 0.0F, green, 0.0F, 1.0F);
        }
```

> **重要：** OpenGL 的 C 接口通过不同的函数名区分参数。`glUniform` 就是一个例子，它的函数名后缀标识要传入的分量数和类型。

| 后缀 | 含义 |
| --- | --- |
| `f` | 浮点分量，例如 `glUniform1f` |
| `i` | 有符号整数分量，例如 `glUniform1i`，也可用 0 或 1 设置布尔 uniform |
| `ui` | 无符号整数分量，例如 `glUniform1ui` |
| `3f` | 分别传入三个浮点分量 |
| `fv` | 从连续内存读取浮点分量，例如 `glUniform4fv` 可传入一个或多个 `vec4` |

可以根据这些规则选择与 uniform 的 GLSL 类型对应的函数。在我们的例子里，要分别设定四个 `float` 值，所以通过 `glUniform4f` 传入数据；也可以用 `glUniform4fv`，传入向量个数 1 和四个分量组成的数组的首地址。

现在你知道如何设置 uniform 变量的值了，我们可以使用它们来渲染了。如果打算让颜色慢慢变化，就要在渲染循环的每一次迭代中更新这个 uniform，否则三角形就不会改变颜色。每轮根据当前时间重新计算 `green`，再用初始化时查到的位置更新颜色。下面摘自 `03_shaders/main.cpp` 的渲染循环。启动后按空格切换到动态绿色。

```c++
    bool animate_color{false};
    bool space_was_down{false};
    while (glfwWindowShouldClose(window) == GLFW_FALSE) {
        process_input(window);
        const bool space_down{glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS};
        if (!std::exchange(space_was_down, space_down) && space_down) {
            animate_color = !animate_color;
            // GLFW: 标题标出当前使用的颜色来源。
            glfwSetWindowTitle(
                window, animate_color ? "OpenGL Lab - Shaders: uniform [Space]" : window_title);
        }

        glClearColor(0.08F, 0.10F, 0.14F, 1.0F);
        glClear(GL_COLOR_BUFFER_BIT);

        glUseProgram(animate_color ? uniform_program : vertex_color_program);
        if (animate_color) {
            // GLFW: 时间单位为秒，正弦值映射到绿色分量的 [0, 1] 区间。
            const float green{static_cast<float>(0.5 * std::sin(glfwGetTime()) + 0.5)};
            // OpenGL: 更新当前程序的 vec4，本次绘制的所有片段共用此颜色。
            glUniform4f(color_location, 0.0F, green, 0.0F, 1.0F);
        }
        glBindVertexArray(vertex_array_object);
        glDrawArrays(GL_TRIANGLES, 0, 3);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }
```

这里的代码对之前代码是一次非常直接的修改。这次，我们在每次迭代绘制三角形前先更新 uniform 值。如果你正确更新了 uniform，你会看到你的三角形逐渐由绿变黑再变回绿色。

[播放原教程的颜色变化演示](../img/01/05/shaders.mp4)

![仓库示例实测的两帧，左侧为中等绿色，右侧为亮绿色](../img/01/05/uniform_green.png)

如果你在哪儿卡住了，可以到[这里](https://learnopengl.com/code_viewer_gh.php?code=src/1.getting_started/3.1.shaders_uniform/shaders_uniform.cpp)查看源码。

uniform 对于设置一个在渲染迭代中会改变的参数是非常有用的工具，它也是一个在程序和着色器间数据交互的很好工具。但假如我们打算为每个顶点设置一个颜色的时候该怎么办？这种情况下，我们就要通过 uniform 提供一组颜色，并让着色器为每个顶点选出对应的颜色。在这一问题上更好的解决方案是在顶点属性中包含更多的数据，这是我们接下来要做的事情。

> **常见误解：** 「给同一个 uniform 写三次，就能为三个顶点分别指定颜色。」如果在一次绘制前连续给同一个颜色 uniform 写三次，绘制时会使用最后写入的值。要让三个顶点各有自己的颜色，可以在顶点属性中分别保存它们的颜色。

> **进阶（uniform 位置缓存）：** **链接成功后查询一次位置，绘制时复用。** 原例把查询写进循环，方便把查位置和写颜色连起来看。这里把查询提前到初始化阶段，渲染循环直接使用 `color_location`。这样反复变化的是颜色值，名称查找只做一次。若程序成功重新链接，要为新的链接结果重新取得位置，再上传绘制所需的值。

### 更多属性！

在前面的教程中，我们了解了如何填充 VBO、配置顶点属性指针以及如何把属性配置记录到 VAO 里。这次，我们同样打算把颜色数据加进顶点数据中。我们将把颜色数据作为三个 `float` 分量加到 `vertices` 数组的每条顶点记录中，把三角形的三个角分别设为偏红、偏绿和偏蓝。仓库示例的顶点数据是位置和颜色交替排列的。下面摘自 `03_shaders/main.cpp` 的默认渐变案例。

```c++
    constexpr std::array<float, 18> vertices{
        // 位置坐标            // 顶点颜色
        -0.5F, -0.5F, 0.0F,  1.0F, 0.15F, 0.15F, 0.5F,  -0.5F, 0.0F,
        0.15F, 0.90F, 0.35F, 0.0F, 0.5F,  0.0F,  0.20F, 0.45F, 1.0F,
    };
```

由于现在有更多的数据要发送到顶点着色器，我们有必要去调整一下顶点着色器，使它能够接收颜色值作为一个顶点属性输入。注意，我们用 `layout` 把 `a_color` 的属性位置设置为 1，再把读到的颜色写给 `vertex_color`。下面摘自 `03_shaders/main.cpp` 的 `vertex_shader_source`。

```glsl
#version 330 core
layout (location = 0) in vec3 a_pos;
layout (location = 1) in vec3 a_color;

out vec3 vertex_color;

void main()
{
    gl_Position = vec4(a_pos, 1.0);
    vertex_color = a_color;
}
```

由于我们不再使用 uniform 来传递片段的颜色了，现在改用 `vertex_color` 输出变量，我们也需要修改片段着色器。下面是同一示例的 `fragment_shader_source`。

```glsl
#version 330 core
in vec3 vertex_color;
out vec4 frag_color;

void main()
{
    frag_color = vec4(vertex_color, 1.0);
}
```

因为我们添加了另一个顶点属性，并且更新了 VBO 中的顶点数据布局，就必须重新配置顶点属性指针。更新后的 VBO 内存中的数据现在看起来像这样：

![](../img/01/05/vertex_attribute_pointer_interleaved.png)

知道了现在的布局，我们就可以使用 `glVertexAttribPointer` 更新顶点格式。当前 VAO 会记下属性格式、字节偏移和当时绑定的 VBO。调用 `glEnableVertexAttribArray` 启用后，绘制时才会从数组读取该属性。下面摘自默认渐变示例的 `03_shaders/main.cpp`。

```c++
    constexpr GLsizei vertex_stride{6 * static_cast<GLsizei>(sizeof(float))};
    constexpr auto color_offset{3 * sizeof(float)};

    // OpenGL: attribute 0 解释顶点位置，layout(location = 0) 与这里的 index 必须一致。
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, vertex_stride, nullptr);
    glEnableVertexAttribArray(0);

    // OpenGL: attribute 1 解释顶点颜色，偏移 3 个 float 后读取同一份 VBO 中的数据。
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, vertex_stride,
                          reinterpret_cast<const void*>(color_offset));
    glEnableVertexAttribArray(1);
```

`glVertexAttribPointer` 函数的前几个参数比较明了。这次我们配置属性位置值为 1 的顶点属性。颜色值由三个 `float` 分量组成，类型参数是 `GL_FLOAT`。归一化参数控制整数存储转换成浮点属性的方式，对这里的浮点数据没有影响。

由于我们现在有两个交错排列的顶点属性，不得不重新计算**步长**值。为获得数组中下一个顶点的同一属性值（比如位置向量的下一个 `x` 分量），我们必须向后移动六个 `float`，其中 3 个是位置值，另外 3 个是颜色值。这使步长值为 `6 * sizeof(float)` 字节，本例中为 24 字节。仓库代码用 `constexpr GLsizei vertex_stride{6 * static_cast<GLsizei>(sizeof(float))};` 表达这一点。

同样，这次我们必须指定一个**偏移量**。对于每个顶点来说，位置属性在前，所以它的偏移量是 0，用 `nullptr` 表示。颜色属性紧随位置数据之后，偏移量就是 `3 * sizeof(float)`，在本例中是 12 字节。此时绑定了 VBO，OpenGL 会把最后一个参数解释为缓冲中的字节偏移。[OpenGL 3.3 Core §2.8](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)

运行程序，你应该会看到类似下图的三色渐变。原图左下角是绿色、右下角是红色；仓库示例的两个角颜色相反，顶部仍偏蓝。

![](../img/01/05/shaders3.png)

如果你在哪卡住了，可以在[这里](https://learnopengl.com/code_viewer_gh.php?code=src/1.getting_started/3.2.shaders_interpolation/shaders_interpolation.cpp)查看源码。

这张图片可能和你预想的不同，因为我们只提供了三个顶点颜色，而图中出现了平滑的颜色过渡。这是**片段插值**（Fragment Interpolation）的结果。当渲染一个三角形时，光栅化（Rasterization）阶段通常会产生比原来指定的顶点更多的片段。光栅化器会根据片段在三角形中的相对位置，为片段着色器计算相应的输入值。

基于这些位置，光栅化器会**插值**（Interpolate）片段着色器的颜色输入。比如说，我们有一个线段，上面的端点是绿色的，下面的端点是蓝色的。在本例各顶点裁剪坐标 `w` 相同的条件下，如果片段在这条边上距蓝色端 70% 的位置，它的输入颜色就是 30% 蓝加 70% 绿。

这正是在这个三角形中发生的事。我们有三个顶点和对应的三个颜色，从图里三角形覆盖的像素来看，可能有数以万计的片段，具体数量随实际投影大小而变。如果仔细看这些颜色，你会看到红色先变为紫色，再变为蓝色。这个例子的颜色使用默认的 `smooth` 插值。若输入声明为 `flat`，则使用图元的激发顶点所输出的值。[GLSL 3.30 §4.3.4](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf) · [OpenGL 3.3 Core §3.6.1](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)

> **分层解释：** 顶点着色器为每个顶点写出 `vertex_color`。光栅化阶段按插值限定为片段计算输入，片段着色器读取这个值，再将颜色写到帧缓冲对应的输出。

> **进阶（透视校正插值）：** **斜着看尺子，近处的刻度在屏幕上占得更宽。** 图中红线画在尺子的正中间。左端靠近镜头时，沿照片走到蓝色虚线，只走过了尺子上较近的一部分。若按屏幕距离均分刻度，就会把红线画到蓝线上。透视校正插值用顶点的裁剪坐标调整权重，使画出来的颜色和纹理与物体表面的位置对应。

![平放时尺子的红色中线位于图像中央。斜放时近端刻度变宽，红线出现在两端屏幕中点的右侧。](../img/01/05/perspective_ruler.png)

**插值怎么算。** 本例的浮点颜色输入默认使用 `smooth`。光栅化器先按片段在**投影后的三角形**中的位置取权重，用它们分别加权各顶点的“颜色除以 `w`”和“1 除以 `w`”，再将前者除以后者。这里的 `w` 来自各顶点的裁剪坐标 `gl_Position.w`。本例三个 `w` 都是 1，沿边取屏幕中点，两端颜色便各占一半。[OpenGL 3.3 Core §3.6.1](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)

把同一个道理用在条纹地面的纹理坐标上。左图用透视校正采样，远处同样宽的地面条纹在画面中逐渐变窄。右图在屏幕上直接线性插值，每道条纹占据近似相同的屏幕间距。两图由本仓库按两种公式绘制。

![同一块条纹地面的模拟对照，左侧透视校正，右侧按屏幕坐标线性插值](../img/01/05/perspective_interpolation.png)

例如，边的近端 `w = 1`、属性为 0，远端 `w = 4`、属性为 1。物体上属性为 0.5 的中点投影到屏幕上全边的 80% 处。屏幕线性插值会在那里读到 0.8，透视校正插值读到 0.5。

## 我们自己的着色器类

编写、编译、管理着色器是件麻烦事。在着色器主题的最后，我们会写一个类来让我们的生活轻松一点，它可以从硬盘读取着色器，然后编译并链接它们，并对它们进行错误检测，这样用起来就方便多了。这也会让你了解该如何把目前所学的知识封装到一个抽象对象中。

为了学习方便，我们先把着色器类的声明放在头文件里。我们先来添加必要的头文件，并定义类结构。

> **本仓库示例**　下面是按仓库类整理的概念声明，实际定义放在 `03_shaders/files/main.cpp`。完整实现还用 `<fstream>` 打开文件、用 `<sstream>` 收集源码，并用 `<string>` 保存结果。

```c++
#ifndef OPENGL_LAB_SHADER_PROGRAM_H
#define OPENGL_LAB_SHADER_PROGRAM_H

#include <filesystem>

#include <glad/glad.h>

class shader_program {
public:
    shader_program(const std::filesystem::path& vertex_path,
                   const std::filesystem::path& fragment_path);
    shader_program(const shader_program&) = delete;
    shader_program& operator=(const shader_program&) = delete;
    ~shader_program();

    void use() const;
    void set_float(const char* name, float value) const;

private:
    GLuint program{};
};

#endif
```

> **重要：** 在上面的头文件顶部，用了几个**预处理指令**（Preprocessor Directives）。它们组成头文件保护，第一次包含时定义保护宏，同一个翻译单元再次包含时便跳过这段定义。不同翻译单元各自预处理，跨翻译单元的定义仍须遵守 C++ 的规则。

着色器类保存了着色器程序的句柄。它的构造函数需要顶点和片段着色器源码的文件路径，源码可以作为文本文件放在磁盘上。此外，我们还加入了一些工具函数。`use()` 用来激活着色器程序，`set_float()` 查询一个 uniform 的位置并设置它的值。底本的布尔和整型 setter 在下文一并解释。

> **职责边界：** 内嵌着色器示例把编译和链接放在同一源文件的辅助函数里，这样翻开一个 `main.cpp` 就能读完整流程。文件版还需负责读取文件、持有程序和释放句柄，所以把这些职责放到着色器类中，再由窗口处理何时加载、校验和替换程序。

> **补充（程序对象的生命周期）**　仓库的类独占程序句柄，在调用线程仍有当前 OpenGL 上下文时由析构函数调用 `glDeleteProgram`。如果程序仍在使用，OpenGL 会在停用后释放它。[OpenGL 3.3 Core §2.11.2](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)

### 从文件读取

我们使用 C++ 文件流读取着色器内容，储存到 `std::string` 对象里。下面是 `01_getting_started__03_shaders_files` 中 `03_shaders/files/main.cpp` 的读取函数，构造函数会对两个文件各调用一次。

```c++
std::string read_source(const std::filesystem::path& path) {
    std::ifstream input{path};
    if (!input.is_open()) {
        throw std::runtime_error{"Cannot open shader: " + path.string()};
    }
    std::ostringstream source;
    std::string line;
    while (std::getline(input, line)) {
        source << line << '\n';
    }
    if (input.bad() || !input.eof() || !source) {
        throw std::runtime_error{"Cannot read shader: " + path.string()};
    }
    return source.str();
}
```

`ifstream` 打开文件，`getline` 逐行读取，再把每行及其换行符写入字符串流。`str()` 返回保存了源码的字符串；文件流离开作用域便关闭，返回的字符串仍有效。底本使用 `rdbuf()` 将文件缓冲写入另一个流，并为文件流设置 `failbit | badbit` 异常掩码。本例使用 `getline`，正常读到文件尾时再读取也会使流退出循环，所以读完后检查是否到达 EOF、是否发生底层错误以及字符串流的状态。打开或读取出错时抛出异常，入口报告路径与失败原因。

下一步，我们需要编译和链接着色器。注意，我们也会检查编译或链接是否失败。如果失败，就打印对应的错误日志。调试的时候，这些日志有助于找到出错的位置。

首先分别编译两个阶段。下面是同一个 `files/main.cpp` 的阶段编译函数。`glShaderSource` 的第二个参数 `1` 表示一段源码，最后的 `nullptr` 表示字符串以空字符结尾。驱动在调用期间复制文本。编译后通过 `GL_COMPILE_STATUS` 查看结果；失败时用着色器对象查询编译日志。

```c++
GLuint compile_shader(GLenum stage, const char* source, const std::filesystem::path& path) {
    // OpenGL: shader 对象保存一个阶段的源码及编译结果。
    const GLuint shader{glCreateShader(stage)};
    if (shader == 0U) {
        std::cerr << "Cannot create shader: " << path << '\n';
        return 0U;
    }
    // OpenGL: 驱动在调用期间复制以空字符结尾的源码。
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);
    GLint compiled{GL_FALSE};
    // OpenGL: 编译诊断保存在 shader 对象上。
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (compiled == GL_TRUE) {
        return shader;
    }
    std::array<char, 2048> log{};
    glGetShaderInfoLog(shader, static_cast<GLsizei>(log.size()), nullptr, log.data());
    std::cerr << "Compile failed: " << path << '\n' << log.data() << '\n';
    glDeleteShader(shader);
    return 0U;
}
```

接着用构造函数把读文件、编译和链接连起来。先用 `c_str()` 把两段字符串交给编译函数，两个阶段成功后，创建一个程序并把它们附加进去。`glLinkProgram` 检查阶段接口并链接程序，链接状态和日志都从**程序对象**查询。代码用 `glDeleteShader` 将阶段对象标记为待删除，若还附加在程序上则会延迟释放。

```c++
    shader_program(const std::filesystem::path& vertex_path,
                   const std::filesystem::path& fragment_path) {
        const std::string vertex_source{read_source(vertex_path)};
        const std::string fragment_source{read_source(fragment_path)};
        const GLuint vertex{compile_shader(GL_VERTEX_SHADER, vertex_source.c_str(), vertex_path)};
        if (vertex == 0U) {
            throw std::runtime_error{"Vertex shader unavailable"};
        }
        const GLuint fragment{
            compile_shader(GL_FRAGMENT_SHADER, fragment_source.c_str(), fragment_path)};
        if (fragment == 0U) {
            glDeleteShader(vertex);
            throw std::runtime_error{"Fragment shader unavailable"};
        }
        // OpenGL: 链接器检查两个阶段的接口，生成供绘制使用的程序。
        program = glCreateProgram();
        if (program != 0U) {
            glAttachShader(program, vertex);
            glAttachShader(program, fragment);
            glLinkProgram(program);
        }
        // OpenGL: 标记两个阶段待删除，程序释放时其附件也会释放。
        glDeleteShader(vertex);
        glDeleteShader(fragment);
        if (program == 0U) {
            throw std::runtime_error{"Cannot create shader program"};
        }
        GLint linked{GL_FALSE};
        glGetProgramiv(program, GL_LINK_STATUS, &linked);
        if (linked != GL_TRUE) {
            std::array<char, 2048> log{};
            glGetProgramInfoLog(program, static_cast<GLsizei>(log.size()), nullptr, log.data());
            glDeleteProgram(program);
            std::cerr << "Link failed: " << vertex_path << " + " << fragment_path << '\n';
            throw std::runtime_error{log.data()};
        }
    }
```

例如，两阶段若把同一个活动 uniform 分别声明成 `float` 和 `vec3`，它们各自可能编译成功，组装到同一个程序时才会报类型冲突。此时应检查链接日志。若第二阶段编译失败，本例先释放第一阶段；若程序链接失败，构造函数会在抛出异常前释放程序。[OpenGL 3.3 Core §2.11.1–2.11.2](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)

`use` 函数非常简单，调用 `glUseProgram` 来激活程序。下面摘自 `files/main.cpp`。

```c++
    void use() const {
        glUseProgram(program);
    }
```

Uniform 的 setter 函数也很类似。它先查询位置，再查这个活动 uniform 的声明类型。`glGetUniformLocation` 返回的位置用于写值；`glGetUniformIndices` 返回的索引用于通过 `glGetActiveUniformsiv` 查询 `GL_UNIFORM_TYPE`。只有查到活动变量且类型为 `GL_FLOAT` 时，才会调用 `glUniform1f`。下面摘自 `files/main.cpp`。与前面演示的一样，调用 setter 前要先用 `use()` 激活程序。[OpenGL 3.3 Core §2.11.4](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)

```c++
    void set_float(const char* name, float value) const {
        // OpenGL: 位置用于写值，活动 uniform 的索引用于查询声明类型。
        const GLint location{glGetUniformLocation(program, name)};
        if (location == -1) {
            throw std::runtime_error{std::string{"Missing active uniform: "} + name};
        }
        GLuint index{GL_INVALID_INDEX};
        glGetUniformIndices(program, 1, &name, &index);
        if (index == GL_INVALID_INDEX) {
            throw std::runtime_error{std::string{"Cannot query uniform type: "} + name};
        }
        GLint type{};
        glGetActiveUniformsiv(program, 1, &index, GL_UNIFORM_TYPE, &type);
        if (type != static_cast<GLint>(GL_FLOAT)) {
            throw std::runtime_error{std::string{"Expected float uniform: "} + name};
        }
        // OpenGL: 仅在位置和类型都符合约定后向当前程序写值。
        glUniform1f(location, value);
    }
```

底本用于布尔和整型的 setter 也经过名称查询这一步。下面是概念写法，假定目标程序已经激活，`location` 是在该程序中查到并检查过的位置。

| GLSL 类型 | 取到位置后如何写值 |
| --- | --- |
| `bool` | `glUniform1i(location, value ? 1 : 0)` |
| `int` | `glUniform1i(location, value)` |
| `float` | `glUniform1f(location, value)` |

现在我们就写完了一个可用的[着色器类](https://learnopengl.com/code_viewer_gh.php?code=includes/learnopengl/shader_s.h)。使用它很简单，只要创建一个着色器对象，就可以激活它、设置 uniform 并绘制。底本在循环中示范这些调用。文件版把读取、编译、链接和错误检查封装在着色器对象中，`load_shader` 负责激活程序并设置案例需要的固定亮度。默认程序在循环前设置，之后每次拖入文件并成功替换程序才重新设置。下面摘自 `files/main.cpp`。

```c++
std::unique_ptr<shader_program> load_shader(const std::filesystem::path& vertex_path,
                                            const std::filesystem::path& fragment_path) {
    auto shader{std::make_unique<shader_program>(vertex_path, fragment_path)};
    shader->use();
    shader->set_float("brightness", 1.0F);
    return shader;
}
```

接下来是同一个 `draw_triangle` 函数的绘制循环。前面已经绑定 VAO 并激活了程序，循环里清空颜色缓冲、绘制并交换缓冲。

```c++
    // GLFW: Esc 和系统关闭按钮都通过窗口关闭标志结束循环。
    while (glfwWindowShouldClose(window) == GLFW_FALSE) {
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
            glfwSetWindowShouldClose(window, GLFW_TRUE);
        }
        // OpenGL: 清空颜色缓冲，再使用当前程序和 VAO 绘制三个顶点。
        glClearColor(0.08F, 0.10F, 0.14F, 1.0F);
        glClear(GL_COLOR_BUFFER_BIT);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        // GLFW: 展示本帧并分发窗口事件。
        glfwSwapBuffers(window);
        glfwPollEvents();
    }
```

片段着色器用 `brightness` 乘以插值后的 RGB。亮度为 1 时保留渐变，把上面的 `set_float` 参数改成 `0.5F` 并重新构建，可以看到三角形变暗。

我们把顶点和片段着色器储存为 [triangle.vs](../../apps/01_getting_started/03_shaders/files/triangle.vs) 和 [triangle.fs](../../apps/01_getting_started/03_shaders/files/triangle.fs)。可以用自己喜欢的名字为着色器文件命名，`.vs` 和 `.fs` 作为扩展名很直观。实际编译阶段由传给 `glCreateShader` 的枚举值决定。

你可以在[这里](https://learnopengl.com/code_viewer_gh.php?code=src/1.getting_started/3.3.shaders_class/shaders_class.cpp)找到使用[新着色器类](https://learnopengl.com/code_viewer_gh.php?code=includes/learnopengl/shader_s.h)的源代码。注意你可以点击源码中的着色器文件路径来查看每一个着色器的源代码。

## 练习

1. 修改顶点着色器让三角形上下颠倒：[参考解答](https://learnopengl.com/code_viewer.php?code=getting-started/shaders-exercise1)
2. 使用 uniform 定义一个水平偏移量，在顶点着色器中使用这个偏移量把三角形移动到屏幕右侧：[参考解答](https://learnopengl.com/code_viewer.php?code=getting-started/shaders-exercise2)
3. 使用 `out` 关键字把顶点位置输出到片段着色器，并将片段的颜色设置为与顶点位置相等（来看看连顶点位置值都在三角形中被插值的结果）。做完这些后，尝试回答下面的问题：为什么在三角形的左下角是黑的？[参考解答](https://learnopengl.com/code_viewer.php?code=getting-started/shaders-exercise3)

完成后可以从仓库根目录运行三个对应目标作对照。先观察第一个三角形的顶点朝向，再看第二个三角形相对默认示例的位置。第三个示例重点观察左下角附近的颜色，并检查这个位置的 `a_pos` 各分量。

```powershell
.\build\mingw-gcc-debug\apps\01_getting_started\03_shaders\01_getting_started__03_shaders_exercise1.exe
.\build\mingw-gcc-debug\apps\01_getting_started\03_shaders\01_getting_started__03_shaders_exercise2.exe
.\build\mingw-gcc-debug\apps\01_getting_started\03_shaders\01_getting_started__03_shaders_exercise3.exe
```

<details>
<summary>查看三个练习的实测画面与解答</summary>

下图取自本仓库三个练习的 MinGW GCC Release 窗口，客户区均为 400×300 像素。

| 练习 1 · 上下颠倒 | 练习 2 · 水平偏移 | 练习 3 · 位置作为颜色 |
| --- | --- | --- |
| ![蓝色顶点朝下](../img/01/05/local_exercise1.png) | ![三角形移到右半边](../img/01/05/local_exercise2.png) | ![左下部为黑色，向右渐红，向上渐绿](../img/01/05/local_exercise3.png) |

1. 顶点着色器把位置的 `y` 分量取反。蓝色仍跟着原来的顶点，因而从上方移到了下方。
2. 这里的 `w` 为 1，整个视口在标准化设备坐标中宽 2 个单位。水平加上 0.5，三角形就向右移动了视口宽度的四分之一，即 100 像素。偏移量保持不变，程序只需在激活后上传一次。
3. **先插值位置，再用插值结果作为颜色。** 左下区域内的 `x` 和 `y` 都是负数，`z` 始终为 0。写入本例的无符号归一化颜色缓冲时，负分量被限制为 0，三个通道都为 0，所以这一片是黑色。试想如果先在顶点处把负数改成 0，再插值，黑色区域还会一样大吗？

</details>

## 本仓库示例

本节的 `03_shaders/main.cpp` 包含逐顶点颜色和动态 uniform 两种绘制方式。`03_shaders/files/main.cpp` 演示外部 GLSL 文件与程序对象的生命周期。三个独立练习的参考代码位于同目录的 [exercise1.cpp](../../apps/01_getting_started/03_shaders/exercise1.cpp)、[exercise2.cpp](../../apps/01_getting_started/03_shaders/exercise2.cpp) 和 [exercise3.cpp](../../apps/01_getting_started/03_shaders/exercise3.cpp)。

- 匿名命名空间内嵌 `vertex_shader_source`（`a_pos` + `a_color` 两个属性，`out vec3 vertex_color`）和 `fragment_shader_source`（`in vec3 vertex_color`，`out vec4 frag_color`）。
- 顶点数据是「位置 + 颜色」交错排列的 6 个 float 一组（`std::array<float, 18>`），三个顶点分别以红、绿、蓝分量为主。
- 两个顶点属性分别用 `glVertexAttribPointer(0, ...)` 和 `glVertexAttribPointer(1, ...)` 配置，步长 `6 * sizeof(float)`，颜色属性偏移 `3 * sizeof(float)`。
- 默认模式的渲染循环不设置颜色 uniform：颜色完全由顶点数据经 GPU 插值产生，`glDrawArrays(GL_TRIANGLES, 0, 3)` 绘制一个渐变三角形。
- 辅助函数 `compile_shader` / `create_shader_program`、输入处理 `process_input`（Esc 退出）、视口回调 `framebuffer_size_callback` 沿用上一节的流程。

首帧和缩放后都需要用[帧缓冲的像素尺寸](https://www.glfw.org/docs/3.4/window_guide.html#window_fbsize)设置视口。首帧主动调用 `glfwGetFramebufferSize`，后续由回调接收新尺寸。试着把窗口拉宽，三角形仍占视口宽度的一半，但它的像素宽高比会变化。要保持形状，还需要调整投影或限制视口的宽高比。

构建并运行（以 MinGW GCC Debug preset 为例，需要先确保 `ucrt64/bin` 在 PATH 中）：

```powershell
conan install . -of build/mingw-gcc-debug -pr:h conan/profiles/mingw-gcc -pr:b conan/profiles/mingw-gcc -s build_type=Debug --build=missing
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug
```

```powershell
.\build\mingw-gcc-debug\apps\01_getting_started\03_shaders\01_getting_started__03_shaders.exe
```

启动时显示逐顶点颜色渐变。按空格切到动态绿色，再按一次回到渐变。按 Esc 退出。另一个目标演示外部 GLSL 文件。

```powershell
.\build\mingw-gcc-debug\apps\01_getting_started\03_shaders\01_getting_started__03_shaders_files.exe
```

文件版默认读取本示例的 `files/triangle.vs` 和 `files/triangle.fs`。可以将一个 `.vs` 或 `.fs` 文件拖入窗口替换对应阶段，也可以一次拖入各一个文件来替换两个阶段。单独替换时，另一个阶段沿用当前文件。修改文件后可再次拖入以重新加载。自选文件可以从随示例提供的 GLSL 改起，按以下接口配合文件版的绘制代码。

- VAO 在位置 0 提供 `vec3` 顶点位置，在位置 1 提供 `vec3` 顶点颜色。顶点着色器在对应位置接收要用的属性，并写入 `gl_Position`。
- 片段着色器使用的阶段输入须与顶点着色器对应的输出匹配。向窗口绘制颜色时，将 RGBA 颜色写到片段输出位置 0。
- 在着色器中声明 `uniform float brightness;`，并让它参与输出计算，确保链接后是活动 uniform。应用会给它写入 `1.0F`。找不到活动的 `brightness` 或查询到的类型与 `float` 不符时，候选程序会校验失败。

启动时若默认文件加载或校验失败，程序会报告错误并退出。运行中拖入的文件若读取、编译、链接或校验失败，窗口会继续用上一个成功加载的程序绘制，并在标题和控制台报告结果。

## 本章整体回顾

把本节放在整个「入门」章节的学习路径里看：

```mermaid
flowchart LR
    A["顶点数据（位置 + 颜色）"] --> B["VBO 上传"]
    B --> C["VAO 记录属性解释"]
    C --> D["顶点着色器（a_pos / a_color）"]
    D --> E["光栅化（片段插值）"]
    E --> F["片段着色器（vertex_color）"]
    F --> G["帧缓冲 / 屏幕"]
```

- 上一节我们第一次配置了 VBO、VAO 和着色器程序，但着色器只是「照着抄」；本节真正理解了 GLSL 的结构：版本声明、`in`/`out`、uniform、`main`。
- 本节最重要的两个新概念：一是**着色器间数据传递**（`out` 变量 → 下一个阶段的 `in` 变量，按名称、类型与插值限定在链接时对接）；二是**片段插值**——正是它让「3 个顶点颜色」变成「表面平滑渐变」。
- 同时我们学会了在顶点数据里塞进更多属性（位置 + 颜色），并相应地调整步长和偏移量——这是后面「纹理坐标」等更多属性的模板。
- 下一节「纹理」会把「更多属性」的套路再推进一步：给每个顶点加上纹理坐标，让片段着色器从图片上采样颜色。纹理坐标同样是逐顶点数据，同样会被 GPU 插值——你会发现插值这个概念在纹理里起着核心作用。

[下一节：纹理](06_textures.md)
