# 网格

| 项目 | 内容 |
| --- | --- |
| 原文 | [Mesh](https://learnopengl.com/Model-Loading/Mesh) |
| 作者 | JoeyDeVries |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/03%20Model%20Loading/02%20Mesh/) |
| 本仓库示例 | [`apps/03_model_loading/02_mesh/`](../../apps/03_model_loading/02_mesh/) |
| 翻译 | Krasjet |
| 校对 | [AoZhang](https://github.com/SuperAoao) |

通过使用 Assimp，我们可以加载不同的模型到程序中，但是载入后它们都被储存为 Assimp 的数据结构。我们最终仍要将这些数据转换为 OpenGL 能够理解的格式，这样才能渲染这个物体。我们从上一节中学到，网格（Mesh）代表的是单个的可绘制实体，我们现在先来定义一个我们自己的网格封装。

首先我们来回顾一下我们目前学到的知识，想想我们要绘制的这个网格需要什么数据。它需要一系列的顶点，每个顶点包含一个位置向量、一个法向量和一个纹理坐标向量。一个网格还应该包含用于索引绘制的索引以及纹理形式的材质数据（漫反射/镜面贴图）。

**一句话核心：** Mesh = 顶点/索引数组上传后的 VAO/VBO/EBO 句柄 + 索引数量 + 材质（贴图、shininess）；`make_mesh` 负责创建、`draw_mesh` 负责绘制、`destroy_mesh` 负责释放——各个网格共用这套函数。

> **本仓库示例**　原例把网格的初始化和绘制写在 `class Mesh` 中。本例用 `struct Mesh` 保存绘制所需的数据，由 `make_mesh`、`draw_mesh` 和 `destroy_mesh` 分别创建、绘制和释放网格。`prepare_material` 负责把每张贴图和着色器中的采样器对应起来。

## 顶点与纹理结构体

既然我们知道了这个网格需要哪些数据，就可以定义一个顶点了。下面是本仓库示例 `main.cpp` 中的 `Vertex`。

```cpp
struct Vertex {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 tex_coords;
};
```

我们将所有需要的向量储存到一个叫做 `Vertex` 的结构体中，我们可以用它来访问每个顶点属性。除了 `Vertex` 结构体之外，还需要将纹理数据整理到一个 `Texture` 结构体中。

```cpp
/** @brief 一个材质槽位借用纹理对象，类型决定采样器名称。 */
enum class texture_kind { diffuse, specular };
struct Texture {
    GLuint id;
    texture_kind kind;
    GLint location{-1};
};
```

我们储存了纹理的 `id` 以及它的类型，比如是漫反射贴图或者是镜面光贴图。这里还保存了对应采样器的位置 `location`，等着色器程序链接成功后再查询。

知道了顶点和纹理的实现，我们可以开始定义网格的结构了（逐字取自示例）：

```cpp
/** @brief 网格持有几何缓冲，纹理由调用方集中释放。 */
struct Mesh {
    GLuint vertex_array_object{0U};
    GLuint vertex_buffer_object{0U};
    GLuint element_buffer_object{0U};
    GLsizei index_count{0};
    std::vector<Texture> textures;
    float shininess{32.0F};
    GLint diffuse_count{0};
    GLint specular_count{0};
};
```

你可以看到这个结构并不复杂。我们将所有必需的数据交给 `make_mesh`，在这里初始化缓冲，并最终使用 `draw_mesh` 函数来绘制网格。注意我们将一个着色器程序传入了 `draw_mesh` 函数中，这可以让我们在绘制之前设置一些 uniform（像是把采样器关联到纹理单元）。

原例在构造函数中用参数设置类的公有变量，再调用 `setupMesh`。这里把两步放在同一个函数里。先把纹理列表移到网格中，记下高光指数和索引数量。顶点和索引随后就会上传，因此网格无需再保存这两个数组的副本。

```cpp
    Mesh mesh{};
    mesh.textures = std::move(textures);
    mesh.shininess = shininess;
    mesh.index_count = static_cast<GLsizei>(indices.size());
```

```mermaid
flowchart LR
    A["顶点数组 vector of Vertex<br/>+ 索引数组"] -->|"make_mesh<br/>一次性上传"| B["VAO + VBO + EBO"]
    T["材质：纹理列表与采样器位置<br/>+ shininess"] --> M["Mesh"]
    B --> M
    M -->|"draw_mesh（每帧）"| C["绑纹理 + 绑 VAO<br/>glDrawElements"]
    M -->|"destroy_mesh（收尾）"| D["释放 VAO/VBO/EBO<br/>先于 glfwTerminate"]
```

## 初始化

多亏了 `make_mesh`，我们现在有一大列的网格数据可以用于渲染。在此之前我们还必须配置正确的缓冲，并通过顶点属性指针定义顶点着色器的布局。现在你应该对这些概念都很熟悉了，但这次会稍微有一点变动：使用结构体中的顶点数据（逐字取自示例）：

```cpp
Mesh make_mesh(const std::vector<Vertex>& vertices, const std::vector<GLuint>& indices,
               std::vector<Texture> textures, float shininess) {
    Mesh mesh{};
    mesh.textures = std::move(textures);
    mesh.shininess = shininess;
    mesh.index_count = static_cast<GLsizei>(indices.size());

    // OpenGL: 申请记录顶点属性与索引缓冲绑定的 VAO。
    glGenVertexArrays(1, &mesh.vertex_array_object);
    // OpenGL: 为顶点和索引申请独立的缓冲对象。
    glGenBuffers(1, &mesh.vertex_buffer_object);
    glGenBuffers(1, &mesh.element_buffer_object);

    // OpenGL: 后续属性与 EBO 绑定保存在该 VAO 中。
    glBindVertexArray(mesh.vertex_array_object);

    // OpenGL: 选择顶点数据的上传目标。
    glBindBuffer(GL_ARRAY_BUFFER, mesh.vertex_buffer_object);
    // OpenGL: 将连续的顶点记录复制到 GPU，长度以字节计。
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex)),
                 vertices.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mesh.element_buffer_object);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(indices.size() * sizeof(GLuint)),
                 indices.data(), GL_STATIC_DRAW);

    // OpenGL: 标准布局允许用 offsetof 查询成员偏移；步长保留结构体实际大小，包含填充。
    static_assert(std::is_standard_layout_v<Vertex>, "Vertex must have standard layout");
    static_assert(std::is_trivially_copyable_v<Vertex>, "Vertex must be trivially copyable");
    constexpr GLsizei vertex_stride{static_cast<GLsizei>(sizeof(Vertex))};
    constexpr auto normal_offset{offsetof(Vertex, normal)};
    constexpr auto tex_coord_offset{offsetof(Vertex, tex_coords)};

    // OpenGL: 从当前 VBO 按步长提取位置属性。
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, vertex_stride, nullptr);
    // OpenGL: 启用对应属性，绘制时才会读取缓冲。
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, vertex_stride,
                          reinterpret_cast<const void*>(normal_offset));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, vertex_stride,
                          reinterpret_cast<const void*>(tex_coord_offset));
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);

    return mesh;
}
```

代码应该和你所想的没什么不同，但有了 `Vertex` 结构体的帮助，我们使用了一些小技巧。

`std::vector<Vertex>` 的元素在内存中连续存放。比如说，如果我们有一个填充了数据的 `Vertex` 结构体，那么在本例的构建配置下，它的内存布局将会是这样。

```text
字节偏移      0    4    8      12   16   20      24   28       32
          |  x    y    z   |  nx   ny   nz   |   u    v   | 下一个顶点 …
              position            normal        tex_coords
```

由于有了这个有用的特性，我们能够直接传入一大列 `Vertex` 结构体的指针作为缓冲的数据。`vertices.data()` 给出首地址，`glBufferData` 还需要知道要复制多少字节。

```cpp
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex)),
                 vertices.data(), GL_STATIC_DRAW);
```

自然，`sizeof` 运算也可以用在结构体上来计算它的字节大小。这里是 32 字节（8 个 float，每个 4 字节）。结构体成员之间及末尾可能有对齐填充，换一套 GLM 配置，大小就有可能改变。

结构体的另外一个很好的用途是可以使用 `offsetof(s, m)`。它的第一个参数是结构体类型，第二个参数是这个结构体中成员的名字。这个宏会返回那个成员距结构体头部的字节偏移量（Byte Offset）。这正好可以用在定义 `glVertexAttribPointer` 函数中的偏移参数。

```cpp
    constexpr GLsizei vertex_stride{static_cast<GLsizei>(sizeof(Vertex))};
    constexpr auto normal_offset{offsetof(Vertex, normal)};
    constexpr auto tex_coord_offset{offsetof(Vertex, tex_coords)};
```

```cpp
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, vertex_stride,
                          reinterpret_cast<const void*>(normal_offset));
```

在这里，法向量的字节偏移量是 3 个 float，即 12 字节，纹理坐标的偏移量是 24 字节。注意，我们同样将步长参数设置为了 `Vertex` 结构体的大小。

> **重要：** `offsetof` 对标准布局类型有标准保证；对非标准布局类型是有条件支持的。不能仅因成员是 `glm::vec3` 或内部使用联合，就断定整个顶点类型不是标准布局。示例通过 `std::is_standard_layout_v<Vertex>` 和 `std::is_trivially_copyable_v<Vertex>` 明确检查上传布局的前提。若库配置改变导致断言失败，应重新设计可上传的顶点表示，而不是忽略诊断。见 [C++ 标准：布局与成员偏移](https://eel.is/c++draft/support.types.layout)。

使用这样的一个结构体不仅能够提供可读性更高的代码，也允许我们很容易地扩展这个结构。如果我们希望添加另一个顶点属性，需要把它添加到结构体中，并更新顶点着色器输入与 VAO 的属性配置。已有成员的偏移和步长就会随布局一起更新。

> **进阶（VAO 与 EBO 的绑定关系）：** **切换 VAO 时，元素缓冲的绑定也会跟着切换。** 在 VAO 上解绑 EBO 会清空它记录的绑定，所以 `make_mesh` 最后只解绑 VAO。核心配置下也不要在 VAO 0 上修改元素缓冲绑定。至于顶点缓冲，`glVertexAttribPointer` 会把当时的 VBO 记录到相应属性中。随后改变 `GL_ARRAY_BUFFER` 的当前绑定并不会改变这些属性。

## 渲染

我们需要为网格定义最后一个函数，让它能够绘制自己。在真正渲染这个网格之前，我们需要先绑定相应的纹理，再调用 `glDrawElements`。然而，这实际上有些困难，我们一开始并不知道这个网格（如果有的话）有多少纹理、纹理是什么类型的。所以我们该如何在着色器中设置纹理单元和采样器呢？

为了解决这个问题，我们需要设定一个命名标准。每个漫反射纹理被命名为 `texture_diffuseN`，每个镜面贴图被命名为 `texture_specularN`。同一类型的编号 `N` 从 1 开始。假设一个网格有三张漫反射贴图和两张镜面贴图，那么它们分别对应 `texture_diffuse1` 到 `texture_diffuse3`，以及 `texture_specular1` 和 `texture_specular2`。如果把采样器放进材质结构体，还要在名称前加上 `material.`。下面是 `02_mesh/main.cpp` 片段着色器中的材质定义。

```glsl
struct Material {
    sampler2D texture_diffuse1;
    sampler2D texture_diffuse2;
    sampler2D texture_diffuse3;
    sampler2D texture_specular1;
    sampler2D texture_specular2;
    int diffuse_count;
    int specular_count;
    float shininess;
};
```

根据这个标准，我们可以在着色器中定义需要的纹理采样器，如果一个网格真的包含了这么多纹理，我们也能知道它们的名字是什么。开发者可以自由选择需要使用的数量，只需要定义正确的采样器，写出怎样使用这些贴图的代码，并遵守相应着色阶段的资源限制。绑定了却不使用也会浪费绑定和 uniform 调用。

> **重要：** 像这样的问题有很多种不同的解决方案。如果你不喜欢这个解决方案，你可以自己想一个解决办法。

最终的渲染代码是这样的。先看程序链接后执行一次的编号和查找，再看每次绘制时的绑定。以下两段均取自 `02_mesh/main.cpp`，三页共用。

```cpp
/** @brief 为材质中的每种贴图独立编号，记录此链接程序的活动采样器位置。 */
bool prepare_material(Mesh& mesh, GLuint program) {
    mesh.diffuse_count = 0;
    mesh.specular_count = 0;
    for (Texture& texture : mesh.textures) {
        const bool diffuse{texture.kind == texture_kind::diffuse};
        const GLint number{diffuse ? ++mesh.diffuse_count : ++mesh.specular_count};
        const std::string name{
            (diffuse ? "material.texture_diffuse" : "material.texture_specular") +
            std::to_string(number)};
        if (texture.id == 0U) {
            std::cerr << "Invalid texture for sampler: " << name << '\n';
            return false;
        }
        texture.location = glGetUniformLocation(program, name.c_str());
        if (texture.location == -1) {
            std::cerr << "Missing active sampler: " << name << '\n';
            return false;
        }
    }
    return mesh.diffuse_count > 0 && mesh.specular_count > 0;
}
```

```cpp
/** @brief 用列表下标分配连续纹理单元。类型内编号从 1 开始，单元从 0 开始。 */
void draw_mesh(const Mesh& mesh, GLuint program, bool layered_color, bool layered_gloss) {
    // OpenGL: 后续 uniform 写入作用于这个已链接的程序。
    glUseProgram(program);
    for (std::size_t i{0U}; i < mesh.textures.size(); ++i) {
        const Texture& texture{mesh.textures[i]};
        // OpenGL: glActiveTexture 接收枚举，采样器 uniform 接收从零开始的单元编号。
        glActiveTexture(GL_TEXTURE0 + static_cast<GLenum>(i));
        glUniform1i(texture.location, static_cast<GLint>(i));
        glBindTexture(GL_TEXTURE_2D, texture.id);
    }
    // OpenGL: 写入材质的镜面高光指数。
    glUniform1f(glGetUniformLocation(program, "material.shininess"), mesh.shininess);
    glUniform1i(glGetUniformLocation(program, "material.diffuse_count"),
                layered_color ? mesh.diffuse_count : 1);
    glUniform1i(glGetUniformLocation(program, "material.specular_count"),
                layered_gloss ? mesh.specular_count : 1);
    glBindVertexArray(mesh.vertex_array_object);
    // OpenGL: 最后一个参数是当前 EBO 的字节偏移，空指针对应起点。
    glDrawElements(GL_TRIANGLES, mesh.index_count, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0U);
    glActiveTexture(GL_TEXTURE0);
}
```

先看 `prepare_material`。它按纹理类型分别计数，把序号拼到类型名后面，再加上 `material.` 前缀，得到材质结构体中采样器的 uniform 名称。程序链接成功后就可以按名称查询位置，保存在对应的 `Texture` 中。绘制时，`draw_mesh` 激活这个程序，把当前纹理单元的编号写入该位置，再绑定这张纹理。

如果材质准备失败，可以从日志判断问题出在哪一步。看到 `Invalid texture for sampler` 时，先看前一条解码或上传错误给出的文件路径。看到 `Missing active sampler` 时，检查着色器是否声明并使用了对应编号的采样器。例如给当前箱子再加一张漫反射贴图，程序就会查找 `material.texture_diffuse4`。

> **重要：** 注意我们在生成采样器名称时，对漫反射计数器和镜面光计数器进行了递增。在 C++ 中，`variable++` 会产生递增前的值，而 `++variable` 则是**先**递增，再使用新值。原例从 1 开始，把原本的计数器值插入 `stringstream`，之后再递增它，供下一次循环使用。本例从 0 开始，先递增，再用 `std::to_string` 转换为字符串，两种写法的第一个编号都是 1。

> **补充（给采样器赋值）**　先用 `glUseProgram` 启用链接成功的目标程序，再向它的采样器位置写入单元编号。对默认 uniform 块中的采样器，若 `glGetUniformLocation` 返回 `-1`，检查名称、数组下标以及该变量是否仍处于活动状态。传入 `-1` 的 `glUniform1i` 调用会忽略这次赋值。[OpenGL 3.3 Core §2.11.4–2.11.5](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)

本例要用的采样器必须能找到。位置属于查询时的链接程序，更换程序或重新链接后需要重新查询。程序只声明了三张漫反射和两张镜面贴图，遇到超出的槽位就会报告缺少哪个采样器。

把五张贴图交错放进列表，就能看出类型内的编号和纹理单元编号有什么不同。比如列表中第三张图是第二张漫反射贴图，采样器名的末尾是 2，恰好绑定在单元 2。第五张图却要把单元 4 写入末尾是 3 的采样器。

| 纹理单元 | 文件 | 采样器 |
| --- | --- | --- |
| 0 | `container2.png` | `material.texture_diffuse1` |
| 1 | `container2_specular.png` | `material.texture_specular1` |
| 2 | `brickwall.jpg` | `material.texture_diffuse2` |
| 3 | `lighting_maps_specular_color.png` | `material.texture_specular2` |
| 4 | `checker.ppm` | `material.texture_diffuse3` |

> **进阶（索引的真正价值）：** **共享索引要求整组顶点属性相同。** 箱子有 8 个角，但同一角点在不同面上的法线或 UV 不同，所以这里用 24 条顶点记录。每个面上的两个三角形可以共用对角线的两个端点。这样，36 个索引就能引用 24 条记录，省掉 12 条重复记录。下一节会从 `mFaces` 取得索引，交给 `make_mesh`。

> **常见误解：** Mesh 应该写成带析构函数的 RAII 类，析构时自动 `glDelete*`。
> **纠正：** 可以用 RAII，但要安排好对象的生命周期，确保释放时线程仍有合适的当前上下文。这里主循环结束后先用 `destroy_mesh` 释放几何资源，再由创建贴图的调用方删除纹理，最后销毁窗口。

让我们看看箱子上的两个三角形是怎样共用顶点的。前六个索引是 0、3、2 和 2、1、0，两个三角形共用第 0、2 号顶点。下面是 `02_mesh/main.cpp` 中箱子的完整顶点与索引。

```cpp
    // 同一面共享顶点，跨面保留各自的法线与 UV。
    const std::vector<Vertex> box_vertices{
        {{-0.5F, -0.5F, -0.5F}, {0.0F, 0.0F, -1.0F}, {0.0F, 0.0F}},
        {{0.5F, -0.5F, -0.5F}, {0.0F, 0.0F, -1.0F}, {1.0F, 0.0F}},
        {{0.5F, 0.5F, -0.5F}, {0.0F, 0.0F, -1.0F}, {1.0F, 1.0F}},
        {{-0.5F, 0.5F, -0.5F}, {0.0F, 0.0F, -1.0F}, {0.0F, 1.0F}},
        {{-0.5F, -0.5F, 0.5F}, {0.0F, 0.0F, 1.0F}, {0.0F, 0.0F}},
        {{0.5F, -0.5F, 0.5F}, {0.0F, 0.0F, 1.0F}, {1.0F, 0.0F}},
        {{0.5F, 0.5F, 0.5F}, {0.0F, 0.0F, 1.0F}, {1.0F, 1.0F}},
        {{-0.5F, 0.5F, 0.5F}, {0.0F, 0.0F, 1.0F}, {0.0F, 1.0F}},
        {{-0.5F, 0.5F, 0.5F}, {-1.0F, 0.0F, 0.0F}, {1.0F, 0.0F}},
        {{-0.5F, 0.5F, -0.5F}, {-1.0F, 0.0F, 0.0F}, {1.0F, 1.0F}},
        {{-0.5F, -0.5F, -0.5F}, {-1.0F, 0.0F, 0.0F}, {0.0F, 1.0F}},
        {{-0.5F, -0.5F, 0.5F}, {-1.0F, 0.0F, 0.0F}, {0.0F, 0.0F}},
        {{0.5F, 0.5F, 0.5F}, {1.0F, 0.0F, 0.0F}, {1.0F, 0.0F}},
        {{0.5F, 0.5F, -0.5F}, {1.0F, 0.0F, 0.0F}, {1.0F, 1.0F}},
        {{0.5F, -0.5F, -0.5F}, {1.0F, 0.0F, 0.0F}, {0.0F, 1.0F}},
        {{0.5F, -0.5F, 0.5F}, {1.0F, 0.0F, 0.0F}, {0.0F, 0.0F}},
        {{-0.5F, -0.5F, -0.5F}, {0.0F, -1.0F, 0.0F}, {0.0F, 1.0F}},
        {{0.5F, -0.5F, -0.5F}, {0.0F, -1.0F, 0.0F}, {1.0F, 1.0F}},
        {{0.5F, -0.5F, 0.5F}, {0.0F, -1.0F, 0.0F}, {1.0F, 0.0F}},
        {{-0.5F, -0.5F, 0.5F}, {0.0F, -1.0F, 0.0F}, {0.0F, 0.0F}},
        {{-0.5F, 0.5F, -0.5F}, {0.0F, 1.0F, 0.0F}, {0.0F, 1.0F}},
        {{0.5F, 0.5F, -0.5F}, {0.0F, 1.0F, 0.0F}, {1.0F, 1.0F}},
        {{0.5F, 0.5F, 0.5F}, {0.0F, 1.0F, 0.0F}, {1.0F, 0.0F}},
        {{-0.5F, 0.5F, 0.5F}, {0.0F, 1.0F, 0.0F}, {0.0F, 0.0F}},
    };
    const std::vector<GLuint> box_indices{
        0U,  3U,  2U,  2U,  1U,  0U,  4U,  5U,  6U,  6U,  7U,  4U,  8U,  9U,  10U, 10U, 11U, 8U,
        12U, 15U, 14U, 14U, 13U, 12U, 16U, 17U, 18U, 18U, 19U, 16U, 20U, 23U, 22U, 22U, 21U, 20U};
```

接着，按表中的顺序加载贴图，给箱子指定材质，并检查程序中的采样器。

```cpp
    const std::filesystem::path root{std::filesystem::path{OPENGL_LAB_ASSET_ROOT} / "textures"};
    const std::array maps{
        create_texture((root / "lighting/container2.png").generic_string()),
        create_texture((root / "lighting/container2_specular.png").generic_string()),
        create_texture((root / "advanced_lighting/brickwall.jpg").generic_string()),
        create_texture((root / "lighting/lighting_maps_specular_color.png").generic_string()),
        create_texture((root / "checker.ppm").generic_string()),
    };
```

```cpp
    Mesh box_mesh{make_mesh(box_vertices, box_indices,
                            {{maps[0], texture_kind::diffuse},
                             {maps[1], texture_kind::specular},
                             {maps[2], texture_kind::diffuse},
                             {maps[3], texture_kind::specular},
                             {maps[4], texture_kind::diffuse}},
                            16.0F)};
    if (!prepare_material(box_mesh, object_program)) {
        destroy_mesh(box_mesh);
        glDeleteTextures(static_cast<GLsizei>(maps.size()), maps.data());
        glDeleteProgram(light_program);
        glDeleteProgram(object_program);
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_FAILURE;
    }
```

白色小立方体只需要位置，直接复用箱子的 VAO 和 EBO。箱子的两个视口都绑定了五张图，左侧始终只用第一张漫反射和第一张镜面贴图。右侧用传入的数量决定参与取色的贴图。为了能看清每张图的作用，这里用 UV 把同一面分成几块。下面是片段着色器的 `main`。

```glsl
void main()
{
    vec3 base = texture(material.texture_diffuse1, tex_coord).rgb;
    vec3 gloss = texture(material.texture_specular1, tex_coord).rgb;
    if (material.diffuse_count >= 2) {
        vec3 second = texture(material.texture_diffuse2, tex_coord).rgb;
        base = mix(base, second, step(1.0 / float(material.diffuse_count), tex_coord.x));
    }
    if (material.diffuse_count >= 3) {
        vec3 third = texture(material.texture_diffuse3, tex_coord).rgb;
        base = mix(base, third, step(2.0 / 3.0, tex_coord.x));
    }
    if (material.specular_count >= 2) {
        vec3 second = texture(material.texture_specular2, tex_coord).rgb;
        gloss = mix(gloss, second, step(0.5, tex_coord.y));
    }
    vec3 color = shade(light, base, gloss);
    frag_color = vec4(color, 1.0);
}
```

以第 3 页右侧为例。假设某个片段的 UV 是 `(0.8, 0.6)`。因为 $0.8$ 大于 $2/3$，漫反射取第三张图，也就是单元 4 的 `checker.ppm`。又因为 $0.6$ 大于 $0.5$，镜面分量取第二张图，也就是单元 3 的彩色镜面贴图。左侧的两个计数都设为 1，仍然使用单元 0 和 1。这里用 UV 选择图片后，采样仍使用原来的 UV，因此每个分区只显示对应图片的一部分。

以下是本仓库的三个实测画面。第 1 页沿 u 方向分成三段，右侧可以依次看到木箱、砖墙和彩色图案。两边的镜面贴图相同。

![](../img/03/02/mesh.png)

按 **空格** 切到第 2 页。两边都用木箱的漫反射贴图，右边在 v ≥ 0.5 时换用第二张镜面贴图。注意观察金属边框上的彩色高光。

![同一张漫反射贴图，比较一张和两张镜面贴图](../img/03/02/mesh_specular.png)

再按 **空格** 切到第 3 页。箱子同步旋转，右边同时使用五张贴图，可以看到高光随朝向变化。

![旋转中的两张和五张贴图对照](../img/03/02/mesh_layers.png)

你可以在[这里](https://learnopengl.com/code_viewer_gh.php?code=includes/learnopengl/mesh.h)找到原文 `Mesh` 类的完整源代码。

我们刚定义的 Mesh 封装是我们之前讨论的很多话题的抽象结果。在下一节中，我们将创建一个模型，作为多个网格对象的容器，并真正地实现 Assimp 的加载接口。

## 练习

下面是本仓库为 `02_mesh` 补充的练习。

- 给 `Vertex` 加一个 `glm::vec3 tangent` 成员，同步修改着色器输入与 attribute 设置，使用 `sizeof/offsetof` 查询新的布局——体会布局约定一旦改动要动哪几处。
- 在画光源小立方体之前，给单元 0 绑定一张 1×1 白色纹理（提示：`glTexImage2D` 宽高传 1）。光源着色器没有采样这张图，光源的颜色会变吗？
- 按 `texture_diffuseN` 命名标准给网格添加第四张漫反射贴图。先观察缺少采样器时的错误，再补上着色器中的声明和第四段取色逻辑。

## 本仓库示例

示例目录：`apps/03_model_loading/02_mesh/`

构建（默认 MinGW GCC Debug，需 MSYS2 UCRT64 在 PATH 中）：

```powershell
conan install . -of build/mingw-gcc-debug -pr:h conan/profiles/mingw-gcc -pr:b conan/profiles/mingw-gcc -s build_type=Debug --build=missing
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug
```

运行：

```powershell
.\build\mingw-gcc-debug\apps\03_model_loading\02_mesh\03_model_loading__02_mesh.exe
```

直接启动，按 **空格** 依次比较漫反射、镜面和旋转中的组合效果，按 **Esc**（退出键）退出。控制台打印顶点、索引和两类贴图的数量。

## 本章整体回顾

本节把散装 GPU 样板收拢成一个抽象：

- **局部（Vertex/Mesh 结构体）**：顶点从裸 float 变成结构体，布局在类型里自描述；Mesh 打包 VAO/VBO/EBO + 索引数 + 纹理列表、分类计数与高光指数。顶点数组连续，可以整块上传；成员偏移用 `offsetof`、步长用 `sizeof`，通过类型特征断言检查布局前提。
- **局部（资源生命周期）**：`make_mesh` 上传一次、`prepare_material` 缓存采样器位置，`draw_mesh` 绑定并绘制、`destroy_mesh` 在上下文销毁前显式释放；VAO 记录 attribute 布局与 EBO 绑定。
- **整体（最后一块缺口）**：Mesh 解决了「一份几何怎么画」，但模型文件里有**几十个 mesh、每个带不同材质**——谁来挨个调用 `make_mesh` 并管理它们？下一节的 **Model** 沿 aiNode 节点树递归遍历，把整个模型文件变成 `std::vector<Mesh>`，并从 aiMaterial 读取贴图路径完成加载。

下一节：[Model](03_model.md)
