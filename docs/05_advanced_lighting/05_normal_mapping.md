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

我们的场景中已经充满了多边形物体，其中每个物体都可能由成百上千个平坦的三角形组成。我们给三角形贴上纹理来增加细节，提升真实感，隐藏多边形几何体是由无数三角形组成的事实。纹理确有助益，然而当你近看它们时，这个事实便隐藏不住了。现实中的物体表面并非是平坦的，而是表现出无数（凹凸不平的）细节。

拿砖块的表面来说，它非常粗糙，显然不是完全平坦的：它包含着接缝处的水泥凹痕，以及非常多的细小的空洞。如果我们在一个有光的场景中看这样一个砖块的表面，问题就出来了。下图中我们可以看到砖块纹理应用到了平坦的表面，并被一个点光源照亮。

![上游教学图：normal_mapping_flat.png](../img/05/05/normal_mapping_flat.png)

光照并没有表现出任何裂痕和孔洞，完全忽略了砖块之间凹进去的线条，表面看起来完全就是平的。我们可以使用镜面光贴图让部分表面的高光暗一些，以此部分地解决问题。镜面遮罩只能改变高光强弱，不能凭空补出法线朝向。为片段提供不同法线，可以模拟许多微小表面的反射方向。

是什么让光照计算把砖墙看成一个平面呢？回想一下漫反射和镜面反射的计算，我们一直在用表面的法向量。现在整个平面上的法向量都指向同一个方向。如果每个片段都有自己不同的法向量会怎样？这样我们就可以根据表面细微的细节对法线向量进行改变，获得一种表面看起来复杂得多的幻觉。

![上游教学图：normal_mapping_surfaces.png](../img/05/05/normal_mapping_surfaces.png)

让每个片段使用自己的法线，我们就可以让光照看起来好像表面由许多微小的平面组成。用一张纹理为每个片段提供法线的技术叫做**法线贴图**（Normal Mapping）。把它应用到砖墙上，效果就像下面这样。

![上游教学图：normal_mapping_compare.png](../img/05/05/normal_mapping_compare.png)

你可以看到细节获得了极大提升。因为我们只需要改变每个片段参与光照计算的法线向量，并不需要改变所有光照公式。原先我们插值得到一个表面法线，现在还可以从纹理中取得这个位置特有的法线。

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

由于法线向量是个几何量，而我们通常用纹理储存颜色信息，用纹理储存法线向量似乎不太直观。如果你想一想，就会知道纹理中的颜色向量用 r、g、b 分量代表一个 3D 向量。类似地，我们也可以将法线向量的 x、y、z 分量储存到纹理中，代替颜色的 r、g、b 分量。单位法线向量的各分量都在 $[-1,1]$ 之间，所以我们先要将它们映射到 $[0,1]$ 的范围。把法线 $\mathbf n$ 编码成 $\mathbf c=(\mathbf n+1)/2$ 就可以了。

将法线向量变换为这样的 RGB 值，我们就能把表面各处的法线保存在 2D 纹理中。教程开头展示的砖块的法线贴图如下所示。

![上游教学图：normal_mapping_normal_map.png](../img/05/05/normal_mapping_normal_map.png)

这会是一张偏蓝色调的纹理。常见切线空间图偏蓝，是因为大部分法线接近切线空间 +Z，对应约 (0.5,0.5,1)。它不表示所有法线都恰好等于 +Z，也不能单看蓝色就断言资源正确。法线向量从 z 轴方向向其它方向轻微偏移，颜色也就发生了轻微变化。例如，你可以看到图中每块砖的上沿偏绿。这表示法线向正 y 方向偏，编码后的绿色分量大于 0.5。

在一个简单的朝向正 z 轴的平面上，我们可以用[这张漫反射纹理](../../assets/textures/advanced_lighting/brickwall.jpg)和[这张法线贴图](../../assets/textures/advanced_lighting/brickwall_normal.jpg)来渲染前面部分的图片。要注意的是这个链接里的法线贴图和上面展示的那个不一样。

> **译注（图片方向）**　早期示例讨论了 SOIL 载入图像的行序，以及链接中的法线图为何把绿色分量反了过来。图片上下翻转改变的是 UV 与图像行的对应；绿色通道翻转改变的是切线空间 Y 分量符号。两者相关但不能无条件互相替代。法线资源可能采用 +Y 或 -Y 约定，应与模型 UV、副切线方向和加载约定一起检查。本仓库颜色、法线使用同一套坐标，资源取自官方代码仓库，由 stb_image 按文件行序解码，不另行翻转图像或绿色分量。

加载纹理，把它们绑定到合适的纹理单元。下面摘自 `05_normal_mapping/main.cpp` 的平面示例。颜色纹理按 sRGB 读取，法线图和镜面遮罩都按线性数据读取。

```cpp
    const GLuint diffuse{
        load_texture(resources, asset_path("textures/advanced_lighting/brickwall.jpg"), true)};
    const GLuint normal{load_texture(
        resources, asset_path("textures/advanced_lighting/brickwall_normal.jpg"), false)};
    const GLuint specular{
        load_texture(resources, asset_path("textures/container_specular.ppm"), false)};
    if (program.id == 0U || diffuse == 0U || normal == 0U || specular == 0U)
        return EXIT_FAILURE;
```

```cpp
        set_int(program, "diffuse_texture", 0);
        set_int(program, "normal_texture", 1);
        set_int(program, "specular_texture", 2);
```

```cpp
                bind_texture(0, diffuse);
                bind_texture(1, normal);
                bind_texture(2, specular);
                draw_object(program, quad, wall);
```

再来看看片段着色器。第 1 页右侧先直接使用下面这一行解码得到的 `mapped`。

```glsl
    vec3 mapped = normalize(texture(normal_texture,tex_coord).rgb * 2.0 - 1.0);
```

> **补充（读取法线）**　采样后用 $2\mathbf c-1$ 把各分量映射回 $[-1,1]$，并将向量重新归一化。法线贴图保存的是方向数据，应使用线性内部格式，不能对采样值执行 sRGB 解码。

这里我们将被采样的法线颜色从 0 到 1 重新映射回 −1 到 1，便能将 RGB 颜色重新处理成法线，然后使用采样出的法线向量进行光照计算。在例子中我们使用的是 Blinn-Phong 着色器。通过慢慢移动光源，你就能明白法线贴图是什么意思了。

![上游教学图：normal_mapping_correct.png](../img/05/05/normal_mapping_correct.png)

按 **L** 让光源左右移动，再按一次停在当前位置。留意左图高光经过砖缝时的形状，再看右图的砖块边缘。

![本仓库第 1 页实测，朝向 +Z 的平面，几何法线与直接使用解码法线](../img/05/05/05_normal_mapping.png)

然而，刚才的做法还有个问题。上面的例子能用，是因为平面的法线正好指向正 Z 方向。可是，如果我们在表面法线指向正 Y 方向的平面上使用同一张法线贴图，会发生什么呢？

![上游教学图：normal_mapping_ground.png](../img/05/05/normal_mapping_ground.png)

光照看起来完全不对！平面现在朝向正 Y 方向，而我们还在把从法线贴图中采样得到的向量直接当作世界空间的方向。平面转过去了，这些向量却没有跟着转。下图展示了这种情况下采样法线的大致方向。

![上游教学图：normal_mapping_ground_normals.png](../img/05/05/normal_mapping_ground_normals.png)

你可以看到采样法线大都朝着 z 方向，它们本该围绕表面法线指向的 y 方向分布。一个可行的方案是为每个表面制作单独的法线贴图。如果是一个立方体，我们就需要为六个方向分别准备数据。如果模型上有无数个朝向不同方向的表面，这就很不方便了。

> **译注**　实际上，对于复杂模型，可以把朝向各个方向的法线储存在同一张图的不同区域。你可能见过不只是蓝色的对象空间法线贴图。物体运动时，还需要把它们从对象空间变换到光照所用的空间。如果希望像使用漫反射纹理那样，把同一块砖墙重复贴在立方体的不同面上，就得考虑每个面的朝向。

切到第 2 页，左侧仍将解码出的三个分量直接当作世界空间方向，右侧让法线跟着平面一起转。按 **G** 把平面放倒，重现上面的地面例子。

![本仓库第 2 页实测，平面绕 Y 轴旋转 −35°，左侧忽略朝向，右侧使用 TBN](../img/05/05/normal_rotated.png)

![本仓库第 2 页实测，按 G 转到 +Y 地面后，比较砖缝和高光](../img/05/05/normal_ground.png)

另一个解决方案是，在一个相对于表面的坐标空间中描述法线，再把这些法线变换到我们进行光照计算的空间里。这样，不管表面朝向哪里，我们始终都能使用同一张法线贴图。这个坐标空间叫做**切线空间**（Tangent Space）。

## 切线空间

切线空间是位于三角形表面之上的局部坐标系。在这个空间中，未受扰动的表面法线永远指着正 z 方向。从法线贴图中采到的向量可以偏离这个方向。使用一个特定的矩阵，我们就能将切线空间中的法线向量变换到世界空间或观察空间中。

回到上个例子。地面的法线朝向正 y 方向，只要让切线空间的正 z 方向和它对齐，贴图中的细节就能跟着表面转过去。切线空间的一大好处是我们可以为不同朝向的表面计算出这样的矩阵。

这种矩阵叫做 **TBN 矩阵**。这三个字母分别代表切线（Tangent）、副切线（Bitangent）和法线（Normal）。要构建这样一个把切线空间变换到其它空间的矩阵，我们需要找到这个坐标空间的三个基向量。这和我们在[摄像机教程](../01_getting_started/09_camera.md)中做的很类似。

我们已经知道了其中的一个向量，也就是表面的法线。切线沿纹理坐标 U 增大的方向，副切线沿 V 增大的方向。下面的图片展示了一个表面的三个向量。

![上游教学图：normal_mapping_tbn_vectors.png](../img/05/05/normal_mapping_tbn_vectors.png)

计算出切线和副切线并不像计算法线那么直接。注意上图中三角形的两条边。沿着其中的一条边从一个顶点走到另一个顶点，纹理坐标 U 和 V 各自变化了多少？如果知道单位 U 和单位 V 的变化各自对应表面上的哪一段位移，就可以把这条边写成这两段位移的线性组合。

设三角形两条边为 $E_1=P_1-P_0$、$E_2=P_2-P_0$，UV 差分为 $(\Delta U_1,\Delta V_1)$、$(\Delta U_2,\Delta V_2)$。下图把两条边和它们对应的纹理坐标变化画在了一起。

![上游教学图：normal_mapping_surface_edges.png](../img/05/05/normal_mapping_surface_edges.png)

注意上图中的边 $E_2$。先沿着切线走 $\Delta U_2$ 个单位，再沿着副切线走 $\Delta V_2$ 个单位，我们就从这条边的起点走到了终点。对 $E_1$ 也做同样的事情，这样就可以把两条边写成线性组合。这里的 $T$、$B$ 还是每单位纹理坐标对应的位移，先别把它们归一化。

$$E_1=\Delta U_1T+\Delta V_1B,\qquad E_2=\Delta U_2T+\Delta V_2B.$$

我们也可以把它按 x、y、z 分量展开。

$$
\begin{aligned}
(E_{1x},E_{1y},E_{1z}) &= \Delta U_1(T_x,T_y,T_z)+\Delta V_1(B_x,B_y,B_z),\\
(E_{2x},E_{2y},E_{2z}) &= \Delta U_2(T_x,T_y,T_z)+\Delta V_2(B_x,B_y,B_z).
\end{aligned}
$$

上面的方程允许我们把它们写成另一种格式，也就是矩阵乘法。

$$
\begin{bmatrix}E_1^T\\E_2^T\end{bmatrix}=
\begin{bmatrix}\Delta U_1&\Delta V_1\\\Delta U_2&\Delta V_2\end{bmatrix}
\begin{bmatrix}T^T\\B^T\end{bmatrix}.
$$

试着把上面的矩阵乘开，你会发现它们确实是同一种等式。把等式写成矩阵形式的好处是，解 $T$ 和 $B$ 会因此变得很容易。只要在等式两边左乘纹理坐标差分矩阵的逆就可以了。

$$
\begin{bmatrix}T^T\\ B^T\end{bmatrix}=
\begin{bmatrix}\Delta U_1&\Delta V_1\\ \Delta U_2&\Delta V_2\end{bmatrix}^{-1}
\begin{bmatrix}E_1^T\\ E_2^T\end{bmatrix}.
$$

我不打算讲解计算逆矩阵的细节。对于这个可逆的二阶矩阵，只要用它的伴随矩阵（Adjugate Matrix）除以行列式 $D=\Delta U_1\Delta V_2-\Delta U_2\Delta V_1$ 即可。

$$
\begin{bmatrix}T^T\\B^T\end{bmatrix}=
\frac1D\begin{bmatrix}\Delta V_2&-\Delta V_1\\-\Delta U_2&\Delta U_1\end{bmatrix}
\begin{bmatrix}E_1^T\\E_2^T\end{bmatrix}.
$$

因此 $T=(\Delta V_2E_1-\Delta V_1E_2)/D$，$B=(-\Delta U_2E_1+\Delta U_1E_2)/D$。若 D=0，UV 映射退化，不能求这个逆，应拒绝或修复数据；不是加一个任意很小的分母就能恢复真实切线。

有了最后这个等式，我们就可以用公式、三角形的两条边以及纹理坐标计算出切线向量 $T$ 和副切线 $B$。

> **译注**　如果你对这些数学内容不理解也不用担心。可以先记住怎样从三角形的顶点和纹理坐标求得切线和副切线，再对照线性代数中的矩阵求逆回看上面的推导。关键是理解切线空间的含义。

### 手工计算切线和副切线

这个教程的 demo 场景中有一个简单的 2D 平面，它朝向正 z 方向。这次我们会使用切线空间来实现法线贴图，所以我们可以使平面朝向任意方向，法线贴图仍然能够工作。使用前面讨论的数学方法，我们来手工计算出表面的切线和副切线向量。

假设平面使用下面的向量建立起来。四个角从左下角开始逆时针编号，两组三角形分别使用 1、2、3 和 1、3、4。

```cpp
mesh make_quad(gpu_resources& resources) {
    std::vector<vertex> vertices{};
    append_triangle(vertices,
                    {glm::vec3{-1.0F, -1.0F, 0.0F}, {1.0F, -1.0F, 0.0F}, {1.0F, 1.0F, 0.0F}},
                    {glm::vec2{0.0F, 0.0F}, {1.0F, 0.0F}, {1.0F, 1.0F}});
    append_triangle(vertices,
                    {glm::vec3{-1.0F, -1.0F, 0.0F}, {1.0F, 1.0F, 0.0F}, {-1.0F, 1.0F, 0.0F}},
                    {glm::vec2{0.0F, 0.0F}, {1.0F, 1.0F}, {0.0F, 1.0F}});
    return upload_mesh(resources, vertices);
}
```

我们先计算第一个三角形的边和纹理坐标差。以左下角为起点，到右下角是 $E_1=(2,0,0)$，到右上角是 $E_2=(2,2,0)$。对应的 UV 差分别是 $(1,0)$ 和 $(1,1)$。代入上面的等式，$D=1$，所以 $T=E_1$，$B=E_2-E_1$。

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

如果你把代码和最后的等式对比，就会发现这就是直接套用。代码把行列式保存在 `determinant` 中，直接对向量做乘除法，最后再归一化，确保切线和副切线都是单位向量。

对第二个三角形采用类似的步骤。两条边分别为 $(2,2,0)$ 和 $(0,2,0)$，UV 差为 $(1,1)$ 和 $(0,1)$，仍然得到 $T=(2,0,0)$ 和 $B=(0,2,0)$。两个三角形共面，纹理坐标的方向和尺度也相同，所以这次共享的两个顶点不需要再取平均。

这里生成的 UV 已知不退化。通用模型加载器必须另外检查输入；同一三角形的三个顶点可共享计算结果，但跨三角形平滑时应考虑硬边、UV 缝与手性，不能把所有方向无条件平均。

最后的切线和副切线向量的值应该是(1, 0, 0)和(0, 1, 0)，它们和法线(0, 0, 1)组成 TBN 矩阵的一组相互垂直的列向量。在平面上显示出来的 TBN 应该是这样的：

![上游教学图：normal_mapping_tbn_shown.png](../img/05/05/normal_mapping_tbn_shown.png)

每个顶点定义了切线和副切线向量，我们就可以开始实现正确的法线贴图了。

### 切线空间法线贴图

为让法线贴图工作，我们先得在着色器中创建一个 TBN 矩阵。我们先将前面计算出来的切线和副切线向量传给顶点着色器，作为它的属性。位置、法线和纹理坐标占用属性位置 0 到 2，新加的两个向量放在 3 和 4。

```cpp
    constexpr std::array<std::size_t, 5> offsets{
        offsetof(vertex, position), offsetof(vertex, normal), offsetof(vertex, tex_coord),
        offsetof(vertex, tangent), offsetof(vertex, bitangent)};
    for (GLuint index{0U}; index < offsets.size(); ++index) {
        // OpenGL: 记录当前数组缓冲、属性格式、步长和字节偏移。
        glVertexAttribPointer(index, index == 2U ? 2 : 3, GL_FLOAT, GL_FALSE, sizeof(vertex),
                              reinterpret_cast<const void*>(offsets[index]));
        // OpenGL: 使指定属性从 VAO 保存的缓冲布局读取。
        glEnableVertexAttribArray(index);
    }
```

把 T/B/N 作为顶点属性上传。变到世界空间时，切线是表面的方向，使用 model 的线性部分；法线使用逆转置。非均匀缩放下应区分这两类向量，再重正交化。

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

> **重要**　`mat3(T,B,N)` 的列就是三个基向量，因此用它左乘切线空间中的方向向量，得到世界方向。对右手正交基，B 的方向为 `cross(N,T)`；原译文的 `cross(T,N)` 会反向，除非同时采用相反的手性约定。镜像 UV 需保存手性，本例通过导入的副切线方向判断符号。如果单独存储了手性符号，就可以省去完整的副切线属性。

现在我们有了 TBN 矩阵，接下来可以怎么做呢？我们有两种选择。

1. 用 TBN 矩阵把从法线贴图中采样得到的法线变换到世界空间，所有的光照计算仍然在世界空间里进行。
2. 反过来，将光源位置、摄像机位置和片段位置变换到切线空间。这样就能直接使用解码后的切线空间法线来计算光照。

**我们来看看第一种情况。** 从法线贴图中采样得来的法线向量是在切线空间表示的，其它光照向量都是在世界空间表示的。把 TBN 传给片段着色器，我们就能用这个矩阵左乘采样得到的法线，将法线变换到和其它光照向量一样的参考空间中。

在顶点着色器中把 `surface_tbn` 声明为 `out mat3`，在片段着色器中用对应的 `in mat3` 接收。第 3 页左侧使用几何法线，右侧使用 `normalize(surface_tbn * mapped)`。因为最后的法线已经在世界空间中了，就不用改变其它的光照代码了。

![本仓库第 3 页实测，同一面旋转后的砖墙，左侧几何法线，右侧把采样法线变换到世界空间](../img/05/05/05_normal_mapping_mapped.png)

**我们同样看看第二种情况。** 我们用 TBN 矩阵的逆矩阵将所有相关的世界空间向量转变到采样所得法线向量的空间，也就是切线空间。TBN 的构建还是一样，但这次需要它的逆矩阵。

注意，这里我们使用 `transpose` 函数。正交矩阵的各个轴既是单位向量又相互垂直，它的转置矩阵与逆矩阵相等。于是，我们只要把指向光源的方向和观察方向也变换到切线空间，就可以直接使用贴图中的法线了。

第二种方法看似要做的更多。如果在片段着色器里把指向光源的方向和观察方向都变换到切线空间，反而要做更多的矩阵乘法。那为什么还要用第二种方法呢？

将向量从世界空间转换到切线空间有个额外好处，我们可以在顶点着色器中就完成这些变换。光源位置和观察位置在一次绘制中保持不变，顶点位置也已经知道了。相比之下，第一种方法里要变换的法线到片段着色器采样时才能得到。

所以我们将变换后的光源位置、观察位置以及顶点位置发送给片段着色器。三个位置用同一组基表示，相减时原点抵消。第 4 页右侧走 `mode == 3` 的分支，左侧走世界空间的做法。这里的 `mode` 是着色器内部算法编号，和窗口页码分开。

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
    vec3 normal, light_dir, view_dir;
    if (mode == 3) {
        normal = mapped;
        light_dir = normalize(tangent_light-tangent_position);
        view_dir = normalize(tangent_camera-tangent_position);
    } else {
        normal = mode == 0 ? normalize(world_normal) : mode == 1 ? mapped :
            normalize(surface_tbn * mapped);
        light_dir = normalize(light_pos-world_position);
        view_dir = normalize(camera_pos-world_position);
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

将法线贴图应用到切线空间上，我们会得到和教程一开始那个例子相似的结果，但这次可以将平面朝向各个方向。按 **T** 让两边一起旋转，再按一次暂停。下面是平面变换和两个视口的实际绘制代码。

```cpp
        glm::mat4 wall{1.0F};
        if (page.object == surface::rotated) {
            if (ground) {
                // GLM/OpenGL: 将 +Z 转到 +Y 并下移，初始视角可以直接看到地面。
                wall = glm::rotate(glm::translate(wall, {0.0F, -0.65F, 0.0F}), glm::radians(-90.0F),
                                   {1.0F, 0.0F, 0.0F});
            } else {
                wall = glm::rotate(glm::rotate(wall, glm::radians(angle),
                                               glm::normalize(glm::vec3{1.0F, 0.0F, 1.0F})),
                                   glm::radians(-35.0F), {0.0F, 1.0F, 0.0F});
            }
        }
        for (int side{0}; side < 2; ++side) {
            glViewport(left + side * size, bottom, size, size);
            const technique current{side == 0 ? page.left : page.right};
            set_int(program, "mode", static_cast<int>(current));
            if (page.object == surface::model) {
                for (const material_mesh& part : imported) {
                    bind_texture(0, part.diffuse);
                    bind_texture(1, part.normal);
                    bind_texture(2, part.specular);
                    draw_object(program, part.geometry,
                                model_matrix({0.0F, 0.0F, 0.0F}, {1.65F, 1.65F, 1.65F}, 0.5F));
                }
            } else {
                bind_texture(0, diffuse);
                bind_texture(1, normal);
                bind_texture(2, specular);
                draw_object(program, quad, wall);
            }
        }
```

![上游教学图：normal_mapping_correct_tangent.png](../img/05/05/normal_mapping_correct_tangent.png)

![本仓库第 4 页实测，左侧在世界空间、右侧在切线空间计算光照，比较砖缝和高光是否对齐](../img/05/05/normal_spaces.png)

你可以在这里找到[源代码](http://www.learnopengl.com/code_viewer.php?code=advanced-lighting/normal_mapping)、[顶点](http://www.learnopengl.com/code_viewer.php?code=advanced-lighting/normal_mapping&type=vertex)和[片段](http://www.learnopengl.com/code_viewer.php?code=advanced-lighting/normal_mapping&type=fragment)着色器。

### 复杂物体

我们已经说明了如何通过手工计算切线和副切线向量来使用切线空间和法线贴图。幸运的是，大多数时候，在模型加载器中实现一次就行了。还记得我们在模型加载一章中使用的 Assimp 吗？只要模型有合适的法线和纹理坐标，就可以让它帮我们计算切线和副切线。

Assimp 有个很有用的后处理选项 `aiProcess_CalcTangentSpace`。把它传给 `ReadFile`，就能让 Assimp 根据网格中的位置、法线和纹理坐标计算每个顶点的切线和副切线。第 5 页使用带材质的箱子模型。

```cpp
std::vector<material_mesh> load_normal_model(gpu_resources& resources) {
    Assimp::Importer importer{};
    const auto path{asset_path("models/relief_box/relief_box.obj")};
    // Assimp: 三角化保留点和线，按图元分组后才能单独跳过这些网格。
    constexpr unsigned int flags{aiProcess_Triangulate | aiProcess_SortByPType |
                                 aiProcess_GenSmoothNormals | aiProcess_CalcTangentSpace |
                                 aiProcess_JoinIdenticalVertices};
    const aiScene* scene{importer.ReadFile(path.string(), flags)};
    if (scene == nullptr || scene->mRootNode == nullptr ||
        (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) != 0U) {
        std::cerr << "Model load failed: " << path << ": " << importer.GetErrorString() << '\n';
        return {};
    }
    std::vector<material_mesh> result{};
    if (!upload_model_node(resources, *scene, *scene->mRootNode, glm::mat4{1.0F},
                           path.parent_path(), result)) {
        std::cerr << "Failed to prepare model: " << path << '\n';
        return {};
    }
    if (result.empty()) {
        std::cerr << "No triangle faces in model: " << path << '\n';
    }
    return result;
}
```

**切线数组存在，仍要检查每个三角形的 UV 能否确定两个独立方向。** 假设三个顶点的纹理坐标分别是 $(0,0)$、$(1,2)$ 和 $(2,4)$。它们彼此不同，却落在同一条直线上。代入前面的公式，$D=1\times4-2\times2=0$。这时无法从两条边唯一求出切线和副切线。若只把原来单位正方形的 U 轴反过来，行列式从 1 变为 −1，仍可求逆。后面重建副切线时还要保留这次镜像带来的手性变化。

第 5 页的 `has_invertible_uvs` 用双精度计算 UV 差和行列式。它检查结果是否有限且非零。把 U、V 一起缩小到原来的万分之一，行列式会缩小到原来的亿分之一，两个方向仍可独立。这里没有设置固定的面积阈值，也没有评估接近共线时求逆的数值误差。

```cpp
bool has_invertible_uvs(const aiMesh& source, const aiFace& triangle) {
    const auto* uv{source.mTextureCoords[0]};
    const auto& a{uv[triangle.mIndices[0]]};
    const auto& b{uv[triangle.mIndices[1]]};
    const auto& c{uv[triangle.mIndices[2]]};
    const glm::dvec2 origin{a.x, a.y};
    const glm::dvec2 delta1{glm::dvec2{b.x, b.y} - origin};
    const glm::dvec2 delta2{glm::dvec2{c.x, c.y} - origin};
    const double determinant{delta1.x * delta2.y - delta1.y * delta2.x};
    return std::isfinite(determinant) && determinant != 0.0;
}
```

递归遍历节点时，`upload_model_node` 先跳过点和线。[Assimp 的三角化与图元分组](https://github.com/assimp/assimp/blob/v5.4.3/include/assimp/postprocess.h)各管一步，前者拆分多边形，后者把点、线和三角形分到不同的网格中。这样，模型中的辅助线即使没有纹理坐标，也不会妨碍绘制有完整材质的三角形。接下来检查网格属性和各面的 UV，再按索引读取 Assimp 算出的切线和副切线。

```cpp
        const aiMesh& source{*scene.mMeshes[node.mMeshes[index]]};
        if ((source.mPrimitiveTypes & aiPrimitiveType_TRIANGLE) == 0U) {
            continue;
        }
        if (!source.HasNormals() || !source.HasTextureCoords(0) ||
            !source.HasTangentsAndBitangents()) {
            std::cerr << "Triangle mesh requires normals, UVs and tangent space: "
                      << source.mName.C_Str() << '\n';
            return false;
        }
        std::vector<vertex> vertices{};
        for (unsigned int face{0U}; face < source.mNumFaces; ++face) {
            const aiFace& triangle{source.mFaces[face]};
            if (triangle.mNumIndices != 3U) {
                std::cerr << "Expected triangle: " << source.mName.C_Str() << ", face " << face
                          << '\n';
                return false;
            }
            if (!has_invertible_uvs(source, triangle)) {
                std::cerr << "Degenerate UVs: " << source.mName.C_Str() << ", face " << face
                          << '\n';
                return false;
            }
            for (unsigned int corner{0U}; corner < 3U; ++corner) {
                const unsigned int v{triangle.mIndices[corner]};
                const auto& p{source.mVertices[v]};
                const auto& n{source.mNormals[v]};
                const auto& t{source.mTangents[v]};
                const auto& b{source.mBitangents[v]};
                const auto& uv{source.mTextureCoords[0][v]};
                vertices.push_back(
                    {glm::vec3{transform * glm::vec4{p.x, p.y, p.z, 1.0F}},
                     glm::normalize(normal_transform * glm::vec3{n.x, n.y, n.z}),
                     {uv.x, uv.y},
                     glm::normalize(glm::mat3{transform} * glm::vec3{t.x, t.y, t.z}),
                     glm::normalize(glm::mat3{transform} * glm::vec3{b.x, b.y, b.z})});
            }
        }
```

模型节点变换会烘焙到上传数据中：位置含平移，切线与副切线用线性部分，法线用逆转置。之后的绘制仍可有整体 model 变换。材质读取过程如下：

```cpp
GLuint material_texture(gpu_resources& resources, const aiMaterial& material, aiTextureType type,
                        const std::filesystem::path& directory, bool srgb, const char* slot) {
    aiString relative{};
    if (material.GetTexture(type, 0, &relative) != AI_SUCCESS) {
        std::cerr << "Missing " << slot << " texture in material: " << material.GetName().C_Str()
                  << '\n';
        return 0U;
    }
    return load_texture(resources, directory / relative.C_Str(), srgb);
}
```

OBJ 的 `map_Bump` 常被导入为 `aiTextureType_HEIGHT`，但 bump 语义本来可以是真高度，**不能把所有 HEIGHT 纹理都当作法线图**。本例自制 MTL 明确注明它存的是官方砖墙切线法线；程序先查 NORMALS，再按该资源约定回退到 HEIGHT，颜色图按 sRGB 读取，法线和镜面遮罩按线性读取。

下面是 `upload_model_node` 中为同一个网格读取三张纹理的代码。`normal_type` 决定向 Assimp 查询哪个条目，最后一个参数说明着色器怎样使用这张纹理。

```cpp
        const aiMaterial& material{*scene.mMaterials[source.mMaterialIndex]};
        const aiTextureType normal_type{material.GetTextureCount(aiTextureType_NORMALS) > 0U
                                            ? aiTextureType_NORMALS
                                            : aiTextureType_HEIGHT};
        material_mesh result{
            upload_mesh(resources, vertices),
            material_texture(resources, material, aiTextureType_DIFFUSE, directory, true,
                             "diffuse"),
            material_texture(resources, material, normal_type, directory, false, "normal"),
            material_texture(resources, material, aiTextureType_SPECULAR, directory, false,
                             "specular")};
        if (result.diffuse == 0U || result.normal == 0U || result.specular == 0U)
            return false;
```

若 `relief_box.mtl` 漏写 `map_Bump`，材质查询就会失败，程序会指出材质 `relief` 缺少法线贴图。若条目存在却指向不存在的图片，查询可以成功，随后 `load_texture` 会报告打不开的图片路径。前一种情况检查材质声明，后一种情况检查相对路径和图片文件。

当然，对于每个模型和文件格式来说，情况都可能不同。例如，模型的一半可能镜像使用另一半的纹理坐标。跨过镜像接缝后，副切线的符号可能改变。如果不考虑这个变化，光照结果就会不对。

模型需要有效 UV 与法线；导入库能计算切线不代表任意镜像、退化或缝合网格都适合直接使用。应保留 UV 缝和硬边的顶点拆分，并让烘焙工具和运行时采用兼容的切线基约定。

运行程序，用新的模型加载器加载一个带镜面光贴图和法线贴图的模型，先看看原来的例子。

![上游教学图：normal_mapping_complex_compare.png](../img/05/05/normal_mapping_complex_compare.png)

![本仓库第 5 页实测，同一 Assimp 箱子的几何法线和材质法线，观察正面、顶面和侧面](../img/05/05/normal_assimp.png)

你可以看到，法线贴图给物体增加了许多细节，却不需要为每个细节增加顶点。在使用法线贴图之前，你可能需要相当多的顶点才能表现一个更精细的网格。下图来自 Paolo Cignoni，图中对比了两种方式。

![上游教学图：normal_mapping_comparison.png](../img/05/05/normal_mapping_comparison.png)

在这个观察位置，高精度网格和使用法线贴图的低精度网格几乎区分不出来。所以法线贴图也是将高精度模型的表面细节保留到低精度模型上的重要工具。仔细看轮廓，真实的几何形状仍有区别。

## 最后一件事

关于法线贴图还有最后一个技巧要讨论。当在更大的网格上计算切线向量的时候，许多三角形会共享顶点。在连续的光滑区域内，将切线向量平均化通常能获得更平滑的结果。这样做有个问题，TBN 的三个轴可能不再相互垂直，转置也就不一定等于逆矩阵了。

使用**格拉姆–施密特正交化**（Gram-Schmidt process），我们可以让 TBN 的三个轴重新相互垂直。下面是顶点着色器中的做法。

```glsl
    vec3 normal = normalize(transpose(inverse(mat3(model))) * a_normal);
    vec3 tangent = normalize(mat3(model) * a_tangent);
    tangent = normalize(tangent - dot(tangent,normal) * normal);
    float handedness = dot(cross(normal,tangent),mat3(model) * a_bitangent) < 0.0 ? -1.0 : 1.0;
    vec3 bitangent = handedness * cross(normal,tangent);
    surface_tbn = mat3(tangent,bitangent,normal);
```

插值、平均和非均匀变换会让 T 不再垂直 N。Gram-Schmidt 处理先从 T 中减去 N 方向分量，再归一化；B 用带手性符号的叉积恢复。本例顶点程序已包含 `T-dot(T,N)*N` 这一步，而非仅把平均后的三个向量各自归一化。这个操作要求 N 已经归一化，且 T 在切平面上的投影非零。顶点处正交化后，跨三角形内部的插值仍可能破坏正交性。附加资源中的 *Normal Mapping Mathematics* 视频解释了这个过程。

> **常见误解：** 将 T、B、N 分别归一化只能使长度为 1，不能保证相互垂直；法线图“偏蓝”也不能证明模型使用了正确空间和手性。

> **进阶（切线基约定）：** **法线贴图与切线生成规则必须配套。** 同一个低模网格可以因 UV 接缝、顶点平均权重和镜像手性不同得到不同的切线基。烘焙时若采用另一套规则，运行时即使公式无误也可能看到接缝。调试时可先显示几何法线，再显示 T/B 与采样法线，逐层确认数据；本例手工平面给出已知正确的参考基，再扩展到 Assimp 导入路径。

## 附加资源

- [砖墙漫反射纹理](../../assets/textures/advanced_lighting/brickwall.jpg)（[上游原图](https://learnopengl.com/img/textures/brickwall.jpg)）
- [砖墙切线空间法线贴图](../../assets/textures/advanced_lighting/brickwall_normal.jpg)（[上游原图](https://learnopengl.com/img/textures/brickwall_normal.jpg)）
- [摄像机教程](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/01%20Getting%20started/09%20Camera.md)
- [源代码](http://www.learnopengl.com/code_viewer.php?code=advanced-lighting/normal_mapping)
- [顶点](http://www.learnopengl.com/code_viewer.php?code=advanced-lighting/normal_mapping&type=vertex)
- [片段](http://www.learnopengl.com/code_viewer.php?code=advanced-lighting/normal_mapping&type=fragment)
- [Tutorial 26: Normal Mapping](http://ogldev.atspace.co.uk/www/tutorial26/tutorial26.html)：ogldev的法线贴图教程。
- [How Normal Mapping Works](https://www.youtube.com/watch?v=LIOPYmknj5Q)：TheBennyBox的讲述法线贴图如何工作的视频。
- [Normal Mapping Mathematics](https://www.youtube.com/watch?v=4FaWLgsctqY)：TheBennyBox关于法线贴图的数学原理的教程。
- [Tutorial 13: Normal Mapping](http://www.opengl-tutorial.org/intermediate-tutorials/tutorial-13-normal-mapping/)：opengl-tutorial.org提供的法线贴图教程。

## 本仓库示例

源码：[main.cpp](../../apps/05_advanced_lighting/05_normal_mapping/main.cpp)，目标 `05_advanced_lighting__05_normal_mapping`。helper 保留在各文件匿名命名空间，不依赖共享源码；GLSL 为内嵌字符串。必需 uniform 在初始化时检查并缓存，资源由上下文有效期内的 RAII 守卫释放。

```powershell
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug --target 05_advanced_lighting__05_normal_mapping
.\build\mingw-gcc-debug\apps\05_advanced_lighting\05_normal_mapping\05_advanced_lighting__05_normal_mapping.exe
```

依赖安装与其他 preset 见[构建指南](../build.md)。直接启动，窗口标题从左到右标明两侧设置。按**空格**循环翻页，WASD 移动，鼠标转向，滚轮调整视野，**Esc** 退出。**L** 启停光源移动，第 2–4 页按 **G** 在地面与斜墙之间切换，按 **T** 启停墙面旋转。**R** 保留页码，复位相机、视野、平面和光源。

| 页 | 左侧 | 右侧 |
| --- | --- | --- |
| 1 | 正面几何法线 | 直接使用解码法线 |
| 2 | 旋转后直接使用解码法线 | TBN 变换 |
| 3 | 旋转后几何法线 | TBN 变换 |
| 4 | 世界空间光照 | 切线空间光照 |
| 5 | 导入模型的几何法线 | 同一模型的法线贴图 |

## 本章整体回顾

UV 决定局部切线方向，TBN 将法线图与光照统一到同一空间；手性、逆转置和正交性不能混淆。

图片和示例资源见[图片记录](../img/05/README.md)与[资源来源](../../assets/chapter05_resources.md)。

技术核校：[英文原文](https://learnopengl.com/Advanced-Lighting/Normal-Mapping)、[OpenGL 3.3 Core 规范](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)、[GLSL 3.30 规范](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)。 Assimp 切线处理另见[官方后处理说明](https://the-asset-importer-lib-documentation.readthedocs.io/en/latest/usage/postprocessing.html)。

下一节：[视差贴图](06_parallax_mapping.md)。
