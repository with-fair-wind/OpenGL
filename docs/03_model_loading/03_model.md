# 模型（Model）

| 项目 | 内容 |
| --- | --- |
| 原文 | [Model](https://learnopengl.com/Model-Loading/Model) |
| 作者 | JoeyDeVries |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/03%20Model%20Loading/03%20Model/) |
| 本仓库示例 | [`apps/03_model_loading/03_model/`](../../apps/03_model_loading/03_model/) |
| 翻译 | Krasjet |
| 校对 | [AoZhang](https://github.com/SuperAoao) |

现在是时候接触 Assimp 并创建实际的加载和转换代码了。这个教程的目标是创建另一个封装来完整地表示一个模型，或者说是包含多个网格、多个纹理的模型。一个包含木制阳台、塔楼、甚至游泳池的房子可能仍会被加载为一个模型。我们会使用 Assimp 来加载模型，并将它转换至多个在[上一节](02_mesh.md)中创建的 `Mesh` 对象。

**一句话核心：** Model = `std::vector<Mesh>` + 模型目录 + 纹理缓存；`load_model` 导入 aiScene → `process_node` 递归节点树 → `process_mesh` 转换单个 mesh（几何 + 材质贴图 + 回退）——文件到可渲染对象只需一次调用。

> **本仓库示例**　原例用 `class Model` 封装导入和绘制。本例用 `struct Model` 保存网格和模型目录，由 `load_model`、`process_node` 和 `process_mesh` 完成导入、节点遍历和网格转换。`load_material_textures` 枚举漫反射和镜面贴图，`draw_model` 负责绘制，`destroy_model` 统一释放资源。以下摘录均来自 `03_model/main.cpp`，两个场景共用。

## 加载流程全景

```mermaid
flowchart TB
    A["load_model(model, path, program)<br/>Importer.ReadFile + 后处理"] --> B["model.directory<br/>= path 的父目录"]
    B --> C["process_node(root)<br/>递归 aiNode 树"]
    C --> D["process_node(node)<br/>处理本节点引用的每个 mesh"]
    D --> E["process_mesh<br/>顶点/索引/材质"]
    E --> F1["几何：aiMesh → vector of Vertex + 索引"]
    E --> F2["材质：按类型逐槽取路径<br/>→ 查缓存 → 未命中时加载"]
    E --> F3["回退：无此类贴图 → 1x1 纯色纹理<br/>shininess ← MTL 的 Ns"]
    F1 --> G["make_mesh(...)<br/>→ Mesh 进 model.meshes"]
    F2 --> G
    F3 --> G
    D -->|"递归处理子节点"| D
    G --> H["渲染循环<br/>draw_model → 逐网格设置变换并调用 draw_mesh"]
```

事不宜迟，我会先把 `Model` 的结构给你。

```cpp
/** @brief 同一模型中的文件纹理按规范化路径共享，纯色回退单独持有。 */
struct Model {
    std::vector<Mesh> meshes;
    std::filesystem::path directory;
    std::unordered_map<std::string, GLuint> textures_loaded;
    std::vector<GLuint> fallback_textures;
    std::size_t cache_hits{0U};
    Model() = default;
    Model(const Model&) = delete;
    Model& operator=(const Model&) = delete;
};
```

`Model` 包含了一个 `Mesh` 对象的 vector（译注：这里指的是 C++ 中的 vector 模板类，之后遇到均不译）。原例的构造函数需要我们给它一个文件路径，在构造函数中，它会直接通过 `loadModel` 来加载文件。本例在创建对象后调用 `load_model`，其余函数将会处理 Assimp 导入过程中的一部分，我们很快就会介绍它们。我们还将储存文件所在的目录，在之后加载纹理的时候还会用到它。

`draw_model` 函数没有什么特别之处，基本上就是遍历所有网格，并调用它们各自的绘制函数。每次绘制之前，我们还会设置这个网格的模型矩阵。

```cpp
/** @brief 遍历网格，节点变换在应用的整体变换之前作用于顶点。 */
void draw_model(const Model& model, GLuint program, const glm::mat4& world) {
    glUseProgram(program);
    for (const Mesh& mesh : model.meshes) {
        const glm::mat4 transform{world * mesh.transform};
        // OpenGL: 按 GLM 列主序写入当前程序的变换矩阵。
        glUniformMatrix4fv(glGetUniformLocation(program, "model"), 1, GL_FALSE,
                           glm::value_ptr(transform));
        draw_mesh(mesh, program);
    }
}
```

## 导入 3D 模型到 OpenGL

要想导入一个模型，并将它转换到我们自己的数据结构中的话，首先我们需要包含 Assimp 对应的头文件。

```cpp
#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
```

首先需要调用的函数是 `load_model`。在 `load_model` 中，我们使用 Assimp 来加载模型至 Assimp 的一个叫做 **scene** 的数据结构中。你可能还记得在模型加载章节的[第一节](01_assimp.md)教程中，这是 Assimp 数据接口的根对象。一旦我们有了这个场景对象，我们就能访问到加载后的模型中所有所需的数据了。

Assimp 很棒的一点在于，它抽象掉了加载不同文件格式的技术细节，只需要一行代码就能完成文件的读取。

```cpp
    const aiScene* scene{importer.ReadFile(path.generic_string(), import_flags)};
```

我们首先声明了 Assimp 命名空间内的一个 `Importer`，之后调用了它的 `ReadFile` 函数。这个函数需要一个文件路径，它的第二个参数是一些**后处理**（Post-processing）的选项。除了加载文件之外，Assimp 允许我们设定一些选项来强制它对导入的数据做一些额外的计算或操作。通过设定 `aiProcess_Triangulate`，我们告诉 Assimp，如果模型中有多边形面，它需要将这些面拆成三角形。点和线会保留。`aiProcess_FlipUVs` 将在处理的时候翻转 y 轴的纹理坐标。你可能还记得我们在[纹理](../01_getting_started/06_textures.md)教程中说过图像的方向问题。本例选择在加载图像时翻转，所以保持 UV 不变。

下面还有几个比较有用的选项。

- `aiProcess_GenNormals` 在模型不包含法向量时生成面法线。本例选用 `aiProcess_GenSmoothNormals` 来生成平滑法线。
- `aiProcess_SplitLargeMeshes` 将比较大的网格分割成更小的子网格。如果你的渲染有最大顶点数限制，只能渲染较小的网格，那么它会非常有用。
- `aiProcess_OptimizeMeshes` 和上个选项目的相反，它会尝试将多个兼容的小网格拼接为一个大的网格，减少绘制调用。

Assimp 提供了很多有用的后处理指令，你可以在[这里](https://github.com/assimp/assimp/blob/v5.4.3/include/assimp/postprocess.h)找到全部的指令。实际上使用 Assimp 加载模型是非常容易的。困难的是之后使用返回的场景对象将加载的数据转换到一个 `Mesh` 对象的数组。

完整的 `load_model` 函数将会是这样的。

```cpp
/** @brief 用目标程序验证材质接口，成功后模型不再依赖 Assimp 的场景内存。 */
bool load_model(Model& model, const std::filesystem::path& path, GLuint program) {
    destroy_model(model);
    Assimp::Importer importer;

    // Assimp: 后处理与 01_assimp 相同；不使用 aiProcess_FlipUVs，
    // 因为纹理统一由 stbi_set_flip_vertically_on_load(1) 翻转，后处理再翻会二次翻转。
    constexpr unsigned int import_flags{aiProcess_Triangulate | aiProcess_GenSmoothNormals |
                                        aiProcess_JoinIdenticalVertices | aiProcess_OptimizeMeshes};
    const aiScene* scene{importer.ReadFile(path.generic_string(), import_flags)};
    if (scene == nullptr || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) != 0U ||
        scene->mRootNode == nullptr) {
        std::cerr << "Failed to import model: " << path << ": " << importer.GetErrorString()
                  << '\n';
        return false;
    }

    model.directory = path.parent_path();
    if (!process_node(model, scene->mRootNode, scene, glm::mat4{1.0F}, program)) {
        std::cerr << "Failed to prepare triangle meshes: " << path << '\n';
        destroy_model(model);
        return false;
    }
    if (model.meshes.empty()) {
        std::cerr << "No triangle faces in model: " << path << '\n';
        return false;
    }
    std::cout << path.filename() << ": " << model.meshes.size() << " meshes, "
              << model.textures_loaded.size() << " uploads, " << model.cache_hits << " cache hits, "
              << model.fallback_textures.size() << " fallbacks\n";
    return true;
}
```

在我们加载了模型之后，我们会检查场景和它的根节点指针是否为空，并且检查场景的 `AI_SCENE_FLAGS_INCOMPLETE` 标记，来查看返回的数据是否完整。如果遇到了这些错误，我们会通过导入器的 `GetErrorString` 函数取得错误信息，报告错误并返回。我们还要获取模型文件所在的目录，本例用 `std::filesystem::path::parent_path` 来完成这一步。

> **注意：** `Importer` 是 `load_model` 的局部变量。函数返回时，导入器会释放它所拥有的 `aiScene`。在这之前，`process_mesh` 已经把顶点和索引上传到 OpenGL 缓冲，并为材质准备好纹理。`Model` 中的每个 `Mesh` 保存的是绘制所需的对象句柄、索引数量和材质参数。渲染时不再访问 `aiScene` 中的指针。

如果什么错误都没有发生，我们希望处理场景中的所有节点，所以我们将第一个节点（根节点）传入递归的 `process_node` 函数。

### 递归节点树

因为每个节点都可能包含多个子节点，我们希望首先处理参数中的节点，再继续处理该节点所有的子节点，以此类推。这正符合一个递归结构，所以我们将定义一个递归函数。递归函数在做一些处理之后，使用不同的参数**递归**调用这个函数自身，直到某个条件被满足，停止递归。在我们的例子中，处理完没有子节点的节点就可以返回了。当根节点的调用返回时，所有节点都已处理完毕。

你可能还记得 Assimp 的结构中，每个节点包含了一系列的网格索引，每个索引指向场景对象中的那个特定网格。我们接下来就想去获取这些网格索引，获取每个网格，处理每个网格，接着对每个节点的子节点重复这一过程。`process_node` 函数的内容如下。

```cpp
/** @brief 先处理本节点引用的场景网格，再递归进入子节点。 */
bool process_node(Model& model, const aiNode* node, const aiScene* scene, const glm::mat4& parent,
                  GLuint program) {
    const glm::mat4 transform{parent * to_glm_mat4(node->mTransformation)};
    for (unsigned int slot{0U}; slot < node->mNumMeshes; ++slot) {
        const aiMesh* mesh{scene->mMeshes[node->mMeshes[slot]]};
        if (!process_mesh(model, mesh, scene, transform, program))
            return false;
    }
    for (unsigned int child{0U}; child < node->mNumChildren; ++child) {
        if (!process_node(model, node->mChildren[child], scene, transform, program))
            return false;
    }
    return true;
}
```

我们首先检查每个节点的网格索引，并索引场景的 `mMeshes` 数组来获取对应的网格。返回的网格将会传递到 `process_mesh` 函数中，它会将构建好的 `Mesh` 对象存储在 `meshes` 列表中，并返回处理是否成功。

本节点的所有网格都被处理之后，我们会遍历节点的所有子节点，并对它们调用相同的 `process_node` 函数。当一个节点不再有任何子节点之后，这个函数将会停止执行。

> **重要：** 认真的读者可能会发现，我们可以基本上忘掉处理任何的节点，只需要遍历场景对象的所有网格，就不需要为了索引做这一堆复杂的东西了。我们仍这么做的原因是，使用节点的最初想法是在网格之间定义一个**父子关系**。通过这样递归地遍历这层关系，我们就能让一个节点成为另一个节点的父节点了。这个系统的一个使用案例是，当你想位移一个汽车的网格时，你可以保证它的所有子网格（比如引擎网格、方向盘网格、轮胎网格）都会随着一起位移。这样的系统能够用父子关系很容易地创建出来。
>
> 如果你想对你的网格数据有更多的控制，通常都建议使用这种方法。这种节点间的关系毕竟是由创建了这个模型的艺术家所定义的。本例在导入时累乘父节点和当前节点的变换，保存在每个网格中。绘制时再乘上模型的整体变换。这里保留了静态层级的结果。若同一网格被多个节点引用，本例会为每次引用各建一份几何缓冲。可供逐帧编辑的节点树并未保留。

下一步就是将 Assimp 的数据解析到上一节中创建的 `Mesh` 结构中。

### 从 Assimp 到网格

将一个 `aiMesh` 对象转化为我们自己的网格对象并不困难。我们要做的只是访问网格的相关属性并将它们储存到我们自己的对象中。处理网格的过程主要有三部分，获取所有的顶点数据，获取网格的索引，并获取相关的材质数据。处理后的数据将会储存在三个 vector 当中，我们会利用它们构建一个 `Mesh` 对象。下面按顺序看 `process_mesh` 的各部分。

获取顶点数据非常简单。我们遍历网格中的所有顶点（使用 `mesh->mNumVertices` 来获取顶点数）。在每次迭代中，我们希望使用所有的相关数据填充一个 `Vertex` 结构体，并将它加到顶点数组中。

顶点的位置是这样处理的。

```cpp
        Vertex vertex{};
        vertex.position =
            glm::vec3{mesh->mVertices[index].x, mesh->mVertices[index].y, mesh->mVertices[index].z};
```

注意，为了传输 Assimp 的数据，我们用 x、y、z 三个分量构造了一个 `glm::vec3`。原因是 Assimp 对向量、矩阵、字符串等都有自己的一套数据类型，它们并不能直接转换到 GLM 的数据类型中。

> **重要：** Assimp 将它的顶点位置数组叫做 `mVertices`，这其实并不是那么直观。

处理法线的步骤也是差不多的。

```cpp
        // Assimp: 请求为缺法线的三角形生成平滑法线，防御式判空避免解引用空指针。
        if (mesh->mNormals != nullptr) {
            const aiVector3D& normal{mesh->mNormals[index]};
            vertex.normal = glm::vec3{normal.x, normal.y, normal.z};
        }
```

纹理坐标的处理也大体相似，但 Assimp 默认允许一个模型在一个顶点上有最多 8 组不同的纹理坐标。我们不会用到那么多，我们只关心第一组纹理坐标。我们同样也想检查网格是否真的包含了纹理坐标（可能并不会一直如此）。

```cpp
        // Assimp: 一个 mesh 可有多组 UV，OpenGL 侧只取第 0 组；缺 UV 时保持 (0, 0)。
        if (mesh->mTextureCoords[0] != nullptr) {
            const aiVector3D& tex_coord{mesh->mTextureCoords[0][index]};
            vertex.tex_coords = glm::vec2{tex_coord.x, tex_coord.y};
        }
        vertices.push_back(vertex);
```

`vertex` 结构体现在已经填充好了需要的顶点属性，我们会在迭代的最后将它压入 `vertices` 这个 vector 的尾部。这个过程会对网格中的每个顶点都重复一遍。

### 索引

Assimp 的接口定义了每个网格都有一个面（Face）数组，每个面代表了一个图元。一个面包含了多个索引，它们定义了在每个图元中，我们应该绘制哪个顶点、以什么顺序绘制。

所以如果我们遍历所有的面，并储存面的索引到 `indices` 这个 vector 中就可以了。外层循环按 `mNumFaces` 遍历 `mFaces`，内层按每个面的 `mNumIndices` 遍历 `mIndices`。这些索引指向当前网格的顶点。这里仅绘制三角形，跳过点和线。

```cpp
    std::vector<GLuint> indices;
    indices.reserve(static_cast<std::size_t>(mesh->mNumFaces) * 3U);
    for (unsigned int face_index{0U}; face_index < mesh->mNumFaces; ++face_index) {
        const aiFace& face{mesh->mFaces[face_index]};
        if (face.mNumIndices != 3U)
            continue;
        for (unsigned int corner{0U}; corner < face.mNumIndices; ++corner) {
            indices.push_back(face.mIndices[corner]);
        }
    }

    if (indices.empty())
        return true;
```

这里返回 `true` 表示可以继续处理下一个网格。`03_model` 把节点变换和可绘制的网格一起保存，之后直接遍历这个列表，因此可以跳过空网格。对照[第一篇的节点遍历](01_assimp.md#上传与渲染遍历节点树)，那里绘制时仍要按场景下标查找网格，所以保留空槽。两种做法都会在整个模型没有三角形时报告 `No triangle faces in model`。

遍历完所有的面之后，我们现在有了一系列的顶点和索引数据，它们可以上传到 VBO 和 EBO，通过 `glDrawElements` 函数来绘制网格。然而，为了结束这个话题，并且给网格添加一些细节，我们还需要处理网格的材质。

### 材质

和节点一样，一个网格只包含了一个指向材质对象的索引。如果想要获取网格真正的材质，我们还需要索引场景的 `mMaterials` 数组。网格材质索引位于它的 `mMaterialIndex` 属性中。它是无符号数，0 也是有效索引，所以我们用场景中的材质数量检查它是否越界。

```cpp
    if (mesh->mMaterialIndex >= scene->mNumMaterials) {
        std::cerr << "Invalid material index\n";
        return false;
    }
    const aiMaterial* material{scene->mMaterials[mesh->mMaterialIndex]};

    std::vector<Texture> textures;
    if (!load_material_textures(model, *material, texture_kind::diffuse, textures) ||
        !load_material_textures(model, *material, texture_kind::specular, textures)) {
        return false;
    }
```

我们首先从场景的 `mMaterials` 数组中获取 `aiMaterial` 对象。接下来我们希望加载网格的漫反射和镜面光贴图。一个材质对象的内部对每种纹理类型都存储了一个纹理位置数组。不同的纹理类型都以 `aiTextureType_` 为前缀。我们使用一个叫做 `load_material_textures` 的工具函数来从材质中获取纹理。这个函数将每个槽位对应的 `Texture` 结构体追加到网格的 `textures` 这个 vector 的尾部。

我们首先通过 `GetTextureCount` 函数检查储存在材质中纹理的数量，这个函数需要一个纹理类型。我们会使用 `GetTexture` 获取每个纹理的文件位置，它会将结果储存在一个 `aiString` 中。我们接下来使用另外一个叫做 `create_texture` 的工具函数，它会用 `stb_image.h` 加载一个纹理并返回该纹理的 ID。如果你不确定这样的代码是如何写出来的话，可以查看[完整代码](../../apps/03_model_loading/03_model/main.cpp)。下面一节会给出加入缓存后的完整循环。

> **补充（贴图类型与容量）**　[Assimp 5.4.3 材质接口](https://github.com/assimp/assimp/blob/v5.4.3/include/assimp/material.h)还可能返回内嵌纹理引用，需要从场景取得数据。本例支持外部二维图像，只使用第 0 组 UV。和上一节一样，着色器最多使用三张漫反射和两张镜面贴图，多张时按 UV 分区展示。遇到缺少的采样器会报告错误。这里没有实现各文件格式的纹理混合运算。

> **重要：** 注意，我们假设了模型文件中纹理文件的路径是相对于模型文件的本地（Local）路径，比如说与模型文件处于同一目录下。我们可以将纹理位置拼接到之前在 `load_model` 中获取的目录上，来获取完整的纹理路径。例如 `box_diffuse.ppm` 会在 `assets/models/stage/` 下查找。`GetTexture` 只返回材质中的引用，拼接目录由应用完成。
>
> 在网络上找到的某些模型会对纹理位置使用绝对（Absolute）路径，这就不能在每台机器上都工作了。在这种情况下，你可能需要手动修改这个文件，来让它对纹理使用本地路径（如果可能的话）。

最后读取高光指数（MTL 的 `Ns`），读取失败或数值不大于零时用 32。我们将三组数据交给 `make_mesh`，保存节点变换，再像上一节一样为每个槽位查找采样器。

```cpp
    float shininess{32.0F};
    if (material->Get(AI_MATKEY_SHININESS, shininess) != aiReturn_SUCCESS || !(shininess > 0.0F)) {
        shininess = 32.0F;
    }
    model.meshes.push_back(make_mesh(vertices, indices, std::move(textures), shininess));
    Mesh& result{model.meshes.back()};
    result.transform = transform;
    return prepare_material(result, program);
```

这就是使用 Assimp 导入模型的全部了。

**本仓库补充**　材质没有声明漫反射贴图时，取 `Kd` 生成 1×1 纯色纹理，读不到颜色时用白色。没有声明镜面贴图时，本例用黑色关闭高光，不再使用 `Ks` 常量。这样着色器就能照常采样。若声明了外部贴图却读不到文件，程序会报告路径并停止导入，以免掩盖资源错误。

> **进阶（1×1 回退纹理与 mipmap 完整性）：** **1×1 纹理的基础层本身就可以构成完整 mip 链。** 按 [OpenGL 3.3 规范 §3.8.11、§3.8.14](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)，mip 链缩小到 1×1 即结束；本例在默认基础层 0 定义了 1×1 RGB 图像，即使使用 `GL_LINEAR_MIPMAP_LINEAR` 也不会因此不完整。`create_solid_texture` 使用 `GL_LINEAR` 足以表达纯色采样。较大的纹理若只定义基础层却选择需要 mipmap 的过滤模式，才需要补齐所需层级、限制层级范围，或改用不需要 mipmap 的过滤模式。

## 重大优化：纹理去重

这还没有完全结束，因为我们还想做出一个重大的（但不是完全必须的）优化。大多数场景都会在多个网格中重用部分纹理。还是想想一个房子，它的墙壁有着花岗岩的纹理。这个纹理也可以被应用到地板、天花板、楼梯、桌子，甚至是附近的一口井上。加载纹理并不是一个低开销的操作，如果各网格独立加载纹理，即便同样的纹理已经被加载过很多遍了，对每个网格仍会加载并生成一个新的纹理。这很快就会变成模型加载实现的性能瓶颈。

所以为了解决这个问题，我们会将所有加载过的文件纹理集中储存。每当我们想加载一个纹理的时候，首先去检查它有没有被加载过。如果有的话，我们会直接使用那个纹理，并跳过整个加载流程，来为我们省下很多处理时间。为了能够比较纹理，我们还需要储存它们的路径。

原例给 `Texture` 添加 `path` 字段，接下来将所有加载过的纹理储存在 `Model` 的另一个 vector 中。这里用 `textures_loaded` 这张表直接把路径映射到纹理 ID，范围同样是一个模型。

之后，在 `load_material_textures` 函数中，我们希望将纹理的路径与储存在 `textures_loaded` 中的记录进行比较，看看当前纹理的路径是否与其中的一个相同。如果是的话，则跳过纹理加载和生成的部分，直接使用找到的纹理对象。更新后的函数如下。

```cpp
bool load_material_textures(Model& model, const aiMaterial& material, texture_kind kind,
                            std::vector<Texture>& textures) {
    const bool diffuse{kind == texture_kind::diffuse};
    const aiTextureType type{diffuse ? aiTextureType_DIFFUSE : aiTextureType_SPECULAR};
    const unsigned int count{material.GetTextureCount(type)};
    if (count == 0U) {
        aiColor3D color{0.0F, 0.0F, 0.0F};
        if (diffuse && material.Get(AI_MATKEY_COLOR_DIFFUSE, color) != aiReturn_SUCCESS) {
            color = aiColor3D{1.0F, 1.0F, 1.0F};
        }
        const GLuint id{create_solid_texture({color.r, color.g, color.b})};
        if (id == 0U) {
            std::cerr << "Failed to create fallback texture\n";
            return false;
        }
        model.fallback_textures.push_back(id);
        textures.push_back({id, kind});
        return true;
    }
    for (unsigned int slot{0U}; slot < count; ++slot) {
        aiString path{};
        if (material.GetTexture(type, slot, &path) != aiReturn_SUCCESS || path.length == 0U ||
            path.C_Str()[0] == '*') {
            std::cerr << "Expected external texture at slot " << slot << ": " << path.C_Str()
                      << '\n';
            return false;
        }
        const std::string key{(model.directory / path.C_Str()).lexically_normal().generic_string()};
        const auto found{model.textures_loaded.find(key)};
        if (found != model.textures_loaded.end()) {
            // 只复用像素对象。类型和采样器位置属于当前网格的槽位。
            textures.push_back({found->second, kind});
            ++model.cache_hits;
            continue;
        }
        const GLuint id{create_texture(key)};
        if (id == 0U)
            return false;
        model.textures_loaded.emplace(key, id);
        textures.push_back({id, kind});
    }
    return true;
}
```

比如包身的材质写的是 `pine.ppm`，翻盖写的是 `./pine.ppm`。将它们分别与模型目录拼接并执行 `lexically_normal()` 后，两次查找会得到相同的键。这样就省去了重复的图像解码和上传。

沿着[背包材质文件](../../assets/models/trail_pack/trail_pack.mtl)再查一次。假设先读包身 `canvas`，空缓存会新增漫反射贴图 `pine.ppm` 和镜面贴图 `woven.ppm`。接着读翻盖 `flap`，两次查找都命中。两个网格仍然各有两条贴图引用，绘制时也各自绑定贴图。把它们放在一起统计，四次引用只需解码、上传两次。

网格只借用纹理对象。模型销毁时先释放各网格的几何缓冲，再逐个删除缓存中的纹理以及单独创建的纯色纹理。导入中途出错也走同一条清理路径。

```cpp
/** @brief 释放所有已取得的资源，包含导入中途失败时建立的部分模型。 */
void destroy_model(Model& model) {
    for (Mesh& mesh : model.meshes)
        destroy_mesh(mesh);
    model.meshes.clear();
    for (const auto& entry : model.textures_loaded)
        glDeleteTextures(1, &entry.second);
    model.textures_loaded.clear();
    for (const GLuint id : model.fallback_textures)
        glDeleteTextures(1, &id);
    model.fallback_textures.clear();
    model.cache_hits = 0U;
}
```

> **补充（同一张图的不同用途）**　复用的是上传后的纹理对象。即使两个材质槽指向同一文件，也应当为每个槽单独记录它的用途，不能把第一次加载时的贴图类型直接套给后面的槽。

> **进阶（什么时候可以共用一张图）：** **路径相同还要看上传方式是否相同。** 本例对文件纹理采用相同的翻转、解码和内部格式，所以在模型内用路径作键。若颜色图要用 sRGB 内部格式，高光数据要用线性格式，缓存键就要包含这项区别。路径的词法规范化只处理多余的路径分量，不会识别符号链接或所有大小写别名。

> **注意：** 有些版本的 Assimp 在使用调试版本或者使用 IDE 的调试模式下加载模型会非常缓慢，所以在遇到缓慢的加载速度时，可以试试使用发布版本。

你可以在[这里](https://learnopengl.com/code_viewer_gh.php?code=includes/learnopengl/model.h)找到优化后 `Model` 类的完整源代码。

## 和箱子模型告别

所以，让我们导入一个由真正的艺术家所创造的模型，替代我这个天才的作品（你要承认，这些箱子可能是你看过的最漂亮的立方体了），测试一下我们的实现吧。由于我不想让我占太多的功劳，我会偶尔让别的艺术家也加入我们，这次我们将会加载由 Berk Gedik 设计的[吉他生存背包](https://sketchfab.com/3d-models/survival-guitar-backpack-low-poly-799f8c4511f84fab8c3f12887f7e6b36)（Survival Guitar Backpack）。原作者稍微修改了材质和路径，这样便可与我们的模型加载代码兼容。这个模型被输出为一个 .obj 文件以及一个 .mtl 文件，.mtl 文件引用了模型的漫反射、镜面光和法线贴图（这个会在后面学习到），你可以在[这里](https://learnopengl-cn.github.io/data/backpack.zip)下载到稍微修改之后的模型，注意，我们不会用到它的一些额外的纹理类型，并且所有的纹理和模型文件应该位于同一个目录下，以供加载纹理。

> **重要：** 你从中文站下载到的版本是修改过的版本，每个纹理的路径都被修改为了本地的相对路径。解压时要保留这些相对路径。

现在在原例的代码中，声明一个 `Model` 对象，将模型的文件位置传入。接下来模型应该会自动加载并（如果没有错误的话）在渲染循环中使用它的 `Draw` 函数来绘制物体，这样就可以了。调用方不再需要自己处理缓冲分配、属性指针和渲染指令，只需要一行调用就可以了。接下来如果你创建一系列着色器，其中片段着色器仅仅输出物体的漫反射纹理颜色，最终的结果看上去会是这样的。

![](../img/03/03/model_diffuse.png)

你可以在[这里](https://learnopengl.com/code_viewer_gh.php?code=src/3.model_loading/1.model_loading/model_loading.cpp)找到完整的源码。注意这个背包的贴图方向，我们通过 `stb_image.h` 来垂直翻转纹理。如果加载图像时没有这样做，也没有翻转 UV，纹理就会显得上下颠倒。

我们可以变得更有创造力一点，根据我们之前在[光照](../02_lighting/05_light_casters.md)教程中学过的知识，引入两个点光源到渲染方程中，结合镜面光贴图，我们能得到很惊人的效果。

![](../img/03/03/model_lighting.png)

甚至我都必须要承认这个可能是比一直使用的箱子要好看多了。使用 Assimp，你能够加载互联网上的无数模型。有很多资源网站都提供了多种格式的免费 3D 模型供你下载。但还是要注意，有些模型会不能正常地载入，纹理的路径会出现问题，或者 Assimp 并不支持它的格式。

**本仓库实测**　上面两张图来自教程原例。为了让你直接运行，本例另做了一个[多部件背包](../../assets/models/trail_pack/README.md)，并保留了原有的舞台。两个模型在进入渲染循环前一起加载。

```cpp
    const std::filesystem::path root{std::filesystem::path{OPENGL_LAB_ASSET_ROOT} / "models"};
    Model pack{};
    Model stage{};
    if (!load_model(pack, root / "trail_pack/trail_pack.obj", object_program) ||
        !load_model(stage, root / "stage/stage.obj", object_program)) {
        destroy_model(pack);
        destroy_model(stage);
        glDeleteProgram(light_program);
        glDeleteProgram(object_program);
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_FAILURE;
    }
```

第 1 页左边只输出漫反射贴图颜色，右边叠加暖色主光和冷色补光。看包扣的高光，再看侧袋的明暗。几何、相机和 UV 都没有变。这里用两个点光源的位置计算光照方向，为了方便比较材质，没有加入距离衰减。下面是两页共用的片段着色器光照函数和 `main`。

```glsl
vec3 shade(PointLight lamp, vec3 base, vec3 gloss)
{
    vec3 norm = normalize(normal);
    vec3 light_dir = normalize(lamp.position - frag_pos);
    float diff = max(dot(norm, light_dir), 0.0);
    vec3 reflect_dir = reflect(-light_dir, norm);
    float spec = diff > 0.0 ? pow(max(dot(normalize(view_pos - frag_pos), reflect_dir), 0.0),
                                  material.shininess) : 0.0;
    return (lamp.ambient + lamp.diffuse * diff) * base + lamp.specular * spec * gloss;
}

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
    vec3 color = shade(light, base, gloss) + shade(fill_light, base, gloss);
    frag_color = vec4(diffuse_only ? base : color, 1.0);
}
```

![本仓库实测，背包的漫反射贴图与双光源](../img/03/03/trail_pack.png)

按 **空格** 切到第 2 页。`assets/models/stage/stage.obj` 中有三个网格，分别走下面三条材质处理路径。

| mesh | 材质 | 考察点 |
| --- | --- | --- |
| ground（地面四边形） | 仅有漫反射贴图（棋盘格，UV 放大 8 倍平铺） | GL_REPEAT 平铺、无镜面贴图的回退 |
| box（箱子） | 漫反射 + 镜面贴图 | 从同一材质分别读取漫反射和镜面贴图 |
| octa（八面体） | 纯色材质，**无任何贴图**，顶点不写法线 | Kd 回退路径、GenSmoothNormals 生成法线 |

渲染循环每帧对两个视口分别调用前面介绍的 `draw_model`。设置好本侧使用的程序后，左边将 `diffuse_only` 设为真，右边设为假。下面两处摘录分别是选择显示方式和绘制当前模型。

```cpp
            glUseProgram(object_program);
            glUniform1i(glGetUniformLocation(object_program, "diffuse_only"), side == 0);
```

```cpp
            draw_model(show_pack ? pack : stage, object_program, glm::mat4{1.0F});
```

控制台输出如实记录了加载过程：

```text
"trail_pack.obj": 29 meshes, 6 uploads, 52 cache hits, 0 fallbacks
"stage.obj": 3 meshes, 3 uploads, 0 cache hits, 3 fallbacks
```

背包每个网格引用两张图，58 次引用中只上传了 6 张文件纹理，其余 52 次都命中缓存。舞台的地面缺少镜面贴图，八面体两种贴图都没有，所以共生成 3 张回退纹理。下面是舞台实测画面，只有右侧的光照会随点光源环绕而变化。

![](../img/03/03/model.png)

> **常见误解：** 模型文件中的顶点天然就是世界坐标。
> **纠正：** 导入的顶点处于模型或网格的局部坐标约定中；它与应用世界坐标的关系由节点变换和应用设置的 model 矩阵决定。本资源的节点变换为单位阵，示例又使用恒等 model，数值才与世界坐标相同。更换资源时应检查节点树；存在节点变换时应按层级累乘，法线还需对应的逆转置变换，不能只对位置应用矩阵。

> **进阶（渲染一个模型要多少次绘制调用）：** **共享贴图节省上传，绘制次数仍取决于网格和视口。** 每个视口中，背包要调用 29 次 `draw_mesh`，舞台要调用 3 次。左右两侧合计分别是 58 次和 6 次，舞台右侧还要画一次光源标记。材质和状态兼容的网格可以考虑合批，重复出现的几何体还可以使用实例化渲染。

### 延伸阅读

- [如何将 Wavefront(.obj) 模型纹理加载到 OpenGL](https://www.youtube.com/watch?v=4DQquG_o-Ac)：由 Matthew Early 制作的如何在 Blender 中设置 3D 模型的视频教程，让它们可以直接在当前的模型加载器下正确工作（因为我们选择的纹理设置并不总能做到开箱即用）。

## 练习

[英文原文](https://learnopengl.com/Model-Loading/Model)另有一道练习，请用两盏点光源重现最后一幅背包场景。可以先独立完成，再对照[参考程序](https://learnopengl.com/code_viewer.php?code=model_loading/model-exercise1)、[着色器](https://learnopengl.com/code_viewer.php?code=model_loading/model-exercise1-shaders)和本仓库第 1 页右侧的暖光、冷光组合。

下面是本仓库为 `03_model` 补充的练习。修改材质文件时，请在资源副本中实验。

- 在 `process_node` 中打印每个节点的 `mTransformation` 和累积变换，检查 `stage.obj` 导入后是否都为单位矩阵。
- 选择舞台场景，把传给 `draw_model` 的第三个参数 `world` 从单位矩阵换成随时间绕 Y 轴旋转的矩阵，观察「地面转起来」的效果。再选定一个角度，比较把同一个变换预先应用到顶点和法线与绘制时使用 `world * mesh.transform` 的结果，注意别把变换应用两次。
- 把 `stage.mtl` 里 `octa_plain` 的 `Kd` 改成别的颜色（如 `1.0 0.2 0.2`），重新运行验证回退纹理的颜色来源。
- 在 `load_material_textures` 中打印每次查找的路径和对象名，验证包身与翻盖确实共用一张图。再试着只在资源副本中把翻盖改用 `tan.ppm`，预测上传次数和缓存命中次数会怎样变化。
  - 先查 `leather` 材质使用的贴图，看看 `tan.ppm` 是否已经在全模型的文件清单里。还要检查 `canvas` 是否继续使用 `pine.ppm`。
  - 再把 `tan.ppm` 复制为同目录下的 `flap_test.ppm`，仅让 `flap` 引用新文件。两次实验都从空缓存开始。比较整包的统计值，想一想像素内容相同的两个文件为什么会得到不同的缓存键。

<details>
<summary>查看纯色回退和纹理缓存练习的实测结果</summary>

两图均为 MinGW GCC Release 窗口，客户区为 640×320。第一张取自正式程序，第二张取自读取独立资源目录的临时副本。舞台右侧的灯会移动，验证材质颜色时请看左侧。

| 原来的 `Kd 0.55 0.70 0.95` | 改成 `Kd 1.0 0.2 0.2` |
| --- | --- |
| ![八面体的纯色回退为浅蓝色](../img/03/03/local_stage_blue.png) | ![改动 Kd 后八面体变红](../img/03/03/local_stage_red.png) |

没有 `map_Kd` 时，`create_solid_texture` 把颜色分量限制到 0–1，再乘以 255 并四舍五入。左侧八面体的 RGB 从 `(140, 179, 242)` 变为 `(255, 51, 51)`。地面和箱子没有变化，舞台仍然是 3 张文件纹理和 3 张回退纹理。若给箱子指定一个不存在的图像文件，程序会报告路径并退出，避免用纯色掩盖文件错误。

| `flap` 的漫反射路径 | 文件纹理上传次数 | 缓存命中次数 | 原因 |
| --- | ---: | ---: | --- |
| `./pine.ppm` | 6 | 52 | 与包身的 `pine.ppm` 归一到同一个路径 |
| `tan.ppm` | 6 | 52 | 皮革已使用该图，包身仍使用 `pine.ppm` |
| `flap_test.ppm` | 7 | 51 | 文件内容与 `tan.ppm` 相同，路径不同 |

两次修改会同时影响使用 `flap` 的顶部翻盖和前袋翻盖。第二行和第三行的背包画面逐像素相同，但第三行多上传了一张文件纹理。每行的上传数和命中数相加都是 58，恰好对应 29 个网格各两次查找。

</details>

## 本仓库示例

示例目录：`apps/03_model_loading/03_model/`

构建（默认 MinGW GCC Debug，需 MSYS2 UCRT64 在 PATH 中）：

```powershell
conan install . -of build/mingw-gcc-debug -pr:h conan/profiles/mingw-gcc -pr:b conan/profiles/mingw-gcc -s build_type=Debug --build=missing
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug
```

运行：

```powershell
.\build\mingw-gcc-debug\apps\03_model_loading\03_model\03_model_loading__03_model.exe
```

直接启动后，按 **空格** 切换背包和舞台，按 **Esc**（退出键）退出。程序从 `assets/models/` 加载资源，控制台显示两个模型各自的导入统计。

## 本章整体回顾

本节把三章知识汇成一条完整管线：

- **局部（Model 加载）**：`load_model`（导入 + 目录记录）→ `process_node`（递归节点树）→ `process_mesh`（几何转换 + 材质贴图 + 回退）→ `make_mesh`；贴图路径相对模型目录解析，未声明贴图时回退 1×1 纯色纹理，shininess 取自 Ns。
- **局部（资源组织）**：`assets/models/<name>/` 下 OBJ + MTL + PPM 自包含；OBJ 和 MTL 可直接用文本编辑器阅读，PPM 使用二进制像素数据。
- **整体（三章汇合）**：模型文件 → Assimp 统一数据模型 → Model/Mesh 封装 → 光照章节的冯氏光照 + 贴图材质管线 → 屏幕。至此入门三部曲（Getting Started / Lighting / Model Loading）闭环：**能开窗口、能打光照、能加载模型**。下一步的 Advanced OpenGL 章节将深入管线的更深处——深度测试、模板测试、混合、帧缓冲、实例化渲染等。

下一节：[高级 OpenGL：深度测试](../04_advanced_opengl/01_depth_testing.md)。
