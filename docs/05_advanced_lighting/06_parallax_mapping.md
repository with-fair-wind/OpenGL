# 视差贴图

| 项目 | 信息 |
| --- | --- |
| 原文 | [Parallax-Mapping](https://learnopengl.com/Advanced-Lighting/Parallax-Mapping) |
| 作者 | Joey de Vries |
| 翻译 | [Django](http://bullteacher.com/) |
| 校对 | 暂无 |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/05%20Advanced%20Lighting/05%20Parallax%20Mapping/) |
| 本仓库示例 | [main.cpp](../../apps/05_advanced_lighting/06_parallax_mapping/main.cpp) |

> **译注**　中文站提示本节暂未完全重写，建议对照[英文原文](https://learnopengl.com/Advanced-Lighting/Parallax-Mapping)阅读。

视差贴图（Parallax Mapping）技术和法线贴图差不多，但它们的原理有所不同。和法线贴图一样，视差贴图能够极大地提升表面细节，使之具有深度感。它也利用了视错觉，对深度有着更好的表达，与法线贴图一起用能够产生难以置信的效果。视差贴图本身不要求特定的光照模型，我们在这里把它作为法线贴图的技术延续来讨论。在开始学习视差贴图之前，强烈建议先对[法线贴图](05_normal_mapping.md)，特别是切线空间有较好的理解。

我们先看看怎样让一个平面真正产生起伏。假设有一张表示表面高度的纹理，我们可以根据每个顶点所在位置的高度，沿着表面法线移动这个顶点。这种做法叫做**位移贴图**（Displacement Mapping）。例如，我们有一个由 1000 个顶点组成的平面，根据纹理中的数据，就可以改变平面上不同区域的高度。这样每个纹素中都包含一个高度值的纹理叫做**高度贴图**。一张简单的砖块表面的高度贴图如下所示。

![上游教学图：parallax_mapping_height_map.png](../img/05/06/parallax_mapping_height_map.png)

整个平面上的每个顶点都根据从高度贴图采样出来的高度值进行位移，平坦的平面就变成凹凸不平的表面。利用上面的高度贴图，我们希望得到下面这样的效果。

![上游教学图：parallax_mapping_plane_heightmap.png](../img/05/06/parallax_mapping_plane_heightmap.png)

移动顶点有一个问题。为了表现细小的起伏，平面必须由很多顶点组成。我们能否不用这么多顶点就取得相似的效果呢？事实上，上图中的表面只用了两个三角形。这两个三角形一共提交了六个顶点。上面的表面使用视差贴图技术渲染，它像法线贴图一样采用了一种聪明的手段欺骗我们的眼睛。

> **补充（几何采样）**　高度图的明暗描述相对高度。若真正按它移动顶点，需要足够密的网格，否则大幅度高度变化会缺少几何采样；这不意味着“一千个顶点必然太昂贵”，而是要比较几何、采样与目标精度的成本。

视差贴图背后的思想是根据观察方向和高度贴图修改纹理坐标，使一个片段所在的表面看起来比实际更高或者更低。为了理解它是如何工作的，看看下面这张砖块表面的图片。

![上游教学图：parallax_mapping_plane_height.png](../img/05/06/parallax_mapping_plane_height.png)

这里起伏的红线代表高度贴图中数值的立体表达，向量 $V$ 代表从片段到观察者的方向。如果平面进行了实际位移，观察者会在点 $B$ 看到表面。然而我们的平面并没有移动，观察射线将在点 $A$ 与平面相交。视差贴图的目的就是让点 $A$ 处的片段使用点 $B$ 对应的纹理坐标。随后我们用它采样，观察者就像看到了点 $B$ 一样。

问题是，怎样从点 $A$ 得到点 $B$ 的纹理坐标呢？视差贴图尝试通过对从片段到观察者的方向向量 $V$ 进行缩放的方式解决这个问题。我们在点 $A$ 处采样高度贴图，得到高度 $H(A)$，再用它来估计沿着观察方向应该走多远。下图展示了经缩放得到的向量 $P$。

![上游教学图：parallax_mapping_scaled_height.png](../img/05/06/parallax_mapping_scaled_height.png)

我们随后选出 $P$ 中与平面对齐的分量作为纹理坐标的偏移量。对于同一个观察方向，片段的高度越高，位移的量就越大。

这个技巧在大多数时候都没问题，但点 $B$ 是粗略估算得到的。当表面的高度变化很快的时候，看起来就不会真实，因为向量 $P$ 的终点可能离 $B$ 很远，就像下图这样。

![上游教学图：parallax_mapping_incorrect_p.png](../img/05/06/parallax_mapping_incorrect_p.png)

我们一直都在假设平面朝向正 z 方向。如果平面朝向另外一个方向，应该选出 $P$ 的哪两个分量呢？这听起来很像我们在法线贴图一节中遇到的问题。

将片段到观察者的向量 $V$ 转换到切线空间中，经变换的 $P$ 向量的 x 和 y 分量将与表面的切线和副切线向量对齐。由于切线和副切线向量与表面纹理坐标的方向相同，我们可以用 $P$ 的 x 和 y 分量作为纹理坐标的偏移量，这样就不用考虑表面的方向了。

理论都有了，下面我们来动手实现视差贴图。

> **补充**　**视差贴图沿观察方向修改纹理坐标，以较少几何模拟表面深度；它本身不移动顶点。** 法线贴图改变反射方向，视差贴图改变“应看见纹理的哪个位置”，两者结合才让外观深度和光照细节相互配合。它不是一种光照方程，因此仍可和不同的直接光照模型组合。

应用准备好表面几何和材质，OpenGL 定义属性插值、纹理采样和片段丢弃的行为，驱动执行着色器。沿着视线走多远、采样几次由我们编写的着色器决定。GLFW 负责窗口和输入。

```mermaid
flowchart LR
    A[世界观察方向] --> B[正交 TBN 的转置]
    B --> C[切线空间视线]
    D[线性深度图] --> E[单次偏移或逐层搜索]
    C --> E
    E --> F[偏移后的 UV]
    F --> G[颜色/法线/镜面遮罩统一采样]
    G --> H[光照与最终编码]
```

## 视差贴图

我们将使用一个简单的 2D 平面，在把它发送给 GPU 之前先计算它的切线和副切线向量，和法线贴图教程做的差不多。我们将向平面贴上漫反射贴图、法线贴图以及一张位移贴图。为什么要将视差贴图和法线贴图连用呢？因为视差贴图产生了表面位移的错觉，当光照不匹配时这种错觉就被破坏了。配套使用描述同一表面的法线贴图和高度贴图，光照才能和位移相匹配。

本例使用[漫反射纹理](../../assets/textures/advanced_lighting/bricks2.jpg)、[法线贴图](../../assets/textures/advanced_lighting/bricks2_normal.jpg)和[位移贴图](../../assets/textures/advanced_lighting/bricks2_disp.jpg)。你可能已经注意到，这张位移贴图和教程开头的高度贴图相比，明暗是相反的。这是因为使用反色高度贴图（也叫深度贴图）沿着视线向表面内部寻找交点更方便。下图反映了这个轻微的改变。

![上游教学图：parallax_mapping_depth.png](../img/05/06/parallax_mapping_depth.png)

我们再次获得 $A$ 和 $B$，但这次我们顺着从观察者指向表面内部的方向走。所以应该从 $A$ 的纹理坐标中减去偏移量，而不是把两个量的顺序颠倒。我们可以在着色器中用 1.0 减去采样得到的高度，或者简单地在图片编辑软件中把这张图反色。

为了沿“进入表面”的方向搜索，本例加载的是深度图，0 表示外层，1 表示更深处。它与高度图的语义相反；若源图存高度，可用 $D=1-H$ 转换一次，不能把已经反相的深度图再反相。

视差贴图是在片段着色器中实现的，因为三角形表面各处的位移效果都不同。我们将需要计算片段到观察者的方向向量 $V$，所以需要观察者位置和片段位置在切线空间中的坐标。法线贴图教程中我们已经有了一个顶点着色器，它把这些向量变换到切线空间。下面是 `06_parallax_mapping/main.cpp` 中的顶点着色器。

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

这里有件事很重要。要把 `tangent_position` 和 `tangent_camera` 一起传给片段着色器。两者相减并归一化后，得到的是相对于表面方向的观察向量。本例仍在世界空间计算光照，所以也保留了世界位置和 TBN 矩阵。

在片段着色器中，我们实现视差贴图的逻辑。先看 `main`，暂时把 `parallax_coords` 当成一个已知函数。

```glsl
void main() {
    vec3 view_tangent = normalize(tangent_camera-tangent_position);
    if (view_tangent.z <= 0.0) discard;
    vec2 uv = parallax_coords(tex_coord,view_tangent);
    if (clip_edges && (any(lessThan(uv,vec2(0.0))) || any(greaterThan(uv,vec2(1.0))))) discard;
    vec3 mapped = normalize(textureLod(normal_texture,uv,0.0).rgb * 2.0 - 1.0);
    vec3 normal = normalize(surface_tbn * mapped);
    vec3 light_dir = normalize(light_pos-world_position);
    vec3 view_dir = normalize(camera_pos-world_position);
    float diffuse = max(dot(normal,light_dir),0.0);
    float specular = diffuse > 0.0 ? pow(max(dot(normal,normalize(light_dir+view_dir)),0.0),32.0) : 0.0;
    vec3 albedo = textureLod(diffuse_texture,uv,0.0).rgb;
    float mask = textureLod(specular_texture,uv,0.0).r;
    vec3 color = (0.1 + diffuse * 0.8) * albedo + vec3(mask * specular * 0.25);
    frag_color = vec4(pow(max(color,vec3(0.0)),vec3(1.0/2.2)),1.0);
}
```

我们定义了一个叫做 `parallax_coords` 的函数，它把片段的纹理坐标和切线空间中从片段到观察者的方向向量作为输入。这个函数返回经位移的纹理坐标。然后我们使用这些纹理坐标采样漫反射贴图、法线贴图和镜面遮罩。这样，片段的颜色和法线向量就对应于表面上的同一处了。

我们来看看这个函数的内部。第 1 页左侧直接返回原坐标，右侧使用基本视差。第 2 页右侧用的是最后一行。

```glsl
    if (mode == 0 || height_scale == 0.0) return uv;
    // 单级纹理显式取第 0 级，步进次数不同的片段无需隐式导数。
    float depth = textureLod(depth_texture,uv,0.0).r;
    float safe_z = max(view_dir.z,0.05);
    if (mode == 1) return uv - view_dir.xy / safe_z * depth * height_scale;
    if (mode == 2) return uv - view_dir.xy * depth * height_scale;
```

这个函数的前几行就是我们刚才讨论的单次偏移。我们用原来的纹理坐标从深度贴图中采样，得到当前片段的深度 $D(A)$。然后用观察方向的 x 和 y 分量除以它的 z 分量，乘上刚才的深度值。我们还引入了一个 `height_scale` uniform 来控制位移强度，因为视差效果如果没有一个缩放参数通常会过于强烈。

基本偏移近似为

$$
\Delta\mathbf{uv}=\frac{\mathbf V_{ts}.xy}{\mathbf V_{ts}.z}\,D(\mathbf{uv})\,h,
\qquad \mathbf{uv}'=\mathbf{uv}-\Delta\mathbf{uv}
$$

其中 $V$ 从表面指向观察者，$h$ 是深度尺度。有一个地方需要注意，就是 `view_dir.xy` 除以 `view_dir.z` 那里。因为向量已经归一化了，在平面正面，z 分量介于 0 和 1 之间。当视线大致平行于表面时，z 接近 0，除法会得到比正对表面时更大的偏移量。

> **本仓库示例**　例如 $V=(0.6,0,0.8)$，深度为 0.4，尺度为 0.1，向表面内走 0.04，U 就要减去 $0.6/0.8\times0.04=0.03$。代码把分母下限设为 0.05，避免掠射时偏移过大。背面的视线满足 $V_z\leq 0$，直接丢弃。

有些人更喜欢不在等式中使用 `view_dir.z`，因为普通的视差贴图在某些角度上会产生不尽如人意的结果。这个技术叫做**有偏移量限制的视差贴图**（Parallax Mapping with Offset Limiting）。在刚才的例子中，U 只减去 $0.6\times0.04=0.024$。选择哪种方法取决于想要的效果，下面仍然使用除以 z 的做法。

最后的纹理坐标随后被用来采样贴图。下图所展示的位移效果中，`height_scale` 等于 0.1。

![上游教学图：parallax_mapping.png](../img/05/06/parallax_mapping.png)

这里你会看到仅用法线贴图和同时使用视差贴图的不同之处。随着观察方向改变，有些砖块看起来会遮住其它砖块的一部分。

![本仓库第 1 页实测，仅用法线贴图与加上基本视差，留意砖缝偏移](../img/05/06/06_parallax_mapping.png)

![本仓库第 2 页实测，基本视差与偏移限制，观察斜视时的差别](../img/05/06/parallax_limited.png)

按住 **Q/E** 可以减小或增大两侧共用的深度尺度，范围是 0 到 0.25，默认值为 0.1。按 **R** 复位。先保持观察位置不变，看看偏移量如何随尺度改变。

```cpp
        const int direction{glfwGetKey(window, GLFW_KEY_E) - glfwGetKey(window, GLFW_KEY_Q)};
        const float next_height{std::clamp(
            height_scale + 0.1F * static_cast<float>(direction) * delta_time, 0.0F, 0.25F)};
        if (height_scale != next_height) {
            height_scale = next_height;
            update_title(window);
        }
```

在视差贴图的那个平面里，你仍然能看到边上有古怪的失真。平面边缘的 UV 可能被偏移到 [0,1] 外；重复环绕会把另一侧的砖块引进来。本例用 `discard` 丢弃这些片段，使平面演示的边缘更合理。第 3 页左侧保留重复环绕的结果，右侧才执行这条检查。

```glsl
    if (clip_edges && (any(lessThan(uv,vec2(0.0))) || any(greaterThan(uv,vec2(1.0))))) discard;
```

![上游教学图：parallax_mapping_edge_fix.png](../img/05/06/parallax_mapping_edge_fix.png)

![本仓库第 3 页实测，重复环绕与丢弃越界片段，比较左边缘和底部](../img/05/06/parallax_edges.png)

丢弃并没有真的生成侧面，不能无条件用于需要连续平铺的任意网格。基本视差在陡峭高度上仍可能出现拉伸或错误覆盖。

你可以在这里找到[源代码](http://www.learnopengl.com/code_viewer.php?code=advanced-lighting/parallax_mapping)，以及[顶点](http://www.learnopengl.com/code_viewer.php?code=advanced-lighting/parallax_mapping&type=vertex)和[片段](http://www.learnopengl.com/code_viewer.php?code=advanced-lighting/parallax_mapping&type=fragment)着色器。

看起来不错，运行起来也很快，因为这一步只需要额外采样一次高度图。不过，如果从侧面看过去，表面起伏陡峭的地方就会出现问题。试着在下面这幅图里找到这些地方。

![上游教学图：parallax_mapping_issues.png](../img/05/06/parallax_mapping_issues.png)

问题的原因是这只是一个大致近似的视差映射。假如我们沿着视线多取几个样本来寻找点 $B$，会得到怎样的结果呢？

## 陡峭视差映射

**陡峭视差映射**（Steep Parallax Mapping）是视差映射的扩展。原理是一样的，但这次我们会沿着观察射线采样多次。通过增加采样次数，即使高度变化非常陡峭，我们也有机会得到更准确的交点。

将归一化深度 $[0,1]$ 分为 $N$ 层，步长 $\Delta d=1/N$，每层的 UV 步长为 $\Delta\mathbf{uv}=\mathbf V_{ts}.xy/\mathbf V_{ts}.z\cdot h/N$。从原 UV 和层深度 0 出发，沿负 UV 偏移逐步进入表面，比较“当前层深度”和“该 UV 的深度图值”。

![上游教学图：parallax_mapping_steep_parallax_mapping_diagram.png](../img/05/06/parallax_mapping_steep_parallax_mapping_diagram.png)

我们从上到下遍历深度层，把每个深度层的深度和当前位置储存在深度贴图里的值进行对比。如果这一层的深度值小于深度贴图中的值，就意味着射线上的采样点还在表面上方。我们继续这个过程，直到有一层的深度大于或者等于采样到的值。此时我们已经到达或穿过了表面。

图中第二层的深度为 0.4，深度贴图中的值 $D(2)=0.73$，因为 $0.4<0.73$，所以我们继续。下一次迭代时，这一层的深度 0.6 大于采样值 $D(3)=0.37$。我们就可以取第三层对应的纹理坐标 $T_3$ 来采样。注意，深度从外向内增大，这两次比较的方向决定了我们何时停下。

为实现这个技术，我们只需要改变 `parallax_coords` 函数。我们先定义层数，计算每一层的深度步长，最后把总的纹理坐标偏移量除以层数。第 4 页左侧使用固定的 10 层，右侧根据视线方向选择层数。

```glsl
    float layers = mode == 3 ? 10.0 : ceil(mix(32.0,8.0,clamp(view_dir.z,0.0,1.0)));
    vec2 delta_uv = view_dir.xy / safe_z * height_scale / layers;
    vec2 current_uv = uv;
    float current_layer = 0.0;
    float sampled_depth = depth;
    float before_depth = depth;
```

然后我们遍历深度层。起点是原来的纹理坐标，层深度为零。每前进一步，我们都要更新纹理坐标、重新采样深度图，再计算当前的层深度。

```glsl
    for (int i=0; i<32 && current_layer < sampled_depth; ++i) {
        before_depth = sampled_depth - current_layer;
        current_uv -= delta_uv;
        sampled_depth = textureLod(depth_texture,current_uv,0.0).r;
        current_layer = float(i+1) / layers;
    }
    if (mode != 5 || current_layer == 0.0) return current_uv;
```

这里第 $i+1$ 步的深度直接用 $(i+1)/N$ 计算。`before_depth` 先记下前一步的深度差，稍后进行插值时会用到。对于陡峭视差映射，我们可以直接返回当前的纹理坐标。固定 10 层指把深度分成 10 份，起点也会采样，找到交点后就提前结束。

用 10 层从一定角度看砖墙，效果已经很好了。但是，当我们遇到像下面木制表面这样起伏陡峭的表面时，陡峭视差映射的威力就显示出来了。

![上游教学图：parallax_mapping_steep_parallax_mapping.png](../img/05/06/parallax_mapping_steep_parallax_mapping.png)

我们可以利用视差贴图的一个特性对算法进行一点改进。当垂直看一个表面时，纹理位移比以一定角度看时小。我们可以在垂直看时使用更少的层，斜着看时增加层数。

这里我们取单位观察方向和切线空间正 z 方向的点积，它恰好就是 `view_dir.z`。用这个结果在 32 和 8 之间插值，向上取整得到层数。正对表面时取 8 层，接近平行时取 32 层。循环最多前进 32 步。

![本仓库第 4 页实测，固定 10 层与按视角选 8–32 层，观察竖直砖缝](../img/05/06/parallax_layers.png)

你可以在[片段着色器](../../apps/05_advanced_lighting/06_parallax_mapping/main.cpp)中找到这段代码。这里也提供木制玩具箱的[漫反射](../../assets/textures/advanced_lighting/toy_box_diffuse.png)、[法线](../../assets/textures/advanced_lighting/toy_box_normal.png)和[深度](../../assets/textures/advanced_lighting/toy_box_disp.png)贴图。第 6 页左侧就是把陡峭视差映射用到这组材质的结果。

陡峭视差映射同样有自己的问题。因为这个技术使用有限的样本，交点只能落在某一层上。如果放大来看，你就能分辨出这些层之间的断层。

![上游教学图：parallax_mapping_steep_artifact.png](../img/05/06/parallax_mapping_steep_artifact.png)

我们可以通过增加样本数减少这个问题，但是很快就会付出很高的采样成本。我们已经知道最后两次采样中有一次还没到达表面，另一次已经越过表面了。能不能利用这两次采样来更准确地确定交点呢？

两种常用的方法叫做 Relief Parallax Mapping 和 Parallax Occlusion Mapping。前一种往往在交叉区间内继续细化，例如用二分搜索，后一种在两个层样本之间做插值。插值可以省去进一步搜索的采样开销，具体精度和效率取决于高度场与采样预算。下面我们讨论后一种方法。

## 视差遮蔽映射

**视差遮蔽映射**（Parallax Occlusion Mapping，POM）和陡峭视差映射的原理相同。找到第一次穿过表面的深度层以后，我们先不急着使用这一层的纹理坐标。真正的交点应该在穿过表面之前和之后的两个采样点之间。我们可以根据这两个位置处射线深度与贴图深度的差值，在线性插值时决定应该更靠近哪一个点。看看下面的图就能理解它是如何工作的。

![上游教学图：parallax_mapping_parallax_occlusion_mapping_diagram.png](../img/05/06/parallax_mapping_parallax_occlusion_mapping_diagram.png)

你可以看到大部分和陡峭视差映射一样，不一样的地方是有个额外的步骤。我们找到穿过表面之前的纹理坐标，计算两个采样点各自的深度差，再在这两个纹理坐标之间进行线性插值。

```glsl
    vec2 previous_uv = current_uv + delta_uv;
    float after_depth = sampled_depth - current_layer;
    float denominator = after_depth-before_depth;
    float weight = abs(denominator) > 0.000001 ? clamp(after_depth/denominator,0.0,1.0) : 0.0;
    return mix(current_uv,previous_uv,weight);
```

设穿越后的差值为 $a=D_{after}-d_{after}$，穿越前为 $b=D_{before}-d_{before}$，则权重 $w=a/(a-b)$，返回 $(1-w)\mathbf{uv}_{after}+w\mathbf{uv}_{before}$。这里在前进之前就保存了 `before_depth`，所以不需要再采样一次，也不需要从当前层倒推前一层的深度。若起点已经命中，则直接返回原坐标。如果跨过的区间内有多次起伏，有限步长仍可能漏掉较近的交点。代码还检查近零分母并将权重限制在 $[0,1]$。

再用图中的数字算一遍。穿越前 $b=0.73-0.4=0.33$，穿越后 $a=0.37-0.6=-0.23$。于是 $w\approx0.41$，从第三层的坐标往第二层退回约 41% 的步长。这样就不用把整条砖缝都挤到第三层上了。

下面是完整的片段着色器。`mode` 是内部算法编号，0 到 5 依次表示原坐标、基本视差、偏移限制、固定层数、自适应层数和 POM。着色器对单级纹理显式使用 `textureLod` 取第 0 级，避免在不同片段循环次数不同时依赖隐式导数。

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
uniform sampler2D depth_texture;
uniform float height_scale;
uniform bool clip_edges;
vec2 parallax_coords(vec2 uv, vec3 view_dir) {
    if (mode == 0 || height_scale == 0.0) return uv;
    // 单级纹理显式取第 0 级，步进次数不同的片段无需隐式导数。
    float depth = textureLod(depth_texture,uv,0.0).r;
    float safe_z = max(view_dir.z,0.05);
    if (mode == 1) return uv - view_dir.xy / safe_z * depth * height_scale;
    if (mode == 2) return uv - view_dir.xy * depth * height_scale;
    float layers = mode == 3 ? 10.0 : ceil(mix(32.0,8.0,clamp(view_dir.z,0.0,1.0)));
    vec2 delta_uv = view_dir.xy / safe_z * height_scale / layers;
    vec2 current_uv = uv;
    float current_layer = 0.0;
    float sampled_depth = depth;
    float before_depth = depth;
    for (int i=0; i<32 && current_layer < sampled_depth; ++i) {
        before_depth = sampled_depth - current_layer;
        current_uv -= delta_uv;
        sampled_depth = textureLod(depth_texture,current_uv,0.0).r;
        current_layer = float(i+1) / layers;
    }
    if (mode != 5 || current_layer == 0.0) return current_uv;
    vec2 previous_uv = current_uv + delta_uv;
    float after_depth = sampled_depth - current_layer;
    float denominator = after_depth-before_depth;
    float weight = abs(denominator) > 0.000001 ? clamp(after_depth/denominator,0.0,1.0) : 0.0;
    return mix(current_uv,previous_uv,weight);
}
void main() {
    vec3 view_tangent = normalize(tangent_camera-tangent_position);
    if (view_tangent.z <= 0.0) discard;
    vec2 uv = parallax_coords(tex_coord,view_tangent);
    if (clip_edges && (any(lessThan(uv,vec2(0.0))) || any(greaterThan(uv,vec2(1.0))))) discard;
    vec3 mapped = normalize(textureLod(normal_texture,uv,0.0).rgb * 2.0 - 1.0);
    vec3 normal = normalize(surface_tbn * mapped);
    vec3 light_dir = normalize(light_pos-world_position);
    vec3 view_dir = normalize(camera_pos-world_position);
    float diffuse = max(dot(normal,light_dir),0.0);
    float specular = diffuse > 0.0 ? pow(max(dot(normal,normalize(light_dir+view_dir)),0.0),32.0) : 0.0;
    vec3 albedo = textureLod(diffuse_texture,uv,0.0).rgb;
    float mask = textureLod(specular_texture,uv,0.0).r;
    vec3 color = (0.1 + diffuse * 0.8) * albedo + vec3(mask * specular * 0.25);
    frag_color = vec4(pow(max(color,vec3(0.0)),vec3(1.0/2.2)),1.0);
}
```

本例分别加载砖墙和玩具箱的颜色、法线和深度图，另用一张共用的镜面遮罩。颜色图按 sRGB 读取，参数贴图按线性数据读取。

```cpp
    const GLuint diffuse{
        load_texture(resources, asset_path("textures/advanced_lighting/bricks2.jpg"), true)};
    const GLuint normal{load_texture(
        resources, asset_path("textures/advanced_lighting/bricks2_normal.jpg"), false)};
    const GLuint specular{
        load_texture(resources, asset_path("textures/container_specular.ppm"), false)};
    if (program.id == 0U || diffuse == 0U || normal == 0U || specular == 0U)
        return EXIT_FAILURE;
    const GLuint depth{
        load_texture(resources, asset_path("textures/advanced_lighting/bricks2_disp.jpg"), false)};
    const GLuint toy_diffuse{load_texture(
        resources, asset_path("textures/advanced_lighting/toy_box_diffuse.png"), true)};
    const GLuint toy_normal{load_texture(
        resources, asset_path("textures/advanced_lighting/toy_box_normal.png"), false)};
    const GLuint toy_depth{
        load_texture(resources, asset_path("textures/advanced_lighting/toy_box_disp.png"), false)};
    if (depth == 0U || toy_diffuse == 0U || toy_normal == 0U || toy_depth == 0U)
        return EXIT_FAILURE;
```

第 5、6 页使用同一组自适应层数，只有右侧继续进行插值。两侧共用相同的深度尺度和贴图，切换到玩具箱时同时换掉纹理单元 0、1、3 的内容。

```cpp
        set_int(program, "diffuse_texture", 0);
        set_int(program, "normal_texture", 1);
        set_int(program, "specular_texture", 2);
        set_float(program, "height_scale", height_scale);
        set_int(program, "depth_texture", 3);
        bind_texture(0, page.toy ? toy_diffuse : diffuse);
        bind_texture(1, page.toy ? toy_normal : normal);
        bind_texture(2, specular);
        bind_texture(3, page.toy ? toy_depth : depth);
        for (int side{0}; side < 2; ++side) {
            glViewport(left + side * size, bottom, size, size);
            const technique current{side == 0 ? page.left : page.right};
            set_int(program, "mode", static_cast<int>(current));
            set_int(program, "clip_edges", !page.show_repeat || side == 1);
            draw_object(program, quad,
                        glm::rotate(glm::mat4{1.0F}, glm::radians(-35.0F), {0.0F, 1.0F, 0.0F}));
        }
```

视差遮蔽映射的效果非常好。尽管还能看到一些轻微的失真和锯齿问题，除非放得很大或者观察角度特别斜，否则通常不太容易注意到。

![上游教学图：parallax_mapping_parallax_occlusion_mapping.png](../img/05/06/parallax_mapping_parallax_occlusion_mapping.png)

![本仓库第 5 页实测，砖墙，陡峭视差与 POM，留意竖直砖缝上的条纹](../img/05/06/06_parallax_mapping_mapped.png)

![本仓库第 6 页实测，玩具箱，陡峭视差与 POM，观察右下角棱锥的斜边](../img/05/06/parallax_toy.png)

你可以在这里找到[源代码](http://www.learnopengl.com/code_viewer.php?code=advanced-lighting/parallax_mapping)，及其[顶点](http://www.learnopengl.com/code_viewer.php?code=advanced-lighting/parallax_mapping&type=vertex)和[片段](http://www.learnopengl.com/code_viewer.php?code=advanced-lighting/parallax_mapping_occlusion&type=fragment)着色器。

结果通常比取整到某一层平滑，但仍是高度场上的近似，不会自动生成真实侧面、位移深度、投影阴影或任意自阴影。适合本来就不容易看清外轮廓的墙面和地面；观察角度过于掠射或高度尺度过大时仍会暴露局限。

> **常见误解：** 名称里的“遮蔽”不表示这一版程序已经计算光源方向的自阴影。它估计观察射线对应的可见 UV，光照仍由偏移后法线参与 Blinn-Phong 计算。

> **进阶（轮廓与深度）：** **片段里的 UV 位移不能替代几何可见性。** 本例的裁剪、光栅化和深度仍来自原来的两个三角形，屏幕上看似凹进去的砖缝不会改变其他物体与它的真实相交。若需要正确轮廓和交叉遮挡，应选择实际几何位移，或额外设计一致的深度与阴影处理。提高层数只能改善当前高度场求交的估计，无法凭空补足未建模的几何。

## 附加资源

- [源代码](http://www.learnopengl.com/code_viewer.php?code=advanced-lighting/parallax_mapping)
- [顶点](http://www.learnopengl.com/code_viewer.php?code=advanced-lighting/parallax_mapping&type=vertex)
- [基本视差片段着色器](http://www.learnopengl.com/code_viewer.php?code=advanced-lighting/parallax_mapping&type=fragment)
- [POM 片段着色器](http://www.learnopengl.com/code_viewer.php?code=advanced-lighting/parallax_mapping_occlusion&type=fragment)
- [Parallax Occlusion Mapping in GLSL](http://sunandblackcat.com/tipFullView.php?topicid=28)：sunandblackcat.com上的视差贴图教程。
- [How Parallax Displacement Mapping Works](https://www.youtube.com/watch?v=xvOT62L-fQI)：TheBennyBox的关于视差贴图原理的视频教程。

## 本仓库示例

源码：[main.cpp](../../apps/05_advanced_lighting/06_parallax_mapping/main.cpp)，目标 `05_advanced_lighting__06_parallax_mapping`。helper 保留在各文件匿名命名空间，不依赖共享源码；GLSL 为内嵌字符串。必需 uniform 在初始化时检查并缓存，资源由上下文有效期内的 RAII 守卫释放。

```powershell
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug --target 05_advanced_lighting__06_parallax_mapping
.\build\mingw-gcc-debug\apps\05_advanced_lighting\06_parallax_mapping\05_advanced_lighting__06_parallax_mapping.exe
```

依赖安装与其他 preset 见[构建指南](../build.md)。直接启动，窗口标题从左到右标明两侧设置。按**空格**循环翻页，WASD 移动，鼠标转向，滚轮调整视野，**Esc** 退出。按住 **Q/E** 减小或增大深度尺度，标题显示当前值。**R** 保留页码，复位相机、视野和深度尺度。

| 页 | 左侧 | 右侧 |
| --- | --- | --- |
| 1 | 只有法线贴图 | 基本视差 |
| 2 | 基本视差 | 偏移限制 |
| 3 | 越界重复 | 丢弃越界片段 |
| 4 | 固定 10 层 | 自适应 8–32 层 |
| 5 | 砖墙，陡峭视差 | 砖墙，POM |
| 6 | 玩具箱，陡峭视差 | 玩具箱，POM |

## 本章整体回顾

单次偏移、多层步进和交叉层插值逐步提高 UV 交点估计，真实几何轮廓与深度仍未改变。

图片和示例资源见[图片记录](../img/05/README.md)与[资源来源](../../assets/chapter05_resources.md)。

技术核校：[英文原文](https://learnopengl.com/Advanced-Lighting/Parallax-Mapping)、[OpenGL 3.3 Core 规范](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)、[GLSL 3.30 规范](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)。

下一节：[HDR](07_hdr.md)。
