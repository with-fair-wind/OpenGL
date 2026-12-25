# 多光源

| 项目 | 内容 |
| --- | --- |
| 原文 | [Multiple lights](https://learnopengl.com/Lighting/Multiple-lights) |
| 作者 | JoeyDeVries |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/02%20Lighting/06%20Multiple%20lights/) |
| 本仓库示例 | [`apps/02_lighting/06_multiple_lights/`](../../apps/02_lighting/06_multiple_lights/) |
| 翻译 | [Geequlim](http://geequlim.com), Krasjet |
| 校对 | [AoZhang](https://github.com/SuperAoao) |

我们在前面的教程中已经学习了许多关于 OpenGL 中光照的知识，其中包括冯氏着色（Phong Shading）、材质（Material）、光照贴图（Lighting Map）以及不同种类的投光物（Light Caster）。在这一节中，我们将结合之前学过的所有知识，创建一个包含六个光源的完全照明场景。我们将模拟一个类似太阳的定向光（Directional Light）光源，四个分散在场景中的点光源（Point Light），以及一个手电筒（Flashlight）。

为了在场景中使用多个光源，我们希望将光照计算封装到 GLSL **函数**中。这样做的原因是，每一种光源都需要一种不同的计算方法，而一旦我们想对多个光源进行光照计算时，代码很快就会变得非常复杂。如果我们只在 `main` 函数中进行所有的这些计算，代码很快就会变得难以理解。

GLSL 中的函数和 C 函数很相似，它有一个函数名、一个返回值类型。如果我们打算把函数的定义写在 `main` 之后，就要在调用它之前声明一个函数原型。我们对每种光源都创建一个不同的函数，分别处理定向光、点光源和聚光灯。

**一句话核心：** 多光源 = 每种投光物写一个 `calc_*_light` 函数，各函数返回 RGB 贡献量，**逐项相加**得到最终颜色；同类多盏灯用 `uniform PointLight point_lights[N]` 数组承载，CPU 侧按 `"point_lights[i].position"` 路径逐个上传。

> **本仓库示例**　直接启动 `02_lighting__06_multiple_lights`。先看第 1 页左边的定向光，再看右边加上四个点光源的效果。按一次空格到第 2 页，再加上手电筒。下面的代码摘自 [06_multiple_lights/main.cpp](../../apps/02_lighting/06_multiple_lights/main.cpp)。

当我们在场景中使用多个光源时，通常使用以下方法：我们需要有一个单独的颜色向量代表片段的输出颜色。对于每一个光源，它对片段的贡献颜色将会加到片段的输出颜色向量上。所以场景中的每个光源都会计算它们各自对片段的影响，并结合为一个最终的输出颜色。大体的结构会是这样（示意伪代码，实际着色器见下文）：

```text
定义一个输出颜色值 output
将定向光的贡献加到输出中       output += calc_dir_light(...)
对所有的点光源做相同的事情     output += calc_point_light(...)   （循环）
也加上其它的光源（比如聚光灯） output += calc_spot_light(...)
```

实际的代码对每一种实现都可能不同，但大体的结构都是差不多的。我们定义了几个函数，用来计算每个光源的影响，并将最终的结果颜色加到输出颜色向量上。例如，如果两个光源都很靠近一个片段，那么它们所结合的贡献将会形成一个比单个光源照亮时更加明亮的片段。

```mermaid
flowchart LR
    A["定向光 dir_light<br/>只有方向"] -->|"calc_dir_light"| S["result 逐项相加"]
    B["点光源 ×4<br/>point_lights[0..3]<br/>位置 + 衰减"] -->|"calc_point_light（循环）"| S
    C["聚光灯 spot_light<br/>相机位置 + 锥角"] -->|"calc_spot_light"| S
    S --> F["frag_color"]
```

## 定向光

我们需要在片段着色器中定义一个函数来计算定向光对相应片段的贡献：它接受一些参数并计算一个定向光照颜色。

首先，我们需要定义一个定向光源最少所需要的变量。我们可以将这些变量储存在一个叫做 `DirLight` 的结构体中，并将它定义为一个 uniform。需要的变量在[上一节](05_light_casters.md)中都介绍过（逐字取自示例 `main.cpp` 的片段着色器）：

```glsl
struct DirLight {
    vec3 direction;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};
```

```glsl
uniform DirLight dir_light;
```

> **重要**　如果我们想调用一个函数（这里是在 `main` 函数中调用），在调用处就要能看到它的声明。本仓库示例将所有 `calc_*_light` 函数定义在 `main` 之前，所以不需要单独的原型声明。[GLSL 3.30 §6.1](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)

函数的内容与上一节的定向光计算基本一致。原例传入定向光、标准化后的法线和观察方向，在函数中根据纹理坐标读取材质。这里先把两张贴图的采样结果放在同一个结构体里，作为第四个参数传入。`Material` 中的两个采样器告诉着色器去哪里取值，`MaterialSample` 中的两个 RGB 向量则是当前片段已经取到的值。

```glsl
struct MaterialSample {
    vec3 diffuse;
    vec3 specular;
};
```

下面的函数用 `surface.diffuse` 计算环境光和漫反射，用 `surface.specular` 调节镜面高光。反光度指数仍由材质的 `material.shininess` 提供。

```glsl
vec3 calc_dir_light(DirLight light, vec3 norm, vec3 view_dir, MaterialSample surface)
{
    vec3 light_dir = normalize(-light.direction);
    float diff = max(dot(norm, light_dir), 0.0);
    vec3 reflect_dir = reflect(-light_dir, norm);
    float spec = diff > 0.0 ? pow(max(dot(view_dir, reflect_dir), 0.0), material.shininess) : 0.0;
    vec3 ambient = light.ambient * surface.diffuse;
    vec3 diffuse = light.diffuse * diff * surface.diffuse;
    vec3 specular = light.specular * spec * surface.specular;
    return ambient + diffuse + specular;
}
```

和上一节一样，先将光的传播方向取反，得到片段指向光源的方向。它与法线的点积决定漫反射强度，反射方向与观察方向的点积用于计算镜面高光。最后将环境光、漫反射和镜面光合并为单个颜色向量返回。

## 点光源

和定向光一样，我们也希望定义一个用于计算点光源对相应片段的贡献（以及衰减）的函数。同样，我们定义一个包含了点光源所需所有变量的结构体（逐字取自示例）：

```glsl
struct PointLight {
    vec3 position;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float constant;
    float linear;
    float quadratic;
};
```

原文在此处用预处理指令定义了场景中点光源的数量（`#define NR_POINT_LIGHTS 4`），并据此创建了一个 `PointLight` 结构体的数组。GLSL 中的数组和 C 数组一样，可以使用一对方括号来创建。本仓库示例的写法（逐字取自示例的片段着色器）：

```glsl
#version 330 core
#define POINT_LIGHT_COUNT 4
```

```glsl
uniform PointLight point_lights[POINT_LIGHT_COUNT];
```

> **重要：** 我们也可以定义**一个**大的结构体（而不是为每种类型的光源定义不同的结构体），包含**所有**不同种光照类型所需的变量，并将这个结构体用到所有的函数中，只需要忽略用不到的变量就行了。然而，当前的方法（一种光源一个结构体）会更直观一点，也不必给每种光源都列出用不到的字段。实际占用的 uniform 资源取决于链接后哪些成员处于活动状态，以及实现怎样分配资源。

点光源函数也接收法线、观察方向和材质采样结果。由于点光源有具体位置，还要传入片段的世界空间位置。用光源位置减去片段位置，向量的方向用于光照计算，长度用于计算距离衰减。函数返回一个 `vec3`，表示这盏灯对片段的颜色贡献。

```glsl
vec3 calc_point_light(PointLight light, vec3 norm, vec3 frag_position, vec3 view_dir,
                      MaterialSample surface)
{
    vec3 light_dir = normalize(light.position - frag_position);
    float diff = max(dot(norm, light_dir), 0.0);
    vec3 reflect_dir = reflect(-light_dir, norm);
    float spec = diff > 0.0 ? pow(max(dot(view_dir, reflect_dir), 0.0), material.shininess) : 0.0;

    float distance = length(light.position - frag_position);
    float attenuation =
        1.0 / (light.constant + light.linear * distance + light.quadratic * distance * distance);

    vec3 ambient = light.ambient * surface.diffuse;
    vec3 diffuse = light.diffuse * diff * surface.diffuse;
    vec3 specular = light.specular * spec * surface.specular;
    return (ambient + diffuse + specular) * attenuation;
}
```

将这些功能抽象到这样一个函数中的优点是，我们能够不用重复的代码而很容易地计算多个点光源的光照了。在 `main` 函数中，我们只需要创建一个循环，遍历整个点光源数组，对每个点光源调用 `calc_point_light` 就可以了。

> **本仓库实测**　第 1 页左侧将四盏点光源的颜色都设为零，右侧根据每盏灯的位置算出片段到灯的方向和距离，再计算各自的贡献。两边的手电筒都还没有打开。

![本仓库实测，定向光与加入四盏点光源后的效果](../img/02/06/lights_points.png)

## 合并结果

现在我们已经定义了一个计算定向光的函数和一个计算点光源的函数了，我们可以将它们合并放到 `main` 函数中（逐字取自示例）：

```glsl
void main()
{
    vec3 norm = normalize(normal);
    vec3 view_dir = normalize(view_pos - frag_pos);

    MaterialSample surface;
    surface.diffuse = texture(material.diffuse, tex_coord).rgb;
    surface.specular = texture(material.specular, tex_coord).rgb;

    vec3 result = calc_dir_light(dir_light, norm, view_dir, surface);
    for (int i = 0; i < POINT_LIGHT_COUNT; ++i) {
        result += calc_point_light(point_lights[i], norm, frag_pos, view_dir, surface);
    }
    result += calc_spot_light(spot_light, norm, frag_pos, view_dir, surface);

    frag_color = vec4(result, 1.0);
}
```

每个光源类型都将它们的贡献加到了最终的输出颜色上，直到所有的光源都处理完了。最终的颜色包含了场景中所有光源的颜色影响所合并的结果。

如果你想的话，你也可以实现一个聚光灯，并将它的效果加到输出颜色中。我们会将 `calc_spot_light` 函数留给读者作为练习。

> **本仓库示例**　可以先照着上一节的手电筒自己写这个函数，再对照下面的实现。回想一下，为什么这里要对聚光方向取反？为什么只在漫反射和镜面光上乘以内外锥之间的强度系数？

```glsl
vec3 calc_spot_light(SpotLight light, vec3 norm, vec3 frag_position, vec3 view_dir,
                     MaterialSample surface)
{
    vec3 light_dir = normalize(light.position - frag_position);
    float diff = max(dot(norm, light_dir), 0.0);
    vec3 reflect_dir = reflect(-light_dir, norm);
    float spec = diff > 0.0 ? pow(max(dot(view_dir, reflect_dir), 0.0), material.shininess) : 0.0;

    float distance = length(light.position - frag_position);
    float attenuation =
        1.0 / (light.constant + light.linear * distance + light.quadratic * distance * distance);

    float theta = dot(light_dir, normalize(-light.direction));
    float epsilon = light.cut_off - light.outer_cut_off;
    float intensity = clamp((theta - light.outer_cut_off) / epsilon, 0.0, 1.0);

    vec3 ambient = light.ambient * surface.diffuse;
    vec3 diffuse = light.diffuse * diff * surface.diffuse;
    vec3 specular = light.specular * spec * surface.specular;
    diffuse *= intensity;
    specular *= intensity;
    return (ambient + diffuse + specular) * attenuation;
}
```

> **注意：** 逐灯调用函数时，先分清哪些工作可以共用。原例在每个光照函数里分别读取漫反射和镜面贴图。按一盏定向光、四盏点光源和一盏聚光灯展开，每次片段着色器调用会走到 12 次 `texture` 调用。本例在 `main` 中用同一组纹理坐标各采样一次，再把结果传给六盏灯。光线方向随灯而变，所以点积、反射向量和高光仍要逐灯计算。这里统计的是源码中的调用次数，实际纹理访问量和耗时还取决于编译器和硬件。

## 设置 uniform 数组

设置定向光结构体的 uniform 应该非常熟悉了，但是你可能会在想我们该如何设置点光源的 uniform 值，因为点光源的 uniform 现在是一个 `PointLight` 的**数组**了。这并不是我们以前讨论过的话题。

很幸运的是，这并不是很复杂。设置一个结构体数组的 uniform 和设置一个结构体的 uniform 是很相似的，但是这一次在访问 uniform 位置的时候，我们需要指明对应的数组下标，比如 `"point_lights[0].position"`。

这意味着我们必须对这四个点光源的每个字段都单独设置 uniform。本仓库示例用一个循环拼接路径来避免逐行手写（渲染循环中，逐字取自示例）：

```c++
            for (std::size_t index{0U}; index < point_light_positions.size(); ++index) {
                const std::string base{"point_lights[" + std::to_string(index) + "]."};
                glUniform3fv(glGetUniformLocation(object_program, (base + "position").c_str()), 1,
                             glm::value_ptr(point_light_positions[index]));
                glUniform3fv(glGetUniformLocation(object_program, (base + "ambient").c_str()), 1,
                             glm::value_ptr(parameters.points[index] * 0.05F));
                glUniform3fv(glGetUniformLocation(object_program, (base + "diffuse").c_str()), 1,
                             glm::value_ptr(parameters.points[index] * 0.8F));
                glUniform3fv(glGetUniformLocation(object_program, (base + "specular").c_str()), 1,
                             glm::value_ptr(parameters.points[index]));
                glUniform1f(glGetUniformLocation(object_program, (base + "constant").c_str()),
                            1.0F);
                glUniform1f(glGetUniformLocation(object_program, (base + "linear").c_str()), 0.09F);
                glUniform1f(glGetUniformLocation(object_program, (base + "quadratic").c_str()),
                            0.032F);
            }
```

衰减三系数取 (1.0, 0.09, 0.032)，对应上一节表格中经验影响距离为 50 的一行。

别忘了，我们还需要为每个点光源定义一个位置向量，所以我们让它们在场景中分散一点。本仓库示例定义一个 `std::array` 来包含点光源的位置（逐字取自示例；原文是 C 风格数组，本仓库用 `std::array<glm::vec3, point_light_count>` 等价实现）：

```c++
constexpr std::array<glm::vec3, point_light_count> point_light_positions{
    glm::vec3{0.7F, 0.2F, 2.0F},
    glm::vec3{2.3F, -3.3F, -4.0F},
    glm::vec3{-4.0F, 2.0F, -12.0F},
    glm::vec3{0.0F, 0.0F, -3.0F},
};
```

接下来我们从 `point_lights` 数组中索引对应的 `PointLight`，将它的 `position` 值设置为刚刚定义的位置值数组中的其中一个。同时我们还要绘制四个灯立方体而不是仅仅一个——只要对每个灯物体创建一个不同的模型矩阵就可以了，和我们之前对箱子的处理类似。

```cpp
                for (std::size_t index{0U}; index < point_light_positions.size(); ++index) {
                    const glm::vec3& position{point_light_positions[index]};
                    glUniform3fv(glGetUniformLocation(light_program, "light_color"), 1,
                                 glm::value_ptr(parameters.points[index]));
                    glm::mat4 light_model{1.0F};
                    light_model = glm::translate(light_model, position);
                    light_model = glm::scale(light_model, glm::vec3{0.12F});
                    glUniformMatrix4fv(glGetUniformLocation(light_program, "model"), 1, GL_FALSE,
                                       glm::value_ptr(light_model));
                    glDrawArrays(GL_TRIANGLES, 0, 36);
                }
```

如果你还使用了手电筒的话，所有光源组合的效果将看起来和下图差不多（原文效果图）：

![](../img/02/06/multiple_lights_combined.png)

图中有一盏模拟太阳的定向光、四盏分散在场景中的点光源，以及随摄像机移动的手电筒。这些都是直接设置的光源，场景没有模拟光线在物体之间的多次反射。你可以在[这里](https://learnopengl.com/code_viewer_gh.php?code=src/2.lighting/6.multiple_lights/multiple_lights.cpp)找到最终程序的源代码。

> **本仓库实测**　第 2 页两侧都有一盏定向光和四盏点光源，右侧再加上手电筒。按方向键转动视角，观察画面中央。灯标记也可能被箱子遮住或落到视野之外。

![](../img/02/06/multiple_lights.png)

> **进阶（片段数 × 光源数的成本）：** **延迟着色本身不会消除光源数量带来的计算成本。** 本例的前向着色器对每个执行的片段遍历全部点光源，工作量随片段数与灯数的乘积增长。延迟着色先将表面数据写入 G-buffer，再对可见表面计算光照，能减少被遮挡表面的重复光照；若仍逐像素遍历所有灯，光照成本依然随「像素数 × 灯数」增长。光体积、分块或聚簇剔除进一步缩小每盏灯影响的像素集合，减少无关计算。参见[英文原文的光体积说明](https://learnopengl.com/Advanced-Lighting/Deferred-Shading)。

> **常见误解：** `uniform` 数组可以一次 `glUniform3fv` 上传整组光源。
> **纠正：** `glUniform3fv` 可以用 `count` 批量设置普通 `vec3` 数组，但不能把光源结构体数组整体打包上传，也不能把 `point_lights[i].position` 这些结构体成员当成普通 `vec3` 数组批量设置。所以示例在循环里拼接字段名称，逐项查询位置并赋值。需要批量传输时，可以将字段分别组织为普通数组，或使用 UBO（uniform block + std140 布局），按其布局规则存储结构体数组。

> **进阶（相加会过曝吗）：** **多个光源的贡献相加，某个颜色分量可能超过 1.0。** 写到本例的归一化定点颜色缓冲时，超出范围的分量会被截断，亮部的层次随之丢失。后面的 HDR 教程会先把结果写到浮点颜色缓冲中，再用色调映射将亮度压到显示范围内。比如 Reinhard 映射会把非负的 $c$ 映射为 $c/(1+c)$。

上面图片中的各个光源使用了我们刚刚设置的属性，但如果你愿意实验这些数值的话，你能够得到很多有意思的结果。艺术家和关卡设计师通常都在编辑器中不断地调整这些光照参数，保证光照与环境相匹配。在我们刚刚创建的简单光照环境中，你可以简单地调整一下光源的属性，创建很多有意思的视觉效果：

![](../img/02/06/multiple_lights_atmospheres.png)

我们也改变了清屏的颜色来更好地反映光照。你可以看到，只需要简单地调整一些光照参数，你就能创建完全不同的氛围。尝试实验一下不同的值，创建出你自己的氛围吧。

> **本仓库示例**　第 3、4 页保持物体、灯的位置和观察方向一致。先看同一块木板，再看小灯和背景，分辨光源颜色与清屏颜色各自改变了什么。下面是四种氛围使用的参数，其中 `points` 按上面的位置数组排列。

```cpp
struct settings {
    glm::vec3 background;
    glm::vec3 sunlight;
    std::array<glm::vec3, point_light_count> points;
    glm::vec3 flashlight;
    bool show_points{true};
};
```

```cpp
constexpr settings desert{
    {0.75F, 0.52F, 0.30F},
    {1.55F, 1.05F, 0.55F},
    {{{1.0F, 0.50F, 0.08F}, {1.0F, 0.25F, 0.0F}, {1.0F, 0.75F, 0.20F}, {1.0F, 0.35F, 0.05F}}},
    {0.85F, 0.62F, 0.32F}};
constexpr settings factory{
    {0.10F, 0.14F, 0.21F},
    {0.35F, 0.50F, 0.82F},
    {{{0.20F, 0.50F, 1.0F}, {0.90F, 0.18F, 0.05F}, {0.10F, 0.35F, 1.0F}, {0.15F, 0.45F, 0.9F}}},
    {0.45F, 0.65F, 1.0F}};
constexpr settings horror{
    {0.015F, 0.008F, 0.025F},
    {0.08F, 0.06F, 0.14F},
    {{{0.85F, 0.03F, 0.02F}, {0.15F, 0.02F, 0.01F}, {0.2F, 0.02F, 0.01F}, {0.5F, 0.01F, 0.01F}}},
    {0.52F, 0.32F, 0.16F}};
constexpr settings lab{{0.85F, 0.92F, 0.94F}, {1.6F, 1.8F, 1.9F}, neutral, {0.32F, 0.65F, 0.58F}};
```

![本仓库实测，沙漠与工厂](../img/02/06/lights_desert.png)

![本仓库实测，恐怖场景与实验室](../img/02/06/lights_lab.png)

> **补充（给两侧设置不同的背景）**　`glViewport` 决定如何把画面映射到窗口里，单独调用它无法限制 `glClear` 的范围。我们先清空整帧的颜色和深度，然后在绘制各侧之前用裁剪测试限制清屏区域。试着只改 `background`，看看箱子上的光照是否改变。

```cpp
            // OpenGL: glClear 不受视口限制，只在当前半边的裁剪框内更新清屏色。
            glEnable(GL_SCISSOR_TEST);
            glScissor((width - 2 * size) / 2 + side * size, (height - size) / 2, size, size);
            const glm::vec3& background{parameters.background};
            glClearColor(background.r, background.g, background.b, 1.0F);
            glClear(GL_COLOR_BUFFER_BIT);
            // OpenGL: 恢复整帧清屏范围，避免下一帧留下旧的深度。
            glDisable(GL_SCISSOR_TEST);
```

## 练习

- 你能通过调节光照属性变量，（大概地）重现上面图片中不同的氛围吗？[参考解答](https://learnopengl.com/code_viewer.php?code=lighting/multiple_lights-exercise2)。

**补充练习**

- 保留 `calc_dir_light` 的调用，把定向光的三个颜色分量都设为零。观察第 2 页，看看只有点光源时和再加上手电筒时有什么不同。
- 把点光源数量宏 `POINT_LIGHT_COUNT` 从 4 改成 2，同步修改 `point_light_count`、位置数组和各组配色中的点光源数组，验证 CPU 和 GLSL 两侧的数量约定。
- 让某个点光源的位置随时间绕圈（复用上一节的 sin/cos 环绕写法），其余保持静止。

## 本仓库示例

示例目录：`apps/02_lighting/06_multiple_lights/`

构建（默认 MinGW GCC Debug，需 MSYS2 UCRT64 在 PATH 中）：

```powershell
conan install . -of build/mingw-gcc-debug -pr:h conan/profiles/mingw-gcc -pr:b conan/profiles/mingw-gcc -s build_type=Debug --build=missing
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug
```

运行：

```powershell
.\build\mingw-gcc-debug\apps\02_lighting\06_multiple_lights\02_lighting__06_multiple_lights.exe
```

按 **空格** 依次查看加入点光源、加入手电筒、沙漠与工厂、恐怖场景与实验室。**WASD** 移动，**方向键** 转向，**R** 重置视角，**Esc** 退出。十个箱子的旋转角由索引决定，保持不动，方便比较光照。

## 本章整体回顾

本节完成光照章节的最后一步拼图：

- **局部（组合方式）**：每种投光物一个 `calc_*_light` 函数，返回 RGB 后相加；uniform 数组 + 字段路径下标管理同类多灯；聚光灯复用相机位置变成手电筒（本仓库补全了原文留作练习的 `calc_spot_light`）。
- **整体（光照章节全景）**：颜色相乘 → 法线与法线矩阵 → 冯氏三分量 → 材质结构体 → 贴图材质 → 投光物衰减/锥角 → 多光源组合。6 个示例层层递进，每一步只引入一个新概念，第 7 篇教程集中复习这些概念。
- **再看「局部→整体」**：光照计算自始至终发生在**片段着色器**这一层，CPU 侧的工作只是「准备 uniform + 发出绘制调用」。这个架构能撑起很复杂的画面，却有一个天花板——场景里的物体依然是手写顶点数组。下一章「模型加载」引入 Assimp 库，把建模软件导出的完整模型（多 mesh、多材质、层级变换）装进本章搭好的光照管线。

下一节：[复习](07_review.md)
