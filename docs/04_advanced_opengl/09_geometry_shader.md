# 几何着色器

| 项目 | 信息 |
| --- | --- |
| 原文 | [Geometry-Shader](https://learnopengl.com/Advanced-OpenGL/Geometry-Shader) |
| 作者 | Joey de Vries |
| 翻译 | Krasjet |
| 校对 | 暂未校对 |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/04%20Advanced%20OpenGL/09%20Geometry%20Shader/) |
| 本仓库示例 | [`apps/04_advanced_opengl/09_geometry_shader/main.cpp`](../../apps/04_advanced_opengl/09_geometry_shader/main.cpp) |

在顶点和片段着色器之间有一个可选的**几何着色器**（Geometry Shader）。几何着色器的输入是一个图元（如点或三角形）的一组顶点。它可以在光栅化之前对这些顶点进行变换。然而，几何着色器最有趣的地方在于，它能够将这一组顶点变换为完全不同的图元，并且还能生成比原来更多的顶点。

> **补充（阶段与输出）**　**几何着色器按一个输入图元处理一组顶点，再显式发射零个或多个输出图元。** 它位于顶点阶段之后、光栅化之前，可以从点生成线和三角形，也可以修改模型三角形或为调试生成辅助线。它是可选阶段，不是每个程序都必须经过的共享工具。

OpenGL 规定输入拓扑、输出拓扑与限制，GLSL 定义数组和发射语义，驱动编译链接并运行；应用负责用匹配的图元类型绘制，并检查阶段编译及跨阶段链接错误。GLFW 不会替应用创建或配置这个阶段。

```mermaid
flowchart LR
    A[顶点属性] --> B[顶点着色器]
    B --> C[图元组装与 gl_in 数组]
    C --> D[几何着色器]
    D --> E[逐顶点设置输出 EmitVertex]
    E --> F[EndPrimitive 划分条带]
    F --> G[裁剪 光栅化 插值 片段着色]
```

废话不多说，我们直接先看一个几何着色器的例子下面的代码来自本仓库第 2 页右侧。

```glsl
#version 330 core
layout (points) in;
layout (line_strip, max_vertices=2) out;
in vec3 point_color[];
out vec3 vertex_color;
void main()
{
    gl_Position = gl_in[0].gl_Position;
    vertex_color = point_color[0];
    EmitVertex();
    gl_Position = gl_in[0].gl_Position + vec4(0.2, 0.0, 0.0, 0.0);
    vertex_color = point_color[0];
    EmitVertex();
    EndPrimitive();
}
```

在几何着色器的顶部，我们需要声明从顶点着色器输入的图元类型。这需要在`in`关键字前声明一个布局修饰符(Layout Qualifier)。这个输入布局修饰符可以从顶点着色器接收下列任何一个图元值。

| 输入布局 | 对应绘制拓扑 | 每次调用输入顶点数 |
| --- | --- | --- |
| `points` | `GL_POINTS` | 1 |
| `lines` | `GL_LINES` / `GL_LINE_STRIP` / `GL_LINE_LOOP` | 2 |
| `lines_adjacency` | `GL_LINES_ADJACENCY` / `GL_LINE_STRIP_ADJACENCY` | 4 |
| `triangles` | `GL_TRIANGLES` / `GL_TRIANGLE_STRIP` / `GL_TRIANGLE_FAN` | 3 |
| `triangles_adjacency` | `GL_TRIANGLES_ADJACENCY` / `GL_TRIANGLE_STRIP_ADJACENCY` | 6 |

接下来，我们还需要指定几何着色器输出的图元类型，这需要在`out`关键字前面加一个布局修饰符。和输入布局修饰符一样，输出布局修饰符也可以接受几个图元值。

输出只能声明 `points`、`line_strip`、`triangle_strip` 之一，并指定 `max_vertices`，表示一次调用最多发射多少顶点。它不是“超过上限的顶点会被可靠地忽略”的容错机制；应用必须遵守声明及实现限制。

有了这3个输出修饰符，我们就可以使用输入图元创建几乎任意的形状了。要生成一个三角形的话，我们将输出定义为`triangle_strip`，并输出3个顶点。

在这个例子中，我们将输出一个`line_strip`，并将最大顶点数设置为2个。

> **提示**　如果你不知道什么是线条带(Line Strip)：线条带连接了一组点，形成一条连续的线，它最少要由两个点来组成。在渲染函数中每多加一个点，就会在这个点与前一个点之间形成一条新的线。在下面这张图中，我们有5个顶点。

![上游教学图：geometry_shader_line_strip.png](../img/04/09/geometry_shader_line_strip.png)

线条带的首两个点组成第一段，后续每点与前一点再组成一段。`EndPrimitive` 结束当前条带，后续发射另起一条；点输出则每次发射各成一个点。`gl_in[]` 是前一阶段内建顶点数据的数组，大小由输入拓扑确定，即使点输入只有一个顶点，仍用 `gl_in[0]` 访问。

为了生成更有意义的结果，我们需要某种方式来获取前一着色器阶段的输出。GLSL提供给我们一个名为`gl_in`的**内建**(Built-in)变量。它是内建接口块 `gl_PerVertex` 的实例数组。每个元素包含前一阶段写入的 `gl_Position`、`gl_PointSize` 和 `gl_ClipDistance` 等数据。参见[上一节](08_advanced_glsl.md)。

有了之前顶点着色器阶段的顶点数据，我们就可以使用2个几何着色器函数，`EmitVertex`和`EndPrimitive`，来生成新的数据了。如果一次调用不发射任何顶点，这个输入图元就不会产生输出。

`EmitVertex` 提交当前输出值后，输出变量变为未定义，下一次发射前要重新赋值所需的 `gl_Position`、颜色、UV 等。`EndPrimitive` 用于分隔输出，不是把此前完全没有定义的顶点“补齐成合法图元”。

现在你（大概）了解了几何着色器的工作方式，你可能已经猜出这个几何着色器是做什么的了。它接受一个点图元作为输入，从这个点向右偏移 0.2，创建一条水平的线图元。如果我们渲染它，看起来会是这样的。

![上游教学图：geometry_shader_lines.png](../img/04/09/geometry_shader_lines.png)

目前还并没有什么令人惊叹的效果，但考虑到这个输出是通过调用下面的渲染函数来生成的，它还是很有意思的。

```cpp
                glDrawArrays(GL_POINTS, 0, 4);
```

虽然这是一个比较简单的例子，它的确向你展示了如何能够使用几何着色器来（动态地）生成新的形状。在之后我们会利用几何着色器创建出更有意思的效果，但现在我们仍将从创建一个简单的几何着色器开始。

## 使用几何着色器

为了展示几何着色器的用法，我们将会渲染一个非常简单的场景，我们只会在标准化设备坐标的 z = 0 平面上绘制四个点。下面的数组给出了这四个点的坐标。

```cpp
    constexpr std::array<float, 12> points{-0.5F, -0.5F, 0.0F, 0.5F, -0.5F, 0.0F,
                                           -0.5F, 0.4F,  0.0F, 0.5F, 0.4F,  0.0F};
    const GLuint vao{create_vertex_array(resources, points.data(), sizeof(points))};
```

顶点着色器只需要将位置的 w 分量设置为 1.0，传递颜色，再指定点的大小。第 1 页左侧直接将颜色交给片段着色器。

```glsl
#version 330 core
layout (location = 0) in vec3 a_pos;
layout (location = 1) in vec3 a_color;
out vec3 point_color;
void main()
{
    gl_Position = vec4(a_pos, 1.0);
    gl_PointSize = 12.0;
    point_color = a_color;
}
```

```glsl
#version 330 core
in vec3 point_color;
out vec4 frag_color;
void main() { frag_color = vec4(point_color, 1.0); }
```

为点的顶点数据生成一个 VAO，绑定位置和颜色缓冲，然后使用上面的 `glDrawArrays` 绘制四个点。如果直接在片段着色器中把颜色写成绿色，使用默认的点大小，你会在黑暗的场景中看到四个很小的绿点。

![上游教学图：geometry_shader_points.png](../img/04/09/geometry_shader_points.png)

但我们之前不是学过这些吗？是的，但是现在我们将会添加一个几何着色器，为场景添加活力。

出于学习目的，我们将会创建一个**传递**(Pass-through)几何着色器，它会接收一个点图元，并直接将它**传递**(Pass)给后续的光栅化阶段。

```glsl
#version 330 core
layout (points) in;
layout (points, max_vertices=1) out;
in vec3 point_color[];
out vec3 vertex_color;
void main()
{
    gl_Position = gl_in[0].gl_Position;
    gl_PointSize = 12.0;
    vertex_color = point_color[0];
    EmitVertex();
    EndPrimitive();
}
```

现在这个几何着色器应该很容易理解了，它只是将它接收到的顶点位置不作修改直接发射出去，并生成一个点图元。本仓库还启用了 `GL_PROGRAM_POINT_SIZE`，所以最后一个顶点处理阶段也要写入点大小。

和顶点与片段着色器一样，几何着色器也需要编译和链接，但这次在创建着色器时我们将会使用`GL_GEOMETRY_SHADER`作为着色器类型。

```cpp
    std::array<GLuint, 3> shaders{};
    shaders[0] = compile_shader(GL_VERTEX_SHADER, vertex);
    shaders[1] = compile_shader(GL_FRAGMENT_SHADER, fragment);
    if (geometry != nullptr) {
        shaders[2] = compile_shader(GL_GEOMETRY_SHADER, geometry);
    }
    const bool compiled{shaders[0] != 0U && shaders[1] != 0U &&
                        (geometry == nullptr || shaders[2] != 0U)};
    GLuint program{0U};
    if (compiled) {
        // OpenGL: 创建跨阶段链接的程序对象。
        program = glCreateProgram();
        for (const GLuint shader : shaders) {
            if (shader != 0U) {
                // OpenGL: 将编译后的阶段附加到程序。
                glAttachShader(program, shader);
            }
        }
        // OpenGL: 链接并校验跨阶段输入/输出接口。
        glLinkProgram(program);
    }
    for (const GLuint shader : shaders) {
        if (shader != 0U) {
            glDeleteShader(shader);
        }
    }
```

编译时阶段类型使用 `GL_GEOMETRY_SHADER`，与顶点/片段阶段一样检查编译日志；链接时把三个阶段都附到同一个 program，再检查链接结果。`create_program` 已支持可选 geometry 参数，成功链接后删除各阶段对象引用。不要因为画面仍是四个点就断言几何阶段没有执行，传递程序本来就保持拓扑和位置。

```cpp
    const GLuint points_program{create_program(resources, vertex_shader_source,
                                               fragment_shader_source, pass_geometry_source)};
    const GLuint line_program{create_program(resources, vertex_shader_source,
                                             fragment_shader_source, line_geometry_source)};
```

上面的片段展示不同拓扑必须分别链接成 program。`layout(points) out`、`layout(line_strip) out` 与三角条带是编译期声明，不能靠一个运行时整数把同一输出布局随意切成另一种图元。本例保留独立点、线、房子程序。传递阶段仍得到同样的四点，正好用于核验新阶段的接线。

![上游教学图：geometry_shader_points.png](../img/04/09/geometry_shader_points.png)

这和没使用几何着色器时是完全一样的！我承认这是有点无聊。按空格翻到第 2 页，仍绘制这四个点，只把右侧换成开头的线条带程序。

![本仓库第 1 页实测，直绘与点传递](../img/04/09/points.png)

![本仓库第 2 页实测，点与水平线](../img/04/09/lines.png)

## 造几个房子

绘制点和线并没有那么有趣，所以我们会使用一点创造力，利用几何着色器在每个点的位置上绘制一个房子。要实现这个，我们可以将几何着色器的输出设置为 **triangle_strip**，并绘制三个三角形：其中两个组成一个正方形，另一个用作房顶。

在 OpenGL 中，三角形带（Triangle Strip）让相邻的三角形可以共用顶点。在第一个三角形绘制完之后，每个后续顶点都和前两个顶点组成一个新的三角形。假设我们一共发出了 6 个顶点，按保持绕序的装配规则，它们组成的四个三角形依次是 $(1,2,3)$、$(3,2,4)$、$(3,4,5)$ 和 $(5,4,6)$。

![上游教学图：geometry_shader_triangle_strip.png](../img/04/09/geometry_shader_triangle_strip.png)

现在回到房子。把输入点当作房子的中心，我们先往左下、右下、左上、右上各偏移一次，这四个顶点就能组成一个正方形。最后再在上边的中点上方添加一个顶点，第三个三角形就成了房顶。

![上游教学图：geometry_shader_house.png](../img/04/09/geometry_shader_house.png)

第 3 页右侧把 `house_mode` 设为 6，先用统一的绿色。在本例中，底部四个顶点围成稍宽的矩形，最后一个顶点是屋脊。

```glsl
#version 330 core
layout (points) in;
layout (triangle_strip, max_vertices = 5) out;
in vec3 point_color[];
out vec3 vertex_color;
uniform int house_mode;
void emit_corner(vec2 offset, vec3 color)
{
    gl_Position = gl_in[0].gl_Position + vec4(offset, 0.0, 0.0);
    vertex_color = color;
    EmitVertex();
}
void main()
{
    vec3 color = house_mode == 6 ? vec3(0.0,1.0,0.0) : point_color[0];
    emit_corner(vec2(-0.16,-0.16),color);
    emit_corner(vec2( 0.16,-0.16),color);
    emit_corner(vec2(-0.16, 0.12),color);
    emit_corner(vec2( 0.16, 0.12),color);
    emit_corner(vec2(0.0,0.30),house_mode == 0 ? vec3(1.0) : color);
    EndPrimitive();
}
```

![上游教学图：geometry_shader_houses.png](../img/04/09/geometry_shader_houses.png)

![本仓库第 3 页实测，从四个点生成四座绿房子](../img/04/09/green.png)

你可以看到，每个房子实际上是由3个三角形组成的——全部都是使用空间中一点来绘制的。这些绿房子看起来是有点无聊，所以我们会再给每个房子分配一个不同的颜色。为了实现这个，我们需要在顶点着色器中添加一个额外的顶点属性，表示颜色信息，将它传递至几何着色器，并再次发送到片段着色器中。

颜色属性配置源码：

```cpp
    constexpr std::array<float, 12> point_colors{1.0F, 0.0F, 0.0F, 0.0F, 1.0F, 0.0F,
                                                 0.0F, 0.0F, 1.0F, 1.0F, 1.0F, 0.0F};
    GLuint color_buffer{0U};
    glGenBuffers(1, &color_buffer);
    resources.buffers.push_back(color_buffer);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, color_buffer);
    glBufferData(GL_ARRAY_BUFFER, sizeof(point_colors), point_colors.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), nullptr);
    glEnableVertexAttribArray(1);
```

然后我们更新顶点着色器，可以使用一个接口块将颜色属性发送到几何着色器中。接下来我们还需要在几何着色器中声明相同的接口块，块名和成员匹配，实例名可以不同。因为几何着色器是作用于输入的一组顶点的，从顶点着色器传来的逐顶点数据会以数组的形式表示出来，即便我们现在只有一个顶点。

> **提示**　我们并不是必须要用接口块来向几何着色器传递数据。本例的顶点着色器发送 `out vec3 point_color`，几何着色器用 `in vec3 point_color[]` 接收。如果同时传入位置、法线、纹理坐标等许多属性，把它们组织为接口块数组会更容易处理。后面的模型案例就采用这种写法。

接下来我们还需要为片段着色器声明一个输出。因为片段着色器只需要一个插值后的颜色，`vertex_color` 是普通的 `vec3`。第 4 页右侧用 `point_color[0]` 设置每个顶点的颜色。

```glsl
#version 330 core
in vec3 vertex_color;
out vec4 frag_color;
void main()
{
    frag_color = vec4(vertex_color, 1.0);
}
```

![上游教学图：geometry_shader_houses_colored.png](../img/04/09/geometry_shader_houses_colored.png)

![本仓库第 4 页实测，统一绿色与逐点着色](../img/04/09/colors.png)

仅仅是为了有趣，我们也可以假装这是冬天，将最后一个顶点的颜色设置为白色，给屋顶落上一些雪。第 5 页右侧将 `house_mode` 设为 0，只有最后一次调用 `emit_corner` 时传入白色，屋顶的颜色就会逐渐变白。

![上游教学图：geometry_shader_houses_snow.png](../img/04/09/geometry_shader_houses_snow.png)

![本仓库第 5 页实测，彩色房子与雪顶](../img/04/09/09_geometry_shader.png)

> **修订（输出生命周期）：** 底本声称“只在第一次发射前设置颜色，后续自动沿用”，不符合 GLSL 的发射语义。本例每次 `emit_corner` 都重写颜色；纹理坐标等其他输出也应同样处理。不要因为某驱动碰巧保留了旧寄存器值就依赖它。

从点扩增形状可用于草、体素等场景，但几何阶段有吞吐与输出放大成本，不能宣称比预建顶点缓冲或实例化一定快。这个案例用于理解图元生成，优化方案需要按硬件和负载测量。

## 爆破物体

尽管绘制房子非常有趣，但我们不会经常这么做。这也是为什么我们接下来要继续深入，来爆破（Explode）物体！虽然这也是一个不怎么常用的东西，但是它能向你展示几何着色器的强大之处。

当我们说**爆破**一个物体时，我们并不是指要将宝贵的顶点集给炸掉，我们是要将每个三角形沿着法向量的方向移动一小段时间。效果就是，整个物体看起来像是沿着每个三角形的法线向量**爆炸**一样。爆炸三角形的效果在背包模型上看起来像是这样的。

**沿每个三角形自己的面法线平移三个顶点，可以让完整模型像碎片一样向外展开。** 它不修改磁盘模型，也不是物理破碎系统；同一个输入顶点被多个三角形引用时，可以在不同几何调用中得到不同位移。

![上游教学图：geometry_shader_explosion_backpack.png](../img/04/09/geometry_shader_explosion_backpack.png)

这样的几何着色器效果的一个好处就是，无论物体有多复杂，它都能够应用上去。

底本用复杂背包，本仓库第 6 页两侧共用 Assimp 导入的 `crate.obj`。程序递归遍历节点、累积变换，建立带法线和纹理坐标的顶点缓冲及索引缓冲。左侧直接画木箱，右侧用几何着色器分开各个三角形。对照同一块箱板，就能看出纹理是否跟着碎片一起移动。

**传给爆破程序的每组三个索引必须来自同一个三角形。** [Assimp 的三角化](https://github.com/assimp/assimp/blob/v5.4.3/include/assimp/postprocess.h)会拆分多边形，却会保留点和线。假如先把一条线的两个索引写入缓冲，再追加三角形的三个索引，`GL_TRIANGLES` 就会把线的两个端点和三角形的第一个顶点拼在一起。`load_model` 同时启用 `aiProcess_SortByPType` 分开图元类型。下面是 `upload_node` 遍历节点网格时的检查。

```cpp
        const aiMesh& mesh{*scene.mMeshes[node.mMeshes[index]]};
        // Assimp: SortByPType 已按图元拆分网格。点和线不参与三角形绘制，也可能没有法线。
        if ((mesh.mPrimitiveTypes & aiPrimitiveType_TRIANGLE) == 0U) {
            continue;
        }
        if (!mesh.HasNormals()) {
            std::cerr << "Missing normals for triangle mesh: " << mesh.mName.C_Str() << '\n';
            return false;
        }
```

第 6 页的位移方向由三个位置算出，第 7 页的黄色线段却要读取模型的顶点法线。两页共用顶点数据，所以在复制前先检查[法线数组](https://github.com/assimp/assimp/blob/v5.4.3/include/assimp/mesh.h)。单个点或线网格可以跳过。若整个场景都没有三角形，或三角形网格在生成法线后仍缺少法线，程序会报告模型路径并退出。前五页用来生成房子的四个点由程序单独提供，不经过这段导入逻辑。

因为我们想要沿着三角形的法向量位移每个顶点，我们首先需要计算这个法向量。我们所要做的是计算垂直于三角形表面的向量，仅使用我们能够访问的3个顶点。你可能还记得在[变换](../01_getting_started/07_transformations.md)小节中，我们使用**叉乘**来获取垂直于其它两个向量的一个向量。如果我们能够获取两个平行于三角形表面的向量`a`和`b`，我们就能够对这两个向量进行叉乘来获取法向量了。

对同一空间的三点 $p_0,p_1,p_2$，建立两条边 $a=p_1-p_0$、$b=p_2-p_0$，法线为 $N=normalize(a\times b)$。交换叉乘顺序会反向；零面积三角形需要在资源处理时排除。这里用**观察空间**位置做叉乘，不能在透视除法后的坐标上求世界几何法线。

观察空间顶点程序同时把模型法线经逆转置矩阵变换，供下一小节复用：

```glsl
#version 330 core
layout (location = 0) in vec3 a_pos;
layout (location = 1) in vec3 a_normal;
layout (location = 2) in vec2 a_tex_coord;
uniform mat4 model;
uniform mat4 view;
out VertexData { vec3 normal; vec2 tex_coord; } vertex_out;
void main() {
    gl_Position = view * model * vec4(a_pos,1.0);
    vertex_out.normal = normalize(mat3(transpose(inverse(view*model))) * a_normal);
    vertex_out.tex_coord = a_tex_coord;
}
```

既然知道了如何计算法向量了，我们就能够计算爆破后的顶点位置了。用法向量和顶点位置向量计算出一个新的向量，它是位置向量沿着法线向量进行位移之后的结果。

时间位移写成 $p'_i=p_i+N\,A\,(\sin t+1)/2$，把正弦从 $[-1,1]$ 映射到 $[0,1]$，确保只向外移动再返回。本例取 $A=0.7$，等价于源码中的 `(sin(time_seconds)+1.0)*0.35`。位置偏移使用 w=0 的方向，随后才乘 projection。

当使用我们的[模型加载器](../03_model_loading/01_assimp.md)绘制一个模型时，**爆破**(Explode)效果的完整几何着色器是这样的。

```glsl
#version 330 core
layout (triangles) in;
layout (triangle_strip, max_vertices = 3) out;
in VertexData { vec3 normal; vec2 tex_coord; } vertex_in[];
out vec2 tex_coord;
uniform mat4 projection;
uniform float time_seconds;
uniform bool explode;
void main() {
    vec3 edge_a = vec3(gl_in[1].gl_Position-gl_in[0].gl_Position);
    vec3 edge_b = vec3(gl_in[2].gl_Position-gl_in[0].gl_Position);
    vec3 normal = normalize(cross(edge_a,edge_b));
    float distance = explode ? (sin(time_seconds)+1.0)*0.35 : 0.0;
    for (int i=0; i<3; ++i) {
        gl_Position = projection * (gl_in[i].gl_Position+vec4(normal*distance,0.0));
        tex_coord = vertex_in[i].tex_coord;
        EmitVertex();
    }
    EndPrimitive();
}
```

注意我们在发射顶点之前输出了对应的纹理坐标。片段着色器仍然采样木箱纹理。

```glsl
#version 330 core
in vec2 tex_coord;
out vec4 frag_color;
uniform sampler2D surface_texture;
void main() { frag_color = texture(surface_texture,tex_coord); }
```

而且别忘了在 OpenGL 代码中设置时间。进入第 6 页时记下起始时刻，每帧把经过的秒数传给 `time_seconds`。左侧始终绘制完整模型，右侧随时间展开、收拢。

![本仓库第 6 页实测，木箱和沿面法线平移的三角形](../img/04/09/explode.png)

## 法向量可视化

在这一部分中，我们将使用几何着色器来实现一个非常有用的例子，显示物体的法向量。当编写光照着色器时，你可能会得到一些奇怪的视觉输出，却很难确定导致问题的原因。法向量可能在加载顶点数据时就出了错，也可能是顶点属性的设置不正确，或者是着色器中的变换出了问题。有什么办法能检查提供的法向量是否正确呢？一个很好的办法就是把它们画出来。

思路是这样的：我们首先不使用几何着色器正常绘制场景。然后再次绘制场景，但这次只显示通过几何着色器生成的法向量。几何着色器接收一个三角形图元，并沿着法向量生成三条线——每个顶点一个法向量。下面是第 6、7 页共用的绘制分支。第 7 页右侧先画模型，再叠加法线，保留相同的变换和深度测试。

```cpp
                const bool exploding{page_index == 5U && side == 1};
                set_matrices(exploding ? model_program : base_program,
                             exploding ? explode_matrices : base_matrices);
                if (exploding) {
                    glUniform1i(explode_uniform, GL_TRUE);
                    // OpenGL: 进入爆破页时从相同相位开始，三角形整体沿面法线移动。
                    glUniform1f(time_uniform, static_cast<float>(now - phase_start));
                }
                // OpenGL: 激活与 surface_texture 的整数单元索引对应的纹理单元。
                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, surface);
                glUniform1i(exploding ? model_texture_uniform : base_texture_uniform, 0);
                draw_model(meshes);
                if (page_index == 6U && side == 1) {
                    set_matrices(normal_program, normal_matrices);
                    draw_model(meshes);
                }
```

这里用的是模型提供的**顶点法线**，与爆破用的三角形面法线不同。平滑曲面上顶点法线不必等于某个相邻面的几何法线。非均匀缩放下，位置乘 model/view，法线乘相应 3×3 逆转置并归一化；不能直接乘原矩阵后认为结果仍垂直。

变换后的观察空间法向量会以接口块的形式传递到下个着色器阶段。接下来，几何着色器会接收每一个顶点（包括一个位置向量和一个法向量），并在每个位置向量处绘制一个法线向量。

几何输入中的位置和法线均在观察空间。线起点是 $p$，终点是 $p+0.3N$，两个端点再分别投影。每条线调用一次 `EndPrimitive`，否则三组法线会连成一条折线。最大输出顶点数是 $3\times2=6$：

```glsl
#version 330 core
layout (triangles) in;
layout (line_strip, max_vertices = 6) out;
in VertexData { vec3 normal; vec2 tex_coord; } vertex_in[];
uniform mat4 projection;
void main() {
    for (int i=0; i<3; ++i) {
        gl_Position = projection * gl_in[i].gl_Position;
        EmitVertex();
        gl_Position = projection * (gl_in[i].gl_Position+vec4(vertex_in[i].normal*0.3,0.0));
        EmitVertex();
        EndPrimitive();
    }
}
```

像这样的几何着色器应该很容易理解了。注意我们将法向量乘以了一个标量（本例为 0.3），来限制显示出的法向量大小（否则它们就有点大了）。

因为法线的可视化通常都是用于调试目的，我们可以使用片段着色器，将它们显示为单色的线（如果你愿意也可以是非常好看的线）。

```glsl
#version 330 core
out vec4 frag_color;
void main() { frag_color = vec4(1.0,0.9,0.0,1.0); }
```

片段程序固定黄色，不需要为法线另外计算光照。运行时先正常绘制再叠加法线，得到类似原图的“毛茸茸”效果：

![上游教学图：geometry_shader_normals_backpack.png](../img/04/09/geometry_shader_normals_backpack.png)

![本仓库第 7 页实测，普通模型与顶点法线叠加](../img/04/09/normals.png)

细线的朝向帮助检查法线是否朝外、是否随模型转动，长度帮助识别归一化和缩放处理错误。这种调试显示也能启发毛发等技术，但真正毛发还需要更完整的几何、透明度和光照模型，不应把几条调试线称为完整毛发渲染。

> **常见误解：** `gl_in[].gl_Position` 不自动保证是世界或观察空间；它就是上个阶段写入的值。本例在模型顶点程序中有意暂存观察空间位置，最后由几何阶段乘投影，不能在两个阶段重复投影。

> **进阶（限制与替代）：** **输出扩增会消耗真实的顶点与带宽预算。** 几何 shader 的输出顶点数、总输出分量和吞吐都有实现限制，声明过大的 `max_vertices` 也不是免费资源。大量重复几何通常应比较预建网格、实例化与几何扩增的实际表现；法线可视化的价值在于调试表达清晰，不依赖它胜过所有其他绘制方案。

## 上游源码与附加资源

- [上游源码或资源对照](https://learnopengl.com/code_viewer_gh.php?code=src/4.advanced_opengl/9.1.geometry_shader_houses/geometry_shader_houses.cpp)
- [上游源码或资源对照](https://learnopengl.com/code_viewer_gh.php?code=src/4.advanced_opengl/9.2.geometry_shader_exploding/geometry_shader_exploding.cpp)
- [上游源码或资源对照](https://learnopengl.com/code_viewer_gh.php?code=src/4.advanced_opengl/9.3.geometry_shader_normals/normal_visualization.cpp)

## 本仓库示例

源码：[`main.cpp`](../../apps/04_advanced_opengl/09_geometry_shader/main.cpp)，目标：`04_advanced_opengl__09_geometry_shader`。正文标为源码的 C++/GLSL 均直接摘取此文件；标为概念说明的独立片段用于说明规范或未启用的更高版本功能。

初始化时按各 program 查询并缓存必需 uniform，任一位置为 -1 就报告失败并返回非零；渲染循环只使用已经检查的位置。位置属于具体 program，不能跨程序复用；也不能仅等待帧末 OpenGL 错误检查，因为 `glUniform*` 对位置 -1 会静默忽略更新。

```powershell
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug --target 04_advanced_opengl__09_geometry_shader
.\build\mingw-gcc-debug\apps\04_advanced_opengl\09_geometry_shader\04_advanced_opengl__09_geometry_shader.exe
```

依赖准备、多配置生成器与其他工具链见[构建指南](../build.md)。直接启动，按 **空格** 翻页，按 **Esc** 退出。三维场景用 WASD 移动、鼠标转向、滚轮缩放，按 **R** 复位。前五页为固定二维图形，第 6、7 页可移动相机。

| 页 | 左侧 | 右侧 |
| --- | --- | --- |
| 1 | 直接绘点 | 传递几何着色器 |
| 2 | 传递点 | 水平线 |
| 3 | 传递点 | 绿色房子 |
| 4 | 绿色房子 | 彩色房子 |
| 5 | 彩色房子 | 雪顶 |
| 6 | 普通模型 | 爆破动画 |
| 7 | 普通模型 | 叠加法线 |

## 本章整体回顾

几何阶段按图元处理输入，用 EmitVertex 和 EndPrimitive 生成输出。点扩增演示拓扑，爆破演示面法线位移，法线显示演示顶点法线与空间一致性；几何阶段不提供无条件的性能提升。

图片出处见[资源记录](../img/04/README.md)，对应关系与验证边界见[覆盖清单](coverage.md)。

技术核校：[英文原文](https://learnopengl.com/Advanced-OpenGL/Geometry-Shader)、[OpenGL 3.3 Core 规范](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)、[GLSL 3.30 规范](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)。

下一节：[实例化](10_instancing.md)。
