# 法线贴图

| 项目 | 信息 |
| --- | --- |
| 原文 | [Normal-Mapping](https://learnopengl.com/Advanced-Lighting/Normal-Mapping) |
| 作者 | Joey de Vries |
| 翻译 | [Django](http://bullteacher.com/) |
| 校对 | [KenLee](https://hellokenlee.github.io/) |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/05%20Advanced%20Lighting/04%20Normal%20Mapping/) |
| 本仓库示例 | [main.cpp](../../apps/05_advanced_lighting/05_normal_mapping/main.cpp) |

> **译注**　中文站提示本节暂未完全重写，建议对照[英文原文](https://learnopengl.com/Advanced-Lighting/Normal-Mapping)阅读。

我们的场景中有很多细节都来自纹理。比如，砖块的表面并不是完全平坦的，它包含许多细小的凹凸，砖块之间还有向内凹陷的缝隙。我们把一张砖墙的纹理贴在平面上，再用前面学过的光照模型照亮它，看看会发生什么。

![上游教学图：normal_mapping_flat.png](../img/05/05/normal_mapping_flat.png)

光照看起来还是像照在一个平坦的表面上。是什么让光照计算把砖墙看成一个平面呢？回想一下漫反射和镜面反射的计算，我们一直在用表面的法向量。现在整个平面上的法向量都指向同一个方向。如果每个片段都有自己不同的法向量会怎样？

镜面遮罩只能改变高光强弱，不能凭空补出法线朝向。为片段提供不同法线，可以模拟许多微小表面的反射方向。

![上游教学图：normal_mapping_surfaces.png](../img/05/05/normal_mapping_surfaces.png)

让每个片段使用自己的法线，我们就可以让光照看起来好像表面由许多微小的平面组成。用一张纹理为每个片段提供法线的技术叫做**法线贴图**（Normal Mapping）。把它应用到砖墙上，效果就像下面这样。

![上游教学图：normal_mapping_compare.png](../img/05/05/normal_mapping_compare.png)

你可以看到，细节有了很大的提升。我们只改变了光照计算中使用的法线，原有的光照公式仍然可以使用。

> **补充**　**法线贴图改变光照使用的局部法线方向，不改变三角形位置或真实轮廓。** 在平面上只贴砖墙颜色，光照仍把它看作一个平面：砖缝和坑洞的颜色存在，却没有相应的方向变化。

法线贴图属于表面凹凸表达技术，但不宜把它与所有 bump mapping 完全等同：高度图求导与直接存法线是不同的数据表示。

应用定义 UV、切线基和贴图约定，Assimp 可以计算导入网格的切线，OpenGL 只按属性和纹理格式提供数值，驱动执行自定义光照；GLFW 不会决定法线图的绿色通道应如何解释。

```mermaid
flowchart LR
    A[几何边与 UV 差分] --> B[T/B/N 顶点属性]
    B --> C[模型变换与重正交化]
    D[线性法线纹理 RGB] --> E[解码到有符号方向]
    C --> F[切线到世界 TBN]
    E --> F
    F --> G[与同空间 L/V 计算光照]
```

## 法线贴图

为使法线贴图工作，我们需要为每个片段提供一个法线。像漫反射贴图和镜面光贴图一样，我们可以使用一个 2D 纹理来储存法线数据。这样我们就可以从 2D 纹理中采样得到特定纹理坐标处的法线向量。

如果你想一想，就会知道纹理中的颜色向量用 r、g、b 分量代表一个 3D 向量。类似地，我们也可以将法线向量的 x、y、z 分量储存到纹理中，代替颜色的 r、g、b 分量。单位法线向量的各分量都在 $[-1,1]$ 之间，所以我们先要将它们映射到 $[0,1]$ 的范围。把法线 $\mathbf n$ 编码成 $\mathbf c=(\mathbf n+1)/2$ 就可以了。

将法线向量变换为这样的 RGB 值，我们就能把表面各处的法线保存在 2D 纹理中。教程开头展示的砖块的法线贴图如下所示。

![上游教学图：normal_mapping_normal_map.png](../img/05/05/normal_mapping_normal_map.png)

常见切线空间图偏蓝，是因为大部分法线接近切线空间 +Z，对应约 (0.5,0.5,1)。它不表示所有法线都恰好等于 +Z，也不能单看蓝色就断言资源正确。模式 0 使用几何法线，模式 2 使用正确的切线基，两者的材质、光源和旋转保持一致。

> **补充（读取法线）**　采样后用 $2\mathbf c-1$ 把各分量映射回 $[-1,1]$，并将向量重新归一化。法线贴图保存的是方向数据，应使用线性内部格式，不能对采样值执行 sRGB 解码。

![上游教学图：normal_mapping_correct.png](../img/05/05/normal_mapping_correct.png)

> **补充（图片方向）**　图片上下翻转改变的是 UV 与图像行的对应；绿色通道翻转改变的是切线空间 Y 分量符号。两者相关但不能无条件互相替代。法线资源可能采用 +Y 或 -Y 约定，应与模型 UV、副切线方向和加载约定一起检查。本仓库颜色、法线使用同一套坐标，资源取自官方代码仓库，不额外逐张随意翻转。

然而，刚才的做法还有个问题。上面的例子能用，是因为平面的法线正好指向正 Z 方向。可是，如果我们在表面法线指向正 Y 方向的平面上使用同一张法线贴图，会发生什么呢？

![上游教学图：normal_mapping_ground.png](../img/05/05/normal_mapping_ground.png)

光照看起来完全不对！平面现在朝向正 Y 方向，而我们还在把从法线贴图中采样得到的向量直接当作世界空间的方向。平面转过去了，这些向量却没有跟着转。下图展示了这种情况下采样法线的大致方向。

![上游教学图：normal_mapping_ground_normals.png](../img/05/05/normal_mapping_ground_normals.png)

模式 1 故意忽略 TBN，把切线方向当世界方向，旋转后的平面会产生错误高光。为每个面重新画一张世界空间图并不适合通用可复用材质。对象空间法线图是另一种合法表示，但需要相应的变换流程，不能把它和切线图混用。

## 切线空间

另一个解决方案是，在一个相对于表面的坐标空间中描述法线，再把这些法线变换到我们进行光照计算的空间里。这样，不管表面朝向哪里，我们始终都能使用同一张法线贴图。这个坐标空间叫做**切线空间**（Tangent Space）。

这种矩阵叫做 **TBN 矩阵**。这三个字母分别代表切线（Tangent）、副切线（Bitangent）和法线（Normal）。要构建这样一个把切线空间变换到其它空间的矩阵，我们需要找到这个坐标空间的三个基向量。这和我们在[摄像机教程](../01_getting_started/09_camera.md)中做的很类似。

我们已经知道了其中的一个向量，也就是表面的法线。切线沿纹理坐标 U 增大的方向，副切线沿 V 增大的方向。下面的图片展示了一个表面的三个向量。

![上游教学图：normal_mapping_tbn_vectors.png](../img/05/05/normal_mapping_tbn_vectors.png)

计算出切线和副切线并不像计算法线那么直接。注意上图中三角形的两条边。沿着其中的一条边从一个顶点走到另一个顶点，纹理坐标 U 和 V 各自变化了多少？如果知道单位 U 和单位 V 的变化各自对应表面上的哪一段位移，就可以把这条边写成这两段位移的线性组合。

设三角形两条边为 $E_1=P_1-P_0$、$E_2=P_2-P_0$，UV 差分为 $(\Delta U_1,\Delta V_1)$、$(\Delta U_2,\Delta V_2)$。由于 T/B 代表沿 UV 轴的表面变化，有

![上游教学图：normal_mapping_surface_edges.png](../img/05/05/normal_mapping_surface_edges.png)

$$E_1=\Delta U_1T+\Delta V_1B,\qquad E_2=\Delta U_2T+\Delta V_2B.$$

每个向量式都可按 XYZ 展开，例如 $E_{1x}=\Delta U_1T_x+\Delta V_1B_x$，其他分量同理。把它们整理为矩阵方程：

$$\begin{bmatrix}E_1^T\\E_2^T\end{bmatrix}=
\begin{bmatrix}\Delta U_1&\Delta V_1\\\Delta U_2&\Delta V_2\end{bmatrix}
\begin{bmatrix}T^T\\B^T\end{bmatrix}.$$

左乘 UV 差分矩阵的逆，即可解出切线基。设 $D=\Delta U_1\Delta V_2-\Delta U_2\Delta V_1$：

$$\begin{bmatrix}T^T\\B^T\end{bmatrix}=
\frac1D\begin{bmatrix}\Delta V_2&-\Delta V_1\\-\Delta U_2&\Delta U_1\end{bmatrix}
\begin{bmatrix}E_1^T\\E_2^T\end{bmatrix}.$$

因此 $T=(\Delta V_2E_1-\Delta V_1E_2)/D$，$B=(-\Delta U_2E_1+\Delta U_1E_2)/D$。若 D=0，UV 映射退化，不能求这个逆，应拒绝或修复数据；不是加一个任意很小的分母就能恢复真实切线。

有了最后这个等式，我们就可以用公式、三角形的两条边以及纹理坐标计算出切线向量$T$和副切线$B$。

> **译注**　如果你对这些数学内容不理解也不用担心。可以先记住怎样从三角形的顶点和纹理坐标求得切线和副切线，再对照线性代数中的矩阵求逆回看上面的推导。关键是理解切线空间的含义。

### 手工计算切线和副切线

这个教程的 demo 场景中有一个简单的 2D 平面，它朝向正 z 方向。这次我们会使用切线空间来实现法线贴图，所以我们可以使平面朝向任意方向，法线贴图仍然能够工作。使用前面讨论的数学方法，我们来手工计算出表面的切线和副切线向量。

> **本仓库示例**　本例用四个位置组成两组三角形，UV 覆盖 [0,1]²。每个三角形分别计算两条边和两个 UV 差，再套用公式。平面朝 +Z，两条切线归一化后是 +X 与 +Y。

```cpp
void append_triangle(std::vector<vertex>& vertices, const std::array<glm::vec3, 3>& points,
                     const std::array<glm::vec2, 3>& uv) {
    const glm::vec3 edge1{points[1] - points[0]};
    const glm::vec3 edge2{points[2] - points[0]};
    const glm::vec2 delta1{uv[1] - uv[0]};
    const glm::vec2 delta2{uv[2] - uv[0]};
    const float determinant{delta1.x * delta2.y - delta2.x * delta1.y};
    const glm::vec3 tangent{glm::normalize((delta2.y * edge1 - delta1.y * edge2) / determinant)};
    const glm::vec3 bitangent{glm::normalize((-delta2.x * edge1 + delta1.x * edge2) / determinant)};
    const glm::vec3 normal{glm::normalize(glm::cross(edge1, edge2))};
    for (std::size_t index{0U}; index < 3U; ++index) {
        vertices.push_back({points[index], normal, uv[index], tangent, bitangent});
    }
}
```

这里生成的 UV 已知不退化。通用模型加载器必须另外检查输入；同一三角形的三个顶点可共享计算结果，但跨三角形平滑时应考虑硬边、UV 缝与手性，不能把所有方向无条件平均。

![上游教学图：normal_mapping_tbn_shown.png](../img/05/05/normal_mapping_tbn_shown.png)

### 切线空间法线贴图

把 T/B/N 作为顶点属性上传。变到世界空间时，切线是表面的方向，使用 model 的线性部分；法线使用逆转置。原文建议把所有基向量一概改用法线矩阵不够准确，非均匀缩放下应区分两类向量，再重正交化。

```glsl
#version 330 core
layout(location=0) in vec3 a_pos;
layout(location=1) in vec3 a_normal;
layout(location=2) in vec2 a_tex_coord;
layout(location=3) in vec3 a_tangent;
layout(location=4) in vec3 a_bitangent;
out vec3 world_position;
out vec3 world_normal;
out vec2 tex_coord;
out mat3 surface_tbn;
out vec3 tangent_light;
out vec3 tangent_camera;
out vec3 tangent_position;
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform vec3 light_pos;
uniform vec3 camera_pos;
void main() {
    vec4 position = model * vec4(a_pos,1.0);
    vec3 normal = normalize(transpose(inverse(mat3(model))) * a_normal);
    vec3 tangent = normalize(mat3(model) * a_tangent);
    tangent = normalize(tangent - dot(tangent,normal) * normal);
    float handedness = dot(cross(normal,tangent),mat3(model) * a_bitangent) < 0.0 ? -1.0 : 1.0;
    vec3 bitangent = handedness * cross(normal,tangent);
    surface_tbn = mat3(tangent,bitangent,normal);
    mat3 world_to_tangent = transpose(surface_tbn);
    tangent_light = world_to_tangent * light_pos;
    tangent_camera = world_to_tangent * camera_pos;
    tangent_position = world_to_tangent * position.xyz;
    world_position = position.xyz;
    world_normal = normal;
    tex_coord = a_tex_coord;
    gl_Position = projection * view * position;
}
```

`mat3(T,B,N)` 的列就是三个基向量，因此把切线方向左乘它，得到世界方向。对右手正交基，B 的方向为 `cross(N,T)`；原译文的 `cross(T,N)` 会反向，除非同时采用相反的手性约定。镜像 UV 需保存手性，本例通过导入的副切线方向判断符号。

现在我们有了 TBN 矩阵，接下来可以怎么做呢？我们有两种选择。

1. 用 TBN 矩阵把从法线贴图中采样得到的法线变换到世界空间，所有的光照计算仍然在世界空间里进行。
2. 反过来，将光源位置、摄像机位置和片段位置变换到切线空间。这样就能直接使用解码后的切线空间法线来计算光照。

> **本仓库示例**　模式 2 和模式 4 对照这两种做法。第二种做法利用正交归一基的转置完成逆变换。

```glsl
#version 330 core
in vec3 world_position;
in vec3 world_normal;
in vec2 tex_coord;
in mat3 surface_tbn;
in vec3 tangent_light;
in vec3 tangent_camera;
in vec3 tangent_position;
out vec4 frag_color;
uniform sampler2D diffuse_texture;
uniform sampler2D normal_texture;
uniform sampler2D specular_texture;
uniform vec3 light_pos;
uniform vec3 camera_pos;
uniform int mode;
void main() {
    vec3 mapped = normalize(texture(normal_texture,tex_coord).rgb * 2.0 - 1.0);
    vec3 normal = mode == 0 ? normalize(world_normal) : mode == 1 ? mapped :
        normalize(surface_tbn * mapped);
    vec3 light_dir = normalize(light_pos-world_position);
    vec3 view_dir = normalize(camera_pos-world_position);
    if (mode == 4) {
        normal = mapped;
        light_dir = normalize(tangent_light-tangent_position);
        view_dir = normalize(tangent_camera-tangent_position);
    }
    float diffuse = max(dot(normal,light_dir),0.0);
    float specular = diffuse > 0.0 ? pow(max(dot(normal,normalize(light_dir+view_dir)),0.0),32.0) : 0.0;
    vec3 albedo = texture(diffuse_texture,tex_coord).rgb;
    float mask = texture(specular_texture,tex_coord).r;
    vec3 color = albedo * (0.08 + 0.8 * diffuse) + vec3(mask * specular * 0.4);
    frag_color = vec4(pow(max(color,vec3(0.0)),vec3(1.0/2.2)),1.0);
}
```

当基是单位正交基时，逆矩阵才等于转置，不是任意 TBN 都能这样替换。在顶点阶段变换位置可减少片段阶段乘法，但基跨曲面变化再插值时，两种组织不一定逐像素严格相同。本例的平面基固定，适合直接比较，优化效果仍需具体测量。

![上游教学图：normal_mapping_correct_tangent.png](../img/05/05/normal_mapping_correct_tangent.png)

### 复杂物体

我们已经说明了如何通过手工计算切线和副切线向量来使用切线空间和法线贴图。幸运的是，大多数时候，在模型加载器中实现一次就行了。还记得我们在模型加载一章中使用的 Assimp 吗？只要模型有合适的法线和纹理坐标，就可以让它帮我们计算切线和副切线。

> **本仓库示例**　模式 3 导入带 UV 的箱子模型，启用 `aiProcess_CalcTangentSpace`，再读取每个网格的 `mTangents`、`mBitangents` 和材质纹理。

```cpp
std::vector<material_mesh> load_normal_model(gpu_resources& resources) {
    Assimp::Importer importer{};
    const auto path{asset_path("models/relief_box/relief_box.obj")};
    const aiScene* scene{importer.ReadFile(
        path.string(), aiProcess_Triangulate | aiProcess_GenSmoothNormals |
                           aiProcess_CalcTangentSpace | aiProcess_JoinIdenticalVertices)};
    if (scene == nullptr || scene->mRootNode == nullptr ||
        (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) != 0U) {
        std::cerr << "Model load failed: " << path << ": " << importer.GetErrorString() << '\n';
        return {};
    }
    std::vector<material_mesh> result{};
    if (!upload_model_node(resources, *scene, *scene->mRootNode, glm::mat4{1.0F},
                           path.parent_path(), result))
        return {};
    return result;
}
```

模型节点变换会烘焙到上传数据中：位置含平移，切线与副切线用线性部分，法线用逆转置。之后的绘制仍可有整体 model 变换。材质读取过程如下：

```cpp
GLuint material_texture(gpu_resources& resources, const aiMaterial& material, aiTextureType type,
                        const std::filesystem::path& directory, bool srgb) {
    aiString relative{};
    if (material.GetTexture(type, 0, &relative) != AI_SUCCESS) {
        std::cerr << "Required material texture missing, type=" << static_cast<int>(type) << '\n';
        return 0U;
    }
    return load_texture(resources, directory / relative.C_Str(), srgb);
}
```

OBJ 的 `map_Bump` 常被导入为 `aiTextureType_HEIGHT`，但 bump 语义本来可以是真高度，**不能把所有 HEIGHT 纹理都当作法线图**。本例自制 MTL 明确注明它存的是官方砖墙切线法线；程序先查 NORMALS，再按该资源约定回退到 HEIGHT，颜色图按 sRGB 读取，法线和镜面遮罩按线性读取。

![上游教学图：normal_mapping_complex_compare.png](../img/05/05/normal_mapping_complex_compare.png)

上图使用上游复杂模型，下图对比高精度几何与低精度几何加法线图。它们说明微观光照细节可以来自纹理，但真实轮廓、遮挡和大尺度几何不能由法线图补回。

![上游教学图：normal_mapping_comparison.png](../img/05/05/normal_mapping_comparison.png)

模型需要有效 UV 与法线；导入库能计算切线不代表任意镜像、退化或缝合网格都适合直接使用。应保留 UV 缝和硬边的顶点拆分，并让烘焙工具和运行时采用兼容的切线基约定。

## 最后一件事

插值、平均和非均匀变换会让 T 不再垂直 N。Gram-Schmidt 处理先从 T 中减去 N 方向分量，再归一化；B 用带手性符号的叉积恢复。本例顶点程序已包含 `T-dot(T,N)*N` 这一步，而非仅把平均后的三个向量各自归一化。

> **常见误解：** 将 T、B、N 分别归一化只能使长度为 1，不能保证相互垂直；法线图“偏蓝”也不能证明模型使用了正确空间和手性。

> **进阶（切线基约定）：** **法线贴图与切线生成规则必须配套。** 同一个低模网格可以因 UV 接缝、顶点平均权重和镜像手性不同得到不同的切线基。烘焙时若采用另一套规则，运行时即使公式无误也可能看到接缝。调试时可先显示几何法线，再显示 T/B 与采样法线，逐层确认数据；本例手工平面给出已知正确的参考基，再扩展到 Assimp 导入路径。

## 附加资源

- [这个diffuse纹理](https://learnopengl.com/img/textures/brickwall.jpg)
- [这个法线贴图](https://learnopengl.com/img/textures/brickwall_normal.jpg)
- [摄像机教程](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/01%20Getting%20started/09%20Camera.md)
- [源代码](http://www.learnopengl.com/code_viewer.php?code=advanced-lighting/normal_mapping)
- [顶点](http://www.learnopengl.com/code_viewer.php?code=advanced-lighting/normal_mapping&type=vertex)
- [像素](http://www.learnopengl.com/code_viewer.php?code=advanced-lighting/normal_mapping&type=fragment)
- [Tutorial 26: Normal Mapping](http://ogldev.atspace.co.uk/www/tutorial26/tutorial26.html)
- [How Normal Mapping Works](https://www.youtube.com/watch?v=LIOPYmknj5Q)
- [Normal Mapping Mathematics](https://www.youtube.com/watch?v=4FaWLgsctqY)
- [Tutorial 13: Normal Mapping](http://www.opengl-tutorial.org/intermediate-tutorials/tutorial-13-normal-mapping/)

## 本仓库示例

源码：[main.cpp](../../apps/05_advanced_lighting/05_normal_mapping/main.cpp)，目标 `05_advanced_lighting__05_normal_mapping`。helper 保留在各文件匿名命名空间，不依赖共享源码；GLSL 为内嵌字符串。必需 uniform 在初始化时检查并缓存，资源由上下文有效期内的 RAII 守卫释放。

```powershell
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug --target 05_advanced_lighting__05_normal_mapping
.\build\mingw-gcc-debug\apps\05_advanced_lighting\05_normal_mapping\05_advanced_lighting__05_normal_mapping.exe
```

依赖安装与其他 preset 见[构建指南](../build.md)。Esc 退出，WASD 移动，鼠标转向，滚轮调整 FOV，空格依次切换以下模式，从模式 0 开始。

| 模式 | 可观察内容 |
| --- | --- |
| 0 | 几何法线基准 |
| 1 | 忽略 TBN 的错误对照 |
| 2 | 旋转平面，采样法线变到世界空间 |
| 3 | Assimp 模型、材质法线/镜面图与切线 |
| 4 | 平面在切线空间计算光照 |

![本仓库模式 0 实测截图](../img/05/05/05_normal_mapping.png)

![本仓库模式 2 实测截图](../img/05/05/05_normal_mapping_mapped.png)

## 本章整体回顾

UV 决定局部切线方向，TBN 将法线图与光照统一到同一空间；手性、逆转置和正交性不能混淆。

图片和示例资源见[图片记录](../img/05/README.md)与[资源来源](../../assets/chapter05_resources.md)。

技术核校：[英文原文](https://learnopengl.com/Advanced-Lighting/Normal-Mapping)、[OpenGL 3.3 Core 规范](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)、[GLSL 3.30 规范](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)。 Assimp 切线处理另见[官方后处理说明](https://the-asset-importer-lib-documentation.readthedocs.io/en/latest/usage/postprocessing.html)。

下一节：[视差贴图](06_parallax_mapping.md)。
