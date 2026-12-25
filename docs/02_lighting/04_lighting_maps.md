# 光照贴图

| 项目 | 内容 |
| --- | --- |
| 原文 | [Lighting Maps](https://learnopengl.com/Lighting/Lighting-maps) |
| 作者 | JoeyDeVries |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/02%20Lighting/04%20Lighting%20maps/) |
| 本仓库示例 | [`apps/02_lighting/04_lighting_maps/`](../../apps/02_lighting/04_lighting_maps/) |
| 翻译 | Krasjet |
| 校对 | [AoZhang](https://github.com/SuperAoao) |

在[上一节](03_materials.md)中，我们讨论了让每个物体都拥有自己独特的材质从而对光照做出不同的反应的方法。这样能够很容易在一个光照的场景中给每个物体一个独特的外观，但这仍不能对一个物体的视觉输出提供足够多的灵活性。

在上一节中，我们将整个物体的材质定义为一个整体，但现实世界中的物体通常并不只包含有一种材质，而是由多种材质所组成。想想一辆汽车：它的外壳非常有光泽，车窗会部分反射周围的环境，轮胎的光泽较弱，高光也不如车身明显，轮毂非常闪亮（如果你洗车了的话）。汽车同样会有漫反射和环境光颜色，它们在整个物体上也不会是一样的。总之，这样的物体在不同的部件上都有不同的材质属性。

所以，上一节中的那个材质系统是肯定不够的，它只是一个最简单的模型，所以我们需要拓展之前的系统，引入**漫反射贴图**和**镜面贴图**（Map）。这允许我们对物体的漫反射分量（本例中环境光也使用同一份材质颜色）和镜面分量有着更精确的控制。

**一句话核心：** 把 `Material` 里的 `vec3 diffuse/specular` 换成 `sampler2D`，材质从「一种颜色」变成「一张图」——每个片段按纹理坐标取自己的材质参数，这是后续模型材质系统的直接基础。

贴图材质的数据链路全景：

```mermaid
flowchart LR
    A["assets/textures/lighting/"] -->|"stb_image 加载"| B["纹理对象"]
    B -->|"绑定到单元 0、1、2"| C["纹理单元"]
    C -->|"material.diffuse / specular / emission"| D["片段着色器 texture() 采样"]
    E["顶点 tex_coord 插值"] --> D
    D --> F["环境光和漫反射用底色，镜面光用镜面贴图，最后加上自发光"]
```

## 漫反射贴图

我们希望通过某种方式对物体的每个片段单独设置漫反射颜色。有能够让我们根据片段在物体上的位置来获取颜色值的系统吗？

这可能听起来很熟悉，而且事实上这个系统我们已经使用很长时间了。这听起来很像在[纹理](../01_getting_started/06_textures.md)教程中详细讨论过的**纹理**，而这基本就是这样：一个纹理。我们仅仅是对同样的原理使用了不同的名字：其实都是使用一张覆盖物体的图像，让我们能够逐片段索引其独立的颜色值。在光照场景中，它通常叫做一个**漫反射贴图**（Diffuse Map），它是一个表现了物体所有漫反射颜色的纹理图像。

为了演示漫反射贴图，我们将会使用[下面的图片](../img/02/04/container2.png)，它是一个有钢制边框的木箱。

![](../img/02/04/container2.png)

在着色器中使用漫反射贴图的方法和纹理教程中是完全一样的。但这次我们会将纹理储存为 `Material` 结构体中的一个 `sampler2D`。我们将之前定义的 `vec3` 漫反射颜色向量替换为漫反射贴图（逐字取自示例 `main.cpp` 的片段着色器）：

```glsl
struct Material {
    sampler2D diffuse;
    sampler2D specular;
    sampler2D emission;
    float shininess;
};
```

> **注意：** `sampler2D` 是所谓的**不透明类型**（Opaque Type）。在 GLSL 3.30 中，采样器可以声明为 uniform，也可以作为函数输入参数，但不能作为普通局部变量随意创建或赋值。包含采样器的结构体也受相应限制。本例把 `Material` 声明为 uniform，应用程序通过 OpenGL 为其中的每个采样器指定纹理单元。[GLSL 3.30 §4.1.7](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)

我们还移除了环境光的材质颜色向量。这个例子中，环境光和漫反射使用同一份材质颜色，所以我们不需要将它们分开储存。

> **重要：** 如果你非常固执，仍想将环境光颜色设置为一个（漫反射值之外）不同的值，你也可以保留这个环境光的 `vec3`，但整个物体仍只能拥有一个环境光颜色。如果想要对不同片段有不同的环境光值，你需要对环境光值单独使用另外一个纹理。

注意我们将在片段着色器中再次需要纹理坐标，所以我们声明一个额外的输入变量。不要忘记将环境光的材质颜色设置为和漫反射材质颜色同样的值。

```glsl
    vec3 diffuse_sample = vec3(texture(material.diffuse, tex_coord));
```

```glsl
    vec3 ambient = light.ambient * diffuse_sample;
```

这就是使用漫反射贴图的全部步骤了。你可以看到，这并不是什么新的东西，但这能够极大地提高视觉品质。为了让它正常工作，我们还需要使用纹理坐标更新顶点数据，将它们作为顶点属性传递给顶点着色器，再传递到片段着色器，加载纹理并将它绑定到合适的纹理单元。

更新后的顶点数据可以在[这里](https://learnopengl.com/code_viewer.php?code=lighting/vertex_data_textures)找到。顶点数据现在包含了顶点位置、法向量和立方体顶点处的纹理坐标。让我们更新顶点着色器来以顶点属性的形式接受纹理坐标，并将它们传递到片段着色器中。下面和后面的代码都摘自 [04_lighting_maps/main.cpp](../../apps/02_lighting/04_lighting_maps/main.cpp)。

```glsl
#version 330 core
layout (location = 0) in vec3 a_pos;
layout (location = 1) in vec3 a_normal;
layout (location = 2) in vec2 a_tex_coord;

out vec3 frag_pos;
out vec3 normal;
out vec2 tex_coord;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    frag_pos = vec3(model * vec4(a_pos, 1.0));
    normal = mat3(transpose(inverse(model))) * a_normal;
    tex_coord = a_tex_coord;
    gl_Position = projection * view * vec4(frag_pos, 1.0);
}
```

记得去更新两个 VAO 的顶点属性指针来匹配新的顶点数据，并加载箱子图像为一个纹理。每个顶点包含 8 个浮点数，灯只使用位置，但也要按新的步长读取。

```c++
    constexpr GLsizei stride{8 * static_cast<GLsizei>(sizeof(float))};
    constexpr auto normal_offset{3 * sizeof(float)};
    constexpr auto texture_offset{6 * sizeof(float)};

    // OpenGL: 选择记录顶点数据布局的 VAO。
    glBindVertexArray(cube_vao);
    // OpenGL: VAO 记录 attribute 格式；这里每个顶点由位置、法线、纹理坐标组成。
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, nullptr);
    // OpenGL: 启用对应索引，绘制时从缓冲中读取。
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride,
                          reinterpret_cast<const void*>(normal_offset));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride,
                          reinterpret_cast<const void*>(texture_offset));
    glEnableVertexAttribArray(2);

    glBindVertexArray(light_vao);
    // OpenGL: 灯光小立方体只需要位置 attribute，但可以复用同一个 VBO。
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, nullptr);
    glEnableVertexAttribArray(0);
```

在绘制箱子之前，我们希望将要用的纹理单元赋值到 `material.diffuse` 这个 uniform 采样器，并绑定箱子的纹理到这个纹理单元。示例启动时从 `assets/textures/lighting/` 加载四张图，后面三张留给镜面贴图和练习使用。

```c++
    const GLuint diffuse_map{create_texture("lighting/container2.png")};
    const GLuint specular_map{create_texture("lighting/container2_specular.png")};
    const GLuint color_map{create_texture("lighting/lighting_maps_specular_color.png")};
    const GLuint emission_map{create_texture("lighting/matrix.jpg")};
```

```c++
    // OpenGL: 指定接收采样器设置的程序。
    glUseProgram(object_program);
    // OpenGL/GLSL: sampler2D 保存纹理单元编号，0、1、2 分别用于漫反射、镜面和自发光。
    glUniform1i(glGetUniformLocation(object_program, "material.diffuse"), 0);
    glUniform1i(glGetUniformLocation(object_program, "material.specular"), 1);
    glUniform1i(glGetUniformLocation(object_program, "material.emission"), 2);
```

每帧绘制各个视口时，先激活纹理单元，再绑定纹理。接下来的两个 `glUniform1i` 调用分别告诉片段着色器是否使用漫反射贴图和镜面光贴图。第 1 页右侧只用漫反射贴图，镜面系数仍固定为 0.5。

```c++
            // OpenGL: 激活相应单元，再绑定这个视口使用的纹理。
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, diffuse_map);
            glActiveTexture(GL_TEXTURE1);
            glBindTexture(GL_TEXTURE_2D, parameters.colored ? color_map : specular_map);
            glActiveTexture(GL_TEXTURE2);
            glBindTexture(GL_TEXTURE_2D, emission_map);
            glUniform1i(glGetUniformLocation(object_program, "use_diffuse_map"),
                        parameters.diffuse_map);
            glUniform1i(glGetUniformLocation(object_program, "use_specular_map"),
                        parameters.specular_map);
```

> **本仓库示例**　按页选择使用常量还是采样值。这里是第 1 页两侧共用的片段着色器中的选择逻辑。左边用珊瑚色，右边保留上面取到的 `diffuse_sample`。

```glsl
    if (!use_diffuse_map) diffuse_sample = vec3(1.0, 0.5, 0.31);
    if (!use_specular_map) specular_sample = vec3(0.5);
```

> **进阶（提取 RGB）：** **本例对漫反射贴图采样一次，环境光和漫反射共用这份颜色。** 对 `sampler2D` 调用 `texture` 得到 `vec4`，用 `vec3(...)` 取前三个分量，用 `.rgb` 也可以。这样，即使箱子的某一面背向光源，环境光下仍然看得见木纹。镜面光用另一份采样值控制。

使用了漫反射贴图之后，细节再一次得到惊人的提升。原文的箱子看起来像这样：

![](../img/02/04/materials_diffuse_map.png)

你可以在[这里](https://learnopengl.com/code_viewer_gh.php?code=src/2.lighting/4.1.lighting_maps_diffuse_map/lighting_maps_diffuse.cpp)找到程序的全部代码。

> **本仓库示例**　直接启动，第 1 页左侧是常量材质，右侧使用漫反射贴图。仔细观察木板右上角的高光。

![本仓库实测，常量材质与漫反射贴图](../img/02/04/maps_diffuse.png)

## 镜面贴图

你可能会注意到，镜面高光看起来有些奇怪，因为我们的物体大部分都是木头，我们想让这个箱子的木头部分显得粗糙些。我们可以将物体的镜面光材质设置为 `vec3(0.0)` 来解决这个问题，但这也意味着箱子钢制的边框将不再能够显示镜面高光了，而我们希望钢制边框仍然有一些镜面高光。所以，我们想要让物体的某些部分以不同的强度显示镜面高光。这个问题看起来和漫反射贴图非常相似。

我们同样可以使用一个专门用于镜面高光的纹理贴图。这也就意味着我们需要生成一个黑白的（如果你想的话也可以是彩色的）纹理，来定义物体每部分的镜面光强度。下面是一个[镜面贴图](../img/02/04/container2_specular.png)（Specular Map）的例子。

> **本仓库示例**　对应的贴图是 `assets/textures/lighting/container2_specular.png`。

![](../img/02/04/container2_specular.png)

镜面高光的强度可以通过图像每个像素的亮度来获取。镜面贴图上的每个像素都可以由一个颜色向量来表示，比如说黑色代表颜色向量 `vec3(0.0)`，灰色代表颜色向量 `vec3(0.5)`。在片段着色器中，我们接下来会采样对应的颜色值并将它乘以光源的镜面强度。一个像素越「白」，乘积就会越大，物体的镜面光分量就会越亮。

由于箱子大部分都由木头组成，我们希望木板上的高光比钢边弱。在这张用于对照的镜面贴图中，整个木头部分设为黑色。实际木材也可能产生镜面反射，上漆后的木板尤其明显。箱子钢制边框的镜面光强度是有细微变化的，钢铁本身会比较容易受到镜面高光的影响，而裂缝则不会。

> **重要：** 从实际角度来说，木头其实也有镜面高光，尽管它的反光度很小（更多的光被散射），影响也比较小，但是为了教学目的，我们可以假设木头不会对镜面光有任何反应。

使用 Photoshop 或 GIMP 之类的工具，将漫反射纹理转换为镜面贴图还是比较容易的：剪切掉一些部分，将图像转换为黑白的，并调整亮度/对比度即可。

### 采样镜面贴图

镜面光贴图和其它的纹理非常类似，所以代码也和漫反射贴图的代码很类似。记得要保证正确地加载图像并生成一个纹理对象。由于我们要在同一次绘制中分别采样两张不同的二维纹理，我们需要为镜面贴图使用一个不同的纹理单元（见[纹理](../01_getting_started/06_textures.md)），所以我们在渲染之前先把它绑定到合适的纹理单元上（即上文渲染循环中的 `GL_TEXTURE1` 绑定）。

接下来更新片段着色器的材质属性，让它接受一个 `sampler2D` 作为镜面光分量。最后我们希望采样镜面贴图，来获取片段所对应的镜面光强度。第 2 页左侧仍然使用常量，右侧保留 `specular_sample` 的采样值。下面是完整的片段着色器，反转镜面颜色和自发光的分支用于后面的练习。

```glsl
#version 330 core
struct Material {
    sampler2D diffuse;
    sampler2D specular;
    sampler2D emission;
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
in vec2 tex_coord;
out vec4 frag_color;

uniform vec3 view_pos;
uniform Material material;
uniform Light light;
uniform bool use_diffuse_map;
uniform bool use_specular_map;
uniform bool invert_specular;
uniform bool use_emission;

void main()
{
    vec3 diffuse_sample = vec3(texture(material.diffuse, tex_coord));
    vec3 specular_sample = vec3(texture(material.specular, tex_coord));

    if (!use_diffuse_map) diffuse_sample = vec3(1.0, 0.5, 0.31);
    if (!use_specular_map) specular_sample = vec3(0.5);
    if (invert_specular) specular_sample = vec3(1.0) - specular_sample;

    vec3 ambient = light.ambient * diffuse_sample;

    vec3 norm = normalize(normal);
    vec3 light_dir = normalize(light.position - frag_pos);
    float diff = max(dot(norm, light_dir), 0.0);
    vec3 diffuse = light.diffuse * diff * diffuse_sample;

    vec3 view_dir = normalize(view_pos - frag_pos);
    vec3 reflect_dir = reflect(-light_dir, norm);
    float spec = diff > 0.0 ? pow(max(dot(view_dir, reflect_dir), 0.0), material.shininess) : 0.0;
    vec3 specular = light.specular * spec * specular_sample;

    vec3 emission = vec3(0.0);
    if (use_emission) {
        float wood = 1.0 - smoothstep(0.0, 0.1, specular_sample.r);
        emission = texture(material.emission, tex_coord).rgb * wood;
    }
    frag_color = vec4(ambient + diffuse + specular + emission, 1.0);
}
```

通过使用镜面贴图我们可以对物体设置大量的细节，比如物体的哪些部分需要有**闪闪发光**的属性，我们甚至可以设置它们对应的强度。镜面贴图能够在漫反射贴图之上给予我们更高一层的控制：

如果你现在运行程序的话，你可以清楚地看到箱子的材质现在和真实的钢制边框箱子非常类似了。

![](../img/02/04/materials_specular_map.png)

你可以在[这里](https://learnopengl.com/code_viewer_gh.php?code=src/2.lighting/4.2.lighting_maps_specular_map/lighting_maps_specular.cpp)找到程序的全部源码。

> **重要：** 如果你想另辟蹊径，你也可以在镜面贴图中使用真正的颜色，不仅设置每个片段的镜面光强度，还设置镜面高光的颜色。对于木头这类非金属，镜面高光的颜色通常主要由光源决定，所以这里使用灰度贴图。金属的镜面反射本身也可能带有颜色。

> **本仓库示例**　按一次空格到第 2 页。左边的木板和钢边共用镜面系数，右边的木板上看不到刚才的大片高光，钢边上仍然有高光。

![](../img/02/04/lighting_maps.png)

> **常见误解：** 没有镜面贴图就无法计算光照。
> **纠正：** 材质可以使用常量镜面系数。本例第 2 页左侧用 0.5，右侧用贴图。若希望彻底去掉高光，可以把镜面系数设为零。下一章的 [Model 加载器](../../apps/03_model_loading/03_model/main.cpp)在材质未声明镜面贴图时创建 1×1 黑色纹理，着色器仍可照常采样。若材质已指定文件而读取失败，加载器会报告路径并返回失败。

> **进阶（纹理单元的数量上限）：** **sampler uniform 保存的是纹理单元编号。** 本示例把 `material.diffuse` 设为 0、`material.specular` 设为 1、`material.emission` 设为 2。可用的纹理单元数量由实现决定：OpenGL 规范保证片段着色器至少可用的纹理图像单元数为 **16**（`GL_MAX_TEXTURE_IMAGE_UNITS`），所有阶段合计至少 48（`GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS`）；查询上限用 `glGetIntegerv`。超限时就要分批绘制或改用纹理数组/图集。

> **进阶（打包材质参数）：** **如果两种参数需要相同的纹理坐标、分辨率和过滤方式，就可以考虑共用一张贴图。** 比如用 RGB 保存漫反射颜色，用空闲的 alpha 通道保存镜面强度，采样一次就能取到两者。如果镜面颜色本身也需要三个通道，或者两张图需要不同的过滤方式，分开储存就更合适。

通过使用漫反射和镜面贴图，我们可以给相对简单的物体添加大量的细节。我们甚至可以使用**法线/凹凸贴图**（Normal/Bump Map）或者**反射贴图**（Reflection Map）给物体添加更多的细节，但这些将会留到之后的教程中。

### 练习

- 调整光源的环境光、漫反射和镜面光向量，看看它们如何影响箱子的视觉输出。

- 尝试在片段着色器中反转镜面贴图的颜色值，让木头显示镜面高光而钢制边缘不反光（由于钢制边缘中有一些裂缝，边缘仍会显示一些镜面高光，虽然强度会小很多）：[参考解答](https://learnopengl.com/code_viewer.php?code=lighting/lighting_maps-exercise2)。
- 使用漫反射贴图创建一个彩色而不是黑白的镜面贴图，看看结果看起来并不是那么真实了。如果你不会生成的话，可以使用这张[彩色的镜面贴图](../img/02/04/lighting_maps_specular_color.png)：[最终效果](../img/02/04/lighting_maps_exercise3.png)。
- 添加一个叫做**自发光贴图**（Emission Map）的东西，它是一个储存了每个片段的**发光值**（Emission Value）的贴图。发光值是一个物体**自发光**（Emit）时可能显现的颜色，这样的话物体就能够忽略光照条件进行发光（Glow）。游戏中某个物体在发光的时候，你通常看到的就是自发光贴图（比如[机器人的眼](../img/02/04/shaders_enemy.jpg)，或是[箱子上的灯带](../img/02/04/emissive.png)）。将[这个](../img/02/04/matrix.jpg)纹理（作者为 creativesam）作为自发光贴图添加到箱子上，产生这些字母都在发光的效果：[参考解答](https://learnopengl.com/code_viewer_gh.php?code=src/2.lighting/4.4.lighting_maps_exercise4/lighting_maps_exercise4.cpp)，[最终效果](../img/02/04/lighting_maps_exercise4.png)。

> **补充练习**　调整 `material.shininess`（2 → 256），观察边框高光斑的大小变化。自发光贴图只给表面自身增加颜色。要让它照亮附近物体或在周围产生光晕，还需要另外计算光照或使用泛光等效果。

> **本仓库示例**　做完练习后，用第 3–5 页核对。左侧始终使用原来的灰度镜面贴图。第 3 页右侧用 `1.0 - specular_sample` 反转强度，第 4 页右侧把彩色镜面贴图绑定到同一个单元 1。第 5 页右侧在光照结果上加上单元 2 的字母纹理。灰度镜面贴图中木板接近黑色，所以用它的红色分量生成遮罩，把字母限制在木板上。留意背光面的字母仍然可见。

![本仓库实测，反转镜面强度](../img/02/04/maps_invert.png)

![本仓库实测，彩色镜面贴图](../img/02/04/maps_color.png)

![本仓库实测，木板上的自发光字母](../img/02/04/maps_emission.png)

## 本仓库示例

示例目录：`apps/02_lighting/04_lighting_maps/`

构建（默认 MinGW GCC Debug，需 MSYS2 UCRT64 在 PATH 中）：

```powershell
conan install . -of build/mingw-gcc-debug -pr:h conan/profiles/mingw-gcc -pr:b conan/profiles/mingw-gcc -s build_type=Debug --build=missing
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug
```

运行：

```powershell
.\build\mingw-gcc-debug\apps\02_lighting\04_lighting_maps\02_lighting__04_lighting_maps.exe
```

按 **空格** 在漫反射贴图、镜面贴图、反转、彩色镜面和自发光五组对照之间循环，按 **Esc** 退出。

## 本章整体回顾

本节让材质从「常量」变成「贴图」：

- **材质采样**　漫反射贴图同时影响环境光和漫反射。镜面贴图可以用灰度控制强度，也可以提供彩色高光。第三个采样器读取自发光贴图，结果经过木板遮罩后加到光照结果上。
- **顶点布局**　本例用 8 个连续的 `float` 保存位置、法线和纹理坐标，属性位置依次为 0、1、2。下一章的 [Mesh](../../apps/03_model_loading/02_mesh/main.cpp) 沿用这三个属性，用 `sizeof` 和 `offsetof` 取得顶点结构体的实际步长和成员偏移。
- **整体（材质管线全景）**　图像由 stb_image 解码，上传到纹理对象，按用途绑定到单元 0、1、2。着色器用插值后的纹理坐标采样，组合光照分量，最后加上自发光。

下一节：[投光物](05_light_casters.md)
