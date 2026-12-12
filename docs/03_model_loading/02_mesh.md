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

**一句话核心：** Mesh = 顶点/索引数组上传后的 VAO/VBO/EBO 句柄 + 索引数量 + 材质（贴图、shininess）；`make_mesh` 负责创建、`draw_mesh` 负责绘制、`destroy_mesh` 负责释放——三函数生命周期，样板代码从此只写一次。

> **本仓库示例**　原例把网格的初始化和绘制写在 `class Mesh` 中。本例用 `struct Mesh` 保存绘制所需的数据，由 `make_mesh`、`draw_mesh` 和 `destroy_mesh` 分别创建、绘制和释放网格。下面会先讨论怎样给同类的多张贴图编号，再看本例只用一张漫反射贴图和一张镜面光贴图时的做法。

## 顶点与纹理结构体

既然我们知道了这个网格需要哪些数据，就可以定义一个顶点了。下面是本仓库示例 `main.cpp` 中的 `Vertex`。

```c++
struct Vertex {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 tex_coords;
};
```

我们将所有需要的向量储存到一个叫做 `Vertex` 的结构体中，我们可以用它来访问每个顶点属性。除了 `Vertex` 结构体之外，还可以将纹理数据整理到一个 `Texture` 结构体中。我们储存纹理的对象名和它的类型，比如 `texture_diffuse` 或 `texture_specular`。这样，一个网格即使有多张纹理，也能分清每张纹理的用途。

> **本仓库示例**　每个网格固定使用一张漫反射贴图和一张镜面贴图，两个对象名直接作为 `Mesh` 的字段保存。后面讨论渲染时，我们再看看怎样为数量不定的纹理命名。

知道了顶点和纹理的实现，我们可以开始定义网格的结构了（逐字取自示例）：

```c++
struct Mesh {
    GLuint vertex_array_object{0};
    GLuint vertex_buffer_object{0};
    GLuint element_buffer_object{0};
    GLsizei index_count{0};
    GLuint diffuse_map{0};
    GLuint specular_map{0};
    float shininess{32.0F};
};
```

几何部分（前四个字段）对应原文类中的私有渲染数据（`VAO/VBO/EBO`）与索引数量；材质部分（后三个字段）对应原文的 `vector<Texture> textures` 的简化版。一个 Mesh 就是一个**可以独立绘制的东西**。

```mermaid
flowchart LR
    A["顶点数组 vector of Vertex<br/>+ 索引数组"] -->|"make_mesh<br/>一次性上传"| B["VAO + VBO + EBO"]
    T["材质：diffuse / specular 贴图<br/>+ shininess"] --> M["Mesh"]
    B --> M
    M -->|"draw_mesh（每帧）"| C["绑纹理 + 绑 VAO<br/>glDrawElements"]
    M -->|"destroy_mesh（收尾）"| D["glDelete*<br/>先于 glfwTerminate"]
```

## 初始化

多亏了 `make_mesh`，我们现在有一大列的网格数据可以用于渲染。在此之前我们还必须配置正确的缓冲，并通过顶点属性指针定义顶点着色器的布局。现在你应该对这些概念都很熟悉了，但这次会稍微有一点变动：使用结构体中的顶点数据（逐字取自示例）：

```c++
Mesh make_mesh(const std::vector<Vertex>& vertices, const std::vector<GLuint>& indices,
               GLuint diffuse_map, GLuint specular_map, float shininess) {
    Mesh mesh{};
    mesh.diffuse_map = diffuse_map;
    mesh.specular_map = specular_map;
    mesh.shininess = shininess;
    mesh.index_count = static_cast<GLsizei>(indices.size());

    glGenVertexArrays(1, &mesh.vertex_array_object);
    glGenBuffers(1, &mesh.vertex_buffer_object);
    glGenBuffers(1, &mesh.element_buffer_object);

    glBindVertexArray(mesh.vertex_array_object);

    glBindBuffer(GL_ARRAY_BUFFER, mesh.vertex_buffer_object);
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

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, vertex_stride, nullptr);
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

代码应该和你所想的没什么不同，但有了 `Vertex` 结构体的帮助，事情变得非常优雅。

`std::vector<Vertex>` 的元素在内存中连续存放，因此可用 `vertices.data()` 和 `vertices.size() * sizeof(Vertex)` 上传整个数组。结构体成员之间及末尾可能有对齐填充；不能由“成员总共有八个 float”就推断所有配置下都紧密排列。

`sizeof(Vertex)` 给出包含填充的步长，`offsetof(Vertex, normal)` 与 `offsetof(Vertex, tex_coords)` 给出实际成员偏移。当前 GLM 1.0.1 / MinGW GCC 配置中，大小为 32 字节、两个偏移为 12 与 24 字节；代码使用查询结果而不是把这些数值写死。

> **重要：** `offsetof` 对标准布局类型有标准保证；对非标准布局类型是有条件支持的。不能仅因成员是 `glm::vec3` 或内部使用联合，就断定整个顶点类型不是标准布局。示例通过 `std::is_standard_layout_v<Vertex>` 和 `std::is_trivially_copyable_v<Vertex>` 明确检查上传布局的前提。若库配置改变导致断言失败，应重新设计可上传的顶点表示，而不是忽略诊断。见 [C++ 标准：布局与成员偏移](https://eel.is/c++draft/support.types.layout)。

增加属性时，需要同时更新 `Vertex`、顶点着色器输入与 VAO 的属性配置；实际步长和已有成员偏移由 `sizeof/offsetof` 计算，不需要另行手算。

> **进阶（VAO 与 EBO 的绑定关系）：** `glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo)` 发生在**某个 VAO 绑定期间**时，这个绑定会被记录进该 VAO 的状态——之后每次 `glBindVertexArray(vao)`，EBO 自动恢复。绑定某个 VAO 时解绑 EBO 会清空该 VAO 的元素缓冲绑定。核心配置下 VAO 0 不是可修改的 VAO，不应在绑定 0 时修改元素缓冲绑定；本例只解绑 VAO，不额外解绑 EBO。这就是 `make_mesh` 里「先绑 VAO、再绑 EBO」的顺序依据，也是为什么 `draw_mesh` 从不需要单独绑定 EBO。注意 VBO 没有这种记录：VAO 只存 attribute 指针（含它们引用的 VBO 绑定），不存「当前 GL_ARRAY_BUFFER 绑定」。

## 渲染

我们需要为网格定义最后一个函数，让它能够绘制自己。在真正渲染这个网格之前，我们需要先绑定相应的纹理，再调用 `glDrawElements`。然而，这实际上有些困难，我们一开始并不知道这个网格（如果有的话）有多少纹理、纹理是什么类型的。所以我们该如何在着色器中设置纹理单元和采样器呢？

为了解决这个问题，我们需要设定一个命名标准。每个漫反射纹理被命名为 `texture_diffuseN`，每个镜面贴图被命名为 `texture_specularN`。同一类型的编号 `N` 从 1 开始。假设一个网格有三张漫反射贴图和两张镜面贴图，那么它们分别对应 `texture_diffuse1` 到 `texture_diffuse3`，以及 `texture_specular1` 和 `texture_specular2`。如果把采样器放进材质结构体，还要在名称前加上 `material.`。

绘制前遍历网格的纹理列表。漫反射与镜面编号各从 1 开始，每取出一种贴图，只增加该种类型的编号。对列表中第 $i$ 张贴图（从 0 开始），用 `glActiveTexture(GL_TEXTURE0 + i)` 选纹理单元，用整数 `i` 设置对应的 sampler uniform，再用 `glBindTexture` 把其二维纹理对象绑定到该单元。纹理准备完毕后，再绑定 VAO 并调用 `glDrawElements`。这里的采样器编号、纹理单元索引与纹理对象名属于三个不同的数据。

> **补充（给采样器赋值）**　先用 `glUseProgram` 启用链接成功的目标程序，再向它的采样器位置写入单元编号。对默认 uniform 块中的采样器，若 `glGetUniformLocation` 返回 `-1`，检查名称、数组下标以及该变量是否仍处于活动状态。传入 `-1` 的 `glUniform1i` 调用会忽略这次赋值。[OpenGL 3.3 Core §2.11.4–2.11.5](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)

采样器要由着色器声明，并在着色器中明确怎样使用这些贴图。可绑定和采样的数量仍受纹理单元及着色阶段的资源限制。下面这份仓库摘录采用每类各一张贴图的接口。

> **重要：** 像这样的问题有很多种不同的解决方案。如果你不喜欢这个解决方案，你可以自己想一个解决办法。

本仓库采用了那个「另外的解决办法」——**每类贴图固定一张**：`Material` 着色器只有 `material.diffuse`/`material.specular` 两个采样器（与光照章节完全一致），`draw_mesh` 把两张贴图固定绑定到纹理单元 0/1（逐字取自示例）：

```c++
void draw_mesh(const Mesh& mesh) {
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, mesh.diffuse_map);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, mesh.specular_map);

    glBindVertexArray(mesh.vertex_array_object);
    glDrawElements(GL_TRIANGLES, mesh.index_count, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
}
```

这适用于本仓库的资产，每个材质的每种类型最多一张贴图。多贴图的绘制过程见本小节前半部分。

> **进阶（索引的真正价值）：** 本示例的索引是 0..35 顺序号，似乎多此一举——但它的价值在**共享顶点**时爆发：有硬边和独立 UV 的立方体通常有 24 个「位置-法线-UV 组合」。由 36 条三角形顶点记录改为 24 条记录和 36 个索引，可以省掉 12 条重复的顶点记录。同一角点在不同面上的法线或 UV 不同时，不能共用同一个索引。上一节 Assimp 给出的 `mFaces` 索引数组正是建模软件算好的共享索引；下一节 `process_mesh` 直接把它喂给 `make_mesh`，享受现成的顶点复用。

> **常见误解：** Mesh 应该写成带析构函数的 RAII 类，析构时自动 `glDelete*`。
> **纠正：** 析构函数**无法保证在 OpenGL 上下文销毁之后不运行**——Mesh 若是全局/静态对象，其析构可能发生在 `glfwTerminate()` 之后，`glDelete*` 在无上下文的线程上是未定义行为。教学示例里更稳妥的模式是**显式生命周期**：`destroy_mesh(mesh)` 在主循环结束后、`glfwDestroyWindow` 之前手动调用（本示例正是如此）。工程代码通常把所有 GL 资源收进一个「资源池」对象，保证它先于窗口析构——本质仍是显式控制销毁顺序。

示例用 Mesh 画**两个**东西：贴图箱子（漫反射 + 镜面贴图、shininess 32）与光源小立方体。从光照章节的 288-float 手写数组到 `std::vector<Vertex>` 的转换（逐字取自示例）：

```c++
    std::vector<Vertex> box_vertices;
    box_vertices.reserve(cube_vertices.size() / 8U);
    for (std::size_t offset{0}; offset < cube_vertices.size(); offset += 8U) {
        box_vertices.push_back(
            Vertex{glm::vec3{cube_vertices[offset], cube_vertices[offset + 1U],
                             cube_vertices[offset + 2U]},
                   glm::vec3{cube_vertices[offset + 3U], cube_vertices[offset + 4U],
                             cube_vertices[offset + 5U]},
                   glm::vec2{cube_vertices[offset + 6U], cube_vertices[offset + 7U]}});
    }

    // 索引就是 0..35 的顺序编号：立方体数据本身已按三角形展开，索引绘制保持一致性。
    std::vector<GLuint> box_indices(cube_vertices.size() / 8U, 0U);
    std::iota(box_indices.begin(), box_indices.end(), 0U);
```

`cube_vertices` 仍是光照章节那份 288-float 数组（数据零改动），按 8 个一组重新打包成 `Vertex`；索引用 `std::iota` 填成 0..35 的顺序号。两个 Mesh 各自持有独立的 GPU 对象（逐字取自示例）：

```c++
    // Mesh: 贴图箱子与光源小立方体共用同一份几何，各自持有独立的 GPU 对象。
    Mesh box_mesh{make_mesh(box_vertices, box_indices, diffuse_map, specular_map, 32.0F)};
    Mesh light_mesh{make_mesh(box_vertices, box_indices, 0U, 0U, 1.0F)};
```

光源小立方体复用同一份几何、不绑贴图（着色器不采样纹理，多绑定的两个句柄 0 只是多余状态，不产生影响）。主循环里画箱子只剩三步：设置 uniform、算 model 矩阵、`draw_mesh(box_mesh)`——对比上一章动辄几十行的循环体，封装的收益直观可见：

![](../img/03/02/mesh.png)

你可以在[这里](https://learnopengl.com/code_viewer_gh.php?code=includes/learnopengl/mesh.h)找到原文 `Mesh` 类的完整源代码。

我们刚定义的 Mesh 封装是我们之前讨论的很多话题的抽象结果。在下一节中，我们将创建一个模型，作为多个网格对象的容器，并真正地实现 Assimp 的加载接口。

## 练习

- 给 `Vertex` 加一个 `glm::vec3 tangent` 成员，同步修改着色器输入与 attribute 设置，使用 `sizeof/offsetof` 查询新的布局——体会布局约定一旦改动要动哪几处。
- 把 `light_mesh` 的 diffuse 换成一张 1×1 白色纹理（提示：`glTexImage2D` 宽高传 1），验证「多绑定纹理不采样无影响」的说法。
- 按原文的 `texture_diffuseN` 命名标准扩展 `Mesh`，支持一个网格多张漫反射贴图（`std::vector` + 循环拼接 uniform 名）。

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

运行时交互：按 **Esc**（退出键）退出程序。场景为自动动画——贴图箱子（`assets/textures/container_*.ppm`）绕斜轴自转，右上点光源（白色小立方体）位置固定。

## 本章整体回顾

本节把散装 GPU 样板收拢成一个抽象：

- **局部（Vertex/Mesh 结构体）**：顶点从裸 float 变成结构体，布局在类型里自描述；Mesh 打包 VAO/VBO/EBO + 索引数 + 材质三件套。顶点数组连续，可以整块上传；成员偏移用 `offsetof`、步长用 `sizeof`，通过类型特征断言检查布局前提。
- **局部（三函数生命周期）**：`make_mesh` 上传一次、`draw_mesh` 绘制一条龙、`destroy_mesh` 在上下文销毁前显式释放；VAO 记录 attribute 布局与 EBO 绑定。
- **整体（最后一块缺口）**：Mesh 解决了「一份几何怎么画」，但模型文件里有**几十个 mesh、每个带不同材质**——谁来挨个调用 `make_mesh` 并管理它们？下一节的 **Model** 沿 aiNode 节点树递归遍历，把整个模型文件变成 `std::vector<Mesh>`，并从 aiMaterial 读取贴图路径完成加载。

下一节：[Model](03_model.md)
