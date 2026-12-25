# Assimp

| 项目 | 内容 |
| --- | --- |
| 原文 | [Assimp](https://learnopengl.com/Model-Loading/Assimp) |
| 作者 | JoeyDeVries |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/03%20Model%20Loading/01%20Assimp/) |
| 本仓库示例 | [`apps/03_model_loading/01_assimp/`](../../apps/03_model_loading/01_assimp/) |
| 翻译 | Cocoonshu, Krasjet, [Geequlim](http://geequlim.com) |
| 校对 | 暂未校对 |

到目前为止的所有场景中，我们一直都在滥用我们的箱子朋友，但时间久了甚至是我们最好的朋友也会感到无聊。在日常的图形程序中，通常都会使用非常复杂且好玩的模型，它们比静态的箱子要好看多了。然而，和箱子对象不同，我们不太能够对像是房子、汽车或者人形角色这样的复杂形状手工定义所有的顶点、法线和纹理坐标。我们想要的是将这些模型（Model）**导入**（Import）到程序当中。模型通常都由 3D 艺术家在 [Blender](http://www.blender.org/)、[3DS Max](http://www.autodesk.nl/products/3ds-max/overview) 或者 [Maya](http://www.autodesk.com/products/autodesk-maya/overview) 这样的工具中精心制作。

这些所谓的 **3D 建模工具**（3D Modeling Tool）可以让艺术家创建复杂的形状，并使用一种叫做 **UV 映射**（uv-mapping）的手段来应用贴图。这些工具可以在导出到模型文件的时候写入顶点坐标、顶点法线以及纹理坐标，具体取决于模型和导出选项。这样即使不了解图形技术细节，艺术家们也拥有一套强大的工具来构建高品质的模型。所有的技术细节都隐藏在了导出的模型文件中——但是，作为图形开发者，我们就**必须**要了解这些技术细节了。

所以，我们的工作就是解析这些导出的模型文件以及提取所有有用的信息，将它们储存为 OpenGL 能够理解的格式。一个很常见的问题是，模型的文件格式有很多种，每一种都会以它们自己的方式来导出模型数据。像是 [Wavefront 的 .obj](http://en.wikipedia.org/wiki/Wavefront_.obj) 这样的模型格式，主要存储几何数据，通常通过配套的 .mtl 文件引用材质信息，像是模型颜色和漫反射/镜面贴图。而以 XML 为基础的 [Collada 文件格式](http://en.wikipedia.org/wiki/COLLADA) 则非常丰富，包含模型、光照、多种材质、动画数据、摄像机、完整的场景信息等等。Wavefront 的 .obj 格式通常被认为是一个易于解析的模型格式，建议至少去它的 wiki 页面看看文件格式是如何封装的，这能让你认识到模型文件的基本结构。

总而言之，不同种类的文件格式有很多，它们之间通常并没有一个通用的结构。所以如果我们想从这些文件格式中导入模型的话，就必须为每一种需要导入的文件格式编写一个导入器。很幸运的是，正好有一个库专门处理这个问题。

**一句话核心：** Assimp 把 OBJ/FBX/glTF 等几十种格式解析成统一的 **aiScene** 数据结构——场景按 **aiNode** 节点树组织，节点引用 **aiMesh**（几何），mesh 通过材质索引关联 **aiMaterial**（材质）；后处理标志（post-processing flags）在导入时把数据整理成 GPU 友好的形式。

## 模型加载库

一个非常流行的模型导入库是 [Assimp](http://assimp.org/)，它是 **Open Asset Import Library**（开放资产导入库）的缩写。Assimp 能够导入很多种不同的模型文件格式（也能够导出部分格式），它会将所有的模型数据加载至 Assimp 的通用数据结构中。当 Assimp 加载完模型之后，我们就能够从它的数据结构中提取我们所需的所有数据了。由于 Assimp 的数据结构保持不变，不论导入的是什么种类的文件格式，它都能够将我们从这些不同的文件格式中抽象出来，用同一种方式访问我们需要的数据。

当使用 Assimp 导入一个模型的时候，它通常会将整个模型加载进一个**场景**（Scene）对象，它会包含导入的模型/场景中的所有数据。Assimp 会将场景载入为一系列的**节点**（Node），每个节点包含了场景对象中所储存数据的索引，每个节点都可以有任意数量的子节点。Assimp 数据结构的（简化）模型如下：

![](../img/03/01/assimp_structure.png)

- 和材质和网格（Mesh）一样，所有的场景/模型数据都包含在 Scene 对象中。Scene 对象也包含了场景根节点的引用。
- 场景的 Root node（根节点）可能包含子节点（和其它的节点一样），它会有一系列指向场景对象中 `mMeshes` 数组中储存的网格数据的索引。Scene 下的 `mMeshes` 数组储存了真正的 Mesh 对象，节点中的 `mMeshes` 数组保存的只是场景中网格数组的**索引**。
- 一个 Mesh 对象本身包含了渲染所需要的所有相关数据，像是顶点位置、法向量、纹理坐标、面（Face）和物体的材质索引。
- 一个网格包含了多个面。在 Assimp 中，一个 `aiFace` 可以表示点、线段、三角形或更多顶点组成的多边形。一个面包含了组成图元的顶点的索引。由于顶点和索引是分开的，使用一个索引缓冲来渲染是非常简单的（见[你好，三角形](../01_getting_started/04_hello_triangle.md)）。
- 最后，一个网格通过 `mMaterialIndex` 引用场景中的一个 Material 对象。它包含了一些函数能让我们获取物体的材质属性，比如说颜色和纹理贴图（比如漫反射和镜面贴图）。

所以，我们需要做的第一件事是将一个物体加载到 Scene 对象中，遍历节点，获取对应的 Mesh 对象（我们需要递归搜索每个节点的子节点），并处理每个 Mesh 对象来获取顶点数据、索引以及它的材质属性。最终的结果是一系列的网格数据，我们会将它们包含在一个 `Model` 对象中。

> **重要：网格**
>
> 当使用建模工具对物体建模的时候，艺术家通常不会用单个形状创建出整个模型。通常每个模型都由几个子模型/形状组合而成。组合模型的每个单独的形状就叫做一个**网格**（Mesh）。比如说有一个人形的角色：艺术家通常会将头部、四肢、衣服、武器建模为分开的组件，并将这些网格组合而成的结果表现为最终的模型。这里我们把一个网格作为绘制物体的基本单位（顶点数据、索引和材质属性）。一个模型（通常）会包括多个网格。

用本仓库的语言把上图重画成数据流，节点树的「结构」与场景的「数据」分离一目了然：

```mermaid
flowchart TB
    S["aiScene<br/>mNumMeshes / mNumMaterials"] --> R["aiNode（根）<br/>mTransformation"]
    R --> N1["aiNode（子）<br/>局部变换"]
    R --> N2["aiNode（子）<br/>局部变换"]
    N1 -->|"mMeshes[] 下标"| M1["aiMesh #0<br/>顶点/法线/UV/面"]
    N2 -->|"mMeshes[] 下标"| M2["aiMesh #1"]
    N2 -->|"同一 mesh 可被多个节点引用<br/>（实例化）"| M1
    M1 -->|"mMaterialIndex"| MAT1["aiMaterial #0<br/>贴图路径/颜色/Ns"]
    M2 -->|"mMaterialIndex"| MAT2["aiMaterial #1"]
```

关键设计点：**aiNode 用索引引用几何数据**——同一 mesh 可以被多个节点引用，相同物体出现 N 次（一排相同的树）时，数据只有一份、节点变换各不相同，这正是**实例化**（instancing）思想的雏形；**节点变换是局部的**，沿树累乘，再应用模型的整体变换，才得到世界变换——与第一章坐标系统的 model 矩阵层级完全同构；**材质保存贴图的引用**，如 OBJ 的 `map_Kd` 所引用的路径。外部图像由应用利用 stb_image 读取。某些格式可将纹理内嵌在场景中，应用需要从 `aiScene` 取得相应数据。

## 构建与引入 Assimp

你可以在 Assimp 的 [GitHub 页面](https://github.com/assimp/assimp/releases)中选择相应的版本。这里的手工构建过程源自 Assimp 3.1.1 时期。我们建议你自己编译 Assimp 库，因为它们的预编译库并不一定能适用于所有系统。如果你忘记如何使用 CMake 自己编译一个库的话，可以复习[创建窗口](../01_getting_started/02_creating_a_window.md#构建-glfw)小节。

构建 Assimp 时可能会出现一些问题，所以我会将它们的解决方案列在这里，便于大家排除错误。

- CMake 在读取配置列表时，可能会报出 DirectX 库丢失的错误。

```text
Could not locate DirectX
CMake Error at cmake-modules/FindPkgMacros.cmake:110 (message):
Required library DirectX not found! Install the library (including dev packages)
and try again. If the library is already installed, set the missing variables
manually in cmake.
```

  先看看是哪个目标需要 DirectX。比如 Windows 上用 Direct3D 显示模型的查看器就需要相应的开发文件。若要复现旧工具的构建，可以查阅当时使用的 [DirectX SDK](https://www.microsoft.com/en-us/download/details.aspx?id=6812)，检查安装目录和 CMake 找到的头文件、库路径。只用 Assimp 5.4.3 导入模型时，保留关闭工具构建的默认设置即可，见[构建选项](https://github.com/assimp/assimp/blob/v5.4.3/CMakeLists.txt)。

- 安装旧版 DirectX SDK 时，可能遇到一个错误码为 `S1023` 的错误。它可能与已安装的特定版本 Visual C++ 2010 运行库有关，详见[微软的说明](https://learn.microsoft.com/en-us/windows/desktop/directx-sdk--august-2009-)。本仓库无需安装这套 SDK，也无需卸载运行库。

一旦配置完成，你就可以生成解决方案文件了，打开解决方案文件并编译 Assimp 库。你可以编译为 Debug 版本，也可以编译为 Release 版本，注意和应用程序的配置、架构匹配。这里的项目使用 x64，所以请确保在 64 位下编译这个库。

使用默认配置构建的 Assimp 是一个动态库（Dynamic Library），所以所生成的 **assimp.dll** 文件（文件名可能带有后缀）需要随我们的程序可执行文件一并包含。你可以简单地将 DLL 复制到我们程序可执行文件的同一目录中。

在旧版工程中，编译之后生成的库和 DLL 文件位于 **code/Debug** 或者 **code/Release** 文件夹中。接着把编译好的 LIB 文件和 DLL 文件拷贝到工程的相应目录下，在解决方案中链接导入库。并且记得把 Assimp 的头文件也复制到你的 **include** 目录中。实际输出路径随生成器和版本变化，你也可以用 CMake 的安装目标收集头文件和库，见 [5.4.3 构建说明](https://github.com/assimp/assimp/blob/v5.4.3/Build.md)。

如果你仍遇到了未报告的错误，欢迎在原文的评论区中寻求帮助。

本仓库通过 **Conan 2** 引入，无需任何手工构建步骤：`conanfile.py` 中声明 `self.requires("assimp/5.4.3")`，CMake 侧 `find_package(assimp CONFIG REQUIRED)` 后链接 `assimp::assimp` 目标即可。由于 assimp 传递依赖了旧版 stb，本仓库在 conanfile 中用 `force=True` 把 stb 统一到项目版本（详见 [`docs/build.md`](../build.md)）。

现在，你应该已经编译完 Assimp 库并将它链接到你的程序中了。下一步，[导入](02_mesh.md)漂亮的 3D 物体！

## 导入：Importer 与后处理

本仓库示例的导入代码（逐字取自示例 `main.cpp`）：

```cpp
    // Assimp: Importer 负责解析并拥有 aiScene，析构时自动释放，不需要手动 delete。
    Assimp::Importer importer;

    // Assimp: 后处理把导入数据整理成 GPU 友好的形式——
    // Triangulate 把多边形拆成三角形；GenSmoothNormals 为缺法线的 mesh 生成平滑法线
    // （已有法线则保持原样）；JoinIdenticalVertices 合并重复顶点；OptimizeMeshes
    // 尝试合并兼容的 mesh。这里保留第一组 UV，与 03_model 的方向约定一致。
    // 03_model 加载图像时调用 stbi_set_flip_vertically_on_load(1)，不再翻转 UV。
    constexpr unsigned int import_flags{aiProcess_Triangulate | aiProcess_GenSmoothNormals |
                                        aiProcess_JoinIdenticalVertices | aiProcess_OptimizeMeshes};
    const std::string path{model_path("crate/crate.obj")};
    const aiScene* scene{importer.ReadFile(path, import_flags)};
    if (scene == nullptr || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) != 0U ||
        scene->mRootNode == nullptr) {
        std::cerr << "Failed to import model: " << path << ": " << importer.GetErrorString()
                  << '\n';
        glDeleteProgram(shader_program);
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_FAILURE;
    }
```

**所有权**：`aiScene` 由 `Importer` 拥有，Importer 析构时自动释放——绝不要自己 `delete scene`。Importer 的生存期必须覆盖所有对 scene 的访问。

**后处理标志**是 Assimp 的精髓，在解析完成后立刻把数据整理成 GPU 想要的样子。本仓库使用的四个：

| 标志 | 作用 |
| --- | --- |
| `aiProcess_Triangulate` | 将多边形面拆成三角形，匹配本例的 `GL_TRIANGLES` 绘制；点和线不会因此变成三角形。OpenGL 本身也支持点和线图元。 |
| `aiProcess_GenSmoothNormals` | 为缺法线的 mesh 生成平滑法线；已有法线则保持原样 |
| `aiProcess_JoinIdenticalVertices` | 合并位置/属性完全相同的重复顶点，省显存 |
| `aiProcess_OptimizeMeshes` | 尝试合并兼容的小 mesh，减少绘制调用次数 |

原文还介绍了更多标志：`aiProcess_FlipUVs` 翻转 UV 的 y 坐标、`aiProcess_SplitLargeMeshes` 把大网格拆小（应对顶点数限制）、`aiProcess_GenNormals` 为缺法线的模型生成面法线、`aiProcess_CalcTangentSpace` 计算切线空间等，按需选择即可，其中 `aiProcess_GenNormals` 和 `aiProcess_GenSmoothNormals` 互斥，全部指令见 [Assimp 5.4.3 后处理标志](https://github.com/assimp/assimp/blob/v5.4.3/include/assimp/postprocess.h)。

> **常见误解：** 也应该加上 `aiProcess_FlipUVs`，教程原文就用了它。
> **纠正：** 先看模型的 UV 和图像的行顺序。本例直接显示 UV，便于检查方向。后面的 `03_model` 加载这些 OBJ 配套的图像时用 `stbi_set_flip_vertically_on_load(1)` 翻转图像，UV 保持原样。如果又翻转 UV，两次翻转的效果就抵消了。

## 上传与渲染：遍历节点树

**导入成功后，还要检查场景里有没有可供本例绘制的三角形。** 比如一个 OBJ 只定义了两点之间的线段，Assimp 会得到一个面，但这个面只有两个索引。若把所有面的索引直接拼起来交给 `GL_TRIANGLES`，来自不同图元的顶点就可能被错误地拼成三角形。

下面摘自 `01_assimp/main.cpp` 的 `upload_mesh`。它只收集有三个索引的面。没有三角形时直接返回空的 `GpuMesh`，跳过后续的 VAO、VBO 与 EBO 分配。

```cpp
    // Assimp: mFaces 里的索引是 mesh 顶点数组的下标，三角化保留点和线，下面只收集三角形。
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
    if (indices.empty()) {
        // 保留场景网格下标对应的空槽，避免后面的节点引用错位。
        return {};
    }
```

为什么还要保留一个空槽？[节点里的 `mMeshes`](https://github.com/assimp/assimp/blob/v5.4.3/include/assimp/scene.h) 保存的是场景网格数组的下标。假设第 0 个网格是线段，第 1 个是箱子，节点仍然用下标 1 引用箱子。若把线段从数组里直接删掉，箱子就会移到下标 0。下面摘自 `main`，每个场景网格都占一个位置。若所有槽位都为空，程序报告文件路径并退出。

```cpp
    // 场景 mesh 只上传一次；同一 mesh 被多个节点引用时（实例化）直接复用 GPU 资源。
    std::vector<GpuMesh> gpu_meshes{};
    gpu_meshes.reserve(scene->mNumMeshes);
    for (unsigned int index{0U}; index < scene->mNumMeshes; ++index) {
        gpu_meshes.push_back(upload_mesh(scene->mMeshes[index]));
    }
    if (std::ranges::none_of(gpu_meshes,
                             [](const GpuMesh& mesh) { return mesh.index_count > 0; })) {
        std::cerr << "No triangle faces in model: " << path << '\n';
        glDeleteProgram(shader_program);
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_FAILURE;
    }
```

有三角形的网格分别使用独立的 VAO、VBO 和 EBO，沿用光照章节的位置、法线和 UV 交错布局。接下来**沿节点树递归绘制**。下面的 `render_node` 跳过当前节点中的空槽，仍然继续访问其余网格和子节点。

```cpp
void render_node(const aiNode* node, const glm::mat4& parent_transform, GLuint shader_program,
                 const std::vector<GpuMesh>& gpu_meshes) {
    // Assimp: 节点变换相对父节点，左乘父级累积变换得到世界变换。
    const glm::mat4 node_transform{parent_transform * to_glm_mat4(node->mTransformation)};

    for (unsigned int mesh_slot{0U}; mesh_slot < node->mNumMeshes; ++mesh_slot) {
        const unsigned int scene_mesh_index{node->mMeshes[mesh_slot]};
        const GpuMesh& gpu_mesh{gpu_meshes[scene_mesh_index]};
        if (gpu_mesh.index_count == 0) {
            continue;
        }

        // OpenGL: 按 GLM 列主序写入当前程序的变换矩阵。
        glUniformMatrix4fv(glGetUniformLocation(shader_program, "model"), 1, GL_FALSE,
                           glm::value_ptr(node_transform));
        glBindVertexArray(gpu_mesh.vertex_array_object);
        // OpenGL: 最后一个参数是当前 EBO 的字节偏移，空指针对应起点。
        glDrawElements(GL_TRIANGLES, gpu_mesh.index_count, GL_UNSIGNED_INT, nullptr);
    }

    for (unsigned int child{0U}; child < node->mNumChildren; ++child) {
        render_node(node->mChildren[child], node_transform, shader_program, gpu_meshes);
    }
}
```

两点值得注意：

1. **矩阵换算**　`aiMatrix4x4` 按行存放元素，`glm::mat4` 构造函数按列接收元素。`to_glm_mat4` 先取第一列 `a1, b1, c1, d1`，再取其余三列，保持数学矩阵不变。这里使用列向量，`父级变换 × 当前节点变换 × 顶点` 会先应用当前节点的变换。比如子节点沿 x 平移 1，父节点缩放 2 倍，子节点原点最终落在 x = 2。
2. **上传一次、绘制多次**：GPU 资源按场景 mesh 下标只建一份；递归时同一 mesh 被多个节点引用就直接复用，只换 model 矩阵。

> **分层解释：** 模型加载涉及的三方职责——
> - **Assimp（库）**：解析文件格式、生成统一数据模型、执行后处理；不碰 OpenGL。
> - **应用程序（本示例）**：把 aiMesh 的数据搬进 VBO/EBO、查看材质引用（到 `03_model` 才交给 stb_image 读取图像）、沿节点树累计变换并发出绘制调用。
> - **OpenGL/驱动**：只接收「顶点数据 + 矩阵 + 绘制命令」，对模型文件一无所知。

## 运行本仓库示例

示例加载 `assets/models/crate/crate.obj`（本仓库手写的单 mesh 立方体模型——OBJ 和 MTL 是文本文件，PPM 贴图使用二进制像素数据），并在控制台打印场景统计：

```text
scene: 1 mesh(es), 2 material(s)
  mesh[0] 'crate': 24 vertices, 12 faces, material 1, normals=yes, uv=yes
  material[0] 'DefaultMaterial': diffuse maps=0
  material[1] 'crate': diffuse maps=1 (first: crate_diffuse.ppm)
```

24 个顶点（每面 4 个）、6 个四边形面被 `aiProcess_Triangulate` 拆成 12 个三角形——OBJ 里写的四边形不需要我们预处理。注意网格用的是索引为 1 的材质。这里打印的 `12 faces` 都是三角形。遇到点或线时，`faces` 也会计入这些图元，不能直接把这个数乘以 3 当作索引总数。下面是本仓库的运行画面，第 1 页固定箱子，左边用颜色显示世界空间法线，右边用红、绿通道分别显示 u、v。

![](../img/03/01/assimp.png)

按 **空格** 切到第 2 页，箱子绕 Y 轴自转。看同一个面，左边的颜色会随朝向变化，右边的渐变则跟着这一面一起转。两边都从整体旋转矩阵开始递归，使用同一帧的角度。

![本仓库实测，旋转中的法线与 UV](../img/03/01/assimp_rotation.png)

下面是 `01_assimp/main.cpp` 两页共用的片段着色器。

```glsl
#version 330 core
in vec3 normal_world;
in vec2 uv;
uniform bool show_uv;
out vec4 frag_color;

void main()
{
    // 法线可视化：把 [-1, 1] 的法线分量映射到 [0, 1] 的 RGB，直观展示几何朝向。
    vec3 color = show_uv ? vec3(uv, 0.2) : normalize(normal_world) * 0.5 + 0.5;
    frag_color = vec4(color, 1.0);
}
```

> **进阶（法线可视化——本示例的验证手段）：** **先看法线，再查光照公式。** 左侧直接输出 `normalize(normal_world) * 0.5 + 0.5`：把法线三个分量从 [-1,1] 映射到 [0,1] 当作 RGB。朝 +x 的面偏红、朝 +y 的面偏绿、朝 +z 的面偏蓝，法线错误（面朝向与颜色不符、明暗分裂）一眼可见。左右对照时，UV 可以帮助你认出旋转前后的同一面。

在接下来的两节中，我们将依次创建自己的 [`Mesh`](02_mesh.md) 和 [`Model`](03_model.md) 封装来加载并使用刚刚介绍的结构储存导入后的模型。如果我们想要绘制一个模型，我们不需要将整个模型渲染为一个整体，只需要渲染组成模型的每个独立的网格就可以了。

## 练习

下面是本仓库为 `01_assimp` 补充的练习。

- 打开 `assets/models/crate/crate.obj` 通读：`mtllib`/`usemtl`/`v`/`vt`/`vn`/`f` 各是什么，数一数 24 个顶点怎么被 6 个四边形面引用。
- 在 `import_flags` 里加上 `aiProcess_FlipUVs`，观察右边绿色渐变的方向，左边的法线颜色有没有变化？再对照 `03_model` 思考为什么加载这些纹理时要避免重复翻转。
- 把 `model_path` 的参数改成不存在的文件，观察 `GetErrorString()` 输出的错误信息与程序的优雅退出。

## 本仓库示例

示例目录：`apps/03_model_loading/01_assimp/`

构建（默认 MinGW GCC Debug，需 MSYS2 UCRT64 在 PATH 中）：

```powershell
conan install . -of build/mingw-gcc-debug -pr:h conan/profiles/mingw-gcc -pr:b conan/profiles/mingw-gcc -s build_type=Debug --build=missing
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug
```

运行：

```powershell
.\build\mingw-gcc-debug\apps\03_model_loading\01_assimp\03_model_loading__01_assimp.exe
```

直接启动后，按 **空格** 在静止与自转之间切换，按 **Esc**（退出键）退出。控制台打印网格与材质统计。

## 本章整体回顾

本节解决了「模型文件怎么变成内存数据」：

- **局部（数据模型）**：aiScene（场景）→ aiNode 树（层级变换 + mesh 引用）→ aiMesh（顶点/法线/UV/索引）→ aiMaterial（贴图路径/参数）；数据与结构分离，mesh 可被多节点共享。
- **局部（导入管线）**：`Importer::ReadFile` + 后处理标志（Triangulate/GenSmoothNormals/JoinIdenticalVertices/OptimizeMeshes）+ 场景完整性检查；aiScene 归 Importer 所有。
- **整体（一条新数据流的起点）**：模型文件 → Assimp → aiScene → 应用侧上传 GPU → 递归节点树绘制。目前「上传」和「绘制」的代码还是手写散装（GpuMesh + render_node），每个新示例都要复制一遍——下一节把这些样板封装成 **Mesh** 结构体，让「一份几何 + 一份材质」成为一个可复用的对象。

下一节：[Mesh](02_mesh.md)
