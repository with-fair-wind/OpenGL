# 高级 GLSL

| 项目 | 信息 |
| --- | --- |
| 原文 | [Advanced-GLSL](https://learnopengl.com/Advanced-OpenGL/Advanced-GLSL) |
| 作者 | Joey de Vries |
| 翻译 | Krasjet |
| 校对 | AoZhang |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/04%20Advanced%20OpenGL/08%20Advanced%20GLSL/) |
| 本仓库示例 | [`apps/04_advanced_opengl/08_advanced_glsl/main.cpp`](../../apps/04_advanced_opengl/08_advanced_glsl/main.cpp) |

这一小节并不会向你展示非常先进非常酷的新特性，也不会对场景的视觉质量有显著的提高。但是，这一节会或多或少涉及GLSL的一些有趣的地方以及一些很棒的技巧，它们可能在今后会帮助到你。简单来说，它们就是在组合使用OpenGL和GLSL创建程序时的一些**最好要知道的东西**，和一些**会让你生活更加轻松的特性**。

我们将会讨论一些有趣的**内建变量**(Built-in Variable)，管理着色器输入和输出的新方式以及一个叫做**Uniform缓冲对象**(Uniform Buffer Object)的有用工具。

> **补充（职责分工）**　**GLSL 内建变量、阶段接口块和 uniform 块解决三类问题：阶段语义、数据组织和多程序共享参数。** 它们都出现在 shader 中，但来源、可写性和更新方式不同。OpenGL/GLSL 规范定义这些接口，驱动负责编译链接和数据读取，应用负责缓冲布局与绑定，GLFW 只提供有效上下文。

```mermaid
flowchart LR
    A[顶点属性与内建输入] --> B[顶点着色器]
    B -->|接口块 插值| C[片段着色器与内建输入]
    D[CPU 写共享 UBO] --> E[上下文 binding point]
    E --> F[各 program 的 uniform block]
    F --> B
    C --> G[颜色和可选深度输出]
```

## GLSL 的内建变量

如果需要当前着色器以外的数据，我们通常需要将数据传进来。我们已经学会使用顶点属性、uniform 和采样器来完成这一任务了。然而，除此之外，GLSL 还定义了一些以 `gl_` 为前缀的变量。我们已经在前面的教程中接触过其中的两个了，顶点着色器的输出向量 `gl_Position` 和片段着色器的输入 `gl_FragCoord`。

`gl_` 前缀为语言保留。已经见过 `gl_Position` 和 `gl_FragCoord`，这里继续研究点大小、顶点编号、朝向和深度输出。它们不是需要应用自行查询位置再上传的普通 uniform；完整名单可查[内建变量资料](https://wikis.khronos.org/opengl/Built-in_Variable_(GLSL))，语义以本例 GLSL 3.30 为准。

### 顶点着色器变量

`gl_Position` 是最终顶点处理阶段的齐次裁剪空间输出，后面还会经历裁剪、透视除法和视口映射。不要把其中 z 分量直接当世界距离。没有后续几何阶段时，由顶点着色器提供该输出。

#### gl_PointSize

我们能够选用的其中一个图元是`GL_POINTS`，如果使用它的话，每一个顶点都是一个图元，都会被渲染为一个点。我们可以通过OpenGL的`glPointSize`函数来设置渲染出来的点的大小，但我们也可以在顶点着色器中修改这个值。

GLSL定义了一个叫做`gl_PointSize`输出变量，它是一个`float`变量，你可以使用它来设置点的宽高（像素）。在顶点着色器中修改点的大小的话，你就能对每个顶点设置不同的值了。

在顶点着色器中修改点大小的功能默认是禁用的，如果你需要启用它的话，你需要启用OpenGL的`GL_PROGRAM_POINT_SIZE`。下面的摘录来自 `08_advanced_glsl/main.cpp`。

```cpp
    glEnable(GL_PROGRAM_POINT_SIZE);
```

一个简单的例子就是用裁剪空间位置的 z 值来设置点的大小。把顶点的位置变换到裁剪空间之后，我们让 `gl_PointSize` 随 `gl_Position.z` 增加。试着远离这些点。在本例使用的常规透视投影下，当 z 为正且在实现支持的点大小范围内时，你会看到这些点随着观察者远离而变大。

```glsl
    gl_Position = projection * view * model * vec4(a_pos, 1.0);
    gl_PointSize = demo_mode == 1 ? clamp(gl_Position.z * 2.0, 1.0, 32.0)
                                  : 5.0 + float(gl_VertexID % 8);
```

> **补充（距离与点大小）**　裁剪空间的 z 并不等于观察者到顶点的距离，也可能为负。点大小必须为正。若要模拟透视下的粒子，应按观察空间的深度计算投影尺寸，并限制大小范围。第 1 页左侧将裁剪空间 z 乘以 2，限制在 1 到 32 之间。实际点大小还受实现支持的范围限制。

![上游教学图：advanced_glsl_pointsize.png](../img/04/08/advanced_glsl_pointsize.png)

你可以想到，对每个顶点使用不同的点大小，会在粒子生成之类的技术中很有意思。

#### gl_VertexID

`gl_Position`和`gl_PointSize`都是**输出变量**，因为它们的值是作为顶点着色器的输出被读取的。我们可以对它们进行写入，来改变结果。顶点着色器还为我们提供了一个有趣的**输入变量**，我们只能对它进行读取，它叫做`gl_VertexID`。

这是只读整数输入。非索引 `glDrawArrays` 时包含 `first` 引入的顶点编号，并不是总从零开始的“本次执行计数”；索引绘制时来自对应顶点索引（还应考虑具有 base-vertex 的调用）。重复索引可以使多次顶点引用拥有相同 ID，驱动也可能复用顶点处理结果，不能用它统计真实 shader 调用次数。

第 1 页右侧在大小表达式中读取该 ID。它也可以用于按顶点编号生成颜色或查询程序定义的数据，但访问数组时仍必须保证边界；后面几何篇使用实际颜色属性演示跨阶段传递，与这里的编号输入区分开。

### 片段着色器变量

![本仓库第 1 页实测，左右分别按裁剪空间 z 和顶点编号设置点大小](../img/04/08/08_advanced_glsl.png)

在片段着色器中，我们也能访问到一些有趣的变量。GLSL提供给我们两个有趣的输入变量，分别是 `gl_FragCoord` 和 `gl_FrontFacing`。

片段输入反映光栅化结果。前面的顶点 ID 与这里的窗口坐标不具有一对一关系，三角形会生成很多片段。

#### gl_FragCoord

`gl_FragCoord.xy` 是窗口坐标，默认左下为原点，像素中心通常位于半整数；z 是窗口深度，w 与插值后的齐次倒数有关。视口有偏移、使用高 DPI 帧缓冲时，不能直接用固定 800 来判断左右。

通过利用片段着色器，我们可以根据片段的窗口坐标，计算出不同的颜色。`gl_FragCoord` 的一个常见用处是对比不同片段计算的视觉输出效果，这在技术演示中可以经常看到。比如说，我们能够将屏幕分成两部分，在窗口的左侧渲染一种输出，在窗口的右侧渲染另一种输出。

如果帧缓冲宽度是 800 像素，当一个片段的 x 坐标小于 400 时，它就在窗口的左侧，所以我们给它一个不同的颜色。

```glsl
    if (demo_mode == 2) color = gl_FragCoord.x < split_x ? vec3(1,0,0) : vec3(0,1,0);
```

> **本仓库示例**　第 2 页右侧用 `gl_FragCoord.x` 与右视口的中线比较。初始窗口宽 1000 像素，右视口从 x = 500 开始，分界在 x = 750。移动摄像机让同一个箱子穿过中线，就能看到它的一部分变红，另一部分变绿。

```cpp
            // OpenGL: gl_FragCoord 是整个窗口的坐标，分界线要加上视口原点。
            glUniform1f(split_uniform, static_cast<float>(x) + 0.5F * static_cast<float>(size));
```

![上游教学图：advanced_glsl_fragcoord.png](../img/04/08/advanced_glsl_fragcoord.png)

我们现在会计算出两个完全不同的片段着色器结果，并将它们显示在窗口的两侧。举例来说，你可以将它用于测试不同的光照技巧。

![本仓库第 2 页实测，右侧按窗口横坐标分色](../img/04/08/frag_coord.png)

#### gl_FrontFacing

片段着色器另外一个很有意思的输入变量是 `gl_FrontFacing`。在[面剔除](04_face_culling.md)教程中，我们提到 OpenGL 能够根据顶点的环绕顺序来决定一个面是正向面还是背向面。`gl_FrontFacing` 就是告诉我们当前片段属于哪一面的只读布尔变量。如果用 `GL_CULL_FACE` 开启面剔除，剔除了背面，就看不到箱子内部的背面片段了。

`gl_FrontFacing`变量是一个`bool`，如果当前片段是正向面的一部分那么就是`true`，否则就是`false`。比如说，我们可以这样子创建一个立方体，在内部和外部使用不同的纹理。

```glsl
    if (demo_mode == 3) {
        vec3 p = fragment_in.local_pos;
        vec3 axis = abs(p);
        vec2 uv = axis.x > axis.y && axis.x > axis.z ? p.zy :
                  axis.y > axis.z ? p.xz : p.xy;
        color = gl_FrontFacing ? texture(front_texture, uv + 0.5).rgb
                               : texture(back_texture, uv + 0.5).rgb;
    }
```

如果我们往箱子里面看，就能看到使用的是不同的纹理。

![上游教学图：advanced_glsl_frontfacing.png](../img/04/08/advanced_glsl_frontfacing.png)

> **本仓库示例**　第 3 页把两张 2×2 的棋盘纹理分别绑定到单元 0、1。左边剔除背面，显示朝外的暖色纹理。右边剔除正面，露出朝内的蓝色纹理。这样从同一个视角就能检查两种结果。切换剔除对象不会改变正反面的定义。

```cpp
            if (page_index == 2U) {
                glEnable(GL_CULL_FACE);
                // OpenGL: 右侧剔除外表面，显示背向摄像机的内壁。
                glCullFace(side == 0 ? GL_BACK : GL_FRONT);
            }
```

![本仓库第 3 页实测，正面和背面分别采样两张纹理](../img/04/08/facing.png)

#### gl_FragDepth

输入变量`gl_FragCoord`能让我们读取当前片段的窗口空间坐标，并获取它的深度值，但是它是一个**只读**(Read-only)变量。我们不能修改片段的窗口空间坐标，但实际上修改片段的深度值还是可能的。GLSL提供给我们一个叫做`gl_FragDepth`的输出变量，我们可以使用它来在着色器内设置片段的深度值。

`gl_FragCoord.z` 只读，`gl_FragDepth` 是可写深度输出。如果 shader 完全不静态写该变量，默认使用光栅化深度；一旦静态写入，就必须在所有实际执行路径上提供定义的值，不能在某个分支没写时指望自动回退。

```glsl
    gl_FragDepth = demo_mode == 4 ? 0.5 : gl_FragCoord.z;
```

举个例子，如果将深度值设为 0.0，在默认的深度范围和 `GL_LESS` 下，它会通过与任何正深度的比较。第 4 页右边让所有片段写 0.5。只要一个位置已经写入了 0.5，后来即使画的是更近的面，也通不过严格小于的比较。看一看两组箱子重叠处的颜色。

![本仓库第 4 页实测，原始深度与固定深度](../img/04/08/frag_depth.png)

然而，由我们自己设置深度值有一个很大的缺点。OpenGL 可能无法在片段着色器运行**之前**得知片段将拥有的深度值，这会限制[深度测试](01_depth_testing.md)一节介绍的提前剔除机会。具体能做哪些优化还取决于实现。

上游还介绍**保守深度**条件。它属于 OpenGL 4.2 / `ARB_conservative_depth`，不能直接塞进本例 `#version 330 core` 作为核心功能：

| 布局条件 | 对实际写入值的约束 |
| --- | --- |
| `depth_any` | 可任意改变，默认情况 |
| `depth_greater` | 不小于原始深度 |
| `depth_less` | 不大于原始深度 |
| `depth_unchanged` | 等于原始深度 |

概念语法为 `layout(depth_greater) out float gl_FragDepth;`，要求相应版本或扩展。比如在完整路径中写入 `gl_FragCoord.z + 0.1`，并确保符合声明，能为实现提供单调性信息；是否能提前拒绝还取决于深度比较方向。这不是“添加限定符必然恢复全部 early-Z”的开关。

例如使用 `GL_LESS` 时，如果原始深度已经不小于缓冲中的值，而 `depth_greater` 又保证新值不会更小，那么它仍然不能通过测试。反过来，如果新值可能更小，就不能单凭原始深度作出这个判断。

## 接口块

到目前为止，每当我们希望从顶点着色器向片段着色器发送数据时，我们都声明了几个对应的输入/输出变量。将它们一个一个声明是着色器间发送数据最简单的方式了，但当程序变得更大时，你希望发送的可能就不只是几个变量了，它还可能包括数组和结构体。

为了帮助我们管理这些变量，GLSL 为我们提供了一个叫做**接口块**（Interface Block）的东西，方便我们将这些变量组合起来。接口块的声明和 `struct` 有点相像。根据它是输入块还是输出块，我们分别使用 `in` 或 `out` 关键字来定义它。

先在顶点着色器里声明一个输出接口块。这里用 `VertexData` 作为块名，用 `vertex_out` 作为实例名。我们像访问结构体一样写入它的 `local_pos` 成员。

```glsl
#version 330 core
layout (location = 0) in vec3 a_pos;
layout (std140) uniform Matrices {
    mat4 projection;
    mat4 view;
};
uniform mat4 model;
uniform int demo_mode;
out VertexData {
    vec3 local_pos;
} vertex_out;
void main()
{
    vertex_out.local_pos = a_pos;
    gl_Position = projection * view * model * vec4(a_pos, 1.0);
    gl_PointSize = demo_mode == 1 ? clamp(gl_Position.z * 2.0, 1.0, 32.0)
                                  : 5.0 + float(gl_VertexID % 8);
}
```

之后，我们还需要在下一个着色器，即片段着色器中，定义一个输入接口块。注意我们使用了同样的块名，但实例名变成了 `fragment_in`。

```glsl
#version 330 core
in VertexData {
    vec3 local_pos;
} fragment_in;
uniform int demo_mode;
uniform float split_x;
uniform sampler2D front_texture;
uniform sampler2D back_texture;
out vec4 frag_color;
void main()
{
    vec3 color = mix(vec3(1.0, 0.35, 0.2), vec3(1.0, 0.8, 0.1), fragment_in.local_pos.z + 0.5);
    if (demo_mode == 2) color = gl_FragCoord.x < split_x ? vec3(1,0,0) : vec3(0,1,0);
    if (demo_mode == 3) {
        vec3 p = fragment_in.local_pos;
        vec3 axis = abs(p);
        vec2 uv = axis.x > axis.y && axis.x > axis.z ? p.zy :
                  axis.y > axis.z ? p.xz : p.xy;
        color = gl_FrontFacing ? texture(front_texture, uv + 0.5).rgb
                               : texture(back_texture, uv + 0.5).rgb;
    }
    gl_FragDepth = demo_mode == 4 ? 0.5 : gl_FragCoord.z;
    frag_color = vec4(color * (0.7 + 0.3 * abs(fragment_in.local_pos.y) * 2.0), 1.0);
}
```

> **补充（接口匹配）**　块名和成员定义参与跨阶段匹配，实例名只是本阶段访问用的名字，可以不同。仅块名相同而成员类型、顺序、数组或相关限定不兼容，仍会链接失败。

本例顶点输出 `VertexData` 的 `vertex_out`，片段输入同名块的 `fragment_in`；通过实例访问成员。它没有把数据变成 UBO，数据仍按顶点输出、光栅化插值、片段输入的路径传递。几何阶段输入则会成为按图元排列的数组，下一篇展开。

## Uniform 缓冲对象

我们已经使用 OpenGL 很长时间了，学会了一些很酷的技巧，但也遇到了一些很麻烦的地方。比如说，当使用多个着色器程序时，尽管许多 uniform 变量的值都是相同的，我们还是需要逐个设置它们。有没有办法只设置一次呢？

OpenGL 为我们提供了一个叫做 **Uniform 缓冲对象**（UBO）的工具。我们可以将这些变量放在一个 uniform 块中，让不同程序中的块通过同一个绑定点访问同一份缓冲数据。

因为Uniform缓冲对象仍是一个缓冲，我们可以使用`glGenBuffers`取得缓冲名称，将它绑定到`GL_UNIFORM_BUFFER`缓冲目标，并将所有相关的uniform数据存入缓冲。在Uniform缓冲对象中储存数据是有一些规则的，我们将会在之后讨论它。首先，我们将使用一个简单的顶点着色器，将`projection`和`view`矩阵存储到所谓的**Uniform块**(Uniform Block)中。

```glsl
layout (std140) uniform Matrices {
    mat4 projection;
    mat4 view;
};
```

在我们大多数的例子中，我们都会在每个渲染迭代中，对每个程序设置`projection`和`view` Uniform矩阵。这是利用Uniform缓冲对象的一个非常完美的例子，因为现在我们只需要存储这些矩阵一次就可以了。

`Matrices` 中包含 **projection 和 view**，不是 projection 和 model；这是底本一句话的笔误。uniform block 的数据来源是缓冲，不能像普通 uniform 一样直接用 `glUniform*` 更新其中成员。没有块实例名时可以直接访问成员名。

你现在可能会在想 `layout (std140)` 这个语句是什么意思。它的意思是说，当前定义的 Uniform 块对它的内容使用一个特定的内存布局。这个语句设置了 **Uniform 块布局**（Uniform Block Layout）。

### Uniform 块布局

Uniform 块的内容是储存在一个缓冲对象中的，它实际上只是一块预留内存。因为这块内存并不会保存它具体保存的是什么类型的数据，我们还需要告诉 OpenGL 内存的哪一部分对应着着色器中的哪一个 uniform 变量。

假设着色器中有一个 `ExampleBlock`，依次存放一个浮点数、一个三维向量、一个 4×4 矩阵、三个浮点数组成的数组、一个布尔值和一个整数。

我们需要知道的是每个变量的大小和从块起始位置算起的字节偏移量。比如说，一个 `vec3` 包含三个浮点数，紧跟在它后面的 `float` 会放在第 4 个浮点数的位置上吗？如果我们只知道每个变量的类型，而不知道使用的布局，就不能想当然地把它们一个挨一个地复制进去。

缓冲只存字节，CPU 和 GLSL 必须就每个成员的偏移、数组/矩阵步长和总大小达成一致。默认 `shared` 由实现布局，同样定义的块可跨 program 共享，但应用需要查询布局；`packed` 可按 program 优化未使用成员，不能假设同布局。`std140` 给出确定规则，方便手工布局与检查。

默认的共享布局让定义一致的块可以共享存储。要知道某个成员放在什么地方，可以先用 `glGetUniformIndices` 获得索引，再用 `glGetActiveUniformsiv` 查询偏移量。逐个查询会产生不少工作量。

通常的做法是，不使用共享布局，而是使用**std140**布局。std140布局声明了每个变量的偏移量都是由一系列规则所决定的，这**显式地**声明了每个变量类型的内存布局。由于这是显式提及的，我们可以手动计算出每个变量的偏移量。

令普通 32 位标量的字节单位 $N=4$。**基准对齐量不等于成员实际占用大小**。当前偏移要先向上对齐到成员的基准对齐量，再放入内容，数组和结构还需按自身步长/尾部规则处理。

| 类型 | std140 规则（本篇的 32 位类型） |
| --- | --- |
| float/int/bool | 基准对齐 4；UBO bool 按 4 字节表示，不能直接复制 C++ bool |
| vec2 | 基准对齐 8，内容 8 字节 |
| vec3 / vec4 | 基准对齐 16，内容分别 12 / 16 字节；vec3 后继成员需按规则计算 |
| 标量/向量数组 | 元素基准对齐向上取到 vec4 对齐，步长通常至少 16 |
| 矩阵 | 按列向量数组（默认列主序）；mat4 四列，列步长 16，总 64 |
| 结构体 | 基准对齐为成员最大对齐再向上取到 16；结尾补齐到结构体对齐 |

用原教程 `ExampleBlock` 逐步计算，而不是只记规则：

| 顺序和成员 | 对齐 | 起点 / 步长 | 推导 |
| --- | --- | --- | --- |
| `float value` | 4 | 0 | 占到 4 |
| `vec3 vector` | 16 | 16 | 从 4 补到 16，内容到 28 |
| `mat4 matrix` | 16 | 32 / 16 | 四列 32、48、64、80，结束 96 |
| `float values[3]` | 16 | 96 / 16 | 三个元素 96、112、128，数组结束 144 |
| `bool boolean` | 4 | 144 | 用 32 位值写入，结束 148 |
| `int integer` | 4 | 148 | 结束 152 |
| 整块尾部 | 16 | **160 字节** | 152 向上补齐到 16 的倍数 |

底本的成员偏移示意有用，但直接只分配 152 字节忽略了整个块的尾部对齐。通用实现应查询 `GL_UNIFORM_BLOCK_DATA_SIZE` 并按实际块大小分配；成员布局可用 `glGetUniformIndices` / `glGetActiveUniformsiv` 校验。也不要无检查地 memcpy 任意 C++ struct，编译器和 GLM 配置可能引入不同填充。

练习：不看答案重新计算上表，并尝试在 vec3 后放一个 float，解释为何“vec3 永远占 16 字节”不是完整规则。简单工程可主动用 vec4 降低布局出错机会，但不能因此改写规范。

使用计算后的偏移量值，根据 std140 布局的规则，我们就能使用 `glBufferSubData` 将变量数据按偏移量填充进缓冲中了。

通过在Uniform块定义之前添加`layout (std140)`语句，我们告诉OpenGL这个Uniform块使用的是std140布局。除此之外还可以选择两个布局，但它们都需要我们在填充缓冲之前先查询每个偏移量。我们已经见过`shared`布局了，剩下的一个布局是`packed`。当使用紧凑(Packed)布局时，是不能保证这个布局在每个程序中保持不变的（即非共享），因为它允许编译器去将uniform变量从Uniform块中优化掉，这在每个着色器中都可能是不同的。

### 使用 Uniform 缓冲

我们已经讨论了如何在着色器中定义 Uniform 块，并设定它们的内存布局了，但我们还没有讨论该如何使用它们。

首先，我们需要调用`glGenBuffers`，取得一个缓冲对象名称。一旦我们有了一个缓冲对象，我们需要将它绑定到`GL_UNIFORM_BUFFER`目标，并调用`glBufferData`，分配足够的内存。

现在，每当我们需要更新缓冲中的数据，我们都会把 `uniform_buffer` 绑定到 `GL_UNIFORM_BUFFER` 目标，并使用`glBufferSubData`来更新它的内存。我们只需要更新这个Uniform缓冲一次，所有使用这个缓冲的着色器就都使用的是更新后的数据了。但是，如何才能让OpenGL知道哪个Uniform缓冲对应的是哪个Uniform块呢？

在 OpenGL 上下文中，定义了一些**绑定点**（Binding Point）。在创建 Uniform 缓冲之后，我们将它绑定到其中一个绑定点上，并将着色器程序中的 Uniform 块关联到相同的绑定点，把它们连接到一起。

> **补充（索引、绑定点与缓冲）**　有三个标识要区分：**program 内的块索引**、**上下文的绑定点编号**、**缓冲对象名称**。先查每个 program 的 `Matrices` 索引，再用 `glUniformBlockBinding` 将它关联到绑定点 0；最后用 `glBindBufferBase` 把实际 UBO 关联到同一编号。

![上游教学图：advanced_glsl_binding_points.png](../img/04/08/advanced_glsl_binding_points.png)

你可以看到，我们可以绑定多个 Uniform 缓冲到不同的绑定点上。因为图中的程序 A 和程序 B 都有一个关联到绑定点 0 的 Uniform 块，它们就可以读取同一份 uniform 数据。要让这些数据的含义一致，两个程序还要约定相同的块布局。

为了将 Uniform 块绑定到一个特定的绑定点，我们需要调用 `glUniformBlockBinding`。第一个参数是程序对象，之后是 Uniform 块索引和绑定点。以图中的 `Lights` 为例，先用程序名称和块名向 `glGetUniformBlockIndex` 查询索引。确认索引有效后，将这个程序中的 `Lights` 关联到绑定点 2。注意我们需要对**每个**使用这个块的程序重复这一步骤。

本例把 `Matrices` 关联到绑定点 0。

```cpp
    std::array<GLint, 4> model_uniforms{};
    for (std::size_t index{0U}; index < programs.size(); ++index) {
        // OpenGL: 查询 program 内的活动 uniform 块索引，失败为 GL_INVALID_INDEX。
        const GLuint block{glGetUniformBlockIndex(programs[index], "Matrices")};
        if (block == GL_INVALID_INDEX) {
            std::cerr << "Matrices uniform block missing\n";
            return EXIT_FAILURE;
        }
        // OpenGL: 把 program 内的块索引关联到上下文绑定点。
        glUniformBlockBinding(programs[index], block, 0);
        model_uniforms[index] = uniform_location(programs[index], "model");
        if (model_uniforms[index] < 0) {
            return EXIT_FAILURE;
        }
    }
```

> **重要：** 上游还提到 `layout(std140, binding=2)`，它在 OpenGL 4.2 / 对应扩展中可把块直接关联到编号，本例 3.3 使用 API 绑定。

接下来，我们还需要绑定Uniform缓冲对象到相同的绑定点上，这可以使用`glBindBufferBase`或`glBindBufferRange`来完成。

创建缓冲后分配两张 mat4 共 128 字节并绑定整块：

```cpp
    GLuint uniform_buffer{0U};
    glGenBuffers(1, &uniform_buffer);
    resources.buffers.push_back(uniform_buffer);
    static_assert(sizeof(glm::mat4) == 64U);
    glBindBuffer(GL_UNIFORM_BUFFER, uniform_buffer);
    glBufferData(GL_UNIFORM_BUFFER, 2 * sizeof(glm::mat4), nullptr, GL_DYNAMIC_DRAW);
    // OpenGL: 把 UBO 对象接到绑定点，使多个 program 共享矩阵。
    glBindBufferBase(GL_UNIFORM_BUFFER, 0, uniform_buffer);
```

`glBindBufferBase` 的三个参数分别是目标、绑定点索引和缓冲对象名称。之前的 `Lights` 例子应把对应缓冲也绑定到 2，两端就连接起来了。

`glBindBufferRange` 也可把一个缓冲的子范围绑定到某编号，需要额外 offset/size，并满足 `GL_UNIFORM_BUFFER_OFFSET_ALIGNMENT` 等约束。这样可让不同绑定点读同一大缓冲的不同区域。不要把普通 `glBindBuffer(GL_UNIFORM_BUFFER,...)` 误作已经建立索引绑定。

现在，所有的东西都配置完毕了，我们可以开始向Uniform缓冲中添加数据了。只要我们需要，就可以使用`glBufferSubData`函数，用一个字节数组添加所有的数据，或者更新缓冲的一部分。要想更新uniform变量`boolean`，先绑定为 `ExampleBlock` 分配的缓冲，再调用 `glBufferSubData`，从偏移 144 开始写入 4 字节的整数 0 或 1。不要直接复制 C++ 的 `bool`。

### 一个简单的例子

所以，我们来展示一个真正使用 Uniform 缓冲对象的例子。如果我们回头看看之前所有的代码例子，我们不断地在使用 3 个矩阵，也就是投影、观察和模型矩阵。绘制同一个场景时，投影和观察矩阵通常可以共用，模型矩阵却可能随每个物体改变。如果我们有多个着色器使用了这同一组矩阵，那么使用 Uniform 缓冲对象可能会更好。

我们会将投影和观察矩阵存储到一个叫做 `Matrices` 的 Uniform 块中。每个物体的模型矩阵仍单独设置。第 5 页的四个立方体各使用一个着色器程序。四个程序使用相同的顶点着色器源码，片段着色器输出不同的颜色。

```cpp
    const std::array<GLuint, 4> programs{
        create_program(resources, vertex_shader_source, fragment_shader_source),
        create_program(resources, vertex_shader_source, second_fragment_source),
        create_program(resources, vertex_shader_source, third_fragment_source),
        create_program(resources, vertex_shader_source, fourth_fragment_source)};
    if (std::any_of(programs.begin(), programs.end(), [](GLuint p) { return p == 0U; })) {
        return EXIT_FAILURE;
    }
```

首先我们为缓冲分配了足够的内存，等于本例 `glm::mat4` 大小的两倍，也就是 128 字节。接下来，我们将整个缓冲链接到绑定点 0。剩余的就是填充这个缓冲了。投影参数保持不变时，投影矩阵可以只上传一次。这里允许滚轮调整视野，所以分别在绘制每个视口前写入投影矩阵和观察矩阵。

```cpp
            const bool fixed_view{page_index == 4U && side == 0};
            const glm::mat4 active_view{
                fixed_view ? glm::lookAt(glm::vec3{0.0F, 0.0F, 5.0F}, glm::vec3{0.0F}, camera_up)
                           : view};
            glBindBuffer(GL_UNIFORM_BUFFER, uniform_buffer);
            // OpenGL: 每个视口只更新一次共享矩阵，四个程序从绑定点 0 读取。
            glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(glm::mat4), glm::value_ptr(projection));
            glBufferSubData(GL_UNIFORM_BUFFER, sizeof(glm::mat4), sizeof(glm::mat4),
                            glm::value_ptr(active_view));
```

前 64 字节保存投影矩阵，后 64 字节保存观察矩阵。这样，在同一个视口中用 4 个不同的着色器程序绘制 4 个立方体时，它们的投影和观察矩阵都是一样的。逐个绘制时，矩阵中只需要更新 `model`。

```cpp
            for (std::size_t index{0U}; index < programs.size(); ++index) {
                const std::size_t active{page_index == 4U ? index : 0U};
                glUseProgram(programs[active]);
                const float direction{index % 2U == 0U ? -1.0F : 1.0F};
                const bool overlap{page_index == 3U};
                const glm::vec3 center{(overlap ? 0.23F : 0.8F) * direction,
                                       index < 2U ? 0.7F : -0.7F,
                                       overlap ? direction * 0.45F : 0.0F};
                const glm::mat4 model{glm::rotate(glm::translate(glm::mat4{1.0F}, center),
                                                  direction * 0.35F, glm::vec3{0.0F, 1.0F, 0.0F})};
                // OpenGL: 模型矩阵属于各程序，位置不能跨程序使用。
                glUniformMatrix4fv(model_uniforms[active], 1, GL_FALSE, glm::value_ptr(model));
                // OpenGL: 第一页用点图元，其余页用三角形。
                glDrawArrays(page_index == 0U ? GL_POINTS : GL_TRIANGLES, 0, 36);
            }
```

![上游教学图：advanced_glsl_uniform_buffer_objects.png](../img/04/08/advanced_glsl_uniform_buffer_objects.png)

因为修改了模型矩阵，每个立方体都移动到了窗口的一边，并且由于使用了不同的片段着色器，它们的颜色也不同。这只是一个很简单的情景，我们可能会需要使用Uniform缓冲对象，但任何大型的渲染程序都可能在一帧中先后使用上百个着色器程序，这时候Uniform缓冲对象的优势就会很大地体现出来了。

![本仓库第 5 页实测，左侧固定观察矩阵，右侧随相机移动](../img/04/08/shared_ubo.png)

先按 `W`，观察右侧四个立方体是否一起靠近，左侧应保持原样。按 `R` 后滚动滚轮，这次两侧都会变化。区别在于每个视口写入缓冲后半段的观察矩阵可以不同，而前半段的投影矩阵都采用当前视野。若同一侧只有一个物体没有响应，先检查它所属程序的块索引是否也连到了绑定点 0。

你可以在[这里](https://learnopengl.com/code_viewer_gh.php?code=src/4.advanced_opengl/8.advanced_glsl_ubo/advanced_glsl_ubo.cpp)找到uniform例子程序的完整源代码。

UBO 可减少重复更新并集中管理参数，但没有保证任何场景都比少量普通 uniform 更快。默认 uniform 的限制可查 `GL_MAX_VERTEX_UNIFORM_COMPONENTS` 等；块的大小、每阶段块数和绑定点另有 `GL_MAX_UNIFORM_BLOCK_SIZE` 等限制，使用 UBO 并不是无限容量。骨骼矩阵较多时它是可选方案之一，仍要检查实际容量。

> **常见误解：** 接口块从前一 shader 阶段接收数据，uniform 块从缓冲接收共享参数；二者都叫 block，却不具有相同生命周期和更新 API。

> **进阶（布局验收）：** **布局约定应能被查询结果验证。** 即使采用 std140，也建议在调试构建中核对块总大小、成员偏移和矩阵步长，尤其使用 vec3、数组或自定义结构时。UBO 的数据错误往往仍能正常编译链接，只是画面出现异常；先验证字节布局，再检查数学计算，比凭画面反复调整矩阵更直接。

## 上游源码与附加资源

- [wiki](https://www.khronos.org/opengl/wiki/Built-in_Variable_(GLSL))
- [上游源码或资源对照](http://www.opengl.org/registry/specs/ARB/uniform_buffer_object.txt)
- [上游源码或资源对照](https://learnopengl.com/code_viewer_gh.php?code=src/4.advanced_opengl/8.advanced_glsl_ubo/advanced_glsl_ubo.cpp)

## 本仓库示例

源码：[`main.cpp`](../../apps/04_advanced_opengl/08_advanced_glsl/main.cpp)，目标：`04_advanced_opengl__08_advanced_glsl`。正文标为源码的 C++/GLSL 均直接摘取此文件；标为概念说明的独立片段用于说明规范或未启用的更高版本功能。

```powershell
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug --target 04_advanced_opengl__08_advanced_glsl
.\build\mingw-gcc-debug\apps\04_advanced_opengl\08_advanced_glsl\04_advanced_opengl__08_advanced_glsl.exe
```

依赖准备、多配置生成器与其他工具链见[构建指南](../build.md)。直接启动，按 **空格** 翻页，按 **Esc** 退出。三维场景用 WASD 移动、鼠标转向、滚轮缩放，按 **R** 复位。第 5 页左侧固定观察矩阵，滚轮同时改变两侧投影。

| 页 | 左侧 | 右侧 |
| --- | --- | --- |
| 1 | 按裁剪空间 z 设置点大小 | 按顶点编号设置点大小 |
| 2 | 物体颜色 | 按窗口坐标分色 |
| 3 | 正面纹理 | 背面纹理 |
| 4 | 光栅化深度 | 固定深度 0.5 |
| 5 | 固定观察矩阵，四程序共享 UBO | 移动相机，四程序共享 UBO |

## 本章整体回顾

内建变量有固定阶段和坐标语义，接口块组织阶段间数据，UBO 则把多程序共享参数放到受布局约束的缓冲中。block index、binding point 和 buffer object 是三个不同概念。

图片出处见[资源记录](../img/04/README.md)，对应关系与验证边界见[覆盖清单](coverage.md)。

技术核校：[英文原文](https://learnopengl.com/Advanced-OpenGL/Advanced-GLSL)、[OpenGL 3.3 Core 规范](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)、[GLSL 3.30 规范](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)。[ARB_uniform_buffer_object](https://registry.khronos.org/OpenGL/extensions/ARB/ARB_uniform_buffer_object.txt)、[ARB_conservative_depth](https://registry.khronos.org/OpenGL/extensions/ARB/ARB_conservative_depth.txt)。

下一节：[几何着色器](09_geometry_shader.md)。
