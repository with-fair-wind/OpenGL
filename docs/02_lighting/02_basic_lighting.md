# 基础光照

| 项目 | 内容 |
| --- | --- |
| 原文 | [Basic Lighting](https://learnopengl.com/Lighting/Basic-Lighting) |
| 作者 | JoeyDeVries |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/02%20Lighting/02%20Basic%20Lighting/) |
| 本仓库示例 | [`apps/02_lighting/02_basic_lighting/`](../../apps/02_lighting/02_basic_lighting/) |
| 翻译 | [Django](http://bullteacher.com/), Krasjet, Geequlim, [BLumia](https://github.com/blumia/) |
| 校对 | [AoZhang](https://github.com/SuperAoao) |

现实世界的光照是极其复杂的，而且会受到诸多因素的影响。为了在有限的计算能力下实时渲染场景，我们在着色器中使用简化的模型，对现实的情况进行近似。这些光照模型都是基于我们对光的物理特性的理解。其中一个模型被称为**冯氏光照模型**（Phong Lighting Model）。冯氏光照模型的主要结构由 3 个分量组成：环境（Ambient）、漫反射（Diffuse）和镜面（Specular）光照。下面这张图展示了这些光照分量看起来的样子：

![](../img/02/02/basic_lighting_phong.png)

- **环境光照**（Ambient Lighting）：即使在黑暗的情况下，世界上通常也仍然有一些光亮（月亮、远处的光），所以物体几乎永远不会是完全黑暗的。为了模拟这个，我们会使用一个环境光照常量，它永远会给物体一些颜色。
- **漫反射光照**（Diffuse Lighting）：模拟光源对物体的方向性影响（Directional Impact）。它是冯氏光照模型中视觉上最显著的分量。物体的某一部分越是正对着光源，它就会越亮。
- **镜面光照**（Specular Lighting）：模拟有光泽物体上面出现的亮点。把镜面反射单独着色时，高光的颜色可以更接近光的颜色。本节先让三项共用物体的颜色，下一节再分开设置。

> **术语说明**　这里把 Phong 译作「冯氏」。**冯氏光照模型**描述如何计算环境、漫反射和镜面三个分量，**冯氏着色**则指插值法线后逐片段计算光照。关于两者的区别，我们会在本节末尾再作讨论。

**一句话核心：** 冯氏模型把光照拆成三个分量的和——**环境光**（永远有一点底光）+ **漫反射**（表面朝向决定明暗）+ **镜面反射**（表面反光形成的亮点）；三个分量都在片段着色器里逐像素计算。

```mermaid
flowchart LR
    A["入射光"] --> B["环境光 Ambient<br/>常数底光"]
    A --> C["漫反射 Diffuse<br/>法线·光线方向"]
    A --> D["镜面反射 Specular<br/>反射线·视线方向"]
    B --> E["相加后乘以物体颜色"]
    C --> E
    D --> E
```

为了创建有趣的视觉场景，我们希望模拟至少这三种光照分量。我们将以最简单的一个开始：**环境光照**。

> **本仓库示例**　直接启动 `02_lighting__02_basic_lighting`，每次按空格前先看右边。第 1 页右边的结果会成为第 2 页左边的起点。视角、物体和光源都不动，观察一下每次多加一个光照分量，箱子上哪些地方变亮了。

## 环境光照

光通常都不是来自于同一个光源，而是来自于我们周围分散的很多光源，即使它们可能并不是那么显而易见。光的一个属性是，它可以向很多方向发散并反弹，从而能够到达不是非常直接临近的点。所以，光能够在其它的表面上**反射**，对一个物体产生间接的影响。考虑到这种情况的算法叫做**全局光照**（Global Illumination）算法，但是这种算法既开销高昂又极其复杂。

由于我们现在对那种又复杂又开销高昂的算法不是很感兴趣，所以我们先用一个常量来近似间接光的影响，这就是这里使用的**环境光照**。我们使用一个很小的光照颜色，添加到物体片段的最终颜色中，这样即便表面没有被光源直接照亮，看起来也仍有一些光亮。

把环境光照添加到场景里非常简单。我们用光的颜色乘以一个很小的常量环境因子，再乘以物体的颜色，然后将最终结果作为片段的颜色。本仓库示例片段着色器中的环境光部分（逐字取自示例 `main.cpp`）：

```glsl
    float ambient_strength = 0.10;
    vec3 ambient = ambient_strength * light_color;
```

先只显示冯氏光照的第一个分量。保留前面相乘得到的 `ambient`，将它与物体颜色相乘后直接作为片段颜色。这个物体非常暗，但由于应用了环境光照，也不是完全黑的。光源立方体没有受到影响，因为它使用了另一个着色器。下图是这一步的效果。箱子各面的亮度不会随朝向改变。运行本仓库示例时，先看第 1 页左侧。

![](../img/02/02/ambient_lighting.png)

## 漫反射光照

环境光照本身不能提供最有趣的结果，但是漫反射光照就能开始对物体产生显著的视觉影响了。漫反射光照使物体上与光线方向越接近的片段能从光源处获得更多的亮度。为了能够更好地理解漫反射光照，请看下图：

![](../img/02/02/diffuse_light.png)

图左上方有一个光源，它所发出的光线落在物体的一个片段上。我们需要测量这个光线是以什么角度接触到这个片段的。如果光线垂直于物体表面，这束光对物体的影响会最大化（译注：更亮）。为了测量光线和片段的角度，我们使用一个叫做**法向量**（Normal Vector）的东西，它是垂直于片段表面的一个向量（这里以黄色箭头表示）。只要将法线和从片段指向光源的方向向量标准化，我们就能够通过点乘算出夹角的余弦值。

你可能记得在[变换](../01_getting_started/07_transformations.md)那一节教程里，我们知道两个单位向量的夹角越小，它们点乘的结果越倾向于 1。当两个向量的夹角为 90 度的时候，点乘会变为 0。这同样适用于角度 $\theta$：$\theta$ 越大，光对片段颜色的影响就应该越小。

> **重要：** 为了（只）得到两个向量夹角的余弦值，我们使用的是单位向量（长度为 1 的向量），所以我们需要确保所有的向量都经过标准化，否则点乘返回的就不仅仅是余弦值了（见[变换](../01_getting_started/07_transformations.md)）。

点乘返回一个标量，我们可以用它计算光线对片段颜色的影响。不同片段朝向光源的方向不同，这些片段被照亮的情况也不同。

所以，计算漫反射光照需要什么？

- **法向量**：一个垂直于顶点表面的向量。
- **定向的光线**：作为光源的位置与片段的位置之间向量差的方向向量。为了计算这个光线，我们需要光的位置向量和片段的位置向量。

### 法向量

法向量垂直于表面，我们在光照计算中使用单位法向量。由于顶点本身并没有表面（它只是空间中一个独立的点），我们利用它周围的顶点来近似这个顶点处的表面。我们能够使用一个小技巧，用叉乘对立方体所有的顶点计算法向量，但是由于 3D 立方体不是一个复杂的形状，所以我们可以简单地把法线数据手工添加到顶点数据中。你可以在[这里](https://learnopengl.com/code_viewer.php?code=lighting/basic_lighting_vertex_data)找到更新后的顶点数据。试着去想象一下，这些法向量真的是垂直于立方体各个面的（一个立方体由 6 个面组成）。

下面是本仓库示例 `main.cpp` 中的顶点数据。36 个顶点，每个顶点有 3 个位置分量和 3 个法线分量，共 216 个 `float`。

```c++
    constexpr std::array<float, 216> vertices{
        -0.5F,-0.5F,-0.5F,0.0F,0.0F,-1.0F, 0.5F,-0.5F,-0.5F,0.0F,0.0F,-1.0F, 0.5F,0.5F,-0.5F,0.0F,0.0F,-1.0F,
        0.5F,0.5F,-0.5F,0.0F,0.0F,-1.0F, -0.5F,0.5F,-0.5F,0.0F,0.0F,-1.0F, -0.5F,-0.5F,-0.5F,0.0F,0.0F,-1.0F,
        -0.5F,-0.5F,0.5F,0.0F,0.0F,1.0F, 0.5F,-0.5F,0.5F,0.0F,0.0F,1.0F, 0.5F,0.5F,0.5F,0.0F,0.0F,1.0F,
        0.5F,0.5F,0.5F,0.0F,0.0F,1.0F, -0.5F,0.5F,0.5F,0.0F,0.0F,1.0F, -0.5F,-0.5F,0.5F,0.0F,0.0F,1.0F,
        -0.5F,0.5F,0.5F,-1.0F,0.0F,0.0F, -0.5F,0.5F,-0.5F,-1.0F,0.0F,0.0F, -0.5F,-0.5F,-0.5F,-1.0F,0.0F,0.0F,
        -0.5F,-0.5F,-0.5F,-1.0F,0.0F,0.0F, -0.5F,-0.5F,0.5F,-1.0F,0.0F,0.0F, -0.5F,0.5F,0.5F,-1.0F,0.0F,0.0F,
        0.5F,0.5F,0.5F,1.0F,0.0F,0.0F, 0.5F,0.5F,-0.5F,1.0F,0.0F,0.0F, 0.5F,-0.5F,-0.5F,1.0F,0.0F,0.0F,
        0.5F,-0.5F,-0.5F,1.0F,0.0F,0.0F, 0.5F,-0.5F,0.5F,1.0F,0.0F,0.0F, 0.5F,0.5F,0.5F,1.0F,0.0F,0.0F,
        -0.5F,-0.5F,-0.5F,0.0F,-1.0F,0.0F, 0.5F,-0.5F,-0.5F,0.0F,-1.0F,0.0F, 0.5F,-0.5F,0.5F,0.0F,-1.0F,0.0F,
        0.5F,-0.5F,0.5F,0.0F,-1.0F,0.0F, -0.5F,-0.5F,0.5F,0.0F,-1.0F,0.0F, -0.5F,-0.5F,-0.5F,0.0F,-1.0F,0.0F,
        -0.5F,0.5F,-0.5F,0.0F,1.0F,0.0F, 0.5F,0.5F,-0.5F,0.0F,1.0F,0.0F, 0.5F,0.5F,0.5F,0.0F,1.0F,0.0F,
        0.5F,0.5F,0.5F,0.0F,1.0F,0.0F, -0.5F,0.5F,0.5F,0.0F,1.0F,0.0F, -0.5F,0.5F,-0.5F,0.0F,1.0F,0.0F,
    };
```

试着想象一下，这些法向量真的是垂直于立方体各个平面的表面的（一个立方体由 6 个平面组成）。

> **常见误解：** 立方体 8 个角点只需要 8 个顶点，法线也可以「每面取一个」让 OpenGL 自动用。
> **纠正：** 顶点数组没有「每面」的概念，只有逐顶点的 attribute。立方体的一个角点相邻三个面、对应三个不同法线，无法共用一个顶点记录——所以必须按面展开成 24 个独立顶点（本示例再按三角形展开为 36 个）。**真正决定顶点数量的，往往不是几何形状，而是「位置、法线、纹理坐标的组合有多少种」。**

由于我们向顶点数组添加了额外的数据，所以我们应该更新光照的顶点着色器。同时，灯使用同样的顶点数组作为它的顶点数据，然而灯的着色器并没有使用新添加的法向量——我们不需要更新灯的着色器，但必须修改灯的顶点属性指针的**步长**（stride，示例中为 `6 * sizeof(float)`）来适应新的顶点数组的大小：只取每个顶点的前三个 float（位置），忽略后三个（法线）（逐字取自示例 `main.cpp`）：

```c++
    glBindVertexArray(light_vao);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, nullptr);
    glEnableVertexAttribArray(0);
```

虽然对灯的着色器使用不能完全利用的顶点数据看起来不是那么高效，但这些顶点数据在箱子对象载入后就已经上传了，所以我们不需要再给灯专门分配一个新的 VBO。

所有光照的计算都是在片段着色器里进行，所以我们需要将法向量由顶点着色器传递到片段着色器（顶点着色器完整代码见下文，其中 `normal` 的输出即为此用）。

### 计算漫反射光照

我们现在对每个顶点都有了法向量，但是我们仍然需要光源的位置向量和片段的位置向量。

**光源位置**是一个静态变量，我们可以在片段着色器中把它声明为 uniform，然后在渲染循环中（渲染循环的外面也可以，因为它不会改变）更新它。本仓库示例在匿名命名空间定义 `constexpr glm::vec3 light_position{1.2F, 1.0F, 2.0F};`，每帧用 `glUniform3fv` 上传到 `light_pos`。

**片段位置**则需要在世界空间中获取。我们会在世界空间中进行所有的光照计算，因此我们需要一个在世界空间中的顶点位置。我们可以通过把顶点位置属性乘以模型矩阵（不是观察和投影矩阵）来把它变换到世界空间坐标。这个在顶点着色器中很容易完成，所以我们声明一个输出变量，并计算它的世界空间坐标。本仓库示例的顶点着色器（逐字取自示例）：

```glsl
#version 330 core
layout (location = 0) in vec3 a_pos;
layout (location = 1) in vec3 a_normal;

out vec3 frag_pos;
out vec3 normal;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    frag_pos = vec3(model * vec4(a_pos, 1.0));
    normal = mat3(transpose(inverse(model))) * a_normal;
    gl_Position = projection * view * vec4(frag_pos, 1.0);
}
```

片段着色器中声明相应的 `in vec3 frag_pos;` 与 `in vec3 normal;`。这两个 in 变量会被光栅化插值——每个片段拿到的是三角形三个顶点世界位置与法线的平滑插值结果。

现在，所有需要的变量都设置好了，我们可以看看片段着色器的完整光照计算。下面摘自 `02_basic_lighting/main.cpp`。先看 `ambient` 和 `diffuse`，第 1 页关闭了镜面项，后面再来解释它。

```glsl
#version 330 core
in vec3 frag_pos;
in vec3 normal;
out vec4 frag_color;

uniform vec3 object_color;
uniform vec3 light_color;
uniform vec3 light_pos;
uniform vec3 view_pos;
uniform bool enable_diffuse;
uniform bool enable_specular;
uniform float shininess;

void main()
{
    float ambient_strength = 0.10;
    vec3 ambient = ambient_strength * light_color;

    vec3 norm = normalize(normal);
    vec3 light_dir = normalize(light_pos - frag_pos);
    float diff = max(dot(norm, light_dir), 0.0);
    vec3 diffuse = diff * light_color;

    vec3 view_dir = normalize(view_pos - frag_pos);
    vec3 reflect_dir = reflect(-light_dir, norm);
    float spec = pow(max(dot(view_dir, reflect_dir), 0.0), shininess);
    float specular_strength = 0.5;
    vec3 specular = specular_strength * spec * light_color;

    vec3 result = ambient;
    if (enable_diffuse) result += diffuse;
    if (enable_specular && diff > 0.0) result += specular;
    result *= object_color;
    frag_color = vec4(result, 1.0);
}
```

我们需要做的第一件事是计算光源和片段位置之间的方向向量。你可能记得在[变换](../01_getting_started/07_transformations.md)教程中，我们能够通过让两个向量相减的方式计算向量差。这里用光源位置减去片段位置，得到的向量就从片段**指向光源**。我们同样希望确保所有相关向量都是单位向量，所以把法线和最终的方向向量都进行标准化：

```glsl
    vec3 norm = normalize(normal);
    vec3 light_dir = normalize(light_pos - frag_pos);
```

> **重要：** 当计算光线与法线的夹角时，我们只关心它们的方向。所以先把这两个向量标准化，这样点乘的结果就是夹角的余弦。插值后的法线不一定是单位向量，尤其要记得重新标准化。以后计算光照衰减时，我们还需要用到光源和片段之间的距离。

下一步，我们对 `norm` 和 `light_dir` 向量进行点乘，计算光源对当前片段实际的漫反射影响。结果值再乘以光的颜色，得到漫反射分量。在 0 到 90 度之间，两个向量的夹角越大，漫反射分量就越小：

```glsl
    float diff = max(dot(norm, light_dir), 0.0);
    vec3 diffuse = diff * light_color;
```

如果两个向量之间的角度大于 90 度，点乘的结果就会变成负数。这意味着光源在表面的背面，对这一面的直接漫反射贡献应当为零。为此，我们使用 `max` 函数返回两个参数之间较大的值。

现在我们有了环境光分量和漫反射分量，我们把它们相加，然后把结果乘以物体的颜色，来获得片段最后的输出颜色。第 1 页两侧的 `enable_specular` 都为假，只有右侧开启了 `enable_diffuse`。

```glsl
    vec3 result = ambient;
    if (enable_diffuse) result += diffuse;
    if (enable_specular && diff > 0.0) result += specular;
    result *= object_color;
    frag_color = vec4(result, 1.0);
```

如果你的应用（和着色器）编译成功了，你会看到类似的输出：

![](../img/02/02/basic_lighting_diffuse.png)

你可以看到使用了漫反射光照，立方体看起来就真的像个立方体了。尝试在你的脑中想象一下每个面的法向量，想象自己在立方体周围移动。注意观察，法向量和指向光源的方向向量之间的夹角越大，漫反射分量就越小。夹角达到或超过 90° 时，漫反射分量为零。

如果你在哪卡住了，可以在[这里](https://learnopengl.com/code_viewer_gh.php?code=src/2.lighting/2.1.basic_lighting_diffuse/basic_lighting_diffuse.cpp)对比一下完整的源代码。

本仓库第 1 页的实测结果。左边只有环境光，右边加上了漫反射。注意右边背向光源的两个面，它们和左边一样暗。

![](../img/02/02/basic_lighting.png)

### 最后一件事：法线矩阵

现在我们已经把法向量从顶点着色器传到了片段着色器。可是，目前片段着色器里的计算都是在世界空间坐标中进行的。所以，我们是不是应该把法向量也转换为世界空间坐标？基本正确，但是这不是简单地把它乘以一个模型矩阵就能搞定的。

首先，法向量只是一个方向向量，不能表达空间中的特定位置。这意味着，位移不应该影响到法向量。对于仿射变换，我们可以只选用模型矩阵左上角 3×3 的部分，也可以把方向向量的 w 分量设置为 0 再乘以 4×4 矩阵。这样可以排除位移的影响，但还不能保证变换后的法线仍然垂直于表面。

其次，如果模型矩阵执行了**不等比缩放**（Non-uniform Scale），用同一矩阵直接变换的法向量就可能不再垂直于表面。下面的图展示了应用不等比缩放的模型矩阵对法向量的影响。

![](../img/02/02/basic_lighting_normal_transformation.png)

注意，正的等比缩放只改变法线的长度，这很容易通过标准化来修复。图中的不等比缩放却改变了表面的倾斜程度。如果直接变换后的法线已经偏离垂直方向，再把它缩成单位长度也没用。

修复这个行为的诀窍是使用一个为法向量专门定制的模型矩阵。这个矩阵称之为**法线矩阵**（Normal Matrix），它使用了一些线性代数的操作来移除对法向量错误缩放的影响。如果你想知道这个矩阵是如何计算出来的，建议去阅读这篇[文章](https://www.lighthouse3d.com/tutorials/glsl-tutorial/the-normal-matrix/)。在模型变换可逆的前提下，法线矩阵被定义为「**模型矩阵左上角 3×3 部分的逆矩阵的转置矩阵**」。真是拗口，如果你不明白这是什么意思，别担心，我们还没有讨论逆矩阵（Inverse Matrix）和转置矩阵（Transpose Matrix）。注意，大部分的资源都会将法线矩阵定义为应用到模型-观察矩阵（Model-view Matrix）上的操作，但是由于我们只在世界空间中进行操作（不是在观察空间），我们只使用模型矩阵。

在顶点着色器中，我们可以使用 `inverse` 和 `transpose` 函数自己生成这个法线矩阵。`transpose` 也能转置非方阵，`inverse` 只接受方阵。如果矩阵奇异或病态，求逆的结果未定义（见 [GLSL 3.30 §8.5](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)）。注意我们还要把逆转置矩阵转换为 3×3 矩阵，取出左上角的线性部分，这样就能乘以 `vec3` 的法向量。

```glsl
    normal = mat3(transpose(inverse(model))) * a_normal;
```

> **注意：** 矩阵求逆可能有较大的开销。本例把求逆写在顶点着色器里，便于看清法线的变换过程。同一物体的顶点共用模型矩阵时，也可以在 CPU 上预先计算法线矩阵，再通过 uniform 把它传递给着色器。

在漫反射光照部分，我们没有对箱子进行任何缩放操作，模型矩阵是单位矩阵。这里保留了逆转置的写法，这样即使以后使用可逆的不等比缩放，也可以正确变换法向量。

> **进阶（为什么是逆转置）：** **变换后的法线仍要垂直于变换后的表面。** 设原来的切向量 $\mathbf{t}$ 与法线 $\mathbf{n}$ 满足 $\mathbf{n}^T\mathbf{t}=0$。用 $M$ 表示模型矩阵左上角可逆的 $3\times3$ 部分。变换后的切向量是 $M\mathbf{t}$，我们要找一条与所有这些切向量都垂直的法线。令 $\mathbf{n}'=(M^{-1})^T\mathbf{n}$，代入就能验证。
>
> $$
> \mathbf{n}'^T M\mathbf{t}=\mathbf{n}^T M^{-1}M\mathbf{t}=\mathbf{n}^T\mathbf{t}=0
> $$
>
> 只做旋转时，$M$ 是正交矩阵，逆转置等于自身。这也解释了为什么直接乘旋转矩阵就能得到正确的法线。

> **职责边界：** 谁负责法线的正确性？
> - **建模/导出工具**：提供正确的原始法线。
> - **应用程序**上传模型矩阵。本例由顶点着色器计算法线矩阵，片段着色器将插值后的法线重新标准化。
> - **OpenGL/驱动**：只负责执行矩阵乘法与插值——它不知道也不检查你的法线是否垂直于表面。

## 镜面光照

如果你还没被这些光照计算搞得精疲力尽，我们就再把**镜面高光**（Specular Highlight）加进来，这样冯氏光照才算完整。

和漫反射光照一样，镜面光照也决定于光的方向向量和物体的法向量，但它还决定于**观察方向**，例如玩家是从什么方向看向这个片段的。镜面光照取决于表面的反射特性。如果我们把物体表面设想为一面镜子，那么镜面光照最强的地方就是我们看到表面上反射光的地方。你可以在下图中看到效果：

![](../img/02/02/basic_lighting_specular_theory.png)

我们通过**沿法向量反射入射光的方向**来计算反射向量，然后计算反射向量与观察方向的角度差，它们之间夹角越小，镜面光的作用就越大。由此产生的效果就是，当我们看向入射光在表面的反射方向时，会看到一点高光。

观察向量是我们计算镜面光照时需要的一个额外变量，我们可以使用观察者的世界空间位置和片段的位置来计算它。之后我们计算出镜面光照强度，用它乘以光源的颜色，并将它与环境光照和漫反射光照部分加和。

> **重要：** 我们选择在世界空间进行光照计算，也可以在观察空间进行。在观察空间中，观察者的位置总是在 (0, 0, 0)。如果你希望在观察空间计算光照，需要把光源位置、片段位置和方向都表示在同一空间里，不要忘记也修改法线矩阵。

要得到观察者的世界空间坐标，我们直接使用摄像机的位置向量即可（它当然就是那个观察者）。那么让我们把另一个 uniform 添加到片段着色器中，并把摄像机的位置向量传给着色器。我们还可以先把镜面强度（Specular Intensity）设为 0.5，让高光有一个适中的亮度。

> **本仓库示例**　按一次空格切到第 2 页。程序将 `glm::lookAt` 使用的观察者位置传给 `view_pos`。两边都有环境光和漫反射，只有右边启用镜面光照。

接下来计算视线方向向量和对应的沿法线轴的反射向量。以下两段仍摘自 `02_basic_lighting/main.cpp` 中的物体片段着色器。

```glsl
    vec3 view_dir = normalize(view_pos - frag_pos);
    vec3 reflect_dir = reflect(-light_dir, norm);
```

需要注意的是我们对 `light_dir` 向量进行了取反。`reflect` 函数要求第一个向量是**从**光源指向片段的向量，但 `light_dir` 当前正好相反，是从片段**指向**光源（由先前计算它时减法的顺序决定）。为了保证我们得到正确的反射向量，我们通过对 `light_dir` 向量取反来获得相反的方向。第二个参数要求是一个法向量，所以我们提供的是已标准化的 `norm` 向量。

剩下要做的是计算镜面分量：

```glsl
    float spec = pow(max(dot(view_dir, reflect_dir), 0.0), shininess);
    float specular_strength = 0.5;
    vec3 specular = specular_strength * spec * light_color;
```

我们先计算视线方向与反射方向的点乘（并确保它不是负值），然后取它的 `shininess` 次幂。**反光度指数**（Shininess）越大，高光越集中、范围越小。这并不表示物体反射的总能量更大，强度与颜色还由镜面系数控制。在下面的图片里，你会看到不同反光度对视觉效果的影响。

![](../img/02/02/basic_lighting_specular_shininess.png)

我们不希望镜面成分过于显眼，所以我们把指数保持为 32。剩下的最后一件事情是把镜面分量加到环境光分量和漫反射分量里，再用结果乘以物体的颜色。最终效果如下图所示。

![](../img/02/02/basic_lighting_specular.png)

你可以在[这里](https://learnopengl.com/code_viewer_gh.php?code=src/2.lighting/2.2.basic_lighting_specular/basic_lighting_specular.cpp)找到完整源码。

> **本仓库示例**　对比第 2 页两边的亮面，右边多了一块高光。前面的 `diff > 0.0` 还排除了背向光源的片段，避免在没有直接光照的那一面叠加高光。

![本仓库实测，第 2 页右侧增加镜面光照](../img/02/02/basic_specular.png)

再按一次空格到第 3 页。现在两边的镜面强度都是 0.5，左边的指数是 8，右边是 128。看一下高光从中心向四周变暗的速度。

![本仓库实测，第 3 页比较指数 8 和 128](../img/02/02/basic_shininess.png)

选一个朝向光源的片段，假设观察方向与反射方向的点积为 0.95。指数为 8 时，$0.95^8\approx0.663$，指数为 128 时，$0.95^{128}\approx0.0014$。如果两条方向完全重合，点积等于 1，两边的幂都等于 1。这样就能解释为什么右图的高光中心仍很亮，稍微离开中心却暗得快。

> **注意（高洛德着色与冯氏着色）：** 在光照着色器的早期，开发者曾经在**顶点着色器**中实现冯氏光照模型。这样做的优势是，相比片段来说，顶点要少得多，因此（开销大的）光照计算频率会更低。然而，顶点着色器中的最终颜色值仅仅是那个顶点的颜色值，片段的颜色值是由插值光照颜色所得来的。结果就是这种光照看起来不会非常真实，除非使用了大量顶点：
>
> ![](../img/02/02/basic_lighting_gouruad.png)
>
> 在顶点上计算光照，再插值顶点颜色，这种方法叫做**高洛德着色**（Gouraud Shading）。**冯氏着色**（Phong Shading）插值的是法向量，再逐片段将它归一化并计算光照。两种方法都可以使用冯氏光照模型。看上图，如果高光落在三个顶点之间，三个顶点都不够亮，只插值颜色就可能漏掉这块高光。本节示例采用冯氏着色。

现在你应该能够看到着色器的强大之处了。只用很少的信息，着色器就能计算出光照如何影响到所有物体的片段颜色。[下一节](03_materials.md)中，我们会更深入地研究光照模型，看看我们还能做些什么。

### 练习

- 目前，我们的光源是静止的，你可以尝试使用 `sin` 或 `cos` 函数让光源在场景中来回移动。观察光照随时间的改变能让你更容易理解冯氏光照模型。[参考解答](https://learnopengl.com/code_viewer.php?code=lighting/basic_lighting-exercise1)（本仓库在投光物一节的示例中实现了环绕光源）。
- 尝试使用不同的环境光、漫反射和镜面强度，观察它们是怎么影响光照效果的。同样，尝试实验一下镜面光照的反光度因子。尝试理解为什么某一个值能够有着特定视觉输出。
- 在观察空间（而不是世界空间）中计算冯氏光照：[参考解答](https://learnopengl.com/code_viewer.php?code=lighting/basic_lighting-exercise2)。
- 尝试实现一个高洛德着色（而不是冯氏着色）。如果你做对了的话，立方体的光照应该会[看起来有些奇怪](../img/02/02/basic_lighting_exercise3.png)，尝试推理为什么它会看起来这么奇怪：[参考解答](https://learnopengl.com/code_viewer_gh.php?code=src/2.lighting/2.4.basic_lighting_exercise3/basic_lighting_exercise3.cpp)。

> **补充练习**　在片段着色器里输出 `vec4(norm * 0.5 + 0.5, 1.0)`（法线可视化），检查每个面的法线朝向是否正确——这也是后续模型加载章节排查法线问题的常用手段。

## 本仓库示例

示例目录：`apps/02_lighting/02_basic_lighting/`

构建（默认 MinGW GCC Debug，需 MSYS2 UCRT64 在 PATH 中）：

```powershell
conan install . -of build/mingw-gcc-debug -pr:h conan/profiles/mingw-gcc -pr:b conan/profiles/mingw-gcc -s build_type=Debug --build=missing
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug
```

运行：

```powershell
.\build\mingw-gcc-debug\apps\02_lighting\02_basic_lighting\02_lighting__02_basic_lighting.exe
```

按 **空格** 依次切换环境光与漫反射对照、镜面光照对照、反光度指数对照，再按一次回到第 1 页。按 **Esc** 退出。

## 本章整体回顾

本节我们逐步加入了冯氏光照模型的三个分量。

- **法向量**描述表面的朝向。用法线矩阵变换法向量，插值后重新标准化。
- **环境光与漫反射**决定底色和随朝向变化的明暗。**镜面光照**还要考虑观察方向。
- **整体**　顶点着色器输出世界空间位置和法线，片段着色器计算三个分量，将启用的分量相加后乘以物体颜色。下一节会为每个分量分别指定材质颜色。

下一节：[材质](03_materials.md)
