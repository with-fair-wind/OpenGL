# 面剔除

| 项目 | 信息 |
| --- | --- |
| 原文 | [Face-culling](https://learnopengl.com/Advanced-OpenGL/Face-culling) |
| 作者 | Joey de Vries |
| 翻译 | Krasjet |
| 校对 | 暂未校对 |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/04%20Advanced%20OpenGL/04%20Face%20culling/) |
| 本仓库示例 | [`apps/04_advanced_opengl/04_face_culling/main.cpp`](../../apps/04_advanced_opengl/04_face_culling/main.cpp) |

尝试在脑子中想象一个 3D 立方体，数数你从任意方向最多能同时看到几个面。如果你的想象力没有那么丰富，可以拿起一个盒子试试。你可以从外面的任意位置、任意方向看向这个立方体，但你不会同时看到三个以上的面。所以我们为什么要浪费时间绘制我们看不见的那几个面呢？如果我们能够以某种方式丢弃这几个看不见的面，我们就有机会省下不少片段着色器调用！

> **重要：** 从特定角度来看只能看见两个甚至一个面。按立方体的面数计算，看不见的面甚至超过了 50%。但每个面的投影面积不同，不能把面数比例直接换算成片段着色器调用次数。

这是一个很好的主意，但我们仍有一个问题需要解决：我们如何知道一个物体的某一个面不能从观察者视角看到呢？

如果我们想象任何一个闭合形状，它的每一个面都有两侧，每一侧要么**面向**用户，要么背对用户。如果我们能够只绘制**面向**观察者的面呢？

这正是**面剔除**(Face Culling)所做的。OpenGL能够检查所有**面向**(Front Facing)观察者的面，并渲染它们，而丢弃那些**背向**(Back Facing)的面，有机会节省很多片段着色器调用（它们的开销很大！）。但我们仍要告诉OpenGL哪些面是正向面(Front Face)，哪些面是背向面(Back Face)。OpenGL使用了一个很聪明的技巧，分析顶点数据的**环绕顺序**(Winding Order)。

> **补充（何时适合剔除）**　**面剔除按三角形投影后的环绕顺序判断正反面，把不需要的一面在片段阶段之前剔除。** 对封闭箱子而言，从外面看通常只需要面向观察者的表面；草叶、纸张、打开的薄壳却可能需要两面，不能直接套用同一策略。

> **补充（性能）**　剔除背面有机会减少后续片段工作，却不意味着必定快 50%：顶点处理仍然存在，收益取决于瓶颈、遮挡、分辨率和驱动。OpenGL 定义面分类与剔除状态，驱动实现；GLFW 只负责上下文和窗口，应用必须保证网格环绕约定一致。

```mermaid
flowchart LR
    A[模型顶点顺序] --> B[变换 裁剪 透视除法]
    B --> C[窗口坐标有向面积]
    C --> D[glFrontFace 决定正反]
    D --> E[glCullFace 选择剔除面]
    E --> F[保留面光栅化与着色]
```

## 环绕顺序

当我们定义一组三角形顶点时，我们会以特定的环绕顺序来定义它们，可能是**顺时针**（Clockwise）的，也可能是**逆时针**（Counter-clockwise）的。每个三角形由三个顶点组成。沿着提交的顺序，从第一个顶点走到第二个、第三个，最后再回到第一个，看看沿着哪个方向绕了一圈。

> **补充**　同一三角形的顶点可以按顺时针（CW）或逆时针（CCW）列出。面对一张纸看见逆时针，从纸背看就变成顺时针，因此一致的外表面顺序能用来分类封闭网格。

![上游教学图：faceculling_windingorder.png](../img/04/04/faceculling_windingorder.png)

可以看到，我们首先定义了顶点1，之后我们可以选择定义顶点2或者顶点3，这个选择将决定这个三角形的环绕顺序。下面只表示图中顶点的提交顺序。

```text
顺时针    1 → 2 → 3
逆时针    1 → 3 → 2
```

每组组成三角形图元的三个顶点就包含了一个环绕顺序。OpenGL在渲染图元的时候将使用这个信息来决定一个三角形是一个**正向**三角形还是**背向**三角形。默认情况下，在窗口坐标中呈逆时针的三角形将会被处理为正向三角形。

当你定义顶点顺序的时候，你应该想象对应的三角形是面向你的，所以你定义的三角形从正面看去应该是逆时针的。这里要注意，OpenGL 实际判定正反面是在顶点处理、裁剪、透视除法和视口变换之后。这些顶点就是从**观察者视角**所见的了。

在这个立方体上，朝向观察者的三角形就呈现出我们所指定的环绕顺序，而立方体另一面的三角形顶点则是以相反的环绕顺序所渲染的。这样的结果就是，我们所面向的三角形将会是正向三角形，而背面的三角形则是背向三角形。下面这张图显示了这个效果：

![上游教学图：faceculling_frontback.png](../img/04/04/faceculling_frontback.png)

在顶点数据中，我们将两个三角形都以逆时针顺序定义（正面的三角形是1、2、3，背面的三角形也是1、2、3（如果我们从正面看这个三角形的话））。然而，如果从观察者当前视角使用1、2、3的顺序来绘制的话，从观察者的方向来看，背面的三角形将会是以顺时针顺序渲染的。虽然背面的三角形是以逆时针定义的，它现在是以顺时针顺序渲染的了。这正是我们想要**剔除**（Cull，丢弃）的不可见面了！

> **补充（窗口坐标）**　OpenGL 默认把窗口坐标中逆时针的三角形认作正面。这个判断不是比较顶点法线和视线方向，也不依赖光照计算；即使法线全部错误，面分类仍使用几何环绕。输入位置在模型空间固定，但相机转动后投影顺序可能改变，正是背面可被识别的原因。

## 面剔除

在本节的开头我们就说过，OpenGL能够丢弃背向观察者的三角形图元。既然已经知道如何设置顶点的环绕顺序了，我们就可以使用OpenGL的**面剔除**选项了，它默认是禁用状态的。

原例在之前教程中使用的立方体顶点数据并不是按照逆时针环绕顺序定义的，所以作者更新了顶点数据，来反映逆时针的环绕顺序，你可以从[这里](https://learnopengl.com/code_viewer.php?code=advanced/faceculling_vertexdata)复制它们。尝试想象这些顶点，确认在每个三角形中它们都是以逆时针定义的，这是一个很好的习惯。

本仓库 `cube_vertices` 已逐三角形校验为从外部观察时 CCW，两个三角形组成每个面。不要只交换某一个三角形的顶点来修复整个面；网格所有面都应遵守约定。若模型变换含负缩放，几何的朝向可能反转，绘制时要考虑相应的 `glFrontFace` 选择。

要想启用面剔除，我们只需要启用OpenGL的`GL_CULL_FACE`选项。在默认的剔除设置下，所有背向面都将被丢弃。尝试飞进立方体内部，看看所有的内面是不是都被丢弃了。当我们想要绘制[上一节](03_blending.md)中的草时，需要让它的正向面和背向面都可见，可以再次禁用面剔除。

OpenGL允许我们改变需要剔除的面的类型。如果我们只想剔除正向面而不是背向面会怎么样？我们可以调用`glCullFace`来定义这一行为。比如 `glCullFace(GL_FRONT)` 表示只剔除正面。

`glCullFace`函数有三个可用的选项：

- `GL_BACK`：只剔除背向面。
- `GL_FRONT`：只剔除正向面。
- `GL_FRONT_AND_BACK`：剔除正向面和背向面。

`glCullFace`的初始值是`GL_BACK`。除了需要剔除的面之外，我们也可以通过调用`glFrontFace`，告诉OpenGL我们希望将顺时针的面（而不是逆时针的面）定义为正向面。默认值是`GL_CCW`，它代表的是逆时针的环绕顺序，另一个选项是`GL_CW`，它（显然）代表的是顺时针顺序。

开启 `GL_CULL_FACE` 后，`glCullFace` 决定丢弃哪类面，`glFrontFace` 决定何为正面。它们是两个独立状态：

| 设置 | 含义 |
| --- | --- |
| `glCullFace(GL_BACK)` | 剔除背面，默认选择 |
| `glCullFace(GL_FRONT)` | 剔除正面 |
| `glCullFace(GL_FRONT_AND_BACK)` | 三角形两面都剔除，不等于禁止所有点线绘制 |
| `glFrontFace(GL_CCW)` / `GL_CW` | 把逆时针 / 顺时针设为正面 |

我们可以来做一个实验，告诉OpenGL现在顺时针顺序代表的是正向面：第 1 页两侧都剔除背面，左侧使用默认的 `GL_CCW`，右侧改成 `GL_CW`。下面是 `04_face_culling/main.cpp` 中三页共用的状态设置与绘制代码。

```cpp
            // OpenGL: 从箱内观察时，先让两侧使用相同的正面定义。
            const bool clockwise{(page_index == 0U && side == 1) ||
                                 (page_index == 1U && side == 0)};
            // OpenGL: 用窗口坐标下的环绕方向定义正面。
            glFrontFace(clockwise ? GL_CW : GL_CCW);
            // OpenGL: 第二页右侧剔除正面，保留下来的几何与左侧相同。
            glCullFace(page_index == 1U && side == 1 ? GL_FRONT : GL_BACK);
            if (page_index == 2U && side == 0) {
                // OpenGL: 禁用剔除后，朝向相机的内壁也会被光栅化。
                glDisable(GL_CULL_FACE);
            } else {
                glEnable(GL_CULL_FACE);
            }
            draw_scene(uniforms);
```

这样的结果是，右边只有原先按逆时针约定判作背面的三角形被渲染了。注意箱子顶面和底面的变化。

![上游教学图：faceculling_reverse.png](../img/04/04/faceculling_reverse.png)

![本仓库第 1 页实测，两种正面定义](../img/04/04/04_face_culling.png)

注意你可以仍使用默认的逆时针环绕顺序，但剔除正向面，来达到保留相同三角形的效果。第 2 页左侧用 `GL_CW` 配合 `GL_BACK`，右侧用 `GL_CCW` 配合 `GL_FRONT`。对同一组多边形，它们保留的几何面相同，但 `gl_FrontFacing` 的真假分类不同，所以双面着色结果不一定一样。本例的片段着色器把背面涂成了品红色。

```glsl
#version 330 core
in vec3 local_pos;
out vec4 frag_color;
uniform vec4 object_color;
void main()
{
    float pattern = mod(floor((local_pos.x + 0.5) * 8.0) +
                        floor((local_pos.z + 0.5) * 8.0), 2.0);
    frag_color = vec4((gl_FrontFacing ? object_color.rgb : vec3(0.9, 0.15, 0.65)) * mix(0.72, 1.0, pattern), object_color.a);
}
```

![本仓库第 2 页实测，相同的几何和不同的正反面标志](../img/04/04/face_classification.png)

关闭面剔除使用 `glDisable(GL_CULL_FACE)`。纹理 alpha 丢弃发生在片段程序内，面剔除更早发生：若草叶的背面已经被剔除，后面再写怎样的透明着色都无法把它找回来。天空盒从内部观察，也必须选择合适环绕或关闭剔除。第 3 页让你直接从橙色箱子内部看向蓝色箱子。左边的内壁挡住了视线，右边剔除背面后可以看到外面的蓝色箱子。

![本仓库第 3 页实测，箱内视角下关闭与开启背面剔除](../img/04/04/face_inside.png)

可以看到，面剔除是一个提高OpenGL程序性能的很棒的工具。但你需要记住哪些物体能够从面剔除中获益，而哪些物体不应该被剔除。

## 练习

你能够重新定义顶点数据，将每个三角形设置为顺时针顺序，并将顺时针的三角形设置为正向面，仍将场景渲染出来吗？[参考解答](https://learnopengl.com/code_viewer_gh.php?code=src/4.advanced_opengl/4.face_culling_exercise1/face_culling_exercise1.cpp)

> **补充（练习提示）**　从立方体外侧看每个面，重排顶点后用 `glFrontFace(GL_CW)` 指定正面。本仓库的模式切换只改变状态，练习还需要你改变顶点顺序。

> **常见误解：** 顶点法线、材质是否透明、深度测试都不决定正面。环绕决定分类，剔除状态决定是否保留，法线决定后续着色，各环节需分别检查。

> **进阶（镜像变换）：** **含反射的变换可能翻转网格定向。** 负缩放常用于镜像模型，但它可能把原本一致的 CCW 外表面变成 CW。应用可以针对该批绘制调整正面定义，或在资源处理阶段修正索引；同时法线仍需使用适当的逆转置矩阵。修复法线只修复光照，不会自动修复面剔除，两项应分别核验。

## 上游源码与附加资源

- [上游源码或资源对照](https://learnopengl.com/code_viewer.php?code=advanced/faceculling_vertexdata)
- [上游源码或资源对照](https://learnopengl.com/code_viewer.php?code=advanced/faceculling-exercise1)

## 本仓库示例

源码：[`main.cpp`](../../apps/04_advanced_opengl/04_face_culling/main.cpp)，目标：`04_advanced_opengl__04_face_culling`。正文标为源码的 C++/GLSL 均直接摘取此文件；标为概念说明的独立片段用于说明规范或未启用的更高版本功能。

```powershell
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug --target 04_advanced_opengl__04_face_culling
.\build\mingw-gcc-debug\apps\04_advanced_opengl\04_face_culling\04_advanced_opengl__04_face_culling.exe
```

依赖准备、多配置生成器与其他工具链见[构建指南](../build.md)。直接启动，按 **空格** 翻页，按 **R** 恢复本页预置视角。用 WASD 移动、鼠标转向、滚轮调整视野角，按 **Esc** 退出。两个视口共用相机，标题按从左到右的顺序标出对照条件。以下页码从 1 开始，源码中的 `page_index` 从 0 开始。

| 页 | 左侧 | 右侧 |
| --- | --- | --- |
| 1 | CCW 为正面，剔除背面 | CW 为正面，剔除背面 |
| 2 | CW 为正面，剔除背面 | CCW 为正面，剔除正面 |
| 3 | 箱内观察，不剔除 | 箱内观察，剔除背面 |

## 本章整体回顾

正反面由投影后的环绕顺序判定，法线负责着色，二者职责不同。只有封闭且背面确实不可见的几何才适合直接剔除背面；负缩放和镜像需要重新检查环绕。

图片出处见[资源记录](../img/04/README.md)，对应关系与验证边界见[覆盖清单](coverage.md)。

技术核校：[英文原文](https://learnopengl.com/Advanced-OpenGL/Face-culling)、[OpenGL 3.3 Core 规范](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)、[GLSL 3.30 规范](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)。

下一节：[帧缓冲](05_framebuffers.md)。
