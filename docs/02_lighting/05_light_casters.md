# 投光物

| 项目 | 内容 |
| --- | --- |
| 原文 | [Light casters](https://learnopengl.com/Lighting/Light-casters) |
| 作者 | JoeyDeVries |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/02%20Lighting/05%20Light%20casters/) |
| 本仓库示例 | [`apps/02_lighting/05_light_casters/`](../../apps/02_lighting/05_light_casters/) |
| 翻译 | Krasjet |
| 校对 | [AoZhang](https://github.com/SuperAoao) |

下文的 C++ 与 GLSL 代码均摘自 [05_light_casters/main.cpp](../../apps/02_lighting/05_light_casters/main.cpp)。

我们目前使用的光照都来自于空间中的一个点。它能给我们不错的效果，但现实世界中，我们有很多种类的光照，每种的表现都不同。将光**投射**（Cast）到物体的光源叫做**投光物**（Light Caster）。在这一节中，我们将会讨论几种不同类型的投光物。学会模拟不同种类的光源是又一个能够进一步丰富场景的工具。

我们首先将会讨论定向光（Directional Light，又称平行光），接下来是点光源（Point Light），它是我们之前学习的光源的拓展，最后我们将会讨论聚光灯（Spotlight）。在下一节中我们将讨论如何将这些不同种类的光照类型整合到一个场景之中。

**一句话核心：** 投光物 = 同一套冯氏光照 + 不同的「到达片段的光强」计算——定向光按方向、点光源按位置 + 衰减、聚光灯按位置 + 锥角；衰减用 $1/(c + ld + qd^2)$ 的二次多项式近似。

> **本仓库示例**　直接启动 `02_lighting__05_light_casters`。按 **空格** 翻页，**WASD** 移动，**方向键** 转动视角，**R** 回到初始视角。左右两边共用一台摄像机。

```mermaid
flowchart TB
    A["冯氏光照三分量<br/>ambient + diffuse + specular"]
    B["定向光 Directional<br/>只有方向，无衰减"]
    C["点光源 Point<br/>有位置，1/(c+ld+qd²) 衰减"]
    D["聚光灯 Spotlight<br/>点光源 + 内外锥角裁剪"]
    B --> A
    C --> A
    D --> A
```

## 定向光

当一个光源处于很远的地方时，来自光源的每条光线就会近似于互相平行。不论物体和/或者观察者的位置，看起来好像所有的光都来自于同一个方向。当我们使用一个假设光源处于**无限**远处的模型时，它就被称为**定向光**（Directional Light），因为它的所有光线都有着相同的方向，它与光源的位置是没有关系的。

定向光非常好的一个例子就是太阳。太阳距离我们并不是无限远，但它已经远到在光照计算中可以把它视为无限远了。所以来自太阳的所有光线将被模拟为平行光线，我们可以在下图看到：

![](../img/02/05/light_casters_directional.png)

因为所有的光线都是平行的，所以物体与光源的相对位置是不重要的，因为对场景中每一个物体光的方向都是一致的。由于光的方向向量保持不变，场景中每个物体的光照计算将会是类似的。

我们可以定义一个光线方向向量而不是位置向量来模拟一个定向光。着色器的计算基本保持不变，但这次我们将直接使用光的 `direction` 向量而不是通过 `position` 来计算 `light_dir` 向量。第 1 页左侧使用下面的 `Light` 结构体。先看 `direction` 和三个光照分量，位置、衰减系数与切光角留到后面使用。

```glsl
struct Light {
    vec3 position;
    vec3 direction;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float constant;
    float linear;
    float quadratic;
    float cut_off;
    float outer_cut_off;
};
```

```glsl
    vec3 light_dir = normalize(-light.direction);
    float attenuation = 1.0;
```

注意我们首先对 `light.direction` 向量取反。我们目前使用的光照计算需要一个从片段**至**光源的光线方向，但人们更习惯定义定向光为一个**从**光源出发的全局方向（比如「光朝下照」）。所以我们需要对全局光照方向向量取反来改变它的方向，使它成为一个指向光源的方向向量。而且，记得对向量进行标准化——假设输入向量已经是单位向量是很不明智的。

最终的 `light_dir` 向量将和以前一样用在漫反射和镜面光计算中。

为了清楚地展示定向光对多个物体具有相同的入射方向，我们将会再次使用[坐标系统](../01_getting_started/08_coordinate_systems.md)章节最后的那个箱子派对的场景。如果你错过了派对，我们先定义了十个不同的[箱子位置](https://learnopengl.com/code_viewer.php?code=lighting/light_casters_container_positions)，并对每个箱子都生成了一个不同的模型矩阵，每个模型矩阵都包含了对应的局部到世界坐标变换。

```c++
            for (std::size_t index{0U}; index < cube_positions.size(); ++index) {
                glm::mat4 model{1.0F};
                // 手电筒页把近处的箱子移到光锥边缘，让明暗过渡落在连续的木板上。
                const glm::vec3 center{spotlight && index == 0U ? glm::vec3{-0.68F, 0.0F, 0.0F}
                                                                : cube_positions[index]};
                model = glm::translate(model, center);
                model = glm::rotate(model, glm::radians(20.0F * static_cast<float>(index + 1U)),
                                    glm::vec3{1.0F, 0.3F, 0.5F});
                glUniformMatrix4fv(glGetUniformLocation(object_program, "model"), 1, GL_FALSE,
                                   glm::value_ptr(model));
                // OpenGL: 每个箱子复用同一组 36 个顶点。
                glDrawArrays(GL_TRIANGLES, 0, 36);
            }
```

同时，不要忘记定义光源的方向。注意我们将方向定义为**从**光源出发的方向，你可以很容易看到光的方向朝下。第 1 页左侧的 `spotlight` 为假，使用固定的方向。

```c++
            const bool spotlight{parameters.kind == source::spot};
            const glm::vec3 light_position{spotlight ? view_position : point_position};
            const glm::vec3 direction{spotlight ? spot_direction : glm::vec3{-0.2F, -1.0F, -0.3F}};
            glUniform1i(glGetUniformLocation(object_program, "directional"),
                        parameters.kind == source::directional);
            glUniform1i(glGetUniformLocation(object_program, "spotlight"), spotlight);
            glUniform1i(glGetUniformLocation(object_program, "soft_edge"), parameters.soft_edge);
            glUniform3fv(glGetUniformLocation(object_program, "light.direction"), 1,
                         glm::value_ptr(direction));
```

> **重要：** 我们一直将光的位置和方向向量定义为 `vec3`，但一些人会喜欢将所有的向量都定义为 `vec4`。当我们将位置向量定义为一个 `vec4` 时，很重要的一点是要将 w 分量设置为 1.0，这样仿射变换中的平移才会作用在这个点上。然而，当我们定义一个方向向量为 `vec4` 的时候，我们不想让位移有任何的效果（因为它仅仅代表的是方向），所以我们将 w 分量设置为 0.0。方向向量就会像这样来表示：`vec4(0.2, 1.0, 0.3, 0.0)`。这也可以作为一个快速检测光照类型的工具：在这种约定下检测 w 分量是否等于 1.0，来检测它是否是光的位置向量；w 分量等于 0.0 则是光的方向向量，据此就能调整光照计算。你知道吗：这正是旧 OpenGL（固定函数管线）区分**位置光源**（Positional Light Source）与定向光的方法。

> **补充（判断光源类型）**　下面的伪代码假设应用直接把 `w` 设为 0 或 1。若经过浮点运算，比较时还要考虑误差。本例用单独的 `directional` 标志选择分支。

```text
如果光向量的 w 为 0，按给定方向计算定向光
否则，用光源位置减去片段位置，计算指向光源的向量
```

如果你现在编译程序，在场景中自由移动，你就可以看到好像有一个太阳一样的光源对所有的物体投光。原文教程的效果图：

![](../img/02/05/light_casters_directional_light.png)

你可以在[这里](https://learnopengl.com/code_viewer_gh.php?code=src/2.lighting/5.1.light_casters_directional/light_casters_directional.cpp)找到程序的所有代码。

> **本仓库示例**　第 1 页左边的光线互相平行。右边的光线从白色小立方体向外发散，暂时没有距离衰减。先找两块朝向相近的木板，再移动视角，看看哪些地方的高光随观察方向改变。

![本仓库实测，定向光与无衰减点光源](../img/02/05/casters_directional.png)

## 点光源

定向光对于照亮整个场景的全局光源是非常棒的，但除了定向光之外我们也需要一些分散在场景中的**点光源**（Point Light）。点光源是处于世界中某一个位置的光源，它会朝着所有方向发光，但光线会随着距离逐渐衰减。想象作为投光物的灯泡和火把，它们都是点光源。

![](../img/02/05/light_casters_point.png)

在之前的教程中，我们一直都在使用一个（简化的）点光源。我们在给定位置有一个光源，它会从它的位置开始朝着所有方向发射光线。然而，我们定义的光源**永远不会衰减**，这看起来像是光源的亮度不随距离变化。在大部分的 3D 模拟中，我们都希望模拟的光源仅照亮光源附近的区域而不是整个场景。

如果你将 10 个箱子加入到光照场景中，你会注意到最后面的箱子和在灯面前的箱子使用相同的光源强度。虽然朝向不同仍会造成明暗差异，但我们希望后排的箱子还会因为离光源更远而变暗。

### 衰减

随着光线传播距离的增长逐渐削减光的强度通常叫做**衰减**（Attenuation）。随距离减少光强度的一种方式是使用一个线性方程——这样的方程能够随着距离的增长线性地减少光的强度，从而让远处的物体更暗。然而，这样的线性方程通常会看起来比较假。在现实世界中，灯在近处通常会非常亮，但随着距离的增加，光源的亮度一开始会下降得非常快，但在远处时剩余的光强度就会下降得非常缓慢了。所以，我们需要一个不同的公式来减少光的强度。

幸运的是一些聪明的人已经帮我们解决了这个问题。下面这个公式根据片段距光源的距离计算衰减值，之后我们会将它乘以光的强度向量：

$$
F_{att} = \frac{1.0}{K_c + K_l \cdot d + K_q \cdot d^2}
$$

在这里 $d$ 代表了片段距光源的距离。接下来为了计算衰减值，我们定义 3 个（可配置的）项：**常数项** $K_c$、**一次项** $K_l$ 和**二次项** $K_q$。

- 常数项通常保持为 1.0。一次项和二次项系数均非负时，分母至少为 1，衰减因子就不会把光的强度放大。
- 一次项在分母中随距离线性增长。
- 二次项在分母中随距离平方增长。两个系数都为正时，近处一次项较大，距离足够远后二次项占主导。

强度乘以整个分母的倒数，因此即使一次项占主导，强度也随距离非线性下降。二次项占主导后，结果逐渐接近平方反比。光在近处较亮，随着距离增加明显变暗，远处的强度逐渐趋近于零。下面这张图显示了在 100 的距离内衰减的效果：

![](../img/02/05/attenuation.png)

你可以看到光在近距离的时候有着最高的强度，但随着距离增长，它的强度明显减弱，并缓慢地在距离大约 100 的时候强度接近 0。这正是我们想要的。

> **进阶（为什么不用平方反比）**　**这个经验公式能限制近处的亮度，便于调整点光源的影响范围。** 在无吸收介质中，理想点光源离表面远 10 倍，距离衰减因子就变为原来的 1%。但距离趋近于零时，平方反比会出现奇异值。取 $K_c=1$，另外两个系数非负，衰减因子就不会超过 1。一次项和二次项谁更大，要看系数与距离。若两项系数均为正，它们在 $d=K_l/K_q$ 时相等。

#### 选择正确的值

那么，该对这三个项设置什么值呢？正确地设定它们的值取决于很多因素：环境、希望光覆盖的距离、光的类型等。在大多数情况下，这都是经验的问题，以及适量的调整。下面这个表格显示了模拟不同影响范围的光源时，这些项可能取的一些值。第一列给出经验上的影响距离。光照并不会在该处突然变为零，实际能看出多远还与光源强度、材质和曝光有关。这些值是大多数光源很好的起始点，由 [Ogre3D 的 Wiki](http://www.ogre3d.org/tikiwiki/tiki-index.php?page=-Point+Light+Attenuation) 提供：

| 经验影响距离 | 常数项 | 一次项 | 二次项 |
| ---- | ------ | ------ | ------ |
| 7 | 1.0 | 0.7 | 1.8 |
| 13 | 1.0 | 0.35 | 0.44 |
| 20 | 1.0 | 0.22 | 0.20 |
| 32 | 1.0 | 0.14 | 0.07 |
| 50 | 1.0 | 0.09 | 0.032 |
| 65 | 1.0 | 0.07 | 0.017 |
| 100 | 1.0 | 0.045 | 0.0075 |
| 160 | 1.0 | 0.027 | 0.0028 |
| 200 | 1.0 | 0.022 | 0.0019 |
| 325 | 1.0 | 0.014 | 0.0007 |
| 600 | 1.0 | 0.007 | 0.0002 |
| 3250 | 1.0 | 0.0014 | 0.000007 |

你可以看到，常数项 $K_c$ 在表中所有的情况下都是 1.0。一次项 $K_l$ 为了覆盖更远的距离通常都很小，二次项 $K_q$ 甚至更小。尝试对这些值进行实验，看看它们在你的实现中有什么效果。在这组箱子所用的场景尺度下，可以先试试表中 32 到 100 之间的几组参数。

#### 实现衰减

为了实现衰减，在片段着色器中我们还需要三个额外的值：也就是公式中的常数项、一次项和二次项。它们最好储存在之前定义的 `Light` 结构体中。注意我们使用上一节中计算 `light_dir` 的方法，从光源位置减去片段位置得到方向向量。这里再看一下前面的结构体。

```glsl
struct Light {
    vec3 position;
    vec3 direction;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float constant;
    float linear;
    float quadratic;
    float cut_off;
    float outer_cut_off;
};
```

然后我们将在 OpenGL 中设置这些项。如果希望光源能够覆盖约 50 个单位的距离，可以使用表格中对应的常数项 1.0、一次项系数 0.09 和二次项系数 0.032。下一节的点光源就用这组参数。

> **本仓库示例**　第 2 页两边的灯位置相同。左边把后两项系数设为 0，右边取表中「32」一行，使前后排的差别更容易看清。把距离 32 代入右边的公式，衰减因子约为 0.013，仍有约 1.3% 的强度。

```c++
            // OpenGL: 关闭衰减时分母恒为 1，开启时取表中 32 一行的系数。
            glUniform1f(glGetUniformLocation(object_program, "light.constant"), 1.0F);
            glUniform1f(glGetUniformLocation(object_program, "light.linear"),
                        parameters.attenuate ? 0.14F : 0.0F);
            glUniform1f(glGetUniformLocation(object_program, "light.quadratic"),
                        parameters.attenuate ? 0.07F : 0.0F);
```

在片段着色器中实现衰减还是比较直接的：我们根据公式计算衰减值，之后再分别乘以环境光、漫反射和镜面光分量。

我们仍需要公式中距光源的距离，还记得我们是怎么计算一个向量的长度的吗？我们可以通过获取片段和光源之间的向量差，并获取结果向量的长度作为距离项。我们可以使用 GLSL 内建的 `length` 函数来完成这一点（逐字取自示例的片段着色器）：

```glsl
    float attenuation = 1.0;
    if (!directional) {
        vec3 offset = light.position - frag_pos;
        float distance = length(offset);
        light_dir = offset / max(distance, 0.00001);
        attenuation = 1.0 / (light.constant + light.linear * distance
                             + light.quadratic * distance * distance);
    }
```

接下来，我们将这个衰减值包含到光照计算中，将它分别乘以环境光、漫反射和镜面光颜色。这里先将三项相加，再乘以同一个衰减值，结果是一样的。点光源的 `intensity` 保持为 1。

```glsl
    vec3 diffuse_sample = texture(material.diffuse, tex_coord).rgb;
    vec3 ambient = light.ambient * diffuse_sample;
    vec3 diffuse = light.diffuse * diff * diffuse_sample;
    vec3 specular = light.specular * spec * texture(material.specular, tex_coord).rgb;
    vec3 result = (ambient + intensity * (diffuse + specular)) * attenuation;
    frag_color = vec4(result, 1.0);
```

> **重要：** 我们可以将环境光分量保持不变，让环境光照不会随着距离减少，但是如果我们使用多于一个的光源，所有的环境光分量将会开始叠加，所以在这种情况下我们也希望衰减环境光照。简单实验一下，看看什么才能在你的环境中效果最好。

> **本仓库示例**　第 2 页把灯固定在同一位置，第 4 页让点光源绕箱子运动。每帧只计算一次灯的位置，再绘制左右两侧。

```c++
        const float time{static_cast<float>(now)};
        const glm::vec3 point_position{
            page.orbit ? glm::vec3{std::sin(time) * 1.8F, 1.0F, std::cos(time) * 2.0F}
                       : glm::vec3{0.95F, 0.78F, 1.4F}};
```

每帧把点光源的位置上传给物体着色器，同时用它更新光源标记小立方体的模型矩阵。如果你运行程序的话，你会获得这样的结果。

![](../img/02/05/light_casters_point_light.png)

你可以看到，前排靠近光源的箱子被照亮了。后排的箱子离光源实在太远，已经很难看清。你可以在[这里](https://learnopengl.com/code_viewer_gh.php?code=src/2.lighting/5.2.light_casters_point/light_casters_point.cpp)找到程序的代码。

> **本仓库实测**　第 2 页左侧关闭衰减，右侧开启衰减。

![](../img/02/05/light_casters.png)

> **本仓库实测**　第 4 页仍然只在右侧开启衰减。白色小立方体标记灯的位置，转动视角可以追踪移出画面的灯。

![本仓库实测，环绕点光源的衰减对照](../img/02/05/casters_orbit.png)

点光源就是一个能够配置位置和衰减的光源。它是我们光照工具箱中的又一个光照类型。

## 聚光灯

我们要讨论的最后一种类型的光是**聚光灯**（Spotlight）。聚光灯是位于环境中某个位置的光源，它只朝一个特定方向而不是所有方向照射光线。这样的结果就是只有在光锥内的片段才会受到它的直接照明，锥外仍然可以有环境光。聚光灯很好的例子就是路灯或手电筒。

在我们的着色器中，聚光灯用一个世界空间位置、一个方向和一个**切光角**（Cutoff Angle）来表示。切光角是光锥轴线到锥面的夹角。对于每个片段，我们会计算片段是否位于锥形内，如果是的话，我们就相应地照亮片段。下面这张图会让你明白聚光灯是如何工作的。

![](../img/02/05/light_casters_spotlight_angles.png)

- `LightDir`：从片段指向光源的向量。
- `SpotDir`：聚光灯所指向的方向。
- `Phi`（$\phi$）是聚光灯的切光角，也就是光锥的半角。
- `Theta`（$\theta$）是从光源到片段的方向与 `SpotDir` 的夹角，等于 `LightDir` 与 `-SpotDir` 的夹角。在聚光灯内部的话 $\theta$ 值应该比 $\phi$ 值小。

所以我们要做的就是计算 `LightDir` 向量和取反的 `SpotDir` 向量之间的点积（还记得它会返回两个单位向量夹角的余弦值吗？），并将它与切光角的余弦值 $\cos\phi$对比。下面我们将以手电筒的形式创建一个聚光灯。

### 手电筒

手电筒（Flashlight）是一个位于观察者位置的聚光灯，通常它都会瞄准玩家视角的正前方。基本上说，手电筒就是普通的聚光灯，但它的位置和方向会随着玩家的位置和朝向不断更新。

所以，在片段着色器中我们需要的值有聚光灯的位置向量（来计算光的方向向量）、聚光灯的方向向量和一个切光角。我们可以将它们储存在 `Light` 结构体中。在第 3 页，硬边只用 `cut_off`，软边还会用到 `outer_cut_off`。

```glsl
struct Light {
    vec3 position;
    vec3 direction;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float constant;
    float linear;
    float quadratic;
    float cut_off;
    float outer_cut_off;
};
```

接下来我们将合适的值传到着色器中。每帧先取得摄像机的位置与朝向。这里的 `spot_direction` 也是构造观察矩阵时用的正前方。

```c++
        const glm::vec3 spot_direction{process_input(window, dt)};
        const glm::vec3 view_position{observer.position};
        const glm::mat4 view{glm::lookAt(view_position, view_position + spot_direction,
                                         glm::vec3{0.0F, 1.0F, 0.0F})};
```

前面设置方向的代码在 `spotlight` 为真时选择 `spot_direction`，同时用 `view_position` 作为灯的位置。接下来设置两个半角的余弦值并上传位置。

```cpp
            // GLM/OpenGL: 半角越小，余弦越大，内锥阈值必须高于外锥。
            glUniform1f(glGetUniformLocation(object_program, "light.cut_off"),
                        std::cos(glm::radians(12.5F)));
            glUniform1f(glGetUniformLocation(object_program, "light.outer_cut_off"),
                        std::cos(glm::radians(17.5F)));
            glUniform3fv(glGetUniformLocation(object_program, "light.position"), 1,
                         glm::value_ptr(light_position));
```

你可以看到，我们并没有给切光角设置一个角度值，反而是用角度值计算了一个**余弦值**，将余弦结果传递到片段着色器中。这样做的原因是：在片段着色器中，我们会计算 `LightDir` 和取反的 `SpotDir` 向量的点积，这个点积返回的将是一个余弦值而不是角度值，所以我们不能直接拿角度值和余弦值进行比较。为了获取角度值我们需要计算点积结果的反余弦（`acos`），这是一个开销很大的计算。所以为了节约性能开销，我们将切光角预先转换为余弦值再传入着色器——两个值现在都是余弦，直接比较即可。

接下来就是计算 $\theta$ 的余弦，并将它和切光角 $\phi$ 的余弦对比，来决定是否在聚光灯的内部。第 3 页左侧走下面的 `else` 分支，右侧的渐变稍后解释。

```glsl
    float intensity = 1.0;
    if (spotlight) {
        float theta = dot(light_dir, normalize(-light.direction));
        if (soft_edge) {
            float epsilon = light.cut_off - light.outer_cut_off;
            intensity = clamp((theta - light.outer_cut_off) / epsilon, 0.0, 1.0);
        } else {
            intensity = theta > light.cut_off ? 1.0 : 0.0;
        }
    }
```

我们首先计算了 `light_dir` 和取反的 `light.direction` 向量之间的点积，取反是因为我们想让向量指向光源。记住要对所有的相关向量标准化。当片段在光锥内时，使用完整的漫反射和镜面光照；在光锥外时，只保留经过距离衰减的环境光。

> **常见误解：** `cut_off`/`outer_cut_off` 直接填角度值（比如 12.5 和 17.5）。
> **纠正：** 它们是**余弦值**（`std::cos(glm::radians(12.5F))` ≈ 0.976）。着色器里比较的是 `dot` 的结果（余弦），两边必须是同一个量纲；直接传角度会让光锥大得离谱或整灯不亮。且余弦在 0°~180° 单调递减，比较方向也要反过来：`theta > cut_off` 才是「在锥内」。

> **重要：** 你可能奇怪为什么在 if 条件中使用的是 `>` 符号而不是 `<` 符号——`theta` 不应该比切光角更小才是在聚光灯内部吗？这并没有错，但不要忘了角度值现在都由余弦值来表示。一个 0 度的角度表示的是 1.0 的余弦值，而一个 90 度的角度表示的是 0.0 的余弦值，你可以在下图中看到：
>
> ![](../img/02/05/light_casters_cos.png)
>
> 你现在可以看到，余弦值越接近 1.0，它的角度就越小。这也就解释了为什么 `theta` 要比切光值更大。切光值目前设置为 12.5° 的余弦（约 0.976），所以只有严格大于这个阈值的 `theta` 值才能保证片段在聚光灯内，从而被照亮。

运行程序，你将会看到一个聚光灯，它只给聚光圆锥内的片段提供直接照明。

![](../img/02/05/light_casters_spotlight_hard.png)

你可以在[这里](https://learnopengl.com/code_viewer_gh.php?code=src/2.lighting/5.3.light_casters_spot/light_casters_spot.cpp)找到硬边聚光灯的程序代码。

但这仍看起来有些假，主要是因为聚光灯有一圈硬边。当一个片段遇到聚光圆锥的边缘时，它会突然失去直接光照，没有一点平滑的过渡。一个真实的聚光灯会在边缘处逐渐减少亮度。

### 平滑/软化边缘

为了创建一种看起来边缘平滑的聚光灯，我们需要模拟聚光灯有一个**内圆锥**（Inner Cone）和一个**外圆锥**（Outer Cone）。我们可以将内圆锥设置为上一部分中的那个圆锥，但我们也需要一个外圆锥，来让光从内圆锥逐渐减暗，直到外圆锥的边界。

为了创建一个外圆锥，我们只需要再定义一个余弦值来代表聚光方向向量和外圆锥表面方向之间的夹角（外锥半角）。然后，如果一个片段处于内外圆锥之间，将会给它计算出一个 0.0 到 1.0 之间的强度值。如果片段在内圆锥之内，它的强度就是 1.0；如果在外圆锥之外，强度值就是 0.0。

我们可以用下面这个公式来计算这个值。为了和着色器中的变量对应，**下式和表中的 $\theta$、$\phi$ 和 $\gamma$ 都表示角度的余弦值**，分别对应片段方向、内切光角和外切光角。

$$
I = \frac{\theta - \gamma}{\epsilon}
$$

这里 $\epsilon$（Epsilon）是内（$\phi$）和外圆锥（$\gamma$）之间的余弦值差（$\epsilon = \phi - \gamma$）。计算得到的 $I$ 还要限制在 0 到 1 之间，才是当前片段使用的强度系数。

很难直观地表现这个公式是怎么工作的，所以我们用一些实例值来看看：

| $\theta$（余弦） | $\theta$（角度） | $\phi$（内切光） | $\phi$（角度） | $\gamma$（外切光） | $\gamma$（角度） | $\epsilon$ | $I$ |
| -- | -- | -- | -- | -- | -- | -- | -- |
| 0.87 | 30° | 0.91 | 25° | 0.82 | 35° | 0.91 − 0.82 = 0.09 | (0.87 − 0.82) / 0.09 = 0.56 |
| 0.90 | 26° | 0.91 | 25° | 0.82 | 35° | 0.09 | (0.90 − 0.82) / 0.09 = 0.89 |
| 0.97 | 14° | 0.91 | 25° | 0.82 | 35° | 0.09 | (0.97 − 0.82) / 0.09 = 1.67 |
| 0.83 | 34° | 0.91 | 25° | 0.82 | 35° | 0.09 | (0.83 − 0.82) / 0.09 = 0.11 |
| 0.64 | 50° | 0.91 | 25° | 0.82 | 35° | 0.09 | (0.64 − 0.82) / 0.09 = −2.0 |
| 0.96593 | 15° | 0.97630 | 12.5° | 0.95372 | 17.5° | 0.02258 | (0.96593 − 0.95372) / 0.02258 ≈ 0.54 |

**译注**　表中前五行按列出的两位小数演算，角度是近似值。最后一行采用本例的内外半角，$\cos(12.5°)\approx0.97630$，$\cos(17.5°)\approx0.95372$。两个余弦值很接近，过早舍入会明显改变结果。你可以看到，我们基本是在内外余弦值之间根据 $\theta$ 插值。如果你仍不明白发生了什么，不必担心，先试着把内外两个边界的余弦值代进去，看看结果是否恰好是 1 和 0。

我们现在有了一个在聚光灯外是负的、在内圆锥内大于 1.0 的、在边缘处于两者之间的强度值了。如果我们正确地**截断**（Clamp）这个值，判断片段在内锥、过渡带还是外锥就不再需要 `if-else` 了，我们能够使用计算出来的强度值直接乘以光照分量。第 3 页右侧使用下面两行。

```glsl
            float epsilon = light.cut_off - light.outer_cut_off;
            intensity = clamp((theta - light.outer_cut_off) / epsilon, 0.0, 1.0);
```

注意我们使用了 `clamp` 函数，它把第一个参数截断在了 0.0 到 1.0 之间，保证强度值不会超出 [0, 1] 区间。之后的漫反射与镜面光乘以这个强度（环境光不乘，让它总是能有一点底光）：

```glsl
    vec3 result = (ambient + intensity * (diffuse + specular)) * attenuation;
    frag_color = vec4(result, 1.0);
```

确保你将 `outer_cut_off` 值添加到了 `Light` 结构体之中，并在程序中设置它的 uniform 值。下面的图片中，我们使用的内切光角是 12.5°，外切光角是 17.5°。

![](../img/02/05/light_casters_spotlight.png)

你可以在[这里](https://learnopengl.com/code_viewer_gh.php?code=src/2.lighting/5.4.light_casters_spot_soft/light_casters_spot_soft.cpp)找到软边聚光灯的程序代码。

> **本仓库实测**　第 3 页把前排箱子向左移，让光锥边界落在木板上。看同一条木纹，左边的亮度在圆弧处突然变化，右边则逐渐过渡。用方向键转动手电筒，看过渡带如何扫过不同的表面。

![本仓库实测，硬边与软边手电筒](../img/02/05/casters_spot.png)

**转动手电筒时，光锥边界离视口中心有多远？** 本例的手电筒位于摄像机处，锥轴始终对准视线。每个正方形视口的竖直视野角为 52°。在距离相机前方 $d$ 的平面上，视口半高为 $d\tan(26°)$，半角为 $\alpha$ 的光锥截面半径为 $d\tan(\alpha)$。两者相除，距离就消去了。

若单侧视口高 320 像素，光锥边界的投影半径就是 $160\tan(\alpha)/\tan(26°)$ 像素。代入 12.5° 和 17.5°，得到约 72.73 和 103.43 像素。内圈以内两边都开足直接光，外圈以外两边都只剩环境光。**只有这两个圆之间的表面才可能显示差异。**

| [初始视角](../img/02/05/local_spot_front.png) | [按右方向键转向后](../img/02/05/local_spot_right.png) |
| --- | --- |
| ![左右视口中近处木箱横跨光锥边缘](../img/02/05/local_spot_front.png) | ![木箱向左移动，硬边圆弧扫到木箱右端](../img/02/05/local_spot_right.png) |

上面两帧取自本仓库 MinGW GCC Release 窗口，客户区均为 640×320。比较每帧左右两侧的同一位置，转向后木纹移动了，过渡带仍在各自视口的同一圈。按 R 可以回到初始视角。

啊，这样看起来就好多了。稍微对内外切光角实验一下，尝试创建一个更能符合你需求的聚光灯。这样的手电筒/聚光灯类型的灯光非常适合恐怖游戏，结合定向光和点光源，环境就会开始被照亮了。在[下一节](06_multiple_lights.md)的教程中，我们将会结合我们至今讨论的所有光照和技巧。

### 练习

- 尝试实验一下上面的所有光照类型和它们的片段着色器。试着对一些向量进行取反，并使用 `<` 来代替 `>`。试着解释不同视觉效果产生的原因。

> **补充练习**　把衰减系数改为表中「7 单位」一行的值（1.0、0.7、1.8）。比较同一位置的亮度，再把光源沿 x、z 轴运动的幅度从 1.8、2.0 调到 4.0、5.0，观察箱子的明暗怎样随距离改变。

## 本仓库示例

示例目录：`apps/02_lighting/05_light_casters/`

构建（默认 MinGW GCC Debug，需 MSYS2 UCRT64 在 PATH 中）：

```powershell
conan install . -of build/mingw-gcc-debug -pr:h conan/profiles/mingw-gcc -pr:b conan/profiles/mingw-gcc -s build_type=Debug --build=missing
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug
```

运行：

```powershell
.\build\mingw-gcc-debug\apps\02_lighting\05_light_casters\02_lighting__05_light_casters.exe
```

按 **空格** 依次切换定向光与点光源、固定点光源衰减、硬边与软边手电筒、环绕点光源衰减。按 **WASD** 移动，**方向键** 转向，**R** 重置视角，**Esc** 退出。

## 本章整体回顾

本节给光源装上了「方向、位置、衰减、锥角」四种个性：

- **局部（三种投光物）**：定向光只有方向（`normalize(-light.direction)`）；点光源有位置 + `1/(c + ld + qd²)` 衰减（三系数按经验影响距离查表）；聚光灯再叠加内外锥角余弦的软边裁剪（`clamp` 截断强度，无需逐区间判断）。
- **局部（动态 uniform）**　第 3 页每帧上传摄像机的位置和朝向，第 4 页用 `glfwGetTime()` 计算灯的位置。物体着色器和灯的模型矩阵使用同一份点光源位置。
- **整体（光照模型定型）**：冯氏三分量 × 材质贴图 × 投光物衰减，单个光源的所有要素齐备。剩下的最后一步是**同时存在多种光源**——下一节把定向光、四个点光源和聚光灯组合进同一个着色器，用 GLSL 函数与 uniform 数组管理它们。

下一节：[多光源](06_multiple_lights.md)
