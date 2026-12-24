# 坐标系统

| 项目 | 内容 |
| --- | --- |
| 原文 | [Coordinate Systems](https://learnopengl.com/Getting-started/Coordinate-Systems) |
| 作者 | JoeyDeVries |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/01%20Getting%20started/08%20Coordinate%20Systems/) |
| 本仓库示例 | [`apps/01_getting_started/06_coordinate_systems/`](../../apps/01_getting_started/06_coordinate_systems/) |
| 翻译 | linkoln, Geequlim, Krasjet, [BLumia](https://github.com/blumia/) |
| 校对 | AoZhang |

上一节我们学会了用矩阵变换顶点。但变换**发生在哪个坐标系里**？接下来看看一个顶点在画到屏幕上之前，要经过哪些坐标空间。OpenGL 需要顶点着色器给出齐次裁剪坐标。裁剪以后，OpenGL 对保留的坐标做透视除法，把它们变成标准化设备坐标（Normalized Device Coordinates，NDC）。这时可见范围在三个轴上都是 $[-1,1]$。然后视口变换把 NDC 映射到窗口坐标。

**一句话核心：** 模型、观察和投影矩阵把局部坐标依次变换到世界、观察和裁剪空间。裁剪后，OpenGL 通过透视除法和视口变换得到窗口坐标。

将坐标变换为 NDC、再转化为屏幕坐标的过程通常是分步进行的，像流水线一样。在流水线中，顶点在最终转化为屏幕坐标之前会经过多个**过渡**坐标系（Intermediate Coordinate System）。好处在于：在特定的坐标系统中，某些操作更方便——例如在局部空间修改物体、在世界空间摆放多个物体、在观察空间模拟相机。对我们比较重要的共有 5 个坐标系统：

- 局部空间（Local Space，也叫物体空间 Object Space）
- 世界空间（World Space）
- 观察空间（View Space，也叫视觉空间 Eye Space）
- 裁剪空间（Clip Space）
- 屏幕空间（Screen Space）

## 概述

你现在可能会对什么是坐标空间、什么是坐标系统感到非常困惑，所以我们将用一种更加通俗的方式来解释它们。下面，我们先看一张整体的图片，之后再讲解每个空间的具体功能。

为了把坐标从一个坐标系变换到另一个，我们需要几个变换矩阵，最重要的是**模型**（Model）、**观察**（View）、**投影**（Projection）三个矩阵。顶点坐标起始于**局部空间**（称为**局部坐标** Local Coordinate），依次变为**世界坐标**（World Coordinate）、**观察坐标**（View Coordinate）、**裁剪坐标**（Clip Coordinate），最后以**屏幕坐标**（Screen Coordinate）结束。下图展示了整个流程：

![](../img/01/08/coordinate_systems.png)

1. 局部坐标是对象相对于局部原点的坐标，也是物体起始的坐标。
2. 下一步把局部坐标变换为世界坐标：世界坐标相对于世界的全局原点，物体将和其他物体一起在世界中摆放。
3. 再把世界坐标变换为观察坐标：每个坐标都从摄像机/观察者的角度观察。
4. 将观察坐标投影到裁剪空间，再裁剪图元。对保留的裁剪坐标除以 $w$，得到各轴范围为 $[-1,1]$ 的标准化设备坐标。
5. 最后，**视口变换**（Viewport Transform）把标准化设备坐标映射到 `glViewport` 定义的窗口区域。光栅化器用变换后的图元产生片段。

上图给出了顶点变成片段以前经过的几个阶段。刚看到这么多坐标空间，可能还不容易分清它们各有什么用途。接下来我们会逐个解释。

你可能已经大致了解了每个坐标空间的作用。需要修改物体本身时，在局部空间中操作比较方便。需要按其它物体的位置摆放这个物体时，在世界空间中操作更直观。我们也可以把三个矩阵预先相乘，从局部坐标直接算出裁剪坐标。分开构造这些矩阵会更灵活。同一个观察和投影矩阵可以给多个物体复用，每个物体只换模型矩阵。下面是分步变换的全景链路。

```mermaid
flowchart LR
    A["局部坐标<br/>Local Space"] -->|"model 模型矩阵"| B["世界坐标<br/>World Space"]
    B -->|"view 观察矩阵"| C["观察坐标<br/>View Space"]
    C -->|"projection 投影矩阵"| D["裁剪坐标<br/>Clip Space"]
    D --> H["图元裁剪"]
    H -->|"透视除法：各分量除以 w"| E["NDC 标准化设备坐标"]
    E -->|"视口变换 glViewport"| F["屏幕坐标<br/>Screen Space"]
    F --> G["光栅化 → 片段 → 像素"]
```

> **职责边界：** 应用用 GLM 计算模型、观察和投影矩阵。GLFW 提供窗口、上下文和帧缓冲尺寸，应用据此设置视口。OpenGL 规范定义矩阵 uniform、图元裁剪、透视除法与视口变换的行为，驱动和 GPU 按这套规则执行绘制。设置视口时只更新状态，绘制时管线才按该状态转换坐标。

## 局部空间

**一句话核心：** 局部空间是物体「出生」时的坐标系——所有顶点都相对物体自身原点定义，与它最终被放在哪里无关。

局部空间是指物体自身的坐标空间。想象你在一个建模软件（比如说 Blender）中创建了一个立方体。你创建的立方体的中心有可能位于局部原点 $(0,0,0)$，即便它最后在程序中处于完全不同的位置。甚至有可能你创建的所有模型都以 $(0,0,0)$ 为初始位置（译注：然而它们会最终出现在世界的不同位置）。所以，你的模型的所有顶点都是在**局部**空间中，它们相对于你的物体来说都是局部的。

我们一直使用的那个箱子的顶点坐标设定在 $-0.5$ 到 $0.5$ 的范围中，$(0,0,0)$ 是它的原点。这些都是局部坐标。

## 世界空间

**一句话核心：** 世界空间是物体在全局场景中的位置；把局部坐标搬进世界空间靠的是**模型矩阵**（Model Matrix）。

如果我们将所有的物体导入到程序当中，它们有可能会全挤在世界的原点 $(0,0,0)$ 上，这并不是我们想要的结果。我们想为每一个物体定义一个位置，从而能在更大的世界当中放置它们。世界空间中的坐标正如其名，是指顶点相对于（游戏）世界的坐标。物体的坐标从局部空间变换到世界空间，这个变换由**模型矩阵**（Model Matrix）实现。

模型矩阵是一种变换矩阵，它能通过对物体进行位移、缩放、旋转来将它置于它本应该在的位置或朝向。想象一下要在郊区的小镇上放一栋房子。你需要先将它缩小（它在局部空间中太大了），绕 Y 轴往左旋转一点以搭配附近的房子，再将它移到镇上的目的地。你也可以把上一节将箱子到处摆放用的那个矩阵大致看作一个模型矩阵。我们将箱子的局部坐标变换到了场景中的不同位置。

## 观察空间

**一句话核心：** 观察空间（也叫摄像机空间、视觉空间）是世界坐标经过观察矩阵变换后、从相机视角看到的空间——「移动相机」等价于「反向移动整个世界」。

观察空间经常被称作 OpenGL 的**摄像机**（Camera）。观察矩阵（View Matrix）由一系列位移和旋转组合而成，把世界坐标变换到观察空间。在下一节中我们将深入讨论如何创建一个这样的观察矩阵来模拟一个摄像机。

## 裁剪空间

**一句话核心：** 顶点着色器输出裁剪坐标。光栅化前，管线裁剪超出齐次裁剪体积的图元部分，然后对保留的坐标执行透视除法。

本节的顶点着色器把四分量的裁剪坐标 $(x_c,y_c,z_c,w_c)$ 写入 `gl_Position`。投影矩阵把应用设定的观察体积映射到 OpenGL 的裁剪体积。例如正射投影若将观察空间 X 轴范围设为 $[-1000,1000]$，那么 $x=1250$ 的点会落在右裁剪平面之外。对穿过平面的图元，OpenGL 可以裁出仍在体积内的部分。[OpenGL 3.3 Core §2.13、§2.19](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)

> **重要：** 如果只是图元（Primitive，如三角形）的**一部分**超出裁剪体积，OpenGL 会重新构建这个三角形为一个或多个三角形，使其适合裁剪范围。

投影矩阵的参数定义了观察空间中的可见体积，透视投影下称为**平截头体**（Frustum）。体积内的图元仍可能被遮挡。图元裁剪完成后，OpenGL 对保留下来的顶点做**透视除法**（Perspective Division），也就是把位置的 $x_c$、$y_c$、$z_c$ 分别除以 $w_c$，得到三分量的 NDC。接下来，视口变换把 NDC 映射到窗口坐标，光栅化再根据图元覆盖的范围生成片段。

### 用一个三角形看懂齐次裁剪

**先判断点在哪一侧。** 在本节的 OpenGL 3.3 默认设置下，一个点在裁剪体积内，需要同时满足三组条件。$x_c$ 对应左、右边界，$y_c$ 对应下、上边界，$z_c$ 对应近、远边界，总共六个裁剪平面。

$$
\begin{aligned}
-w_c &\le x_c \le w_c \\
-w_c &\le y_c \le w_c \\
-w_c &\le z_c \le w_c
\end{aligned}
$$

先只看右边界 $x_c=w_c$。下面两个点的前三个分量相同，改变 $w_c$ 就会改变裁剪结果。

| 裁剪坐标 $(x_c,y_c,z_c,w_c)$ | 右边界判定 | 结果 |
| --- | --- | --- |
| $(1.5,0,0,1)$ | $1.5>1$ | 在右边界外 |
| $(1.5,0,0,2)$ | $1.5<2$ | 在右边界内，透视除法后 $x_{\mathrm{ndc}}=0.75$ |

**再看整个三角形。** 为了能在一张平面图上看清裁剪，令三个顶点的 $z_c=0$、$w_c=2$。图中只画会切过这个三角形的右边界 $x_c=2$，其余五个平面都没有截到它。

![右裁剪平面经过三角形的边 BA 和 CA，在 D、E 处切掉 A 所在的外侧区域，保留 BDEC](../img/01/08/clip_space_triangle.png)

*本仓库绘制的裁剪空间示意图。实线围成的四边形是保留区域，右侧虚线围成的三角区域被裁去。*

1. 顶点为 $A=(3,0,0,2)$、$B=(1,1,0,2)$、$C=(1,-1,0,2)$。$A$ 超出右边界，$B$ 和 $C$ 在里面。
2. 沿 $BA$、$CA$ 两条边找交点。两条边的 $x_c$ 都从 $1$ 变到 $3$，所以 $x_c=2$ 恰好在边的中点。取两端坐标的平均值，得到 $D=(2,0.5,0,2)$、$E=(2,-0.5,0,2)$。管线保留四边形 $BDEC$，可以把它拆成两个三角形继续处理。
3. 对保留顶点做透视除法。本例的 $w_c$ 都是 $2$，所以 $D$ 变成 $(1,0.25,0)$，$E$ 变成 $(1,-0.25,0)$。裁剪空间的右边界 $x_c=w_c$ 在 NDC 中对应 $x_{\mathrm{ndc}}=1$。当 $w_c>0$ 时，将 $-w_c\le x_c\le w_c$ 的各项除以 $w_c$，就能看出为什么 NDC 的横向范围是 $[-1,1]$。另外两个轴同理。

> **常见误解：** 「只要有一个顶点越界，整个三角形就会被丢弃。」三角形有一个顶点越界时，仍可能保留上图这样的四边形。即使三个顶点都在体积外，三角形也可能横穿其中。判断一个三角形能否保留，要看它与裁剪体积有没有相交。如果三个顶点都在**同一个**裁剪平面的外侧，整个三角形才可以仅凭这个平面判定为完全在外。

> **进阶（为什么先裁剪再除以 $w_c$）：** **图元的边可能经过 $w_c=0$。** 本节采用的右手透视投影令 $w_c=-z_{\mathrm{view}}$。如果一条边从相机前方延伸到后方，两端的 $w_c$ 一正一负，边上就有一个点的 $w_c$ 为零，无法对它做透视除法。就算两个端点都能除，把除法后的端点直接连起来也无法表示原边跨过零点的情形。管线先在裁剪空间求交，再把留在裁剪体积内的部分转换为 NDC。[OpenGL 3.3 Core §2.13、§2.19](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)

投影矩阵有两种形式，每种定义不同的平截头体：**正射投影**和**透视投影**。

### 正射投影

**一句话核心：** 正射投影用长方体限定可见范围，同样大小的物体放得更远，投影不会变小。

正射投影矩阵定义一个类似立方体的平截头箱，宽、高、**近**（Near）平面和**远**（Far）平面之外的坐标都会被裁剪：

![](../img/01/08/orthographic_frustum.png)

用 GLM 创建正射投影矩阵时，可以像下面这样指定六个边界。这是独立概念示例，假定已包含 `<glm/gtc/matrix_transform.hpp>`，并使用本章的右手坐标、默认深度范围。仓库的倾斜平面和立方体案例在后文使用透视投影。

```text
const glm::mat4 projection{glm::ortho(0.0F, 800.0F, 0.0F, 600.0F, 0.1F, 100.0F)};
```

前两个参数指定左、右平面的 X 坐标，第三、第四个参数指定下、上平面的 Y 坐标。这四个边界决定了长方体横截面的大小。最后两个参数指定本例中近平面和远平面到观察空间原点的距离，近平面在 $z_{view}=-0.1$，远平面在 $z_{view}=-100$。观察空间中的点 $(400,300,-10)$ 会投影到画面中心。在同一深度，把点沿 X 轴右移 100 个单位，在宽 800 像素的视口中也会向右移 100 像素。

正射投影保持位置顶点的 $w_c=1$，所以裁剪后的透视除法不改变前三个分量。把上面的点沿观察方向移得更远，只会改变它的深度，屏幕上的横纵位置不变。要得到近大远小的效果，我们接下来使用透视投影。[GLM 1.0.1 投影矩阵实现](https://github.com/g-truc/glm/blob/1.0.1/glm/ext/matrix_clip_space.inl)

### 透视投影

**一句话核心：** 透视投影模拟「近大远小」：在观察空间的横向位置保持不变时，深度越大，透视除法后的横向偏移越小。

在实际生活中，你会注意到同样大小的东西离你越远，看起来越小。这个效果称之为**透视**（Perspective）。透视的效果在我们看一条很长的高速公路或铁路时尤其明显，正如下面图片显示的那样。

![](../img/01/08/perspective.png)

看上图中的两条平行线，它们越向远处延伸，在画面中就越靠近。透视投影矩阵在把平截头体映射到裁剪空间的同时，**修改每个顶点的 $w_c$ 值**。在本节的右手观察坐标系中，相机沿负 Z 轴看，顶点沿观察方向越深，$-z_{\mathrm{view}}$ 就越大，$w_c$ 随之增大。裁剪后，透视除法用 $w_c$ 除保留下来的顶点的前三个分量：

$$
out = \begin{pmatrix} x / w \\ y / w \\ z / w \end{pmatrix}
$$

这就是 $w_c$ 分量重要的另一个原因。想象两块同样高、正对相机的平板，第二块沿观察方向的深度是第一块的两倍。投影矩阵将它们的竖直高度乘以同一个系数，但第二块的上下端点还要除以两倍的 $w_c$，所以它在 NDC 和同一视口里的投影高度只有一半。GLM 创建透视投影矩阵，本仓库示例渲染循环中的调用如下（参数逐一对应 fov、宽高比、near、far）：

```c++
        const glm::mat4 projection{
            glm::perspective(glm::radians(45.0F), framebuffer_aspect, 0.1F, 100.0F)};
```

第一个参数是 **fov**（**视野**，Field of View），这里是以弧度传入的垂直视野角。本例取 45°。想得到《毁灭战士》（DOOM）这类第一人称游戏的宽阔视野，可以试着增大这个角度。第二个参数是宽高比（视口宽 ÷ 高）。第三、四个参数是近、远平面距离，本例取 0.1 和 100。

这四个参数一起定义了下面的平截头体。它的远端比近端宽。在默认裁剪规则下，投影后满足 $|x_c|\le w_c$、$|y_c|\le w_c$ 和 $|z_c|\le w_c$ 的部分位于裁剪体内。三角形跨过边界时，只裁掉越界的部分，留下的部分仍然可以参与光栅化。

![](../img/01/08/perspective_frustum.png)

> **重要：** 如果把透视矩阵的 `near` 值设得太大（如 10.0），OpenGL 会裁去图元中位于相机前方、沿观察方向的深度小于 10.0 的部分。在游戏里，镜头太靠近物体时，物体的表面可能就这样被近裁剪面切开。

正射投影下，位置顶点变换后 $w_c$ 保持为 1，透视除法不会改变前三个分量。透视投影下，同样大小的物体摆得越深，投影越小。下图是 Blender 中两种投影的对比：

![](../img/01/08/perspective_orthographic.png)

在正射图里，比较两条同样长、都平行于画面的边。即使一条更远，它们的投影长度仍然相等。这也是二维渲染、建筑与工程制图以及 Blender 建模常用正射视图的原因。两条边到观察者的距离依然不同，深度测试仍能区分前后。

若想跟着推导透视矩阵与正射矩阵，可以参看[投影矩阵推导](http://www.songho.ca/opengl/gl_projectionmatrix.html)。

## 把它们都组合到一起

为上述每一步创建变换矩阵后，一个顶点坐标按以下过程变换到裁剪坐标：

$$
V_{clip} = M_{projection} \cdot M_{view} \cdot M_{model} \cdot V_{local}
$$

注意矩阵运算的顺序是**相反的**（从右往左读：先 model、再 view、最后 projection）。最终的裁剪坐标应赋值给顶点着色器的 `gl_Position`，OpenGL 会自动执行图元裁剪，随后做透视除法。

> **重要：然后呢？**
>
> 顶点着色器用组合变换给出裁剪坐标，其中有些顶点可能落在裁剪体积之外。OpenGL 裁剪图元后，对留下的坐标做透视除法得到 NDC。接着用 `glViewport` 的参数把 NDC 映射到连续的窗口坐标，这一步叫视口变换。光栅化器再根据图元在窗口中的覆盖范围生成片段。

> **进阶（NDC 到窗口坐标：视口变换公式）：** **视口参数决定 NDC 映射到帧缓冲的哪块矩形。** NDC 左下角映射到视口左下角，右上角映射到视口右上角。视口变换得到连续坐标，随后光栅化才决定哪些采样位置被图元覆盖。视口宽高比与投影矩阵使用的宽高比不一致时，画面会被拉伸。

设视口为 `glViewport(x, y, width, height)`，NDC 点 $(x_n,y_n)$ 映射到 $((x_n+1)\cdot width/2+x,\ (y_n+1)\cdot height/2+y)$。窗口大小改变时，本例用 `framebuffer_size_callback` 更新视口，并在帧缓冲宽、高均大于零时更新透视投影使用的宽高比。

> **职责边界：** 投影矩阵决定如何从观察空间得到裁剪坐标，控制视野角、近远平面和投影形状。`glViewport` 作用于裁剪、透视除法之后的 NDC。窗口改变大小时，应用用帧缓冲的物理像素尺寸更新视口，再单独更新透视投影的宽高比。[OpenGL 3.3 Core §2.13.1](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)

这一节的主题较难理解，如果还不确定每个空间的作用也不必太担心。接下来我们会在实际代码中用到这些空间，之后也会有更多例子。

## 进入 3D

知道怎样将 3D 坐标变成屏幕上的 2D 坐标之后，我们就可以开始画立体的物体了。先用手头的纹理矩形试一下这三种变换，再把它换成立方体。下面各段源码都来自 `06_coordinate_systems/main.cpp`。

**模型矩阵。** 在开始绘制 3D 场景时，先创建一个模型矩阵。它可以把物体局部坐标中的顶点平移、缩放或旋转到世界空间。让我们把这块平面绕 X 轴旋转，使它看起来像是放在地面上。从默认画面按一次空格，能看到本例将矩形倾斜 −55°。
```c++
            const glm::mat4 model{
                glm::rotate(glm::mat4{1.0F}, glm::radians(-55.0F), glm::vec3{1.0F, 0.0F, 0.0F})};
```

将局部顶点乘以这个模型矩阵，便得到平面在世界空间中的坐标。接下来创建观察矩阵。为了看清平面，可以把摄像机从原点向后移一点。

**观察矩阵。** 想一想，从画面上看，摄像机向后移动，等效于整个场景向相反的方向移动。本例把场景沿 Z 轴负方向平移 3 个单位，摄像机就相当于位于 $(0,0,3)$、看向原点、上方向为 $+Y$。下一节会用 `glm::lookAt` 构造这样的观察矩阵。

> **重要：右手坐标系。** 对本例的观察空间，伸出右手的拇指、食指和中指，使它们相互垂直，分别指向 $+X$、$+Y$、$+Z$。例如面向屏幕时，$+X$ 向右，$+Y$ 向上，$+Z$ 指向观察者，摄像机看向 $-Z$。
>
> ![右手坐标系的三条轴](../img/01/08/coordinate_systems_right_handed.png)
>
> 换成左手时，在保持 X、Y 朝向的条件下，Z 朝向会反过来。应用可以选择自己的世界与观察坐标约定。本例的 OpenGL 投影将观察空间从近到远的位置映射到由小到大的 NDC 深度。

**投影矩阵。** 最后还要给场景加上透视。这里选择 45° 的垂直视野角、0.1 的近平面距离和 100 的远平面距离，宽高比用帧缓冲的像素尺寸计算。下面是每帧构造观察、投影矩阵的代码。
```c++
        const glm::mat4 view{glm::translate(glm::mat4{1.0F}, glm::vec3{0.0F, 0.0F, -3.0F})};
        const glm::mat4 projection{
            glm::perspective(glm::radians(45.0F), framebuffer_aspect, 0.1F, 100.0F)};
```

**组合三次变换。** 矩阵都准备好之后，就要把它们交给着色器。先在顶点着色器中声明三个 `mat4` uniform，将矩阵与顶点位置相乘。式子 $P V M p$ 从右往左读，先模型变换，再观察变换，最后投影。下面是同一程序的 `vertex_shader_source`。
```glsl
#version 330 core
layout (location = 0) in vec3 a_pos;
layout (location = 1) in vec2 a_tex_coord;

out vec2 tex_coord;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    gl_Position = projection * view * model * vec4(a_pos, 1.0);
    tex_coord = a_tex_coord;
}
```

还要在每帧把矩阵传入着色器。本例先激活程序并上传这一帧共用的观察、投影矩阵。

```c++
        glUseProgram(shader_program);
        glUniformMatrix4fv(view_uniform, 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(projection_uniform, 1, GL_FALSE, glm::value_ptr(projection));
```

接着绑定对应的 VAO，并在绘制平面前上传它自己的模型矩阵。矩形仍由四个顶点组成，用六个索引绘制两个三角形。

```c++
            glUniformMatrix4fv(model_uniform, 1, GL_FALSE, glm::value_ptr(model));
            // OpenGL: 从平面 VAO 的 EBO 读取六个索引。
            glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(plane_indices.size()),
                           GL_UNSIGNED_INT, nullptr);
```

切到倾斜平面案例，检查三个矩阵各带来了什么效果。平面倾斜了，与摄像机有一段距离，还能看见近宽远窄的透视效果。下图是原教程的结果，本例用的是仓库自己的纹理。

![原教程的倾斜平面](../img/01/08/coordinate_systems_result.png)

如果结果不同，可以从模型、观察、投影三个矩阵逐个检查，再对照参考实现。[倾斜平面参考源码](https://learnopengl.com/code_viewer_gh.php?code=src/1.getting_started/6.1.coordinate_systems/coordinate_systems.cpp)

### 更加 3D

到目前为止，我们一直都在使用一个 2D 平面，而且甚至是在 3D 空间里！让我们大胆地把 2D 平面拓展为一个立方体。立方体有六个面，每个面由两个三角形组成。每个三角形有三个顶点，按非索引方式提交就需要 36 条顶点记录，其中有些位置重复。位置与纹理坐标仍然交错存放，每条记录有 3 个位置分量和 2 个纹理坐标分量，一共是 180 个 `float`。这些数据可以在本例的 `vertices` 数组中找到。[原教程的立方体顶点数据](https://learnopengl.com/code_viewer.php?code=getting-started/cube_vertices)

为了好玩一点，让立方体随着时间旋转。用 GLFW 返回的秒数乘以角速度，得到它绕斜轴转过的弧度。两个单立方体模式使用相同的顶点数据和模型矩阵。以下是渲染循环中的单立方体分支。
```c++
            // GLFW/GLM: 秒数乘以角速度得到绕斜轴旋转的弧度数。
            const float angle{static_cast<float>(glfwGetTime()) * glm::radians(50.0F)};
            const glm::mat4 model{glm::rotate(glm::mat4{1.0F}, angle, glm::vec3{0.5F, 1.0F, 0.0F})};
            glUniformMatrix4fv(model_uniform, 1, GL_FALSE, glm::value_ptr(model));
            // OpenGL: 每个面由两个三角形组成，共读取 36 个顶点。
            glDrawArrays(GL_TRIANGLES, 0, 36);
```

从倾斜平面再按一次空格，就会看到一个旋转的立方体。[播放未开启深度测试的演示](../img/01/08/coordinate_system_no_depth.mp4)

它看起来确实像一个立方体，却有点奇怪。一些本应被挡住的面出现在前面。我们用 `glDrawArrays` 画出的三角形按顺序提交，此时没有启用深度测试，后面画的三角形就可以覆盖已经写入的颜色。要让 OpenGL 决定哪一层该挡住另一层，就需要用 Z 缓冲做深度测试。

#### Z 缓冲

OpenGL 把用于比较的深度值保存在 **Z 缓冲**（Z-buffer）里，它也叫深度缓冲。GLFW 的默认帧缓冲配置会请求深度位数，深度缓冲实际由所创建的上下文提供。默认的深度比较函数是 `GL_LESS`。启用深度测试后，当前片段只有在深度小于该位置已存的深度时才通过测试，深度写入开启时还会更新缓冲。默认清除深度值是 1，本例保留这一设置。[OpenGL 3.3 Core §4.1.5、§4.2.3](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)

透视除法得到 $z_{\mathrm{ndc}}$ 后，视口变换按默认深度范围把 $[-1,1]$ 映射到 $[0,1]$，得到窗口深度。对本节的透视投影，观察空间深度到窗口深度的映射是非线性的。使用定点深度缓冲时，近平面附近因此能区分更小的深度变化。[OpenGL 3.3 Core §2.13.1](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) · [深度值精度](../04_advanced_opengl/01_depth_testing.md#深度值精度)

新建上下文的深度测试默认关闭。默认的十立方体和开启深度测试的单立方体案例都显式启用 `GL_DEPTH_TEST`，另外两种案例则显式关闭它。以下摘自 `06_coordinate_systems/main.cpp` 的渲染循环。
```c++
        const bool use_depth{mode == 0U || mode == 3U};
        // OpenGL: 每个案例明确设置深度测试，避免继承上一案例的状态。
        if (use_depth) {
            glEnable(GL_DEPTH_TEST);
        } else {
            glDisable(GL_DEPTH_TEST);
        }
```

深度值属于帧缓冲，所以新一帧要和颜色一起清除，避免用上一帧的深度遮挡这一帧的立方体。以下是渲染循环中的清除调用。
```c++
        glClearColor(0.06F, 0.08F, 0.12F, 1.0F);
        glClear(use_depth ? GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT : GL_COLOR_BUFFER_BIT);
```

再按一次空格开启深度测试，对照之前的结果。几何、纹理、旋转和观察视角都采用同一组参数，后面的面现在会正确被挡住。[播放开启深度测试的演示](../img/01/08/coordinate_system_depth.mp4) · [深度测试参考源码](https://learnopengl.com/code_viewer_gh.php?code=src/1.getting_started/6.2.coordinate_systems_depth/coordinate_systems_depth.cpp)

#### 更多的立方体！

现在我们想在屏幕上显示 10 个立方体。每个立方体看起来都是一样的，区别在于它们在世界中的位置及旋转角度不同。立方体的图形布局已经定义好了，所以当渲染更多物体的时候我们不需要改变我们的顶点缓冲和属性配置，我们唯一需要做的只是改变每个对象的模型矩阵来将立方体变换到世界坐标系中。

先在数组中为每个立方体定义一个位置向量，把它放到世界空间中相应的位置。以下是同一文件使用的 `cube_positions`。
```c++
    constexpr std::array<glm::vec3, 10> cube_positions{
        glm::vec3{0.0F, 0.0F, 0.0F},    glm::vec3{2.0F, 5.0F, -15.0F},
        glm::vec3{-1.5F, -2.2F, -2.5F}, glm::vec3{-3.8F, -2.0F, -12.3F},
        glm::vec3{2.4F, -0.4F, -3.5F},  glm::vec3{-1.7F, 3.0F, -7.5F},
        glm::vec3{1.3F, -2.0F, -2.5F},  glm::vec3{1.5F, 2.0F, -2.5F},
        glm::vec3{1.5F, 0.2F, -1.5F},   glm::vec3{-1.3F, 1.0F, -1.5F},
    };
```

循环内每次构造一个新的模型矩阵。先写入位移，再把旋转矩阵乘在它的右边，顶点实际先旋转再移动到各自的位置。每画一个立方体就更新一次 `model` 并调用 `glDrawArrays`。以下摘自默认多立方体模式。
```c++
            for (std::size_t index{0}; index < cube_positions.size(); ++index) {
                glm::mat4 model{1.0F};
                model = glm::translate(model, cube_positions[index]);
                const float angle{20.0F * static_cast<float>(index)};
                model = glm::rotate(model,
                                    glm::radians(angle) + static_cast<float>(glfwGetTime()) * 0.25F,
                                    glm::vec3{1.0F, 0.3F, 0.5F});

                // OpenGL: 每个立方体只改变 model uniform，VAO/VBO 和纹理都可以复用。
                glUniformMatrix4fv(model_uniform, 1, GL_FALSE, glm::value_ptr(model));
                glDrawArrays(GL_TRIANGLES, 0, 36);
            }
```

这个版本在每个立方体的角度偏移上加了随时间变化的角度。运行后能看到同一份几何在多个世界位置被分别绘制。下图是原教程的结果。[多立方体参考源码](https://learnopengl.com/code_viewer_gh.php?code=src/1.getting_started/6.3.coordinate_systems_multiple/coordinate_systems_multiple.cpp)

![原教程的十个立方体](../img/01/08/coordinate_systems_multiple_objects.png)

### 练习

1. 对 GLM 的 `glm::perspective` 函数中的垂直视野角和宽高比参数进行实验。看能否搞懂它们是如何影响透视平截头体的。
2. 将观察矩阵在各个方向上进行位移，来看看场景是如何改变的。想一想，场景的位移相当于摄像机向哪个方向移动？
3. 使用模型矩阵只让索引是 3 的倍数的箱子旋转，而让剩下的箱子保持静止。第一个箱子的索引是 0，所以它也要旋转。[参考解答](https://learnopengl.com/code_viewer.php?code=getting-started/coordinate_systems-exercise3)

## 本仓库示例

示例位于 `apps/01_getting_started/06_coordinate_systems/main.cpp`。按构建指南安装依赖并配置后，从仓库根目录运行以下命令。[构建指南](../build.md)

```powershell
cmake --build --preset mingw-gcc-debug
```

```powershell
.\build\mingw-gcc-debug\apps\01_getting_started\06_coordinate_systems\01_getting_started__06_coordinate_systems.exe
```

启动时显示十立方体。按空格依次切换倾斜平面、关闭深度测试的单立方体、开启深度测试的单立方体，再回到十立方体。标题显示当前案例。按 Esc 退出。

## 本章整体回顾

本节把上一节的「单个变换矩阵」扩展为「三级变换管线」：

- **局部（五个空间）**：局部、世界、观察、裁剪、屏幕——每个空间解决一个具体问题：建模、摆放、取景、裁剪、显示。
- **局部（三个矩阵）**：model 矩阵（物体位置/姿态）、view 矩阵（相机）、projection 矩阵（视锥 + 透视），三者相乘得到最终的 MVP 矩阵，在顶点着色器中对每个顶点执行一次。
- **整体（新增机制）**：GLFW 在创建窗口时请求深度缓冲的位数，窗口系统和 OpenGL 实现提供默认帧缓冲的深度附件。启用深度测试的模式通过 `glEnable(GL_DEPTH_TEST)` 开启比较，并在每帧开始时用 `glClear` 清除深度缓冲。

本例的观察矩阵用 `glm::translate` 把场景沿 Z 轴负方向平移 3 个单位，等效于相机固定在 $(0,0,3)$ 并看向原点。下一节「摄像机」会用键盘和鼠标更新相机位置和朝向，由此重新计算观察矩阵。滚轮则通过改变视野角更新投影矩阵。

下一节：[摄像机](09_camera.md)
