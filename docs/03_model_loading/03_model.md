# 模型（Model）

| 项目 | 内容 |
| --- | --- |
| 原文 | [Model](https://learnopengl.com/Model-Loading/Model) |
| 作者 | JoeyDeVries |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/03%20Model%20Loading/03%20Model/) |
| 本仓库示例 | [`apps/03_model_loading/03_model/`](../../apps/03_model_loading/03_model/) |
| 翻译 | Krasjet |
| 校对 | [AoZhang](https://github.com/SuperAoao) |

现在是时候接触 Assimp 并创建实际的加载和转换代码了。这个教程的目标是创建另一个封装来完整地表示一个模型，或者说是包含多个网格、多个纹理的模型。一个包含木制阳台、塔楼、甚至游泳池的房子可能仍会被加载为一个模型。我们会使用 Assimp 来加载模型，并将它转换至多个在上一节中创建的 `Mesh` 对象。

**一句话核心：** Model = `std::vector<Mesh>` + 模型目录；`load_model` 导入 aiScene → `process_node` 递归节点树 → `process_mesh` 转换单个 mesh（几何 + 材质贴图 + 回退）——文件到可渲染对象只需一次调用。

> **本仓库示例**　原例用 `class Model` 封装导入和绘制。本例用 `struct Model` 保存网格和模型目录，由 `load_model`、`process_node` 和 `process_mesh` 完成导入、节点遍历和网格转换。目前每个材质只读取第一张漫反射贴图和第一张镜面光贴图。后文还会讲解怎样遍历全部贴图并避免重复加载。

## 加载流程全景

```mermaid
flowchart TB
    A["load_model(path)<br/>Importer.ReadFile + 后处理"] --> B["model.directory<br/>= path 的父目录"]
    B --> C["process_node(root)<br/>递归 aiNode 树"]
    C --> D["process_node(node)<br/>处理本节点引用的每个 mesh"]
    D --> E["process_mesh(mesh, scene)<br/>顶点/索引/材质"]
    E --> F1["几何：aiMesh → vector of Vertex + 索引"]
    E --> F2["材质：GetTexture 取路径<br/>→ 模型目录拼接 → stb_image 加载"]
    E --> F3["回退：缺贴图 → 1x1 纯色纹理<br/>shininess ← MTL 的 Ns"]
    F1 --> G["make_mesh(...)<br/>→ Mesh 进 model.meshes"]
    F2 --> G
    F3 --> G
    C -->|"子节点"| D
    G --> H["渲染循环<br/>for (mesh : model.meshes) draw_mesh(mesh)"]
```

Model 本体只有两个字段（逐字取自示例 `main.cpp`）：

```c++
struct Model {
    std::vector<Mesh> meshes;
    std::string directory;
};
```

`Model` 包含了一个 `Mesh` 对象的 vector；`directory` 储存模型文件所在目录——材质里的贴图路径都是相对它解析的（OBJ 的 MTL 通常只写文件名），这与「模型和贴图放同一目录」的常见资源组织方式一致。绘制函数没有什么特别之处，基本上就是遍历所有网格，并调用它们各自的绘制函数。

## 导入 3D 模型到 OpenGL

要想导入一个模型，并将它转换到我们自己的数据结构中的话，首先我们需要包含 Assimp 对应的头文件（`<assimp/Importer.hpp>`、`<assimp/scene.h>`、`<assimp/postprocess.h>`）。

首先需要调用的是 `load_model`。在 `load_model` 中，我们使用 Assimp 来加载模型至它的一个叫做 scene 的数据结构中——这是 Assimp 数据接口的根对象，一旦我们有了这个场景对象，我们就能访问到加载后的模型中所有所需的数据了。Assimp 很棒的一点在于，它抽象掉了加载不同文件格式的所有技术细节，只需要一行代码就能完成所有的工作。本仓库示例的 `load_model`（逐字取自示例）：

```c++
bool load_model(Model& model, const std::filesystem::path& path) {
    Assimp::Importer importer;

    // Assimp: 后处理与 01_assimp 相同；不使用 aiProcess_FlipUVs，
    // 因为纹理统一由 stbi_set_flip_vertically_on_load(1) 翻转，后处理再翻会二次翻转。
    constexpr unsigned int import_flags{aiProcess_Triangulate | aiProcess_GenSmoothNormals |
                                        aiProcess_JoinIdenticalVertices | aiProcess_OptimizeMeshes};
    const aiScene* scene{importer.ReadFile(path.generic_string(), import_flags)};
    if (scene == nullptr || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) != 0U ||
        scene->mRootNode == nullptr) {
        std::cerr << "Failed to import model: " << importer.GetErrorString() << '\n';
        return false;
    }

    model.directory = path.parent_path().generic_string();
    model.meshes.clear();
    process_node(model, scene->mRootNode, scene);

    std::cout << "loaded '" << path.filename().generic_string() << "': " << model.meshes.size()
              << " mesh(es)\n";
    return !model.meshes.empty();
}
```

`aiProcess_Triangulate` 将多边形面拆为三角形，但不会把点和线变成三角形。本例资源只包含多边形面，处理后可用 `GL_TRIANGLES` 绘制；泛用导入器还需检查或过滤其他图元类型。（原文还设定了 `aiProcess_FlipUVs`，在处理时翻转 y 轴的纹理坐标，以配合它「不翻转」的纹理加载方式；本仓库的加载端统一 `stbi_set_flip_vertically_on_load(1)`，所以**不用** FlipUVs，避免二次翻转——详见上一节的说明。）

在我们加载了模型之后，我们会检查场景和它的根节点指针是否为空，并且检查场景的 `AI_SCENE_FLAGS_INCOMPLETE` 标记，来查看返回的数据是否完整。如果遇到了这些错误，我们会通过导入器的 `GetErrorString` 函数取得错误信息，报告错误并返回。我们还要获取模型文件所在的目录，本例用 `std::filesystem::path::parent_path` 来完成这一步。

> **注意：** `Importer` 是 `load_model` 的局部变量。函数返回时，导入器会释放它所拥有的 `aiScene`。在这之前，`process_mesh` 已经把顶点和索引上传到 OpenGL 缓冲，并为材质准备好纹理。`Model` 中的每个 `Mesh` 保存的是绘制所需的对象句柄、索引数量和材质参数。渲染时不再访问 `aiScene` 中的指针。

如果什么错误都没有发生，我们希望处理场景中的所有节点，所以我们将第一个节点（根节点）传入递归的 `process_node` 函数。

### 递归节点树

你可能还记得 Assimp 的结构中，每个节点包含了一系列的网格索引，每个索引指向场景对象中的那个特定网格。我们接下来就想去获取这些网格索引，获取每个网格，处理每个网格，接着对每个节点的子节点重复这一过程。

因为每个节点都可能包含多个子节点，我们希望首先处理参数中的节点，再继续处理该节点所有的子节点，以此类推。这正符合一个递归结构。递归到没有子节点的节点时，处理完它自己的网格就返回。等根节点的调用返回，整棵树也就遍历完了。以下摘自本例。

```c++
void process_node(Model& model, const aiNode* node, const aiScene* scene) {
    for (unsigned int mesh_slot{0U}; mesh_slot < node->mNumMeshes; ++mesh_slot) {
        const aiMesh* mesh{scene->mMeshes[node->mMeshes[mesh_slot]]};
        model.meshes.push_back(process_mesh(model, mesh, scene));
    }

    for (unsigned int child{0U}; child < node->mNumChildren; ++child) {
        process_node(model, node->mChildren[child], scene);
    }
}
```

我们首先检查每个节点的网格索引，并索引场景的 `mMeshes` 数组来获取对应的网格。返回的网格将会传递到 `process_mesh` 函数中，它会返回一个 `Mesh` 对象，我们将它存储在 `meshes` 列表中。所有网格都被处理之后，我们会遍历节点的所有子节点，并对它们调用相同的函数。当一个节点不再有任何子节点之后，这个函数将会停止执行。

> **重要：** 认真的读者可能会发现，我们可以基本上忘掉处理任何的节点，只需要遍历场景对象的所有网格，就不需要为了索引做这一堆复杂的东西了。我们仍这么做的原因是，使用节点的最初想法是在网格之间定义一个**父子关系**。通过这样递归地遍历这层关系，我们就能将某个网格定义为另一个网格的父网格了。这个系统的一个使用案例是，当你想位移一个汽车的网格时，你可以保证它的所有子网格（比如引擎网格、方向盘网格、轮胎网格）都会随着一起位移。然而，本仓库示例为了教学简单**没有累乘节点变换**（多数 OBJ 导出器会把变换直接烘焙进顶点坐标，stage.obj 的节点树全为单位阵——见下文「常见误解」）；要支持层级变换，需要把父级变换矩阵一路传入并在 `process_mesh` 中应用到顶点上，这正是 01_assimp 示例的 `render_node` 做的事。

### 从 Assimp 到网格

将一个 `aiMesh` 对象转化为我们自己的网格对象并不困难。处理网格的过程主要有三部分，获取所有的顶点数据，获取网格的索引，并获取相关的材质数据。我们会利用它们构建一个 `Mesh` 对象，并把它返回给函数的调用者。

获取顶点数据非常简单。我们遍历网格中的所有顶点（使用 `mesh->mNumVertices` 来获取顶点数）。在每次迭代中，我们希望使用所有的相关数据填充一个 `Vertex` 结构体，并将它加到顶点数组中。

首先获取顶点的位置。Assimp 把顶点位置数组叫做 `mVertices`，我们将其中一个位置的 x、y、z 分量取出来，放进一个 `glm::vec3` 中。处理法线的步骤也差不多，只是这一次要从 `mNormals` 中读取数据。

> **本仓库示例**　`process_mesh` 的几何部分与 `01_assimp` 的 `upload_mesh` 类似。Assimp 与 GLM 各有自己的向量类型，本例直接用分量和花括号初始化 GLM 向量。

纹理坐标的处理值得注意——Assimp 允许一个模型在一个顶点上有最多 **8 组**不同的纹理坐标，我们只关心第 0 组，并且要检查网格是否真的包含了纹理坐标（可能并不会一直如此）；缺失时补 (0, 0)。

### 索引

Assimp 的接口定义了每个网格都有一个面（Face）数组，每个面代表了一个图元。一个面包含了多个索引，它们定义了在每个图元中，我们应该绘制哪个顶点、以什么顺序绘制。

外层循环按 `mNumFaces` 遍历 `mFaces`，内层按每个面的 `mNumIndices` 遍历 `mIndices`。将索引依次加入同一个 `indices` 容器，然后上传到 EBO，绘制时交给 `glDrawElements`。本例的资源由多边形面组成，`aiProcess_Triangulate` 将它们分成三角形。这个选项保留输入文件里的点和线，换用这样的资源时应按图元类型分开处理。

### 材质

和节点一样，一个网格只包含了一个指向材质对象的索引。如果想要获取网格真正的材质，我们还需要索引场景的 `mMaterials` 数组。网格材质索引位于它的 `mMaterialIndex` 属性中。

沿用上一节的纹理列表时，对每一种贴图先调用 `GetTextureCount` 获取数量，再从 0 开始调用 `GetTexture` 读取每个槽位。对成功返回的外部路径，以模型目录为基准定位图像并建立纹理对象。把对象名、类型和路径存到相应条目中，分别为漫反射与镜面处理一次，然后把两个列表交给同一个网格。路径也可用于下面的去重步骤。Assimp 还可能返回内嵌纹理的引用，此时需要从场景中取得数据。[Assimp 5.4.3 材质接口](https://github.com/assimp/assimp/blob/v5.4.3/include/assimp/material.h)

本仓库示例的材质处理（逐字取自示例）：

```c++
    const aiMaterial* material{scene->mMaterials[mesh->mMaterialIndex]};

    GLuint diffuse_map{0};
    aiString texture_path{};
    if (material->GetTextureCount(aiTextureType_DIFFUSE) > 0U &&
        material->GetTexture(aiTextureType_DIFFUSE, 0, &texture_path) == aiReturn_SUCCESS) {
        std::filesystem::path texture_file{model.directory};
        texture_file /= texture_path.C_Str();
        diffuse_map = create_texture_from_file(texture_file.generic_string());
    }

    GLuint specular_map{0};
    if (material->GetTextureCount(aiTextureType_SPECULAR) > 0U &&
        material->GetTexture(aiTextureType_SPECULAR, 0, &texture_path) == aiReturn_SUCCESS) {
        std::filesystem::path texture_file{model.directory};
        texture_file /= texture_path.C_Str();
        specular_map = create_texture_from_file(texture_file.generic_string());
    }

    // 材质回退：漫反射缺贴图用 Kd 纯色，镜面缺贴图用黑色（该 mesh 无高光）。
    aiColor3D diffuse_color{1.0F, 1.0F, 1.0F};
    material->Get(AI_MATKEY_COLOR_DIFFUSE, diffuse_color);
    if (diffuse_map == 0U) {
        std::cout << "  mesh '" << mesh->mName.C_Str()
                  << "': no diffuse map, fallback to material color\n";
        diffuse_map =
            create_solid_texture(glm::vec3{diffuse_color.r, diffuse_color.g, diffuse_color.b});
    }
    if (specular_map == 0U) {
        specular_map = create_solid_texture(glm::vec3{0.0F, 0.0F, 0.0F});
    }

    float shininess{32.0F};
    if (material->Get(AI_MATKEY_SHININESS, shininess) != aiReturn_SUCCESS) {
        shininess = 32.0F;
    }

    return make_mesh(vertices, indices, diffuse_map, specular_map, shininess);
```

按顺序拆解：

1. **取贴图路径**：`GetTexture(aiTextureType_DIFFUSE, 0, ...)` 取第 0 张漫反射贴图的**路径字符串**（OBJ 的 `map_Kd`）；`GetTextureCount` 先确认存在。原文为每种类型加载**全部**贴图（返回 `vector<Texture>`），本仓库每种类型只取第 0 张——与上一节「每类贴图固定一张」的简化一致。
2. **路径解析**：`model.directory / 贴图路径`——MTL 里写的 `box_diffuse.ppm` 拼成 `assets/models/stage/box_diffuse.ppm`，交给 stb_image 版的 `create_texture_from_file`。**我们假设了模型文件中纹理文件的路径是相对于模型文件的本地（Local）路径**，比如说与模型文件处于同一目录下（这也是为什么 `load_model` 需要记录目录字符串）。在网络上找到的某些模型会对纹理位置使用绝对（Absolute）路径，这就不能在每台机器上都工作了——在这种情况下，你可能需要手动修改模型文件，让它对纹理使用本地路径。
3. **回退**：材质没有（或加载失败）漫反射贴图时，读取 MTL 的 `Kd` 纯色生成 **1×1 纯色纹理**；镜面缺贴图回退**黑色**（高光归零）。回退成纹理而不是给着色器加分支——采样逻辑完全不用改（呼应上一章光照贴图一节的「常见误解」）。
4. **shininess**：从 `AI_MATKEY_SHININESS`（MTL 的 `Ns`）读取，失败默认 32——材质参数尽量尊重建模师的设定。

> **进阶（1×1 回退纹理与 mipmap 完整性）：** **1×1 纹理的基础层本身就可以构成完整 mip 链。** 按 [OpenGL 3.3 规范 §3.8.11、§3.8.14](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)，mip 链缩小到 1×1 即结束；本例在默认基础层 0 定义了 1×1 RGB 图像，即使使用 `GL_LINEAR_MIPMAP_LINEAR` 也不会因此不完整。`create_solid_texture` 使用 `GL_LINEAR` 足以表达纯色采样。较大的纹理若只定义基础层却选择需要 mipmap 的过滤模式，才需要补齐所需层级、限制层级范围，或改用不需要 mipmap 的过滤模式。

## 重大优化：纹理去重

这还没有完全结束，因为我们还想做出一个重大的（但不是完全必须的）优化。大多数场景都会在多个网格中重用部分纹理。还是想想一个房子，它的墙壁有着花岗岩的纹理。这个纹理也可以被应用到地板、天花板、楼梯、桌子，甚至是附近的一口井上。加载纹理并不是一个低开销的操作，如果各网格独立加载纹理，即便同样的纹理已经被加载过很多遍了，对每个网格仍会加载并生成一个新的纹理。这很快就会变成模型加载实现的性能瓶颈。

我们在 `Texture` 中增加 `path` 字段，并由 `Model` 保存所有已加载的纹理。遍历某种材质贴图时，先将这一项的路径与 `textures_loaded` 中的记录比较。找到已有对象时，把它的引用交给当前网格，跳过图片解码、创建纹理和上传。没有找到时才加载，并把结果同时登记到缓存和网格的纹理列表。

共享后由缓存的所有者统一释放 OpenGL 纹理，网格仅保存引用。缓存键需要能区分实际文件和会改变上传结果的设置，例如 sRGB 或线性内部格式。

> **补充（同一张图的不同用途）**　复用的是上传后的纹理对象。即使两个材质槽指向同一文件，也应当为每个槽单独记录它的用途，不能把第一次加载时的贴图类型直接套给后面的槽。

> **进阶（本仓库的取舍）：** 本仓库的 stage.obj 三个材质各用各的贴图，不存在重复，所以省略了去重缓存。真实项目里贴图动辄几十 MB，去重缓存（`std::unordered_map<std::string, GLuint>`——路径到纹理 id 的映射）几乎是必须的，这也是「全局纹理管理器」的雏形，可按上面的流程为重复贴图建立缓存。

> **注意：** 有些版本的 Assimp 在使用调试版本或者使用 IDE 的调试模式下加载模型会非常缓慢，所以在遇到缓慢的加载速度时，可以试试使用发布版本。

[带缓存的 Model 源码](https://learnopengl.com/code_viewer_gh.php?code=includes/learnopengl/model.h)

## 和箱子模型告别

原文加载了一个由真正的艺术家创造的模型——Berk Gedik 设计的[吉他生存背包](https://sketchfab.com/3d-models/survival-guitar-backpack-low-poly-799f8c4511f84fab8c3f12887f7e6b36)（Survival Guitar Backpack，导出为 .obj + .mtl，漫反射/镜面/法线贴图齐全），替换掉一直使用的箱子。[教程版背包压缩包](https://learnopengl-cn.github.io/data/backpack.zip)已把材质中的纹理引用改为相对路径。将 OBJ、MTL 和贴图解压到同一目录，保留这些相对路径。构造模型时传入 OBJ 路径，在渲染循环中绘制该模型。先让片段着色器仅输出漫反射贴图采样结果，检查贴图路径和 UV 朝向。与前面的导入步骤一致，这个案例在加载图像时做纵向翻转。

![](../img/03/03/model_diffuse.png)

[模型绘制参考源码](https://learnopengl.com/code_viewer_gh.php?code=src/3.model_loading/1.model_loading/model_loading.cpp)

再结合光照章节的知识加入两个点光源，采样镜面贴图调节高光。对各光源分别计算漫反射与镜面贡献并相加，与上一张仅显示漫反射贴图的图像对照。

![](../img/03/03/model_lighting.png)

本仓库没有分发这个大模型，而是加载手写的 `assets/models/stage/stage.obj`——一个「考点全覆盖」的小场景：**3 个 mesh、3 种材质**：

| mesh | 材质 | 考察点 |
| --- | --- | --- |
| ground（地面四边形） | 仅有漫反射贴图（棋盘格，UV 放大 8 倍平铺） | GL_REPEAT 平铺、无镜面贴图的回退 |
| box（箱子） | 漫反射 + 镜面贴图 | 光照章节箱子的完整复刻 |
| octa（八面体） | 纯色材质，**无任何贴图**，顶点不写法线 | Kd 回退路径、GenSmoothNormals 生成法线 |

渲染循环里遍历 `model.meshes`，逐个上传各自的 shininess 并绘制（逐字取自示例）：

```c++
        // Assimp: stage.obj 的节点变换为单位阵；model 恒等时模型坐标与世界坐标重合。
        const glm::mat4 model{1.0F};
        glUniformMatrix4fv(glGetUniformLocation(object_program, "model"), 1, GL_FALSE,
                           glm::value_ptr(model));

        // Model: 每个 mesh 携带自己的材质（贴图 + shininess），逐个设置并绘制。
        for (const Mesh& mesh : stage.meshes) {
            glUniform1f(glGetUniformLocation(object_program, "material.shininess"), mesh.shininess);
            draw_mesh(mesh);
        }
```

控制台输出如实记录了加载过程：

```text
  mesh 'octa': no diffuse map, fallback to material color
loaded 'stage.obj': 3 mesh(es)
```

点光源绕场景中心环绕运动，让三种材质轮流正对光照：

![](../img/03/03/model.png)

> **常见误解：** 模型文件中的顶点天然就是世界坐标。
> **纠正：** 导入的顶点处于模型或网格的局部坐标约定中；它与应用世界坐标的关系由节点变换和应用设置的 model 矩阵决定。本资源的节点变换为单位阵，示例又使用恒等 model，数值才与世界坐标相同。更换资源时应检查节点树；存在节点变换时应按层级累乘，法线还需对应的逆转置变换，不能只对位置应用矩阵。

> **进阶（渲染一个模型要多少次绘制调用）：** 本例 3 个 mesh = 3 次 `draw_mesh` = 3 次 draw call。真实模型（一个游戏角色）几百个 mesh、几十张贴图，逐 mesh 绘制会撞上 CPU 提交瓶颈。工业界的优化方向：**纹理图集**（把多张贴图拼一张，多 mesh 合并成一个 draw）、**实例化渲染**（`glDrawArraysInstanced`，一个 draw 画 N 份）、**批处理**（顶点数据合并 + 用顶点属性区分材质）。前提都是本节的抽象：先把「模型 = mesh 集合」理清楚，才谈得上合并。

使用 Assimp，你能够加载互联网上的无数模型。有很多资源网站都提供了多种格式的免费 3D 模型供你下载。但还是要注意，有些模型会不能正常地载入，纹理的路径会出现问题，或者 Assimp 并不支持它的格式。

## 延伸阅读

- [如何将 Wavefront(.obj) 模型纹理加载到 OpenGL](https://www.youtube.com/watch?v=4DQquG_o-Ac)：由 Matthew Early 制作的如何在 Blender 中设置 3D 模型的视频教程，让它们可以直接在当前的模型加载器下正确工作（因为我们选择的纹理设置并不总能做到开箱即用）。

## 练习

- 在 `process_node` 中累乘节点变换并打印每个节点的 `mTransformation`，验证 stage.obj 全为单位阵。
- 给 stage 换一个会旋转的 model 矩阵（`glm::rotate(model, time, up)`），观察「地面转起来」的效果——顺便体会烘焙变换与运行时变换的等价性。
- 把 `stage.mtl` 里 `octa_plain` 的 `Kd` 改成别的颜色（如 `1.0 0.2 0.2`），重新运行验证回退纹理的颜色来源。
- 实现原文的贴图去重缓存：`std::unordered_map<std::string, GLuint>`，让多个 mesh 共享同一张贴图。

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

运行时交互：按 **Esc**（退出键）退出程序。场景为自动动画——棋盘格地面、贴图箱子与纯色八面体（三条加载路径各取其一）在环绕点光源下被照亮；控制台打印加载统计与回退信息。模型资源从 `assets/models/stage/` 加载。

## 本章整体回顾

本节把三章知识汇成一条完整管线：

- **局部（Model 加载）**：`load_model`（导入 + 目录记录）→ `process_node`（递归节点树）→ `process_mesh`（几何转换 + 材质贴图 + 回退）→ `make_mesh`；贴图路径相对模型目录解析，缺贴图回退 1×1 纯色纹理，shininess 取自 Ns。
- **局部（资源组织）**：`assets/models/<name>/` 下 OBJ + MTL + PPM 自包含；纯文本资源可直接阅读、diff 友好。
- **整体（三章汇合）**：模型文件 → Assimp 统一数据模型 → Model/Mesh 封装 → 光照章节的冯氏光照 + 贴图材质管线 → 屏幕。至此入门三部曲（Getting Started / Lighting / Model Loading）闭环：**能开窗口、能打光照、能加载模型**。下一步的 Advanced OpenGL 章节将深入管线的更深处——深度测试、模板测试、混合、帧缓冲、实例化渲染等。

下一章：[高级 OpenGL：深度测试](../04_advanced_opengl/01_depth_testing.md)。
