# 立方体贴图

| 项目 | 信息 |
| --- | --- |
| 原文 | [Cubemaps](https://learnopengl.com/Advanced-OpenGL/Cubemaps) |
| 作者 | Joey de Vries |
| 翻译 | Krasjet |
| 校对 | 暂未校对 |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/04%20Advanced%20OpenGL/06%20Cubemaps/) |
| 本仓库示例 | [`apps/04_advanced_opengl/06_cubemaps/main.cpp`](../../apps/04_advanced_opengl/06_cubemaps/main.cpp) |

我们已经使用 2D 纹理很长时间了，但除此之外仍有更多的纹理类型等着我们探索。在本节中，我们将讨论**立方体贴图**（Cube Map）。

简单来说，立方体贴图就是一个包含了 6 幅 2D 图像的纹理，每幅图像组成了立方体的一个面。你可能会奇怪，这样一个立方体有什么用途呢？为什么要把 6 幅图像合并到一张纹理中，而不直接使用 6 个单独的纹理呢？立方体贴图有一个非常有用的特性，它可以通过一个方向向量来进行索引/采样。假设我们有一个 1x1x1 的单位立方体，方向向量的原点位于它的中心。我们用图中橘黄色的方向向量从立方体贴图上采样一个纹理值。

![上游教学图：cubemaps_sampling.png](../img/04/06/cubemaps_sampling.png)

> **重要：** 方向向量的大小并不重要。只要提供了非零方向，OpenGL 就能确定相应的面和面内位置，根据过滤方式返回采样值。

如果我们假设将这样的立方体贴图应用到一个立方体上，采样立方体贴图所使用的方向向量将和立方体（插值的）顶点位置非常相像。这样子，只要立方体的中心位于原点，我们就能使用立方体的实际位置向量来对立方体贴图进行采样了。接下来，我们可以将立方体每个顶点的位置当作它的纹理坐标。最终得到的结果就是可以访问立方体贴图上正确**面**(Face)纹理的一个纹理坐标。

OpenGL 定义面选择与采样规则，驱动执行；stb_image 负责读取图片，应用负责六面顺序、朝向和尺寸，GLFW 不负责解释图片内容。

> **补充（方向采样）**　**立方体贴图把六幅正方形图像组成按方向采样的环境；采样输入是方向，不是某一面的二维 UV。** 方向的主分量决定选择哪个面，再投影到该面。非零方向乘一个正比例因子不会改变采样位置，零向量不提供有效方向。

```mermaid
flowchart LR
    A[六面图像及方向约定] --> B[CUBE_MAP 存储]
    C[天空盒位置方向] --> E[samplerCube]
    D[入射方向与法线] --> F[reflect / refract]
    F --> E
    B --> E
    E --> G[环境颜色]
```

## 创建立方体贴图

立方体贴图是和其它纹理一样的，所以如果想创建一个立方体贴图的话，我们需要取得一个纹理名称，并将其绑定到纹理目标上，之后再做其它的纹理操作。这次要绑定到`GL_TEXTURE_CUBE_MAP`。

```cpp
    GLuint cubemap{0U};
    // OpenGL: 创建供六面图像共享的纹理名称。
    glGenTextures(1, &cubemap);
    resources.textures.push_back(cubemap);
    glBindTexture(GL_TEXTURE_CUBE_MAP, cubemap);
```

因为立方体贴图包含有 6 幅图像，每个面一个，我们需要调用`glTexImage2D`函数6次，参数和之前教程中很类似。但这一次我们将纹理目标(**target**)参数设置为立方体贴图的一个特定的面，告诉OpenGL我们在对立方体贴图的哪一个面创建纹理。这就意味着我们需要对立方体贴图的每一个面都调用一次`glTexImage2D`。

由于我们有6个面，OpenGL给我们提供了6个特殊的纹理目标，专门对应立方体贴图的一个面。

| 面目标 | 轴向 | 本例文件 |
| --- | --- | --- |
| `GL_TEXTURE_CUBE_MAP_POSITIVE_X` | +X | right.jpg |
| `GL_TEXTURE_CUBE_MAP_NEGATIVE_X` | -X | left.jpg |
| `GL_TEXTURE_CUBE_MAP_POSITIVE_Y` | +Y | top.jpg |
| `GL_TEXTURE_CUBE_MAP_NEGATIVE_Y` | -Y | bottom.jpg |
| `GL_TEXTURE_CUBE_MAP_POSITIVE_Z` | +Z | front.jpg |
| `GL_TEXTURE_CUBE_MAP_NEGATIVE_Z` | -Z | back.jpg |

底本早期表格把 +Z/-Z 称为后/前，而资源列表又使用 front/back；本篇保留可验证的轴向和实际资源对应，避免让“前”混同相机朝向。六面必须是相同大小的正方形，并在同一级别采用相同的内部格式；若 min filter 需要 mipmap，还必须提供相应级别。本例只用 `GL_LINEAR`，不要求 mipmap。

这六个枚举值连续递增。所以如果我们有一个纹理路径的数组或者 vector，就可以从 `GL_TEXTURE_CUBE_MAP_POSITIVE_X` 开始，每次把面编号加到这个枚举值上。下面是 `06_cubemaps/main.cpp` 的 `load_cubemap` 中循环上传的部分。

```cpp
    int side{0};
    for (std::size_t face{0U}; face < names.size(); ++face) {
        const auto path{asset_path("textures/skybox") / names[face]};
        int width{0};
        int height{0};
        int channels{0};
        const std::unique_ptr<unsigned char, stbi_image_deleter> pixels{
            stbi_load(path.string().c_str(), &width, &height, &channels, STBI_rgb_alpha)};
        if (!pixels || width != height || (face != 0U && width != side)) {
            std::cerr << "Invalid cubemap face: " << path << '\n';
            return 0U;
        }
        side = width;
        // OpenGL: 分别上传六面 level 0 图像，面目标决定轴向而非绑定六个纹理。
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + static_cast<GLenum>(face), 0, GL_RGBA8, width,
                     height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.get());
    }
```

因为立方体贴图和其它纹理没什么不同，我们也需要设定它的环绕和过滤方式。

```cpp
    // OpenGL: 立方体纹理采用不需要 mipmap 的线性过滤与边缘延拓。
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
```

不要被 `GL_TEXTURE_WRAP_R` 吓到，它仅仅是为纹理的第三个坐标分量设置环绕方式。我们把三个方向的环绕方式都设为 `GL_CLAMP_TO_EDGE`。在没有启用跨面过滤时，延拓边缘可以避免过滤时混入同一面另一端的颜色，不能修复六张图片朝向不一致的问题。

在绘制使用立方体贴图的物体之前，我们要先激活对应的纹理单元，并绑定立方体贴图，这和普通的2D纹理没什么区别。

```cpp
        // OpenGL: 选择纹理单元；sampler uniform 中填写相应的零起始索引。
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_CUBE_MAP, cubemap);
```

在片段着色器中，我们使用了一个不同类型的采样器 `samplerCube`。我们仍然使用 `texture` 函数来采样，但这次使用一个 `vec3` 的方向向量而不是 `vec2`。本例的天空盒片段着色器会像是这样。

```glsl
#version 330 core
in vec3 direction;
out vec4 frag_color;
uniform samplerCube environment_map;
void main()
{
    frag_color = texture(environment_map, direction);
}
```

看起来很棒，但为什么要用它呢？恰巧有一些很有意思的技术，使用立方体贴图来实现的话会简单多了。其中一个技术就是创建一个**天空盒**（Skybox）。

## 天空盒

天空盒是一个包围场景的大立方体，它包含周围环境的 6 幅图像，让玩家以为自己处在一个比实际大得多的环境当中。游戏中使用天空盒的例子有群山、白云或星空。下面这张截图中展示的是《上古卷轴 3》的星空。

![上游教学图：cubemaps_morrowind.jpg](../img/04/06/cubemaps_morrowind.jpg)

你可能已经猜到了，立方体贴图能很好地满足天空盒的需求。我们有一个 6 面的立方体，每个面都需要一幅图像。在上面的图片中，几张夜空的图片就让玩家产生了位于广袤宇宙中的错觉。

你可以在网上找到很多像这样的天空盒资源。比如说这个[网站](http://www.custommapmakers.org/skyboxes.php)就提供了很多天空盒。天空盒图像通常有以下的形式。

![上游教学图：cubemaps_skybox.png](../img/04/06/cubemaps_skybox.png)

如果你将这六个面折成一个立方体，你就会得到一个完全贴图的立方体，模拟一个巨大的场景。一些资源可能会提供这样格式的天空盒，你必须手动提取六个面的图像，但在大部分情况下它们都是6张单独的纹理图像。

之后我们将在场景中使用这个天空盒。你可以下载[原资源压缩包](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/data/skybox.rar)。

### 加载天空盒

因为天空盒本身就是使用一个立方体贴图来绘制的，加载天空盒和之前加载立方体贴图时并没有什么不同。为了加载天空盒，我们将使用下面的函数。原例把六个路径放进一个 vector 传给函数，本例把同样的顺序写在函数开头的固定长度数组里。程序从 `assets/textures/skybox/` 逐张解码，先检查尺寸，上传后释放相应的像素数据。

```cpp
/** @brief 顺序是 +X/-X/+Y/-Y/+Z/-Z；六面必须同尺寸、正方形。 */
GLuint load_cubemap(gpu_resources& resources) {
    constexpr std::array<const char*, 6> names{"right.jpg",  "left.jpg",  "top.jpg",
                                               "bottom.jpg", "front.jpg", "back.jpg"};
    GLuint cubemap{0U};
    // OpenGL: 创建供六面图像共享的纹理名称。
    glGenTextures(1, &cubemap);
    resources.textures.push_back(cubemap);
    glBindTexture(GL_TEXTURE_CUBE_MAP, cubemap);
    int side{0};
    for (std::size_t face{0U}; face < names.size(); ++face) {
        const auto path{asset_path("textures/skybox") / names[face]};
        int width{0};
        int height{0};
        int channels{0};
        const std::unique_ptr<unsigned char, stbi_image_deleter> pixels{
            stbi_load(path.string().c_str(), &width, &height, &channels, STBI_rgb_alpha)};
        if (!pixels || width != height || (face != 0U && width != side)) {
            std::cerr << "Invalid cubemap face: " << path << '\n';
            return 0U;
        }
        side = width;
        // OpenGL: 分别上传六面 level 0 图像，面目标决定轴向而非绑定六个纹理。
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + static_cast<GLenum>(face), 0, GL_RGBA8, width,
                     height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.get());
    }
    // OpenGL: 立方体纹理采用不需要 mipmap 的线性过滤与边缘延拓。
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    return cubemap;
}
```

函数本身应该很熟悉了。它基本就是上一部分中立方体贴图的代码，只不过合并到了一个便于管理的函数中。

调用之前，先对照上表检查 `names` 中六张照片的次序。现在我们就将这个天空盒加载为一个立方体贴图了，纹理名称保存在 `cubemap` 中。我们可以用它替换已经用了很长时间的纯色背景。

```cpp
    const GLuint cubemap{load_cubemap(resources)};
```

所有面统一请求 RGBA，避免三通道行对齐与图片通道差异造成误解。天空盒照片通常不应套用普通 2D 纹理的全局垂直翻转设置；若素材方向不同，应根据六面的坐标约定修正。

### 显示天空盒

由于天空盒是绘制在一个立方体上的，和其它物体一样，我们需要准备 VAO、VBO 以及一组[顶点数据](https://learnopengl.com/code_viewer.php?code=advanced/cubemaps_skybox_data)。本例的箱子已有同样的立方体位置数据，所以复用它的 VAO。画完导入模型后，还要记得重新绑定这个 VAO。

用于贴图3D立方体的立方体贴图可以使用立方体的位置作为纹理坐标来采样。当立方体处于原点(0, 0, 0)时，它的每一个位置向量都是从原点出发的方向向量。这个方向向量正是获取立方体上特定位置的纹理值所需要的。正是因为这个，我们只需要提供位置向量而不用纹理坐标了。

要渲染天空盒的话，我们需要一组新的着色器，它们都不是很复杂。因为我们只有一个顶点属性，顶点着色器非常简单。先看 `sky_last` 为假的路径。

```glsl
#version 330 core
layout (location = 0) in vec3 a_pos;
out vec3 direction;
uniform mat4 view;
uniform mat4 projection;
uniform bool keep_translation;
uniform bool sky_last;
void main()
{
    direction = a_pos;
    mat4 sky_view = keep_translation ? view : mat4(mat3(view));
    vec4 position = projection * sky_view * vec4(a_pos * 32.0, 1.0);
    gl_Position = sky_last ? position.xyww : position;
}
```

片段着色器非常直观。我们将顶点属性的位置向量作为纹理的方向向量，并使用它从立方体贴图中采样纹理值。

有了立方体贴图纹理，渲染天空盒现在就非常简单了。将 `environment_map` 设为 0，并把立方体贴图绑定到纹理单元 0。首先渲染天空盒，禁用深度写入。画完以后恢复深度写入，再绘制场景里的其它物体，这样它们就会覆盖背景。

如果你运行一下，就会发现一个问题。我们希望天空盒是以玩家为中心的，这样不论玩家移动了多远，天空盒都不会变近，让玩家产生周围环境非常大的印象。然而，当前的观察矩阵包含了旋转和平移，所以当玩家移动的时候，立方体贴图也会移动！我们希望移除观察矩阵中的位移部分，让移动不会影响天空盒的位置向量。

你可能还记得在[基础光照](../02_lighting/02_basic_lighting.md)小节中，我们通过取 4×4 矩阵左上角的 3×3 矩阵来移除变换矩阵的位移部分。我们可以将观察矩阵转换为 3×3 矩阵（移除位移），再将其转换回 4×4 矩阵，来达到类似的效果。

这将移除任何的位移，但保留旋转变换，让玩家仍然能够环顾场景。

> **本仓库示例**　第 1 页左侧把天空盒当作边长 32 的普通立方体，右侧使用 `mat4(mat3(view))`。保持鼠标不动，按 A 或 D 横移。注意远处的山峰，右边的山峰应该留在原处。再转动鼠标，两边的视线都会改变。

有了天空盒，最终的效果就是一个看起来巨大的场景了。如果你在箱子周围转一转，你就能立刻感受到距离感，极大地提升了场景的真实度。最终的结果看起来是这样的。

![上游教学图：cubemaps_skybox_result.png](../img/04/06/cubemaps_skybox_result.png)

![本仓库第 1 页实测，保留与去除观察矩阵的平移](../img/04/06/06_cubemaps.png)

试一试不同的天空盒，看看它们是怎样对场景的观感产生巨大影响的。

### 优化

目前我们是首先渲染天空盒，之后再渲染场景中的其它物体。这样能够工作，但如果最终只有一小部分天空盒可见，很多片段着色器的工作就白费了。

所以，我们试着最后渲染天空盒。这样，深度缓冲中就已经有了场景中其它物体的深度值。若实现能进行提前深度测试，就有机会跳过那些被挡住的天空盒片段。问题是，天空盒本身只是一个跟随摄像机移动的立方体。如果直接使用它的深度，它很可能会画到其它物体的前面。关闭深度测试也不能解决问题，天空盒反而会覆盖刚刚画好的场景。

> **译注（天空盒的距离）**　以摄像机为中心、边长为 1 的立方体为例，面中心距摄像机 0.5，角点却距摄像机 $\sqrt{3}/2$。各点到摄像机的距离并不相同。即使把立方体放大，也不能保证它总在场景的最远处。下面我们直接指定它的深度。

在[坐标系统](../01_getting_started/08_coordinate_systems.md)小节中我们说过，裁剪之后要进行**透视除法**，将裁剪坐标的 `xyz` 分量除以 `w`。从[深度测试](01_depth_testing.md)小节中我们知道，相除之后的 z 是标准化设备坐标的 z，还要经过深度范围映射才得到窗口深度。

我们需要让天空盒具有最大的窗口深度值 1.0，只要它前面有一个更近的物体，深度测试就会失败。本例顶点着色器把输出改为 `position.xyww`，这样透视除法后 $z/w=1$，天空盒就落在默认深度范围的最远端。

第 2 页左边先画天空盒，右边最后画。右边还要把 `GL_LESS` 改为 `GL_LEQUAL`，因为清除后的深度值默认是 1，天空盒恰好也在 1。严格小于会连空白处也通不过。下面是两边共用的绘制函数。

```cpp
            const bool sky_last{page_index >= 2U || (page_index == 1U && side == 1)};
            const auto draw_sky = [&]() {
                glBindVertexArray(vao);
                // OpenGL: 最后画的天空盒深度为 1，需要允许与清除值相等。
                glDepthFunc(sky_last ? GL_LEQUAL : GL_LESS);
                // OpenGL: 保留场景深度，先画天空盒时也不遮挡后续几何。
                glDepthMask(GL_FALSE);
                // OpenGL: 选择天空盒程序后再更新它的 uniform。
                glUseProgram(sky_program);
                // OpenGL: GLM 按列存储矩阵，GL_FALSE 表示不转置。
                glUniformMatrix4fv(sky_view, 1, GL_FALSE, glm::value_ptr(view));
                glUniformMatrix4fv(sky_projection, 1, GL_FALSE, glm::value_ptr(projection));
                // OpenGL: sampler 接收纹理单元编号，布尔 uniform 也用整数设置。
                glUniform1i(sky_environment, 0);
                glUniform1i(translation_uniform,
                            page_index == 0U && side == 0 ? GL_TRUE : GL_FALSE);
                glUniform1i(last_uniform, sky_last ? GL_TRUE : GL_FALSE);
                // OpenGL: 立方体的 12 个三角形共用位置数据。
                glDrawArrays(GL_TRIANGLES, 0, 36);
                glDepthMask(GL_TRUE);
                glDepthFunc(GL_LESS);
            };
            if (!sky_last) {
                draw_sky();
            }
```

最后画时，程序在绘制物体之后调用同一个函数。

```cpp
            if (sky_last) {
                draw_sky();
            }
```

天空盒画完后恢复深度比较函数和写掩码。提前深度测试能节省多少片段工作取决于实现和遮挡范围。你可以在[这里](https://learnopengl.com/code_viewer_gh.php?code=src/4.advanced_opengl/6.1.cubemaps_skybox/cubemaps_skybox.cpp)找到优化后的源代码。

![本仓库第 2 页实测，两种绘制顺序保留相同背景和遮挡](../img/04/06/sky_order.png)

## 环境映射

我们现在将整个环境映射到了一个纹理对象上了，能利用这个信息的不仅仅只有天空盒。通过使用环境的立方体贴图，我们可以给物体反射和折射的属性。这样使用环境立方体贴图的技术叫做**环境映射**（Environment Mapping），其中最流行的两个是**反射**（Reflection）和**折射**（Refraction）。

> **补充（视差）**　静态立方体贴图记录的是从一个位置看到的环境。物体离这个位置越远，附近景物在反射中的位置就越容易出现偏差。

### 反射

当物体（或物体的一部分）**反射**它周围的环境时，观察者从不同的角度看过去，会看到环境中不同位置的颜色。镜子就是一个很好的例子。

反射的原理并不难。下面这张图展示了我们如何计算反射向量，并如何使用这个向量来从立方体贴图中采样。

![上游教学图：cubemaps_reflection_theory.png](../img/04/06/cubemaps_reflection_theory.png)

反射需要入射方向和表面法线，且必须处在同一空间。世界空间中，$I=normalize(P-C)$ 从相机指向表面，$N$ 为单位外法线；`reflect(I,N)` 给出 $R=I-2(N\cdot I)N$。方向若写反，会采到不对应的环境。

因为我们已经在场景中配置好天空盒了，创建反射效果并不会很难。我们将会改变箱子的片段着色器，让箱子有反射性。本例第 3、4 页左侧的 `plain_box` 和 `refract_mode` 均为假。

```glsl
#version 330 core
in vec3 world_pos;
in vec3 local_pos;
in vec3 world_normal;
uniform bool imported_model;
out vec4 frag_color;
uniform samplerCube environment_map;
uniform vec3 camera_pos;
uniform mat4 model;
uniform bool refract_mode;
uniform bool plain_box;
void main()
{
    if (plain_box) {
        frag_color = vec4(0.85, 0.45, 0.16, 1.0) * vec4(0.65 + local_pos.y * 0.4, 0.8, 1.0, 1.0);
        return;
    }
    vec3 axis = abs(local_pos);
    vec3 normal = axis.x > axis.y && axis.x > axis.z ? vec3(sign(local_pos.x), 0.0, 0.0) :
                  axis.y > axis.z ? vec3(0.0, sign(local_pos.y), 0.0) : vec3(0.0, 0.0, sign(local_pos.z));
    normal = normalize(mat3(transpose(inverse(model))) * normal);
    if (imported_model) normal = normalize(world_normal);
    vec3 incident = normalize(world_pos - camera_pos);
    vec3 direction = refract_mode ? refract(incident, normal, 1.0 / 1.52) : reflect(incident, normal);
    frag_color = texture(environment_map, direction);
}
```

我们先计算了从摄像机指向片段的入射方向 `incident`，并使用它来计算反射向量。之后我们就用这个方向从天空盒立方体贴图中采样。注意，我们现在又有了插值的法线和位置变量，所以我们需要更新一下顶点着色器。

```glsl
#version 330 core
layout (location = 0) in vec3 a_pos;
layout (location = 1) in vec3 a_normal;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
out vec3 world_pos;
out vec3 local_pos;
out vec3 world_normal;
void main()
{
    world_pos = vec3(model * vec4(a_pos, 1.0));
    local_pos = a_pos;
    world_normal = mat3(transpose(inverse(model))) * a_normal;
    gl_Position = projection * view * vec4(world_pos, 1.0);
}
```

顶点程序输出世界位置。模型法线使用模型矩阵左上角 3×3 部分的逆转置矩阵变换。发生非均匀缩放时，直接用模型矩阵的线性部分变换法线，可能让它不再垂直于表面。普通立方体模式可由各面坐标构造轴向法线，导入模型模式则必须读模型的真实法线属性，不能继续猜测面轴。

因为我们使用了法线，还需要更新[顶点数据](https://learnopengl.com/code_viewer.php?code=lighting/basic_lighting_vertex_data)和属性指针。导入模型用位置 1 传递法线。还要记得设置 `camera_pos` 这个 uniform。渲染箱子之前，先按前面的步骤绑定立方体贴图，再设置物体程序和各个参数。

```cpp
            glBindVertexArray(vao);
            glUseProgram(program);

            glUniformMatrix4fv(model_uniform, 1, GL_FALSE, glm::value_ptr(model));
            glUniformMatrix4fv(view_uniform, 1, GL_FALSE, glm::value_ptr(view));
            glUniformMatrix4fv(projection_uniform, 1, GL_FALSE, glm::value_ptr(projection));
            // OpenGL: 上传三分量世界空间向量。
            glUniform3fv(camera_uniform, 1, glm::value_ptr(camera_position));

            glUniform1i(environment_uniform, 0);
            glUniform1i(plain_uniform, page_index < 2U ? GL_TRUE : GL_FALSE);
            glUniform1i(refract_uniform, side == 1 ? GL_TRUE : GL_FALSE);
            const bool use_model{page_index == 3U};
            glUniform1i(imported_uniform, use_model ? GL_TRUE : GL_FALSE);
            if (use_model) {
                draw_model(imported);
            } else {
                glDrawArrays(GL_TRIANGLES, 0, 36);
            }
```

编译并运行代码，你将会得到一个像是镜子一样的箱子。周围的天空盒被反射在箱子上。

![上游教学图：cubemaps_reflection.png](../img/04/06/cubemaps_reflection.png)

你可以在[这里](https://learnopengl.com/code_viewer_gh.php?code=src/4.advanced_opengl/6.2.cubemaps_environment_mapping/cubemaps_environment_mapping.cpp)找到完整的源代码。

当反射应用到一整个物体上（像是箱子）时，这个物体看起来就像是钢或者铬这样的高反射性材质。如果我们加载[模型加载](../03_model_loading/03_model.md)小节中原图所用的背包模型，就会得到一种整个背包都是用铬做成的效果。

![上游教学图：cubemaps_reflection_backpack.png](../img/04/06/cubemaps_reflection_backpack.png)

> **本仓库示例**　第 3 页左侧是立方体反射，第 4 页左侧从第三章的场景 OBJ 递归导入多个网格，再用同一环境程序绘制。底本的背包图展示复杂法线下的效果，本例用仓库自带模型；模型导入、节点变换、法线矩阵、索引绘制和环境采样步骤保留。

这看起来非常棒，但在现实中大部分的模型都不具有完全反射性。我们可以引入**反射贴图**(Reflection Map)，来给模型更多的细节。与漫反射和镜面光贴图一样，反射贴图也是可以采样的纹理图像，它决定这个片段的反射性。通过使用反射贴图，我们可以知道模型的哪些部分该以什么强度显示反射。在本节的练习中，将由你来为我们之前创建的模型加载器中引入反射贴图，显著提升模型的细节。

### 折射

环境映射的另一种形式是**折射**，它和反射很相似。当光线从一种介质斜着进入另一种折射率不同的介质时，传播方向会发生变化。将你的半只胳膊伸进水里，看看它在水面处仿佛弯折的样子，这就是折射的效果。

折射是通过[斯涅尔定律](https://en.wikipedia.org/wiki/Snell%27s_law)（Snell’s Law）描述的。光线与法线的夹角满足 $n_1\sin\theta_1=n_2\sin\theta_2$。使用环境贴图的话看起来像是这样。

![上游教学图：cubemaps_refraction_theory.png](../img/04/06/cubemaps_refraction_theory.png)

同样，我们有一个观察向量$\color{gray}{\bar{I}}$，一个法向量$\color{red}{\bar{N}}$，而这次是折射向量$\color{green}{\bar{R}}$。可以看到，观察向量的方向轻微弯曲了。弯折后的向量$\color{green}{\bar{R}}$将会用来从立方体贴图中采样。

折射可以使用 GLSL 内建的 `refract(I, N, eta)` 函数来实现，它需要单位入射方向、单位法线和两种介质的**折射率**（Refractive Index）之比 $n_1/n_2$。

折射率决定了材质中光线弯曲的程度，每个材质都有自己的折射率。一些最常见的折射率可以在下表中找到。这些是近似值，还会随材料和波长变化。

| 材质 | 折射率 |
| --- | --- |
| 空气 | 1.00 |
| 水  | 1.33 |
| 冰  | 1.309 |
| 玻璃 | 1.52 |
| 钻石 | 2.42 |

我们使用这些折射率来计算光传播的两种材质间的比值。假设箱子是玻璃制的，沿观察方向从**空气**进入**玻璃**，这个比值就是 $1.00/1.52\approx 0.658$。

我们已经绑定了立方体贴图，提供了顶点数据和法线，并设置了摄像机位置的 uniform。唯一要修改的就是片段着色器。第 3、4 页右侧使用同一段片段程序，只把 `refract_mode` 设为真。

```glsl
    vec3 incident = normalize(world_pos - camera_pos);
    vec3 direction = refract_mode ? refract(incident, normal, 1.0 / 1.52) : reflect(incident, normal);
    frag_color = texture(environment_map, direction);
```

通过改变折射率，你可以创建完全不同的视觉效果。编译程序并运行，但结果并不是很有趣，因为我们只使用了一个简单的箱子，它不太能显示折射的效果，现在看起来只是有点像一个放大镜。对背包使用相同的着色器却能够展现出我们期待的效果：一个类玻璃的物体。

![上游教学图：cubemaps_refraction_backpack.png](../img/04/06/cubemaps_refraction_backpack.png)

![本仓库第 3 页实测，箱子的反射和折射](../img/04/06/cube_glass.png)

![本仓库第 4 页实测，导入模型的反射和折射](../img/04/06/model_glass.png)

第 4 页可以盯住 `stage.obj` 的地面。左右两块地面的轮廓相同，左侧反射出明亮的天空，右侧按折射方向采到较暗的环境。两边共用同一批三角形。导入时，`upload_node` 用累积节点变换处理位置，用其线性部分的逆转置处理法线。绘制时，顶点着色器再处理整个模型的旋转。这样，片段着色器就能在世界空间中用同一条入射方向和同一个法线分别计算反射与折射。

你可以想象出有了光照、反射、折射和顶点移动的正确组合，你可以创建出非常漂亮的水。如果要想获得物理上更准确的结果，还要考虑光线离开物体时的第二次折射。现在我们使用的只是单面折射（Single-side Refraction）。

它没有追踪从玻璃另一侧出射的第二次折射，也没有厚度、吸收和物体内部光路，所以只是环境折射近似。全内反射时 GLSL 的 `refract` 返回零向量，实际材质需检测并选择反射等回退，而不是把零方向当可靠的贴图坐标。本演示固定空气到较高折射率的比值。

### 动态环境贴图

现在我们使用的都是静态图像的组合来作为天空盒，看起来很不错，但它没有在场景中包括可移动的物体。之前只画一个箱子时，我们很难注意到这一点。如果我们有一个镜子一样的物体，周围还有多个物体，镜子中可见的只有天空盒，看起来就像它是场景中唯一一个物体一样。

通过使用帧缓冲，我们能够从物体的位置把场景渲染到立方体贴图的六个面上。之后我们就可以使用这个动态生成的立方体贴图来创建包含其它物体的反射和折射表面了。这就叫做**动态环境映射**（Dynamic Environment Mapping）。

> **补充（捕获环境）**　动态环境做法是在反射物体位置放置六个朝向 ±X/±Y/±Z 的 90° 相机，逐面把场景渲染到立方体贴图，再在最终视角采样更新后的环境。捕获时通常排除反射物体自身，确保六面使用一致朝向、投影和曝光。

虽然它看起来很棒，但它有一个很大的缺点：每完整更新一次环境贴图，就需要从物体的位置向六个方向渲染场景，这对程序来说是非常大的性能开销。现代的程序通常会尽可能使用天空盒，并在可能的时候使用预先生成的立方体贴图，只要它们能产生一点动态环境贴图的效果。虽然动态环境贴图是一个很棒的技术，但是要想在不降低性能的情况下让它工作还是需要非常多的技巧的。

按这种逐面绘制的方法，一个反射探针每帧完整更新会多画六遍场景，加上最终视角就是七遍；多个探针、阴影和反射物体之间的递归还会继续增加开销。可以降低分辨率、分帧更新或只在必要时刷新。本例使用静态照片，动态捕获只讲解原理。

### 练习

尝试在我们之前在[模型加载](../03_model_loading/01_assimp.md)小节中创建的模型加载器中引入反射贴图。你可以在这里找到[带反射贴图的纳米装资源](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/data/nanosuit_reflection.zip)。仍有几点要注意。

- 这份练习资源把反射贴图存放在材质的环境光贴图字段中。加载材质的时候，使用 `aiTextureType_AMBIENT` 读取它。
- 作者直接使用镜面光纹理图像来创建反射贴图，所以反射贴图在模型的某些地方不能准确地映射。
- 如果模型加载器本身在着色器中已经占用了前三个纹理单元，你需要将天空盒绑定到第 4 个纹理单元（索引 3）上，因为我们要从同一个着色器中对天空盒采样。

如果你都做对了，它看起来应该和这张[反射贴图示意](../img/04/06/cubemaps_reflection_map.png)差不多。可对照[环境映射基础示例](https://learnopengl.com/code_viewer_gh.php?code=src/4.advanced_opengl/6.3.cubemaps_environment_mapping/cubemaps_environment_mapping.cpp)

> **补充（反射遮罩）**　使用贴图的值混合普通光照结果与环境反射。白色趋向环境反射，黑色保留原有表面，中间值插值。导入 OBJ 时，注意区分 MTL 的环境光贴图字段 `map_Ka` 和漫反射贴图字段 `map_Kd`。本仓库第 3、4 页展示反射和折射，按材质遮罩混合留给这道练习。

> **常见误解：** 立方体贴图保存的是一组方向颜色，不是场景几何；反射方向正确不等于近处反射的空间位置和视差也正确。

> **进阶（接缝与过滤）：** **环绕方式与跨面过滤解决不同问题。** `GL_CLAMP_TO_EDGE` 避免面内越界重复；OpenGL 3.3 的 `GL_TEXTURE_CUBE_MAP_SEAMLESS` 可让合适的线性过滤跨越相邻面，但它不能修复素材之间不连续的亮度或旋转。制作资源时先保证六面的内容连续，再选择过滤策略；环境反射的粗糙度还需要预过滤等额外处理。

## 上游源码与附加资源

- [网站](http://www.custommapmakers.org/skyboxes.php)
- [上游源码或资源对照](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/data/skybox.rar)
- [上游源码或资源对照](https://learnopengl.com/code_viewer.php?code=advanced/cubemaps_skybox_data)
- [上游源码或资源对照](https://learnopengl.com/code_viewer_gh.php?code=src/4.advanced_opengl/6.1.cubemaps_skybox/cubemaps_skybox.cpp)
- [顶点数据](https://learnopengl.com/code_viewer.php?code=lighting/basic_lighting_vertex_data)
- [上游源码或资源对照](https://learnopengl.com/code_viewer_gh.php?code=src/4.advanced_opengl/6.2.cubemaps_environment_mapping/cubemaps_environment_mapping.cpp)
- [斯涅尔定律](https://en.wikipedia.org/wiki/Snell%27s_law)
- [上游源码或资源对照](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/data/nanosuit_reflection.zip)

## 本仓库示例

源码：[`main.cpp`](../../apps/04_advanced_opengl/06_cubemaps/main.cpp)，目标：`04_advanced_opengl__06_cubemaps`。正文标为源码的 C++/GLSL 均直接摘取此文件；标为概念说明的独立片段用于说明规范或未启用的更高版本功能。

```powershell
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug --target 04_advanced_opengl__06_cubemaps
.\build\mingw-gcc-debug\apps\04_advanced_opengl\06_cubemaps\04_advanced_opengl__06_cubemaps.exe
```

依赖准备、多配置生成器与其他工具链见[构建指南](../build.md)。直接启动，按 **空格** 翻页，按 **Esc** 退出。两个视口共用相机，WASD 移动、鼠标转向、滚轮缩放，按 **R** 复位。

| 页 | 左侧 | 右侧 |
| --- | --- | --- |
| 1 | 观察矩阵保留平移 | 去除平移 |
| 2 | 先画天空盒 | 最后画天空盒 |
| 3 | 箱子反射 | 箱子折射 |
| 4 | 模型反射 | 模型折射 |

## 本章整体回顾

立方体贴图以方向选择六面之一。天空盒去除视图平移以模拟远景，环境映射用同一空间中的入射方向和法线计算反射或折射；动态环境需要从物体位置重新捕获六面。

图片出处见[资源记录](../img/04/README.md)，对应关系与验证边界见[覆盖清单](coverage.md)。

技术核校：[英文原文](https://learnopengl.com/Advanced-OpenGL/Cubemaps)、[OpenGL 3.3 Core 规范](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)、[GLSL 3.30 规范](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)。[纹理与立方体贴图参考](https://registry.khronos.org/OpenGL-Refpages/gl3/html/glTexImage2D.xhtml)。

下一节：[高级数据](07_advanced_data.md)。
