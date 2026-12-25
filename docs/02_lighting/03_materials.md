# 材质

| 项目 | 内容 |
| --- | --- |
| 原文 | [Materials](https://learnopengl.com/Lighting/Materials) |
| 作者 | JoeyDeVries |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/02%20Lighting/03%20Materials/) |
| 本仓库示例 | [`apps/02_lighting/03_materials/`](../../apps/02_lighting/03_materials/) |
| 翻译 | Krasjet |
| 校对 | [AoZhang](https://github.com/SuperAoao) |

在现实世界里，每个物体会对光产生不同的反应。比如，钢制物体看起来通常会比陶土花瓶更闪闪发光，一个木头箱子也不会与一个钢制箱子反射同样程度的光。有些物体反射光的时候不会有太多的**散射**（Scatter），因而产生较小的高光点，而有些物体则会散射很多，产生一个有着更大半径的高光点。如果我们想要在 OpenGL 中模拟多种类型的物体，我们必须针对每种表面定义不同的**材质**（Material）属性。

**一句话核心：** 材质 = 物体对环境光、漫反射、镜面反射的三种响应颜色 + 反光度；冯氏光照模型的三个分量各自变成「光的强度 × 材质的响应」，换一组材质参数就能表现完全不同的表面。

在上一节中，我们定义了一个物体和光的颜色，并结合环境光与镜面强度分量，来决定物体的视觉输出。当描述一个表面时，我们可以分别为三个光照分量定义一个**材质颜色**（Material Color）：环境光照（Ambient Lighting）、漫反射光照（Diffuse Lighting）和镜面光照（Specular Lighting）。通过为每个分量指定一个颜色，我们就能够对表面的颜色输出有细粒度的控制了。现在，我们再添加一个**反光度**（Shininess）分量，结合上述的三个颜色，我们就有了全部所需的材质属性了（逐字取自示例 `main.cpp` 的片段着色器）：

```glsl
struct Material {
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float shininess;
};
```

在片段着色器中，我们创建一个**结构体**（Struct）来储存物体的材质属性。我们也可以把它们储存为独立的 uniform 值，但是作为一个结构体来储存会更有条理一些。

如你所见，我们为冯氏光照模型的每个分量都定义一个颜色向量。`ambient` 材质向量定义了在环境光照下这个表面反射的是什么颜色，通常与表面的颜色相同。`diffuse` 材质向量定义了在漫反射光照下表面的颜色——漫反射颜色（和环境光照一样）也被设置为我们期望的物体颜色。`specular` 材质向量设置的是表面上镜面高光的颜色（甚至可能反映一个特定表面的颜色）。最后，`shininess` 控制镜面高光的集中程度。

```mermaid
flowchart TB
    A["Light 光源强度<br/>light.ambient / diffuse / specular"] --> C1["环境光<br/>light.ambient × material.ambient"]
    A --> C2["漫反射<br/>light.diffuse × diff × material.diffuse"]
    A --> C3["镜面反射<br/>light.specular × spec × material.specular"]
    B["Material 材质响应<br/>ambient / diffuse / specular / shininess"] --> C1
    B --> C2
    B --> C3
    C1 --> R["frag_color = 三项相加"]
    C2 --> R
    C3 --> R
```

有这 4 个元素定义一个物体的材质，我们能够模拟很多现实世界中的材质。[devernay.free.fr](http://devernay.free.fr/cours/opengl/materials.html) 中的一个表格展示了一系列材质属性，它们模拟了现实世界中的真实材质。下图展示了几组现实世界的材质参数值对我们的立方体的影响：

![](../img/02/03/materials_real_world.png)

可以看到，通过正确地指定一个物体的材质属性，我们对这个物体的感知也就不同了。效果非常明显，但是要想获得更真实的效果，我们需要以更复杂的形状替换这个立方体——这正是[模型加载](../03_model_loading/01_assimp.md)章节要做的事。

搞清楚一个物体正确的材质设定是个困难的工程，这主要需要实验和丰富的经验。用了不合适的材质而毁了物体的视觉质量是件经常发生的事。

让我们试着在着色器中实现这样的一个材质系统。

## 设置材质

我们在片段着色器中创建了一个材质结构体的 uniform，所以下面我们希望修改一下光照的计算来遵从新的材质属性。由于所有材质变量都储存在一个结构体中，我们可以从 uniform 变量 `material` 中访问它们。本仓库示例的片段着色器（完整，逐字取自示例）：

```glsl
#version 330 core
struct Material {
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float shininess;
};

struct Light {
    vec3 position;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

in vec3 frag_pos;
in vec3 normal;
out vec4 frag_color;

uniform vec3 view_pos;
uniform Material material;
uniform Light light;

void main()
{
    vec3 ambient = light.ambient * material.ambient;

    vec3 norm = normalize(normal);
    vec3 light_dir = normalize(light.position - frag_pos);
    float diff = max(dot(norm, light_dir), 0.0);
    vec3 diffuse = light.diffuse * diff * material.diffuse;

    vec3 view_dir = normalize(view_pos - frag_pos);
    vec3 reflect_dir = reflect(-light_dir, norm);
    float spec = pow(max(dot(view_dir, reflect_dir), 0.0), material.shininess);
    vec3 specular = diff > 0.0 ? light.specular * spec * material.specular : vec3(0.0);

    frag_color = vec4(ambient + diffuse + specular, 1.0);
}
```

可以看到，我们现在在需要的地方访问了材质结构体中的所有属性，并且这次是根据材质的颜色来计算最终的输出颜色的。上一节中我们把三项相加后再乘以物体颜色，现在物体的每个材质属性都乘上了各自对应的光照分量。这样，即使箱子是珊瑚红色的，镜面高光也可以是白色的。

我们现在可以通过设置适当的 uniform 来设置应用中物体的材质了。对于这里的结构体 uniform，我们必须设置每个单独的成员，但要以变量名 `material` 为前缀。下面的代码摘自 `03_materials/main.cpp` 的渲染循环。

```cpp
            // OpenGL/GLSL: 结构体 uniform 用 "material.diffuse" 这种字段路径逐个设置。
            // OpenGL: 按 RGB 分量写入当前材质参数。
            glUniform3f(glGetUniformLocation(object_program, "material.ambient"), 1.0F, 0.50F,
                        0.31F);
            glUniform3f(glGetUniformLocation(object_program, "material.diffuse"), 1.0F, 0.50F,
                        0.31F);
            const float specular{parameters.material_specular};
            glUniform3f(glGetUniformLocation(object_program, "material.specular"), specular,
                        specular, specular);
            // OpenGL: 反光度指数控制高光集中程度。
            glUniform1f(glGetUniformLocation(object_program, "material.shininess"), 32.0F);
```

我们将环境光和漫反射分量设置成我们想要让物体所拥有的颜色，而将镜面分量设置为一个中等亮度的颜色，我们不希望镜面分量过于强烈。我们仍将反光度保持为 32。

现在我们能够轻松地在应用中影响物体的材质了。先将光的三个分量都设为白色。运行 `02_lighting__03_materials`，看看第 1 页左边的箱子，你会得到像下面这样的结果。

![](../img/02/03/materials_with_material.png)

不过看起来真的不太对劲？

### 光的属性

这个物体太亮了。物体过亮的原因是我们给环境光、漫反射和镜面光都用了全强度的白光。光源对环境光、漫反射和镜面光分量也分别具有不同的强度。前面的章节中，我们通过使用一个强度值改变环境光和镜面光强度的方式解决了这个问题。我们想做类似的事情，但是这次是要为每个光照分量分别指定一个强度向量。

如果我们假设 `light_color` 是 `vec3(1.0)`，并且用同样的白光去乘每个光照分量，那么这一步就没有减弱任何一个分量。现在，物体的环境光分量完全地影响了立方体的颜色，可是环境光分量实际上不应该对最终的颜色有这么大的影响，所以我们会将光源的环境光强度设置为一个小一点的值，从而限制环境光颜色。

> **本仓库示例**　先只把环境光强度从 1.0 调到 0.1。比较下面两个箱子的背光面，哪一面更容易看出区别？

![本仓库实测，第 1 页只减弱右侧的环境光](../img/02/03/materials_ambient.png)

我们可以用同样的方式影响光源的漫反射和镜面光强度。这和我们在[上一节](02_basic_lighting.md)中所做的极为相似，你可以认为我们已经创建了一些光照属性来影响各个光照分量。我们希望为光照属性创建类似材质结构体的东西：

```glsl
struct Light {
    vec3 position;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};
```

一个光源对它的 `ambient`、`diffuse` 和 `specular` 光照分量有着不同的强度。环境光照通常被设置为一个比较低的强度，因为我们不希望环境光颜色太过主导。光源的漫反射分量通常被设置为我们希望光所具有的那个颜色，通常是一个比较明亮的白色。镜面光分量通常会保持为 `vec3(1.0)`，让三个颜色分量都保留原来的强度。注意我们也将光源的位置向量加入了结构体。

和材质 uniform 一样，我们需要更新片段着色器，让它分别读取光源的三个分量。我们接下来在应用中设置光照强度。第 2 页右边使用的 `balanced` 将环境光和漫反射强度分别设置为 0.2 和 0.5，镜面光强度保持为 1。下面摘自本例的渲染循环。

```cpp
            // OpenGL: 从连续的三个浮点数更新一个 vec3。
            glUniform3fv(glGetUniformLocation(object_program, "light.position"), 1,
                         glm::value_ptr(light_position));
            glUniform3fv(glGetUniformLocation(object_program, "light.ambient"), 1,
                         glm::value_ptr(ambient_color));
            glUniform3fv(glGetUniformLocation(object_program, "light.diffuse"), 1,
                         glm::value_ptr(diffuse_color));
            glUniform3f(glGetUniformLocation(object_program, "light.specular"), 1.0F, 1.0F, 1.0F);
```

现在我们已经调整了光照对物体材质的影响，我们得到了一个与上一节很相似的视觉效果，但这次我们有了对光照和物体材质的完全掌控：

![](../img/02/03/materials_light.png)

> **本仓库示例**　按一次空格到第 2 页。左边保留三个光照分量都为白色的效果，右边使用刚刚设好的强度。再看受光面，你能看出之前被一片亮白掩盖的高光了吗？

![本仓库实测，第 2 页对照全强度白光和调整后的光照](../img/02/03/materials.png)

再按一次空格到第 3 页。这次保持光源不变，只改变材质的 `specular`。左边三个分量都是 0，右边都是 0.5。

![本仓库实测，第 3 页对照有无材质镜面响应](../img/02/03/materials_specular.png)

改变物体的视觉效果现在变得相对容易了。让我们做点更有趣的事！

### 不同的光源颜色

在本节前面的例子中，我们只对光源设置了从白到灰到黑范围内的颜色，这样只会改变物体各个分量的强度，而不是它的真正颜色。由于现在能够非常容易地访问光照的属性了，我们可以随着时间改变它们的颜色，从而获得一些非常有意思的效果：

[查看原文的效果视频](../img/02/03/materials.mp4)

你可以看到，不同的光照颜色能够极大地影响物体的最终颜色输出。由于光照颜色能够直接影响物体能够反射的颜色（回想[颜色](01_colors.md)这一节），这对视觉输出有着显著的影响。

我们可以利用 `sin` 和 `glfwGetTime` 函数改变光源的环境光和漫反射颜色，从而很容易地让光源的颜色随着时间变化。视频里的案例可以沿用刚才设置光源的步骤，在渲染循环里改变每一帧写入的值。

1. 用 `glfwGetTime()` 取得以秒为单位的时间 $t$。分别用 $\sin(2t)$、$\sin(0.7t)$、$\sin(1.3t)$ 驱动红、绿、蓝三路。原案例直接取正弦值。如果要让光照强度保持非负，可以用 $0.5+0.5\sin(kt)$ 把每路映射到 $[0,1]$。
2. 将变化的 RGB 乘以 0.5 得到漫反射颜色，再将漫反射颜色乘以 0.2 得到更弱的环境光颜色。镜面分量和物体材质保持原值，便于观察变化来自哪里。
3. 在绘制箱子前将两个颜色分别上传到 `light.diffuse` 和 `light.ambient`。例如，当红通道较强而蓝通道较弱时，漫反射会偏红，环境光也会随之改变，原有镜面高光仍由固定的镜面光颜色与材质决定。

> **本仓库示例**　从启动画面按三次空格到第 4 页。两边的漫反射强度都是 0.5，环境光强度都是 $0.5\times0.2=0.1$。左侧以白光为参照，右侧把上面三路正弦值映射到 $[0,1]$，避免负的光照强度。下面两段摘自 `03_materials/main.cpp`，先在每帧开始时取得同一个时间值，再为左右视口分别计算颜色。

```cpp
        // GLFW: 时钟单位是秒。三条正弦曲线使用同一时刻，映射到非负强度。
        const float time{static_cast<float>(glfwGetTime())};
        const glm::vec3 wave{std::sin(time * 2.0F), std::sin(time * 0.7F), std::sin(time * 1.3F)};
        const glm::vec3 animated_color{0.50F + 0.50F * wave};
```

```cpp
            const settings& parameters{side == 0 ? page.left : page.right};
            // 只有最后一页右侧使用动态光色，镜面光与灯标记始终为白色。
            const glm::vec3 source_color{parameters.animated ? animated_color : light_color};
            const glm::vec3 ambient_color{source_color * parameters.ambient};
            const glm::vec3 diffuse_color{source_color * parameters.diffuse};
```

![本仓库实测，第 4 页左侧白光、右侧动态光色的一帧](../img/02/03/materials_animated.png)

做对照时，用第 4 页左侧作为右侧的参照。第 3 页右侧的环境光强度是 0.2，翻页后左侧已经改为 0.1。跨页比较会把环境光强度的变化也算进去。观察背光面尤其容易看出这一步的区别。

注意右边的小灯仍然是白色的。它使用独立的着色器程序，修改物体程序的 `light.diffuse` 不会改变灯程序的 `light_color`。下面第一道练习就要用到这一点。

尝试并实验一些光照和材质值，看看它们是怎样影响视觉输出的。你可以在[这里](https://learnopengl.com/code_viewer_gh.php?code=src/2.lighting/3.1.materials/materials.cpp)找到原文应用的源码。

> **进阶（结构体 uniform）**　**普通结构体 uniform 的成员要分别查询和设置。** 比如 `material.diffuse` 是一个可以单独查询的位置。程序成功重新链接后，缓存的位置需要重新查询。若要通过缓冲对象更新一组数据，可以使用 uniform 块，并按块的布局和对齐规则准备数据。第四章的[高级 GLSL](../04_advanced_opengl/08_advanced_glsl.md)会演示这种方式。

> **常见误解：** 材质的 ambient/diffuse/specular 是三个独立自由的颜色，随手乱填也行。
> **纠正：** 本节用 ambient 近似环境光照，用 diffuse 和 specular 分别调节漫反射与镜面高光。三个分量直接相加，冯氏模型没有自动约束反射总能量。全填 (1,1,1) 时，加和容易超过输出范围。后续 PBR 章节会进一步说明怎样在漫反射和镜面反射之间分配能量。

> **进阶（冯氏模型的边界）**　**冯氏模型可以调出不同的高光，但不会自动保证能量守恒。** 例如，增大镜面系数时，漫反射并不会随之减弱。Blinn-Phong 改用半程向量计算高光，仍然需要选取合适的系数和指数。后面的 PBR 章节会从能量分配的角度重新讨论漫反射和镜面反射。

### 练习

- 你能做到这件事吗：改变光照颜色，同时让光源立方体的颜色跟着改变？
- 你能像教程一开始那样，通过定义相应的材质来模拟现实世界的物体吗？注意[材质表格](http://devernay.free.fr/cours/opengl/materials.html)中的环境光值与漫反射值不一样，它们没有考虑光照的强度。要想正确地设置它们的值，你需要将所有的光照强度都设置为 `vec3(1.0)`，这样才能得到一致的输出：[参考解答](https://learnopengl.com/code_viewer_gh.php?code=src/2.lighting/3.2.materials_exercise1/materials_exercise1.cpp)——青色塑料（Cyan Plastic）容器。

> **补充（练习提示）**　第 4 页已经计算了动态光色。试着让灯程序的 `light_color` 也使用当前视口的 `source_color`，注意设置前要先切换到 `light_program`。
>
> **补充练习**　把第 3 页左侧的镜面系数从 0 改成 0.25，和右侧的 0.5 比较。保持指数不变，观察高光的变化。

## 本仓库示例

示例目录：`apps/02_lighting/03_materials/`

构建（默认 MinGW GCC Debug，需 MSYS2 UCRT64 在 PATH 中）：

```powershell
conan install . -of build/mingw-gcc-debug -pr:h conan/profiles/mingw-gcc -pr:b conan/profiles/mingw-gcc -s build_type=Debug --build=missing
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug
```

运行：

```powershell
.\build\mingw-gcc-debug\apps\02_lighting\03_materials\02_lighting__03_materials.exe
```

按 **空格** 依次切换环境光强度、光源各分量的强度、材质镜面系数和动态光色四组对照，再按一次回到第 1 页。第 4 页只有右侧箱子的颜色随时间变化，光源立方体仍为白色。按 **Esc** 退出。

## 本章整体回顾

本节把上一节的冯氏光照模型参数化：

- **局部（材质结构体）**：`Material{ambient, diffuse, specular, shininess}` 打包物体表面性质；`Light{position, ambient, diffuse, specular}` 打包光源属性；两者解耦，光与物体各自调节强度。
- **局部（结构体 uniform）**：`glUniform*` 用 `"material.diffuse"` 字段路径逐个设置结构体成员；镜面反射公式 `pow(max(dot(view, reflect), 0), shininess)` 完整落地。
- **整体（新问题）**：目前一次绘制中的所有片段共用**一组**材质参数——箱子正面想有图案、侧面想要不同颜色怎么办？答案是让材质的 diffuse/specular 从**纹理**中逐像素采样。下一节「光照贴图」把 `vec3` 换成 `sampler2D`，为模型加载章节的材质系统铺路。

下一节：[光照贴图](04_lighting_maps.md)
