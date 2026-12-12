# 面剔除

| 项目 | 信息 |
| --- | --- |
| 原文 | [Face-culling](https://learnopengl.com/Advanced-OpenGL/Face-culling) |
| 作者 | Joey de Vries |
| 翻译 | Krasjet |
| 校对 | 暂未校对 |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/04%20Advanced%20OpenGL/04%20Face%20culling/) |
| 本仓库示例 | [`apps/04_advanced_opengl/04_face_culling/main.cpp`](../../apps/04_advanced_opengl/04_face_culling/main.cpp) |

尝试在脑子中想象一个 3D 立方体，数数你从任意方向最多能同时看到几个面。如果你的想象力没有那么丰富，可以拿起一个盒子试试。你可以从外面的任意位置、任意方向看向这个立方体，但你不会同时看到三个以上的面。所以我们为什么要浪费时间绘制我们看不见的那几个面呢？

如果我们想象任何一个闭合形状，它的每一个面都有两侧，每一侧要么**面向**用户，要么背对用户。如果我们能够只绘制**面向**观察者的面呢？

这正是**面剔除**（Face Culling）所做的。但我们仍要告诉 OpenGL 哪些面是正面（Front Face），哪些面是背面（Back Face）。OpenGL 使用了一个很巧妙的办法，分析顶点的**环绕顺序**（Winding Order）。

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

OpenGL 默认把窗口坐标中逆时针的三角形认作正面。这个判断不是比较顶点法线和视线方向，也不依赖光照计算；即使法线全部错误，面分类仍使用几何环绕。输入位置在模型空间固定，但相机转动后投影顺序可能改变，正是背面可被识别的原因。

![上游教学图：faceculling_frontback.png](../img/04/04/faceculling_frontback.png)

本仓库 `cube_vertices` 已逐三角形校验为从外部观察时 CCW，两个三角形组成每个面。不要只交换某一个三角形的顶点来修复整个面；网格所有面都应遵守约定。若模型变换含负缩放，几何的朝向可能反转，绘制时要考虑相应的 `glFrontFace` 选择。

## 面剔除

开启 `GL_CULL_FACE` 后，`glCullFace` 决定丢弃哪类面，`glFrontFace` 决定何为正面。它们是两个独立状态：

| 设置 | 含义 |
| --- | --- |
| `glCullFace(GL_BACK)` | 剔除背面，默认选择 |
| `glCullFace(GL_FRONT)` | 剔除正面 |
| `glCullFace(GL_FRONT_AND_BACK)` | 三角形两面都剔除，不等于禁止所有点线绘制 |
| `glFrontFace(GL_CCW)` / `GL_CW` | 把逆时针 / 顺时针设为正面 |

对应初始化源码：

```cpp
    glEnable(GL_CULL_FACE);
    // OpenGL: 选择丢弃背面三角形。
    glCullFace(GL_BACK);
    // OpenGL: 依据窗口坐标中的顶点环绕顺序定义正面。
    glFrontFace(GL_CCW);
```

模式 0 保留外表面，模式 1 把 CW 改为正面，仍剔除背面，于是外表面被丢弃、可以看见原先朝内的表面。本例片段着色器也提供 `gl_FrontFacing` 颜色区分，但启用背面剔除后保留下来的片段都属于当前定义的正面；颜色不能替代环绕设置。

```cpp
        if (key_pressed(window, GLFW_KEY_SPACE, previous_space)) {
            reverse_winding = !reverse_winding;
        }
        glFrontFace(reverse_winding ? GL_CW : GL_CCW);
```

![上游教学图：faceculling_reverse.png](../img/04/04/faceculling_reverse.png)

底本把“CCW 正面 + 剔除正面”和“CW 正面 + 剔除背面”作对照：对同一组多边形，它们保留的几何面相同，但 `gl_FrontFacing` 的真假分类不同，所以双面着色结果不一定一样。

关闭面剔除使用 `glDisable(GL_CULL_FACE)`。纹理 alpha 丢弃发生在片段程序内，面剔除更早发生：若草叶的背面已经被剔除，后面再写怎样的透明着色都无法把它找回来。天空盒从内部观察，也必须选择合适环绕或关闭剔除。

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

依赖准备、多配置生成器与其他工具链见[构建指南](../build.md)。按 Esc 退出。用 WASD 和鼠标移动视角，滚轮调整视野角。空格从模式 0 起按表中顺序循环切换。

| 模式 | 可观察内容 |
| --- | --- |
| 0 | CCW 为正面，剔除背面 |
| 1 | CW 为正面，剔除背面 |

![本仓库模式 0 实测截图](../img/04/04/04_face_culling.png)

## 本章整体回顾

正反面由投影后的环绕顺序判定，法线负责着色，二者职责不同。只有封闭且背面确实不可见的几何才适合直接剔除背面；负缩放和镜像需要重新检查环绕。

图片出处见[资源记录](../img/04/README.md)，对应关系与验证边界见[覆盖清单](coverage.md)。

技术核校：[英文原文](https://learnopengl.com/Advanced-OpenGL/Face-culling)、[OpenGL 3.3 Core 规范](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)、[GLSL 3.30 规范](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)。

下一节：[帧缓冲](05_framebuffers.md)。
