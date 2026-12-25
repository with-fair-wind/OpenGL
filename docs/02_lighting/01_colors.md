# 颜色

| 项目 | 内容 |
| --- | --- |
| 原文 | [Colors](https://learnopengl.com/Lighting/Colors) |
| 作者 | JoeyDeVries |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/02%20Lighting/01%20Colors/) |
| 本仓库示例 | [`apps/02_lighting/01_colors/`](../../apps/02_lighting/01_colors/) |
| 翻译 | [Geequlim](http://geequlim.com/), Krasjet |
| 校对 | [AoZhang](https://github.com/SuperAoao) |

在前面的教程中我们已经简要提到过该如何在 OpenGL 中使用颜色（Color），但是我们至今所接触到的都是很浅层的知识。本节我们将会更深入地讨论什么是颜色，并且还会为接下来的光照（Lighting）教程创建一个场景。

**一句话核心：** 在图形学的简化模型里，**最终颜色 = 光源颜色 × 物体颜色**（逐分量相乘）——相乘不是随意规定，而是「物体吸收一部分光、反射剩余部分」这一物理事实的直接近似。

## 现实中的光与颜色

现实世界中有无数种颜色，每一个物体都有它们自己的颜色。我们需要使用（有限的）数值来模拟真实世界中（无限）的颜色，所以并不是所有现实世界中的颜色都可以用数值来表示。然而我们仍能通过数值表现出非常多的颜色，甚至你可能都不会注意到与现实的颜色有任何差异。颜色可以数字化地由红色（Red）、绿色（Green）和蓝色（Blue）三个分量组成，它们通常被缩写为 RGB。在给定的 RGB 色彩空间和设备范围内，可以用这三个值组合出很多颜色。原文用 `glm::vec3(1.0f, 0.5f, 0.31f)` 表示一种**珊瑚红**（Coral）颜色，本仓库示例把它写作常量 `glm::vec3{1.0F, 0.50F, 0.31F}`。

我们在现实生活中看到一个不透明、自己不发光的物体时，看到的是它向我们眼睛所在方向**反射**（Reflect）的光。物体会**吸收**（Absorb）一部分入射光，不同波长的光被吸收的比例也可能不同。例如，太阳发出的可见白光其实是由许多不同的颜色组合而成的（如下图所示）。如果我们将白光照在一个蓝色的玩具上，玩具会较多地反射蓝光，较少地反射其它可见波段的光。反射光进入眼睛，让这个玩具看起来是蓝色的。下图显示的是一个珊瑚红的玩具，它以不同强度反射了多个颜色。

![](../img/02/01/light_reflection.png)

你可以看到，白色的阳光实际上包含了许多不同波长的可见光。玩具对它们的反射程度各不相同。被反射到眼睛里的光组合起来，就让我们感知到了图中的珊瑚红。

> **重要：** 从技术上来说，情况会更复杂一些，但我们将在 PBR 章节中进一步探讨。

我们可以用一个简单的模型将这个想法应用在图形领域。当我们在 OpenGL 中创建一个光源时，我们希望给光源一个颜色。在上一段中我们有一个白色的太阳，所以我们也将光源设置为白色。当我们把光源的颜色与物体的颜色值相乘，就能近似表示这种光照下物体的颜色。让我们再次审视我们的玩具（这一次它还是珊瑚红），看看如何在图形学中计算出它的反射颜色——将两个颜色向量在同一线性 RGB 空间里逐分量相乘，结果就是此简化模型的颜色向量：

| 光源颜色 | 物体颜色（反射率） | 相乘结果 |
| --- | --- | --- |
| `(1.0, 1.0, 1.0)` 白 | `(1.0, 0.5, 0.31)` 珊瑚红 | `(1.0, 0.50, 0.31)` 珊瑚红 |
| `(0.0, 1.0, 0.0)` 绿 | `(1.0, 0.5, 0.31)` 珊瑚红 | `(0.0, 0.50, 0.0)` 深绿 |
| `(0.33, 0.42, 0.18)` 深橄榄绿 | `(1.0, 0.5, 0.31)` 珊瑚红 | `(0.33, 0.21, 0.0558)` |

我们可以看到，玩具在白色光源下对红、绿、蓝三个分量都做出了一定的反射。由此，在这个简化模型中，我们可以把物体的颜色理解为**物体对光源各颜色分量的反射比例**。现在，如果我们使用绿色的光源又会发生什么呢？

可以看到，并没有红色和蓝色的光让我们的玩具来吸收或反射。这个玩具反射了一半的绿色分量，看上去是深绿色（Dark-greenish）的。这样做的结果是，一个珊瑚红的玩具突然变成了深绿色物体。现在我们来看另一个例子，使用深橄榄绿色（Dark olive-green）的光源。

> **补充（逐分量相乘）**　蓝色分量是 $0.18\times0.31=0.0558$，保留两位小数约为 0.06。光源里绿色比红色多，乘上玩具的反射率以后，红色却比绿色多了。看看第二组对照里的小灯和箱子，你能看出这个区别吗？

可以看到，我们可以使用不同的光源颜色来让物体显现出意想不到的颜色。有创意地利用颜色其实并不难。

这些颜色的理论已经足够了，下面我们来构造一个实验用的场景吧。

> **常见误解：** 物体的颜色和光的颜色「叠加」（相加）得到最终颜色。
> **纠正：** 这里是**逐分量相乘**。如果一个物体只能反射红光，反射率是 `(1, 0, 0)`，用纯绿光 `(0, 1, 0)` 照射它，得到的是 `(0, 0, 0)`。这和上面能反射一半绿光的珊瑚红玩具不同。

## 创建一个光照场景

在接下来的教程中，我们将会广泛地使用颜色来模拟现实世界中的光照效果，创造出一些有趣的视觉效果。由于我们现在将会使用光源了，我们希望将它们显示为可见的物体，并在场景中至少加入一个物体来测试模拟光照的效果。

首先我们需要一个物体来作为**被照亮**（lit）的对象，我们将使用前面教程中那个著名的立方体箱子。我们还需要一个物体来代表光源在 3D 场景中的位置。简单起见，我们依然使用一个立方体来代表光源——我们已拥有立方体的[顶点数据](https://learnopengl.com/code_viewer.php?code=getting-started/cube_vertices)。

填写顶点缓冲对象（VBO）、设定顶点属性指针这些步骤对你来说应该已经很容易了，所以我们不再赘述。如果你仍然觉得困难，建议复习[之前的教程](../01_getting_started/04_hello_triangle.md)。

我们首先需要一个顶点着色器来绘制箱子。与之前的顶点着色器相比，箱子的顶点位置处理保持不变（这一次我们不需要纹理坐标了）。本仓库 `01_colors/main.cpp` 中箱子和灯的顶点着色器内容相同，下面是其中一份。

```glsl
#version 330 core
layout (location = 0) in vec3 a_pos;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    gl_Position = projection * view * model * vec4(a_pos, 1.0);
}
```

因为我们还要创建一个表示灯（光源）的立方体，所以我们还要为这个灯创建一个专门的 VAO。当然我们也可以让这个灯和其它物体使用同一个 VAO，简单地对它的 model（模型）矩阵做一些变换就好了，然而接下来的教程中我们会频繁地对顶点数据和属性指针做出修改，我们并不想让这些修改影响到灯（我们只关心灯的顶点位置），因此有必要为灯创建一个新的 VAO（逐字取自示例）：

```cpp
    // OpenGL: 为箱子和灯分别申请顶点数组名称。
    glGenVertexArrays(1, &cube_vao);
    glGenVertexArrays(1, &light_vao);
    // OpenGL: 两套顶点数组共用一个顶点缓冲。
    glGenBuffers(1, &vbo);

    // OpenGL: 选择这次上传的目标缓冲。
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    // OpenGL: 一次上传静态顶点，大小参数以字节计。
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices.size() * sizeof(float)),
                 vertices.data(), GL_STATIC_DRAW);

    // OpenGL: 后续属性配置记录在当前 VAO 中。
    glBindVertexArray(cube_vao);
    // OpenGL: 记录当前位置属性的格式、字节步长和 VBO 关联。
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * static_cast<GLsizei>(sizeof(float)),
                          nullptr);
    // OpenGL: 允许绘制时从缓冲读取位置属性。
    glEnableVertexAttribArray(0);

    // OpenGL: 光源小立方体复用同一个 VBO，只是绑定到另一个 VAO，方便独立绘制。
    glBindVertexArray(light_vao);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * static_cast<GLsizei>(sizeof(float)),
                          nullptr);
    glEnableVertexAttribArray(0);
```

灯立方体复用箱子的 VBO。调用 `glVertexAttribPointer` 时，OpenGL 把当时绑定在 `GL_ARRAY_BUFFER` 上的缓冲与属性 0 关联起来，记录在当前 VAO 中。切换到 `light_vao` 时这个缓冲仍然绑定着，所以可以再记录一次关联，无须重复上传。

两套 VAO 各自保存属性配置。以后只给箱子启用法线属性，不会让灯也启用它。不过，如果把共享 VBO 改成位置和法线交错排列，每个顶点从 3 个浮点数变成 6 个，两个 VAO 的位置步长就都得更新。

现在我们已经创建了表示灯和被照亮的物体箱子，只需要再定义一个片段着色器（逐字取自示例）：

```glsl
#version 330 core
out vec4 frag_color;

uniform vec3 object_color;
uniform vec3 light_color;

void main()
{
    frag_color = vec4(object_color * light_color, 1.0);
}
```

这个片段着色器从 uniform 变量中接受物体的颜色和光源的颜色。正如本节一开始所讨论的那样，我们将光源的颜色和物体（反射的）颜色相乘。我们把物体的颜色设置为之前提到的珊瑚红色，并把光源设置为白色。下面是 `01_colors/main.cpp` 中物体和白光的颜色。

```cpp
constexpr glm::vec3 object_color{1.0F, 0.50F, 0.31F};
constexpr glm::vec3 white_light{1.0F, 1.0F, 1.0F};
```

要注意的是，如果箱子和灯使用同一个着色器程序，当我们修改计算物体颜色的方式时，灯的颜色也可能随之改变，这并不是我们想要的效果。我们不希望灯的颜色在接下来的教程中因光照计算的结果而受到影响，而是希望它能够与其它的计算分离。

为了实现这个目标，我们需要为灯的绘制创建另外的一套着色器，从而能保证它能够在其它光照着色器发生改变的时候不受影响。顶点着色器与上面那份是一样的，可以直接复用；灯的片段着色器则输出 `light_color`，保证灯的颜色一直发亮（逐字取自示例）：

```glsl
#version 330 core
out vec4 frag_color;

uniform vec3 light_color;

void main()
{
    frag_color = vec4(light_color, 1.0);
}
```

当我们想要绘制物体的时候，使用光照着色器绘制箱子；当想要绘制灯的时候，就使用灯的着色器。在之后的教程里我们会逐步更新这个光照着色器，从而能够慢慢地实现更真实的效果。

使用这个灯立方体的主要目的是为了让我们知道光源在场景中的具体位置。我们通常在场景中定义一个光源的位置，但这只是一个位置，它并没有视觉意义。为了显示真正的灯，我们将表示光源的立方体绘制在与光源相同的位置，并将它缩小一点。灯的位置在本例中是固定的，所以只需在渲染循环之前设置一次模型矩阵。

```cpp
    glm::mat4 light_model{1.0F};
    light_model = glm::translate(light_model, light_position);
    light_model = glm::scale(light_model, glm::vec3{0.2F});
```

每个视口都要画两次。下面这段开始前，程序已经选中箱子的着色器程序并上传了颜色和矩阵。先让箱子的 VAO 提供 36 个顶点，组成 12 个三角形，再切换到灯的程序和 VAO，绘制同一组顶点。

```cpp
            glBindVertexArray(cube_vao);
            // OpenGL: 每三个顶点组成一个三角形，立方体共有十二个三角形。
            glDrawArrays(GL_TRIANGLES, 0, 36);

            glUseProgram(light_program);
            glUniform3fv(glGetUniformLocation(light_program, "light_color"), 1,
                         glm::value_ptr(light_color));
            glUniformMatrix4fv(glGetUniformLocation(light_program, "model"), 1, GL_FALSE,
                               glm::value_ptr(light_model));
            glUniformMatrix4fv(glGetUniformLocation(light_program, "view"), 1, GL_FALSE,
                               glm::value_ptr(view));
            glUniformMatrix4fv(glGetUniformLocation(light_program, "projection"), 1, GL_FALSE,
                               glm::value_ptr(projection));
            glBindVertexArray(light_vao);
            glDrawArrays(GL_TRIANGLES, 0, 36);
```

两个程序各自保存 uniform 的值。即使观察矩阵和投影矩阵相同，也要分别传给两个程序。灯使用自己的模型矩阵，因而这次绘制会得到位于光源处的小立方体。

如果一切顺利，原文教程的运行效果如下图所示：

![](../img/02/01/colors_scene.png)

没什么好看的是吗？但我保证在接下来的教程中它会变得更加有趣。

如果你觉得将上面的代码片段整合到一起非常困难，可以来[这里](https://learnopengl.com/code_viewer_gh.php?code=src/2.lighting/1.colors/colors.cpp)看一下源代码，并仔细研究我的代码和注释。

> **本仓库示例**　直接启动 `02_lighting__01_colors`。左边一直是白光，右边先用纯绿光。按一次空格，右边换成深橄榄绿光。比较两个小立方体的颜色，再比较两个大立方体的颜色。下面是 `01_colors/main.cpp` 在绘制每个视口前选择光色的语句。`side` 为 0 时绘制左侧，`page.right_light` 保存当前页右侧的光色。

```cpp
            const glm::vec3 light_color{side == 0 ? white_light : page.right_light};
```

![本仓库实测，第 1 页左侧白光、右侧纯绿光](../img/02/01/colors.png)

![本仓库实测，第 2 页左侧白光、右侧深橄榄绿光](../img/02/01/colors_olive.png)

怎样用画面检查上面的乘法？先在小灯内部取一个像素，再取同一侧箱子内部的像素。第 2 页右侧实测的 8 位 RGB 分别是 `(84, 107, 46)` 和 `(84, 54, 14)`。红色分量保留，绿色约减半，蓝色只剩原来的 31% 左右。计算时应先用浮点数相乘，最后再换算到 0–255。

> **分层解释：** 这一步分别由谁负责？
> - **应用程序（本示例）**：决定光源颜色、物体颜色，把它们作为 uniform 上传；为灯维护独立的 VAO 与着色器程序。
> - **OpenGL 管线**：物体片段着色器读取两个 uniform，逐分量相乘后输出片段颜色。
> - **物理世界**：真实的「吸收-反射」发生在连续光谱上，RGB 三分量相乘只是它的高度简化——但对入门渲染已经足够逼真。

## 光照在管线中的位置

颜色组合发生在片段着色器——这是整个光照章节的主战场。本节版本的全景链路：

```mermaid
flowchart LR
    A["顶点着色器<br/>MVP 变换"] --> B["光栅化<br/>插值生成片段"]
    B --> C["片段着色器<br/>object_color × light_color"]
    C --> D["帧缓冲 → 屏幕"]
    E["uniform<br/>object_color / light_color"] -.-> C
```

接下来的几节会往这个片段着色器里逐步添加法线与光照方向、视线方向、材质结构体、贴图和多种光源。**骨架不变，只是着色器内部的计算越来越丰富。**

> **进阶（RGB 与光谱）**　**RGB 的逐分量乘法是近似。** 对普通的不透明漫反射表面，入射光谱与表面反射率都随波长变化。计算观察到的颜色时，要把反射光谱按观察者的颜色匹配函数加权积分。两种光谱在白光下可能看上去一样，换一种照明却能看出区别。只保留三个 RGB 分量时，这种差别可能已经丢失了。

> **进阶（让光源随时间变色）**　**每帧只需改变光源的颜色，物体的反射率可以保持不变。** 在[材质](03_materials.md)一节里，我们会给三个颜色分量分别设置不同的变化频率。先试着预测一下，当光源的红色分量逐渐降低时，珊瑚红的箱子会有什么变化？再看看光源和物体一起变色时，它们的颜色是否始终相同。

## 练习

以下是本仓库的补充练习。

- 用 `sin` 和 `glfwGetTime` 让光色随时间变化，观察立方体颜色如何跟着变化。
- 把物体颜色换成纯红 `(1, 0, 0)`，在第 1 页比较它与原来的珊瑚红箱子在绿光下的区别。
- 把物体换成纯白反射率 `(1, 1, 1)`，观察它在不同光色下的表现：此时物体颜色完全由光源决定。

## 本仓库示例

示例目录：`apps/02_lighting/01_colors/`

构建（默认 MinGW GCC Debug，需 MSYS2 UCRT64 在 PATH 中）：

```powershell
conan install . -of build/mingw-gcc-debug -pr:h conan/profiles/mingw-gcc -pr:b conan/profiles/mingw-gcc -s build_type=Debug --build=missing
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug
```

运行：

```powershell
.\build\mingw-gcc-debug\apps\02_lighting\01_colors\02_lighting__01_colors.exe
```

窗口标题从左到右列出当前两种光色。按 **空格** 在白光与纯绿光、白光与深橄榄绿光两组对照间切换，按 **Esc** 退出。

## 本章整体回顾

本节是光照章节的「第一块积木」：

- **局部（一个公式）**：最终颜色 = 光源颜色 × 物体颜色，逐分量相乘；相乘对应「吸收-反射」的物理直觉。
- **局部（一个场景骨架）**：物体 + 光源标记两套着色器、两个 VAO、固定视角——下一节会沿用这套骨架。
- **整体（一个缺口）**：目前光照结果与表面朝向、光源方向完全无关——立方体六个面亮度一样，「看起来是张卡片而不是立方体」。下一节引入**法向量**和**漫反射**，让朝向光源的面亮、背向光源的面暗，物体才会真正「立体」起来。

下一节：[基础光照](02_basic_lighting.md)
