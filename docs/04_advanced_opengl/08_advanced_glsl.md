# 高级 GLSL

| 项目 | 信息 |
| --- | --- |
| 原文 | [Advanced-GLSL](https://learnopengl.com/Advanced-OpenGL/Advanced-GLSL) |
| 作者 | Joey de Vries |
| 翻译 | Krasjet |
| 校对 | AoZhang |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/04%20Advanced%20OpenGL/08%20Advanced%20GLSL/) |
| 本仓库示例 | [`apps/04_advanced_opengl/08_advanced_glsl/main.cpp`](../../apps/04_advanced_opengl/08_advanced_glsl/main.cpp) |

这一节不会对场景的视觉质量有显著的提高。不过，我们会涉及 GLSL 中一些有趣的地方以及一些很棒的技巧，它们可能在今后会帮助到你。

我们将会讨论一些有趣的**内建变量**（Built-in Variable）、管理着色器输入和输出的新方式，以及一个叫做 **Uniform 缓冲对象**（Uniform Buffer Object）的有用工具。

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

`GL_POINTS` 把顶点画成点图元。固定状态 `glPointSize` 可设置统一尺寸；启用 `GL_PROGRAM_POINT_SIZE` 后，最终顶点处理阶段写出的 `gl_PointSize` 可按顶点变化，单位是像素。尺寸还受实现支持范围和光栅化规则约束。

一个简单的例子就是用裁剪空间位置的 z 值来设置点的大小。把顶点的位置变换到裁剪空间之后，我们让 `gl_PointSize` 取 `gl_Position.z` 的值。试着远离这些点。在本例使用的常规透视投影下，当 z 为正且在实现支持的点大小范围内时，你会看到这些点随着观察者远离而变大。

> **补充（距离与点大小）**　裁剪空间的 z 并不等于观察者到顶点的距离，也可能为负。点大小必须为正。若要模拟透视下的粒子，应按观察空间的深度计算投影尺寸，并限制大小范围。本仓库模式 1 把立方体顶点画成点，按 `gl_VertexID` 选择不同大小，便于在同一画面比较。

![上游教学图：advanced_glsl_pointsize.png](../img/04/08/advanced_glsl_pointsize.png)

#### gl_VertexID

这是只读整数输入。非索引 `glDrawArrays` 时包含 `first` 引入的顶点编号，并不是总从零开始的“本次执行计数”；索引绘制时来自对应顶点索引（还应考虑具有 base-vertex 的调用）。重复索引可以使多次顶点引用拥有相同 ID，驱动也可能复用顶点处理结果，不能用它统计真实 shader 调用次数。

本例在大小表达式中读取该 ID。它也可以用于按顶点编号生成颜色或查询程序定义的数据，但访问数组时仍必须保证边界；后面几何篇使用实际颜色属性演示跨阶段传递，与这里的编号输入区分开。

### 片段着色器变量

片段输入反映光栅化结果。前面的顶点 ID 与这里的窗口坐标不具有一对一关系，三角形会生成很多片段。

#### gl_FragCoord

`gl_FragCoord.xy` 是窗口坐标，默认左下为原点，像素中心通常位于半整数；z 是窗口深度，w 与插值后的齐次倒数有关。视口有偏移、使用高 DPI 帧缓冲时，不能直接用固定 800 来判断左右。

通过利用片段着色器，我们可以根据片段的窗口坐标，计算出不同的颜色。`gl_FragCoord` 的一个常见用处是对比不同片段计算的视觉输出效果，这在技术演示中可以经常看到。比如说，我们能够将屏幕分成两部分，在窗口的左侧渲染一种输出，在窗口的右侧渲染另一种输出。

如果帧缓冲宽度是 800 像素，当一个片段的 x 坐标小于 400 时，它就在窗口的左侧，所以我们给它一个不同的颜色。

> **本仓库示例**　模式 2 将 x 与实际帧缓冲宽度的一半比较，左红右绿，可用于并排比较光照算法。它改变的是已有几何片段颜色，不会自动生成覆盖全屏的四边形。

![上游教学图：advanced_glsl_fragcoord.png](../img/04/08/advanced_glsl_fragcoord.png)

#### gl_FrontFacing

片段着色器另外一个很有意思的输入变量是 `gl_FrontFacing`。在[面剔除](04_face_culling.md)教程中，我们提到 OpenGL 能够根据顶点的环绕顺序来决定一个面是正向面还是背向面。`gl_FrontFacing` 就是告诉我们当前片段属于哪一面的只读布尔变量。如果用 `GL_CULL_FACE` 开启面剔除，剔除了背面，就看不到箱子内部的背面片段了。

模式 3 关闭剔除，以两种颜色代替底本的内外两张纹理；从箱子外看正面，从内部看背面。可以把同一条件用于选择两个 sampler，实现原图中的内外不同材质。法线方向不参与这个布尔值判定。

![上游教学图：advanced_glsl_frontfacing.png](../img/04/08/advanced_glsl_frontfacing.png)

#### gl_FragDepth

`gl_FragCoord.z` 只读，`gl_FragDepth` 是可写深度输出。如果 shader 完全不静态写该变量，默认使用光栅化深度；一旦静态写入，就必须在所有实际执行路径上提供定义的值，不能在某个分支没写时指望自动回退。

模式 4 写 0.5，其他模式显式写回 `gl_FragCoord.z`，用来对比深度行为。写深度通常限制可用的提前测试优化，但“不论何种情况都关闭所有早期工作”过于绝对；实际优化依赖规范允许的语义和实现。本例为教学把模式放进同一程序，因此其他模式也承担静态深度输出的约束，生产程序可拆成不同 shader 变体。

上游还介绍**保守深度**条件。它属于 OpenGL 4.2 / `ARB_conservative_depth`，不能直接塞进本例 `#version 330 core` 作为核心功能：

| 布局条件 | 对实际写入值的约束 |
| --- | --- |
| `depth_any` | 可任意改变，默认情况 |
| `depth_greater` | 不小于原始深度 |
| `depth_less` | 不大于原始深度 |
| `depth_unchanged` | 等于原始深度 |

概念语法为 `layout(depth_greater) out float gl_FragDepth;`，要求相应版本或扩展。比如在完整路径中写入 `gl_FragCoord.z + 0.1`，并确保符合声明，能为实现提供单调性信息；是否能提前拒绝还取决于深度比较方向。这不是“添加限定符必然恢复全部 early-Z”的开关。

## 接口块

到目前为止，每当我们希望从顶点着色器向片段着色器发送数据时，我们都声明了几个对应的输入/输出变量。将它们一个一个声明是着色器间发送数据最简单的方式了，但当程序变得更大时，你希望发送的可能就不只是几个变量了，它还可能包括数组和结构体。

为了帮助我们管理这些变量，GLSL 为我们提供了一个叫做**接口块**（Interface Block）的东西，方便我们将这些变量组合起来。接口块的声明和 `struct` 有点相像。根据它是输入块还是输出块，我们分别使用 `in` 或 `out` 关键字来定义它。

> **补充（接口匹配）**　块名和成员定义参与跨阶段匹配，实例名只是本阶段访问用的名字，可以不同。仅块名相同而成员类型、顺序、数组或相关限定不兼容，仍会链接失败。

本例顶点输出 `VertexData` 的 `vertex_out`，片段输入同名块的 `fragment_in`；通过实例访问成员。它没有把数据变成 UBO，数据仍按顶点输出、光栅化插值、片段输入的路径传递。几何阶段输入则会成为按图元排列的数组，下一篇展开。

顶点程序完整源码同时展示接口块和接下来的 uniform 块：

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
    gl_PointSize = 5.0 + float(gl_VertexID % 8);
    gl_Position = projection * view * model * vec4(a_pos, 1.0);
}
```

片段程序完整源码展示输入块及上述内建变量：

```glsl
#version 330 core
in VertexData {
    vec3 local_pos;
} fragment_in;
uniform int demo_mode;
uniform float frame_width;
out vec4 frag_color;
void main()
{
    vec3 color = vec3(1.0, 0.35, 0.2);
    if (demo_mode == 2) color = gl_FragCoord.x < frame_width * 0.5 ? vec3(1,0,0) : vec3(0,1,0);
    if (demo_mode == 3) color = gl_FrontFacing ? vec3(1,0.5,0.1) : vec3(0.1,0.7,1);
    gl_FragDepth = demo_mode == 4 ? 0.5 : gl_FragCoord.z;
    frag_color = vec4(color * (0.7 + 0.3 * abs(fragment_in.local_pos.y) * 2.0), 1.0);
}
```

## Uniform 缓冲对象

我们已经使用 OpenGL 很长时间了，学会了一些很酷的技巧，但也遇到了一些很麻烦的地方。比如说，当使用多个着色器程序时，尽管许多 uniform 变量的值都是相同的，我们还是需要逐个设置它们。有没有办法只设置一次呢？

OpenGL 为我们提供了一个叫做 **Uniform 缓冲对象**（UBO）的工具。我们可以将这些变量放在一个 uniform 块中，让不同程序中的块通过同一个绑定点访问同一份缓冲数据。

> **本仓库示例**　四个程序使用同一组观察矩阵和投影矩阵，每帧只要更新一份共享数据。每个物体不同的模型矩阵仍用普通 uniform。

`Matrices` 中包含 **projection 和 view**，不是 projection 和 model；这是底本一句话的笔误。uniform block 的数据来源是缓冲，不能像普通 uniform 一样直接用 `glUniform*` 更新其中成员。没有块实例名时可以直接访问成员名。

### Uniform 块布局

你现在可能会在想 `layout (std140)` 这个语句是什么意思。它的意思是说，当前定义的 Uniform 块对它的内容使用一个特定的内存布局。这个语句设置了 **Uniform 块布局**（Uniform Block Layout）。

Uniform 块的内容是储存在一个缓冲对象中的，它实际上只是一块预留内存。因为这块内存并不会保存它具体保存的是什么类型的数据，我们还需要告诉 OpenGL 内存的哪一部分对应着着色器中的哪一个 uniform 变量。

我们需要知道的是每个变量的大小和从块起始位置算起的字节偏移量。比如说，一个 `vec3` 包含三个浮点数，紧跟在它后面的 `float` 会放在第 4 个浮点数的位置上吗？如果我们只知道每个变量的类型，而不知道使用的布局，就不能想当然地把它们一个挨一个地复制进去。

缓冲只存字节，CPU 和 GLSL 必须就每个成员的偏移、数组/矩阵步长和总大小达成一致。默认 `shared` 由实现布局，同样定义的块可跨 program 共享，但应用需要查询布局；`packed` 可按 program 优化未使用成员，不能假设同布局。`std140` 给出确定规则，方便手工布局与检查。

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

### 使用 Uniform 缓冲

我们已经讨论了如何在着色器中定义 Uniform 块，并设定它们的内存布局了，但我们还没有讨论该如何使用它们。

在 OpenGL 上下文中，定义了一些**绑定点**（Binding Point）。在创建 Uniform 缓冲之后，我们将它绑定到其中一个绑定点上，并将着色器程序中的 Uniform 块关联到相同的绑定点，把它们连接到一起。

> **补充（索引、绑定点与缓冲）**　有三个标识要区分：**program 内的块索引**、**上下文的绑定点编号**、**缓冲对象名称**。先查每个 program 的 `Matrices` 索引，再用 `glUniformBlockBinding` 将它关联到绑定点 0；最后用 `glBindBufferBase` 把实际 UBO 关联到同一编号。

![上游教学图：advanced_glsl_binding_points.png](../img/04/08/advanced_glsl_binding_points.png)

你可以看到，我们可以绑定多个 Uniform 缓冲到不同的绑定点上。因为图中的程序 A 和程序 B 都有一个关联到绑定点 0 的 Uniform 块，它们就可以读取同一份 uniform 数据。要让这些数据的含义一致，两个程序还要约定相同的块布局。

本例对四个 program 逐个查询、检查 `GL_INVALID_INDEX` 并绑定：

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
    GLuint uniform_buffer{0U};
```

创建缓冲后分配两张 mat4 共 128 字节并绑定整块：

```cpp
    glGenBuffers(1, &uniform_buffer);
    resources.buffers.push_back(uniform_buffer);
    static_assert(sizeof(glm::mat4) == 64U);
    glBindBuffer(GL_UNIFORM_BUFFER, uniform_buffer);
    glBufferData(GL_UNIFORM_BUFFER, 2 * sizeof(glm::mat4), nullptr, GL_DYNAMIC_DRAW);
    // OpenGL: 把 UBO 对象接到绑定点，使多个 program 共享矩阵。
    glBindBufferBase(GL_UNIFORM_BUFFER, 0, uniform_buffer);
```

`glBindBufferRange` 也可把一个缓冲的子范围绑定到某编号，需要额外 offset/size，并满足 `GL_UNIFORM_BUFFER_OFFSET_ALIGNMENT` 等约束。这样可让不同绑定点读同一大缓冲的不同区域。不要把普通 `glBindBuffer(GL_UNIFORM_BUFFER,...)` 误作已经建立索引绑定。

上游还提到 `layout(std140, binding=2)`，它在 OpenGL 4.2 / 对应扩展中可把块直接关联到编号，本例 3.3 使用 API 绑定。更新原示例的 bool 时，应把 32 位 0/1 写入偏移 144 的四字节，而不是复制 `sizeof(bool)`。

### 一个简单的例子

所以，我们来展示一个真正使用 Uniform 缓冲对象的例子。如果我们回头看看之前所有的代码例子，我们不断地在使用 3 个矩阵，也就是投影、观察和模型矩阵。绘制同一个场景时，投影和观察矩阵通常可以共用，模型矩阵却可能随每个物体改变。如果我们有多个着色器使用了这同一组矩阵，那么使用 Uniform 缓冲对象可能会更好。

> **本仓库示例**　四个独立 program 使用同一顶点程序、不同固定基础色的片段程序，绘制四个位置不同的立方体。`Matrices` 里的 projection/view 每帧只更新一次；每个物体只切换 program 和自己的 model。

```cpp
        glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(glm::mat4), glm::value_ptr(projection));
        glBufferSubData(GL_UNIFORM_BUFFER, sizeof(glm::mat4), sizeof(glm::mat4),
                        glm::value_ptr(view));
        glBindVertexArray(vao);
```

其中 view 随相机改变，projection 随 FOV、宽高比改变；本例每帧更新两者以保持代码直观，工程上可在真正改变时更新。四个块共享的前提是定义和布局一致，不是只把它们绑定到同一个编号就会自动转换类型。

![上游教学图：advanced_glsl_uniform_buffer_objects.png](../img/04/08/advanced_glsl_uniform_buffer_objects.png)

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

依赖准备、多配置生成器与其他工具链见[构建指南](../build.md)。按 Esc 退出。用 WASD 和鼠标移动视角，滚轮调整视野角。空格从模式 0 起按表中顺序循环切换。

| 模式 | 可观察内容 |
| --- | --- |
| 0 | 四程序共享 UBO |
| 1 | gl_PointSize 与 gl_VertexID |
| 2 | gl_FragCoord 左右对比 |
| 3 | gl_FrontFacing 双面颜色 |
| 4 | gl_FragDepth 固定深度 |

![本仓库模式 0 实测截图](../img/04/08/08_advanced_glsl.png)

## 本章整体回顾

内建变量有固定阶段和坐标语义，接口块组织阶段间数据，UBO 则把多程序共享参数放到受布局约束的缓冲中。block index、binding point 和 buffer object 是三个不同概念。

图片出处见[资源记录](../img/04/README.md)，对应关系与验证边界见[覆盖清单](coverage.md)。

技术核校：[英文原文](https://learnopengl.com/Advanced-OpenGL/Advanced-GLSL)、[OpenGL 3.3 Core 规范](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)、[GLSL 3.30 规范](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)。[ARB_uniform_buffer_object](https://registry.khronos.org/OpenGL/extensions/ARB/ARB_uniform_buffer_object.txt)、[ARB_conservative_depth](https://registry.khronos.org/OpenGL/extensions/ARB/ARB_conservative_depth.txt)。

下一节：[几何着色器](09_geometry_shader.md)。
