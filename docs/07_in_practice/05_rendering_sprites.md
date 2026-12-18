# 渲染精灵

| 项目 | 信息 |
| --- | --- |
| 原文 | [Rendering Sprites](https://learnopengl.com/In-Practice/2D-Game/Rendering-Sprites) |
| 作者 | Joey de Vries |
| 翻译 | [ZMANT](https://github.com/Itanq) |
| 校对 | Krasjet |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/06%20In%20Practice/2D-Game/03%20Rendering%20Sprites/) |
| 本仓库示例 | [`07_in_practice__05_rendering_sprites`](../../apps/07_in_practice/05_rendering_sprites/main.cpp) |

> **中文底本原注：** 本节暂未进行完全的重写，错误可能会很多。如果可能的话，请对照原文进行阅读。如果有报告本节的错误，将会延迟至重写之后进行处理。

为了给我们当前这个黑漆漆的游戏世界带来一点生机，我们将会渲染一些精灵(Sprite)来填补这些空虚。**精灵**有很多种定义，但这里主要是指一张2D图片，它通常和一些与摆放相关的属性数据一起使用，比如位置、旋转角度以及二维的大小。简单来说，精灵就是那些可以在2D游戏中渲染的图像/纹理对象。

我们可以像前面大多数教程里做的那样，用顶点数据创建2D形状，将所有数据传进GPU并手动变换图形。然而，在我们这样的大型应用中，我们最好是对2D形状渲染做一些抽象化。如果我们要对每一个对象手动定义形状和变换的话，很快就会变得非常凌乱了。

在这个教程中，我们将会定义一个渲染类，让我们用最少的代码渲染大量的精灵。这样，我们就可以把游戏代码和繁琐的OpenGL渲染代码分开，这也是在一个大型工程中常用的做法。不过，我们首先还要配置一个合适的投影矩阵。

**每个精灵都可以用同一个四边形来画。** 换一张纹理，就换了四边形上的图案。换一个模型矩阵，就能改变它的位置、大小和朝向。下面的 C++ 代码摘自本例的 [`main.cpp`](../../apps/07_in_practice/05_rendering_sprites/main.cpp)，三页画面共用同一个精灵渲染器。

## 2D投影矩阵

从这个[坐标系统](../01_getting_started/08_coordinate_systems.md)教程中，我们明白了投影矩阵的作用是把观察空间坐标变换到裁剪空间。经过裁剪和透视除法之后，我们才得到标准化设备坐标。通过生成合适的投影矩阵，我们就可以在不同的坐标系下计算，这可能比把所有的坐标都指定为标准化设备坐标再计算要更容易处理。

我们不需要对坐标系应用透视，因为这个游戏完全是2D的，所以一个正射投影矩阵(Orthographic Projection Matrix)就可以了。我们可以定义如下的投影矩阵，让我们直接用屏幕上的位置来指定世界坐标：

```cpp
    // GLM/OpenGL: bottom 大于 top，画布上的 y 从上向下增加。
    const glm::mat4 projection{glm::ortho(0.0F, 800.0F, 600.0F, 0.0F, -1.0F, 1.0F)};
```

前面的四个参数依次指定了正射投影体的左、右、下、上边界。这个投影矩阵把0到800之间的x坐标映射到−1到1之间。y坐标从0增加到600时，对应的标准化设备坐标的y分量则从1减小到−1。这里我们指定了投影体顶部的y坐标值为0，底部的y坐标值为600。所以，这个场景的左上角坐标为(0,0)，右下角坐标为(800,600)，就像屏幕坐标那样。当视口为800×600时，一个画布单位对应一个像素。

![正射投影把左上角为原点的画布映射到标准化设备坐标](../img/07/05/projection.png)

这样我们就可以指定所有的顶点坐标为屏幕上的像素坐标了，这对2D游戏来说相当直观。

把上图左边的一个点 $(x,y)$ 代进去看看。这里顶点的初始 $w=1$，正射投影后 $w$ 仍为 1。做完透视除法，横、纵坐标分别为

$$
x_{\mathrm{ndc}} = \frac{2x}{800}-1,\qquad
y_{\mathrm{ndc}} = 1-\frac{2y}{600}.
$$

把左上角 $(0,0)$ 代进去，得到 $(-1,1)$。画布中心 $(400,300)$ 落在 $(0,0)$，右下角 $(800,600)$ 则落在 $(1,-1)$。最后两个参数 `-1.0F` 和 `1.0F` 指定近、远裁剪面，本例把精灵放在 $z=0$ 的平面上。

> **常见误解：** 画布右下角是 $(800,600)$，最后一个像素的下标也是它吗？这两个数表示画布的右边界和下边界。按左上角起算，800 × 600 画布的最后一个像素下标是 $(799,599)$，在一比一显示时，它的中心位于 $(799.5,599.5)$。窗口缩放时，示例按 GLFW 报告的帧缓冲像素尺寸居中设置 4∶3 视口，画布的坐标范围保持不变。

## 渲染精灵

渲染一个实际的精灵应该不会太复杂。我们创建一个有纹理的四边形，它在之后可以使用一个模型矩阵来变换，然后我们会用之前定义的正射投影矩阵来投影它。

> **重要：** 由于这里的场景使用固定视角，观察矩阵可以取单位矩阵，着色器里就不需要再乘一个单独的观察矩阵。我们可以直接使用投影矩阵把世界空间坐标变换到裁剪空间坐标。

```mermaid
flowchart LR
    A[单位四边形的位置] --> B[模型矩阵]
    B --> C[画布中的位置]
    C --> D[正射投影矩阵]
    D --> E[裁剪与透视除法]
    E --> F[视口变换与光栅化]
    G[顶点纹理坐标] --> F
    F --> H[片段着色器采样纹理]
    I[精灵颜色] --> J[逐分量相乘]
    H --> J
    J --> K[混合到帧缓冲]
```

游戏代码决定精灵摆在哪里、画多大。GLFW 创建窗口和上下文，GLAD 加载函数。驱动按 OpenGL 的规则处理顶点、插值、采样和混合。这里的模型矩阵改变顶点位置，纹理坐标跟着顶点一起传下去。

为了变换精灵我们会使用下面这个[顶点着色器](../../apps/07_in_practice/05_rendering_sprites/sprite.vs)：

```glsl
#version 330 core
layout (location = 0) in vec4 a_vertex;
out vec2 tex_coord;

uniform mat4 model;
uniform mat4 projection;

void main() {
    tex_coord = a_vertex.zw;
    gl_Position = projection * model * vec4(a_vertex.xy, 0.0, 1.0);
}
```

注意，我们仅用了一个`vec4`变量来存储位置和纹理坐标数据。因为位置和纹理坐标数据都只包含了两个float，所以我们可以把它们组合在一起作为一个单一的顶点属性。

[片段着色器](../../apps/07_in_practice/05_rendering_sprites/sprite.fs)也比较直观。我们会在这里获取一个纹理和一个颜色向量，它们都会影响片段的最终颜色。有了这个uniform颜色向量，我们就可以很方便地在游戏代码中改变精灵的颜色了。

```glsl
#version 330 core
in vec2 tex_coord;
out vec4 frag_color;

uniform sampler2D image;
uniform vec3 sprite_color;

void main() {
    frag_color = vec4(sprite_color, 1.0) * texture(image, tex_coord);
}
```

例如，把 `sprite_color` 设为白色 $(1,1,1)$，采样得到的各个分量就保持原样。设为绿色 $(0,1,0)$，红、蓝分量变为 0，绿色分量保留原值。这样黑色的轮廓仍然是黑色的。注意乘数的第四个分量始终是 1，纹理中的 alpha 也就保留了下来。

为了让精灵的渲染更加有条理，我们定义了一个`sprite_renderer`类，有了它只需要一个函数就可以渲染精灵了。它的定义如下：

```cpp
/** @brief 精灵共享一套单位四边形和程序，每次绘制单独设置模型矩阵和颜色。 */
class sprite_renderer {
public:
    /** @brief 缓存 uniform 位置。资源管理器中的程序必须比渲染器活得久。 */
    explicit sprite_renderer(const shader& program);
    sprite_renderer(const sprite_renderer&) = delete;
    sprite_renderer& operator=(const sprite_renderer&) = delete;
    ~sprite_renderer();

    /**
     * @brief position 是旋转前的左上角。角度以度为单位，正角在画布上顺时针旋转。
     * @param pivot 相对于未旋转四边形的比例坐标，默认在中心。
     */
    void draw_sprite(const texture_2d& texture, glm::vec2 position, glm::vec2 size = {10.0F, 10.0F},
                     float degrees = 0.0F, glm::vec3 color = glm::vec3{1.0F},
                     glm::vec2 pivot = {0.5F, 0.5F}) const;

private:
    void init_render_data();

    const shader& program;
    const GLint model_location;
    const GLint color_location;
    GLuint quad_vao{};
    GLuint vbo{};
};
```

`sprite_renderer`类封装了对着色器程序的引用、一个顶点数组对象、一个顶点缓冲对象，以及渲染和初始化函数。它的构造函数接受一个着色器对象用于之后的渲染。

默认的 `size` 是 10 × 10，旋转角度是 0，颜色为白色。最后一个参数 `pivot` 是为了比较旋转原点加上的。省略它就和原例一样，绕精灵中心旋转。程序由上一节介绍的[资源管理器](04_setting_up.md#资源管理)持有。我们在构造渲染器时查询需要反复使用的 uniform 位置。

```cpp
sprite_renderer::sprite_renderer(const shader& program)
    : program{program},
      model_location{program.location("model")},
      color_location{program.location("sprite_color")} {
    init_render_data();
}
```

### 初始化

首先，让我们深入研究一下负责配置`quad_vao`的`init_render_data`函数：

```cpp
void sprite_renderer::init_render_data() {
    // OpenGL: 位置 xy 与纹理坐标 uv 共用属性 0，图片第一行对应左上方。
    // clang-format off
    constexpr std::array<float, 24> vertices{
        // x     y     u     v
        0.0F, 1.0F, 0.0F, 1.0F,
        1.0F, 0.0F, 1.0F, 0.0F,
        0.0F, 0.0F, 0.0F, 0.0F,

        0.0F, 1.0F, 0.0F, 1.0F,
        1.0F, 1.0F, 1.0F, 1.0F,
        1.0F, 0.0F, 1.0F, 0.0F,
    };
    // clang-format on

    // OpenGL: 创建本渲染器唯一的顶点数组和缓冲。
    glGenVertexArrays(1, &quad_vao);
    glGenBuffers(1, &vbo);
    // OpenGL: 单位四边形只上传一次，位置、大小和旋转由模型矩阵决定。
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices.data(), GL_STATIC_DRAW);
    // OpenGL: 在这个 VAO 中启用属性 0，记录它的格式和当前 VBO。
    glBindVertexArray(quad_vao);
    glEnableVertexAttribArray(0U);
    glVertexAttribPointer(0U, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), nullptr);
    glBindBuffer(GL_ARRAY_BUFFER, 0U);
    glBindVertexArray(0U);
    if (glGetError() != GL_NO_ERROR || !quad_vao || !vbo) {
        // OpenGL: 构造尚未完成，失败时需要就地清理。
        glDeleteVertexArrays(1, &quad_vao);
        glDeleteBuffers(1, &vbo);
        throw std::runtime_error{"Cannot initialize sprite vertex data"};
    }
}
```

这里，我们首先定义了一组以四边形的左上角为(0,0)坐标的顶点。这样，平移时可以指定左上角要移到哪里，缩放时也可以保持左上角不动。在2D图形和GUI系统中，通常就把元素左上角的位置定义为元素的位置。

接下来我们简单地向GPU传递顶点数据，并且配置顶点属性，当然在这里仅有一个顶点属性。因为所有的精灵共享着同样的顶点数据，我们只需要为这个精灵渲染器定义一个VAO就行了。

每个顶点连续存放四个 `float`。属性 0 从缓冲区开头读取，步长是 `4 * sizeof(float)`。前两个数是四边形的位置，后两个数是同一顶点的纹理坐标。左上角的纹理坐标取 $(0,0)$，左下角取 $(0,1)$。本例没有翻转图片行，stb_image 解码的第一行正好落在图像顶部。

> **进阶（顶点绕序）：** **启用背面剔除时，要看三角形变换到窗口坐标后的绕序。** 试着按数组顺序连起左下、右上、左上三个顶点。把原始数值画在普通的 y 轴向上的坐标纸上，它们是顺时针的。本例的正射投影把 y 轴翻转了一次，最终两个三角形在窗口坐标中都是逆时针的，恰好符合默认的正面约定。

`glVertexAttribPointer` 调用时，当前 VBO 和属性格式一起记录到了 VAO 中。随后把 `GL_ARRAY_BUFFER` 绑定到 0 不会抹掉这条记录。渲染器在析构时释放两种对象。

```cpp
sprite_renderer::~sprite_renderer() {
    // OpenGL: 先删除记录属性的 VAO，再释放它引用的顶点缓冲。
    glDeleteVertexArrays(1, &quad_vao);
    glDeleteBuffers(1, &vbo);
}
```

### 渲染

渲染精灵并不是太难。我们使用精灵渲染器的着色器，配置一个模型矩阵并且设置相关的uniform。这里最重要的就是变换的顺序：

```cpp
void sprite_renderer::draw_sprite(const texture_2d& texture, glm::vec2 position, glm::vec2 size,
                                  float degrees, glm::vec3 color, glm::vec2 pivot) const {
    program.use();
    // GLM/OpenGL: 对列向量而言，最右侧的矩阵先作用。先缩放，再围绕指定点旋转，最后定位。
    const glm::vec2 origin{pivot * size};
    glm::mat4 model{1.0F};
    model = glm::translate(model, glm::vec3{position, 0.0F});
    model = glm::translate(model, glm::vec3{origin, 0.0F});
    model = glm::rotate(model, glm::radians(degrees), glm::vec3{0.0F, 0.0F, 1.0F});
    model = glm::translate(model, glm::vec3{-origin, 0.0F});
    model = glm::scale(model, glm::vec3{size, 1.0F});
    program.set_matrix(model_location, model);
    program.set_color(color_location, color);

    // OpenGL: image 采样器在初始化时已指向纹理单元 0。
    glActiveTexture(GL_TEXTURE0);
    texture.bind();
    glBindVertexArray(quad_vao);
    // OpenGL: 复用同样的六个顶点绘制两个三角形。
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0U);
}
```

当试图在一个场景中用旋转矩阵和缩放矩阵放置一个对象的时候，建议是首先做缩放变换，再旋转，最后才是位移变换。这里我们把列向量放在矩阵右边，最右边的变换先作用在顶点上。所以，使用GLM依次构造模型矩阵时，顺序看起来是相反的：平移、旋转、缩放。

注意 `glm::mat4 model{1.0F}` 把模型矩阵初始化为单位矩阵。每次调用 `glm::translate`、`glm::rotate` 或 `glm::scale` 时，新变换都乘在已有矩阵的右边。`draw_sprite` 的角度参数以度为单位，而 [`glm::rotate`](https://github.com/g-truc/glm/blob/1.0.1/glm/ext/matrix_transform.hpp) 接受弧度。因此我们先用 `glm::radians` 将角度转换为弧度。

旋转变换可能看起来稍微有点让人望而却步。我们从[变换](../01_getting_started/07_transformations.md)教程里面知道直接应用二维旋转矩阵时，旋转是围绕原点(0,0)进行的。因为我们指定了四边形的左上角为(0,0)，如果不做其他处理，旋转就会围绕这个(0,0)进行。简单来说，在四边形左上角的**旋转原点**(Origin of Rotation)会产生不想要的结果。我们想要做的是把旋转原点移到四边形的中心，这样旋转就会围绕四边形中心而不是左上角了。我们会在旋转之前先平移四边形，让它的中心落在原点上。

![左侧绕左上角旋转，右侧绕四边形中心旋转](../img/07/05/rotation-origin.png)

因为我们首先会缩放这个四边形，我们在平移精灵的中心时还需要把精灵的大小考虑进来（这也是为什么我们乘以了精灵的`size`向量）。在旋转变换应用之后，我们会反转之前的平移操作。

用下一小节的尺寸 $(300,400)$ 试一试。缩放之后，四边形中心在局部坐标 $(150,200)$。先减去 $(150,200)$，中心就落在 $(0,0)$。不管转多少度，这个点都不会动。再加回 $(150,200)$，最后把整个四边形平移到指定的位置。把这个操作写成矩阵，设位置为 $p$，大小为 $s$，支点相对左上角的偏移为 $c$，就有

$$
M=T(p)\,T(c)\,R_z(\theta)\,T(-c)\,S(s).
$$

从右向左读，正好对应刚才的五步。默认的 `pivot` 为 $(0.5,0.5)$，逐分量乘以 `size` 得到 $c$。若改成 $(0,0)$，中间两次平移的距离都为零，旋转就围绕左上角进行。

> **进阶（旋转的方向）：** **这里绕正 z 轴旋转正角度，画面上看起来是顺时针的。** 想象一支从中心指向右边的箭头。旋转 90° 后，方向从 $(1,0)$ 变成 $(0,1)$。正射投影把画布里更大的 y 值放到屏幕下方，所以箭头最后指向下方。换成左下角为原点、y 轴向上的投影，同样的旋转就会让箭头指向上方。

窗口第 2 页把这两种旋转放在一起。灰框是旋转前的四边形，青色十字是保持不动的支点。按 A 减到 0°，再按 D 增至 90°，看左边的图案如何绕过左上角，右边的中心又是怎样留在原位的。

![本仓库第 2 页实测，同为 45 度时左上角支点与中心支点的对照](../img/07/05/lab_pivot.png)

把所有变换组合起来我们就能以任何想要的方式放置、缩放并旋转每个精灵了。下面你可以找到精灵渲染器完整的源代码：

- **精灵渲染器**：[头文件](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/sprite_renderer.h)，[代码](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/sprite_renderer)

如果代码查看器无法打开，也可以对照英文仓库的[精灵渲染器实现](https://github.com/JoeyDeVries/LearnOpenGL/blob/master/src/7.in_practice/3.2d_game/0.full_source/sprite_renderer.cpp)。

## 你好，精灵

有了`sprite_renderer`类，我们终于能够渲染实际的图像到屏幕上了！让我们在游戏代码里面初始化一个精灵渲染器并且加载我们最喜爱的[纹理](../../assets/textures/in_practice/awesomeface.png)：

先看 `game` 中的三个成员。渲染器要等程序加载成功后才能构造，所以这里用 `std::optional` 来保存它。成员按声明的逆序销毁，渲染器引用的程序会在渲染器之后释放。

```cpp
    // OpenGL: 按声明逆序销毁，保证程序在 renderer 析构后才释放。
    resource_manager resources;
    std::optional<sprite_renderer> renderer;
    std::optional<texture_2d> white;
```

接下来在 `game::init` 里面加载两个着色器文件，配置纹理单元与投影矩阵，构造渲染器，再加载带透明通道的笑脸纹理。最后的白色纹理只有一个纹素，用来画两组对照中的辅助图形。

```cpp
void game::init() {
    const std::filesystem::path dir{OPENGL_LAB_SHADER_DIR};
    const auto& program{
        resources.load_shader(dir / "sprite.vs", dir / "sprite.fs", nullptr, "sprite")};
    // GLM/OpenGL: bottom 大于 top，画布上的 y 从上向下增加。
    const glm::mat4 projection{glm::ortho(0.0F, 800.0F, 600.0F, 0.0F, -1.0F, 1.0F)};
    program.use();
    program.set_integer(program.location("image"), 0);
    program.set_matrix(program.location("projection"), projection);
    renderer.emplace(program);
    const std::filesystem::path assets{OPENGL_LAB_ASSET_ROOT};
    resources.load_texture(assets / "textures/in_practice/awesomeface.png", "face");

    // OpenGL: 对照页的参考框、支点和棋盘格也用同一个四边形绘制。
    constexpr std::array<unsigned char, 4> pixel{255U, 255U, 255U, 255U};
    white.emplace(1, 1, pixel.data());
}
```

然后，在渲染函数里面我们就可以渲染一下我们心爱的吉祥物来检测是否一切都正常工作了：

```cpp
void game::render() const {
    if (page == 1) {
        renderer->draw_sprite(resources.get_texture("face"), {200.0F, 200.0F}, {300.0F, 400.0F},
                              45.0F, {0.0F, 1.0F, 0.0F});
    } else if (page == 2) {
        draw_pivot_example({194.0F, 204.0F}, {0.0F, 0.0F});
        draw_pivot_example({528.0F, 204.0F}, {0.5F, 0.5F});
    } else {
        draw_tint_example({72.0F, 172.0F}, {1.0F, 1.0F, 1.0F});
        draw_tint_example({472.0F, 172.0F}, {0.0F, 1.0F, 0.0F});
    }
}
```

这里我们把精灵放置在靠近屏幕中心的位置，它的高度会比宽度大一点。我们同样也把它旋转了45度并把它设置为绿色。注意，我们设定的精灵的位置是精灵四边形**旋转前**左上角的位置。

第 1 页给出的左上角是 $(200,200)$，中心就是 $(200+150,200+200)=(350,400)$。旋转之后，这个中心保持不动，左上角那个顶点已经转到了约 $(385.36,152.51)$。如果想把精灵的中心放到画布正中央，就要从 $(400,300)$ 减去半个精灵的大小，传入 $(250,100)$。

如果你一切都做对了，你应该可以看到下面的结果：

![原教程效果，绿色笑脸绕中心旋转 45 度](../img/07/05/rendering-sprites.png)

你可以在[这里](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/game_rendering-sprites)找到更新后的游戏类源代码。

切到第 3 页，比较同一张纹理在白色和绿色乘数下的结果。两边的棋盘格都能从四角透出来。这是因为片段着色器保留了纹理的 alpha，随后才按上一节设置的[混合方式](../04_advanced_opengl/03_blending.md)把精灵叠在背景上。

![本仓库第 3 页实测，左侧保留纹理原色，右侧只保留绿色分量](../img/07/05/lab_color.png)

现在我们已经让渲染系统正常工作了，我们可以在下一节[《关卡》](06_levels.md)教程中用它来构建游戏的关卡。

## 本仓库示例

[`apps/07_in_practice/05_rendering_sprites/main.cpp`](../../apps/07_in_practice/05_rendering_sprites/main.cpp) 直接读取同目录中的 `sprite.vs` 和 `sprite.fs`，以及[本节的笑脸纹理](../../assets/textures/in_practice/awesomeface.png)。按[构建指南](../build.md)安装依赖后，在仓库根目录运行以下命令。

```powershell
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug --target 07_in_practice__05_rendering_sprites
.\build\mingw-gcc-debug\apps\07_in_practice\05_rendering_sprites\07_in_practice__05_rendering_sprites.exe
```

按空格循环翻页，Esc 退出。

| 页 | 观察方法 |
| --- | --- |
| 1 · [你好，精灵](../img/07/05/lab_sprite.png) | 对照上面的原图，观察非等比缩放、绕中心旋转 45° 和绿色着色 |
| 2 · 旋转原点 | A、D 每次减、加 15°，范围为 0° 到 90°。标题显示角度，按 R 或重新进入本页恢复 45° |
| 3 · 颜色与透明度 | 比较原色和绿色乘数，观察棋盘格、轮廓和眼睛 |

## 本章整体回顾

四边形顶点上的纹理坐标决定在哪里采样，模型矩阵决定这个四边形在画布上的位置、大小和朝向。正射投影让我们能直接使用左上角起算的坐标。把这些步骤封装到 `draw_sprite` 之后，再画一个精灵只需要给出纹理和摆放参数。

下一节：[关卡](06_levels.md)。
