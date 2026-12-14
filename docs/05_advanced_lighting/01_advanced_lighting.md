# 高级光照

| 项目 | 信息 |
| --- | --- |
| 原文 | [Advanced-Lighting](https://learnopengl.com/Advanced-Lighting/Advanced-Lighting) |
| 作者 | Joey de Vries |
| 翻译 | Krasjet |
| 校对 | 暂未校对 |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/05%20Advanced%20Lighting/01%20Advanced%20Lighting/) |
| 本仓库示例 | [main.cpp](../../apps/05_advanced_lighting/01_advanced_lighting/main.cpp) |

在[光照](../02_lighting/02_basic_lighting.md)小节中，我们简单地介绍了冯氏光照模型（Phong），它让我们的场景有了一定的真实感。虽然冯氏模型看起来已经很不错了，但是使用它的时候仍然存在一些细节问题，我们将在这一节里讨论它们。

> **补充（两种高光）**　**Blinn-Phong 用半程向量与法线的夹角构造高光，Phong 用反射方向与观察方向的夹角构造高光。** 两者都是经验模型，不是完整的物理材质模型。

GLFW 建立 OpenGL 上下文，驱动编译并执行 GLSL；光源强度、材质指数和向量所在空间由应用约定。OpenGL 不会因为某个 uniform 叫 shininess 就替我们计算反射。先保证法线、光线与视线处于同一空间，再讨论高光曲线。

```mermaid
flowchart LR
    A[顶点与模型变换] --> B[世界位置与法线]
    B --> C[构造 L 与 V]
    C --> D[Phong 的 R 或 Blinn 的 H]
    D --> E[镜面项加漫反射与环境项]
    E --> F[最终编码与窗口输出]
```

## Blinn-Phong

冯氏光照可以对真实光照做出很好的近似，而且计算起来也很快。但是它的镜面反射在一些情况下会出现问题，特别是物体的高光指数很低、产生大片高光区域时。下面这张图展示了当高光指数为 1.0 时地板上出现的效果。

![上游教学图：advanced_lighting_phong_limit.png](../img/05/01/advanced_lighting_phong_limit.png)

可以看到，在镜面高光区域的边缘出现了一道很明显的断层。当观察向量和反射向量之间的夹角超过 90 度时，点积的结果为负数，截断后的镜面光分量就变为 0.0。你可能会觉得，当反射方向与视线夹角大于 90 度时，原本就不应该接收到光，所以这为什么是个问题呢？

当考虑漫反射光的时候，如果法线和指向光源的方向夹角大于 90 度，光源就处于被照表面的下方。对于单面、不透光的表面，来自这个光源的直接漫反射分量的确为零。但是，在考虑镜面高光时，我们测量的是视线与反射方向的夹角。看一下下面这两张图。

![上游教学图：advanced_lighting_over_90.png](../img/05/01/advanced_lighting_over_90.png)

现在问题就应该很明显了。左图中是我们熟悉的冯氏光照中的反射向量，其中的夹角 $\theta$小于 90 度。而右图中，视线与反射方向之间的夹角明显大于 90 度，尽管观察者和光源仍在表面的同一侧。高光指数较大时，接近这个边界的贡献早已很小。高光很宽时，这个截断却可能留下明显的边界。

> **本仓库示例**　Phong 镜面项为 $k_s\max(\mathbf V\cdot\mathbf R,0)^p$，其中 $\mathbf R=\operatorname{reflect}(-\mathbf L,\mathbf N)$，三个方向都需归一化。这里的 $p$ 是高光指数：指数越小，高光越宽；它不是物体反射了多少能量。第 1 页左侧使用 $p=1$，便于观察宽高光的边界。沿着木地板从近处往远处看，左侧高光上缘有一条弧线，右侧的过渡比较缓和。

![本仓库第 1 页实测，Phong 1 与 Blinn-Phong 4 的地板高光](../img/05/01/01_advanced_lighting.png)

1977 年，James F. Blinn 在冯氏着色模型上加以扩展，引入了**Blinn-Phong**着色模型。Blinn-Phong 模型与冯氏模型非常相似，但是它在镜面光的处理上有一些不同，让我们能够解决之前提到的问题。Blinn-Phong 模型不再依赖于反射向量，而是采用了所谓的**半程向量**(Halfway Vector)，即从表面指向光源和观察者的两个单位向量的角平分线方向上的单位向量。半程向量与法线向量越接近，镜面光分量就越大。

![上游教学图：advanced_lighting_halfway_vector.png](../img/05/01/advanced_lighting_halfway_vector.png)

当从表面指向观察者的方向正好与（现在不需要的）反射向量对齐时，半程向量就会与法线完美契合。所以当观察方向越接近于原本反射光线的方向时，镜面高光就会越强。

现在，只要光源和观察者都在表面法线指向的半球内，且半程向量有定义，它与表面法线之间的夹角就不会超过 90 度。它产生的效果会与冯氏光照有些许不同，特别是在高光指数较低、亮斑较宽的时候。早期 OpenGL 固定功能管线的镜面光照也采用了半程向量。

获取半程向量的方法很简单，只需要将指向光源和观察者的两个单位向量加到一起，并将结果归一化(Normalize)就可以了。

$$
\mathbf H=\frac{\mathbf L+\mathbf V}{\lVert\mathbf L+\mathbf V\rVert}
$$

翻译成 GLSL，先取出单位法线和两个方向，再把方向相加。下面的 `halfway` 暂时存放尚未归一化的和。

```glsl
    vec3 normal = normalize(vertex_in.normal);
    vec3 light_dir = normalize(light_pos - vertex_in.position);
    vec3 view_dir = normalize(camera_pos - vertex_in.position);
    vec3 halfway = light_dir + view_dir;
```

接下来，镜面光分量的实际计算只不过是对表面法线和半程向量进行一次截断点乘（Clamped Dot Product），把夹角余弦的负值截为零，之后对这个值取高光指数次方。

$$
I_s=k_s\max(\mathbf N\cdot\mathbf H,0)^q.
$$

```glsl
            float nh = dot(halfway, halfway) > 0.000001 ?
                max(dot(normal, normalize(halfway)), 0.0) : 0.0;
            specular = pow(nh, shininess);
```

> **补充（半程向量的方向）**　若 $\mathbf L=-\mathbf V$，它们的和为零，无法归一化。代码先判断光源和相机是否都在表面的正面，再用长度的平方检查方向是否接近抵消。只要两个方向与法线的点积都为正，它们的和与法线的点积也为正。

对于这里的镜面项，Blinn-Phong 测量的是法线与半程向量之间的夹角，而冯氏模型测量的是观察方向与反射向量间的夹角。

在引入半程向量之后，我们现在应该就不会再看到冯氏光照中高光断层的情况了。下图左右两侧展示的是两种方法在高光指数均为 0.5 时的对比。

![上游教学图：advanced_lighting_comparrison.png](../img/05/01/advanced_lighting_comparrison.png)

第 2 页将两种模型的 `shininess` 都设为 0.5。对照左侧高光的边界，这一次它比第 1 页更明显。注意，代码中还有一个 `0.5 * specular`，这里的 0.5 是镜面项的强度系数。两者恰好取了相同的数值，含义却不同。

![本仓库第 2 页实测，两侧高光指数均为 0.5](../img/05/01/same_exponent.png)

除此之外，冯氏模型与 Blinn-Phong 模型也有一些细微的差别：半程向量与表面法线的夹角通常会小于观察与反射向量的夹角。所以，如果你想获得和冯氏着色类似的效果，通常需要在使用 Blinn-Phong 模型时将高光指数设置更高一点。我们可以从冯氏着色时高光指数的 2 到 4 倍开始尝试。这是经验值，具体还要根据材质和观察角度来调节。

下面是冯氏着色高光指数为 8.0，Blinn-Phong 着色高光指数为 32.0 时的一个对比。

![上游教学图：advanced_lighting_comparrison2.png](../img/05/01/advanced_lighting_comparrison2.png)

![本仓库第 3 页实测，Phong 8 与 Blinn-Phong 32](../img/05/01/exponents.png)

在这组参数下，你可以看到，Blinn-Phong 的高光会比冯氏模型更锐利一些。为了得到与冯氏模型类似的结果，你可能会需要不断进行一些微调。把右侧指数从 32 改成 16，再看地板上的亮斑，你会发现它变宽了。

这里，我们使用了一个简单的片段着色器，让我们能够在冯氏反射与 Blinn-Phong 反射间进行切换。第 4 页使用这组 8 和 16 的参数。

```glsl
#version 330 core
in VertexData { vec3 position; vec3 normal; vec2 tex_coord; } vertex_in;
out vec4 frag_color;
uniform sampler2D diffuse_texture;
uniform vec3 camera_pos;
uniform vec3 light_pos;
uniform bool blinn;
uniform float shininess;
void main() {
    vec3 normal = normalize(vertex_in.normal);
    vec3 light_dir = normalize(light_pos - vertex_in.position);
    vec3 view_dir = normalize(camera_pos - vertex_in.position);
    vec3 halfway = light_dir + view_dir;
    float specular = 0.0;
    float diffuse = max(dot(normal, light_dir), 0.0);
    if (diffuse > 0.0 && dot(normal, view_dir) > 0.0) {
        if (blinn) {
            float nh = dot(halfway, halfway) > 0.000001 ?
                max(dot(normal, normalize(halfway)), 0.0) : 0.0;
            specular = pow(nh, shininess);
        } else {
            vec3 reflected = reflect(-light_dir, normal);
            specular = pow(max(dot(view_dir, reflected), 0.0), shininess);
        }
    }
    vec3 albedo = texture(diffuse_texture, vertex_in.tex_coord * 4.0).rgb;
    vec3 linear_color = (0.05 + 0.65 * diffuse) * albedo + vec3(0.5 * specular);
    frag_color = vec4(pow(max(linear_color, vec3(0.0)), vec3(1.0 / 2.2)), 1.0);
}
```

本仓库用同一个程序分两次绘制。左右共用相机、光源、木纹、环境项和漫反射项。前两页只绘制地板，后两页加上箱子，方便从不同朝向的表面观察高光。

```cpp
constexpr std::array<comparison, 4> pages{{
    {"1/4  Phong 1 | Blinn-Phong 4", 1.0F, 4.0F, true},
    {"2/4  Phong 0.5 | Blinn-Phong 0.5", 0.5F, 0.5F, true},
    {"3/4  Phong 8 | Blinn-Phong 32", 8.0F, 32.0F, false},
    {"4/4  Phong 8 | Blinn-Phong 16", 8.0F, 16.0F, false},
}};
```

```cpp
        const comparison& page{pages[page_index]};
        for (int side{0}; side < 2; ++side) {
            glViewport(left + side * size, bottom, size, size);
            set_int(program, "blinn", side);
            // OpenGL: 两次绘制共享相机、光源和材质，仅改变镜面项。
            glUniform1f(program.uniforms.at("shininess"), side == 0 ? page.phong : page.blinn);
            draw_scene(program, cube, quad, page.floor_only);
        }
```

![本仓库第 4 页实测，左侧保持 Phong 8，右侧改用 Blinn-Phong 16](../img/05/01/switch.png)

你可以在[这里](https://learnopengl.com/code_viewer_gh.php?code=src/5.advanced_lighting/1.advanced_lighting/advanced_lighting.cpp)找到这个Demo的源代码。原示例按 `B` 切换两种模型。本仓库将它们放在同一窗口，按空格换一组指数。

> **常见误解：** Blinn-Phong 不会自动解决所有高光问题，也不能直接替代基于物理的微表面 BRDF；贴图精度、法线插值、颜色空间和能量归一化仍会影响结果。

> **进阶（方向与职责）：** **镜面模型的输入必须具有明确方向约定。** 本例 L 从表面指向光源，V 从表面指向相机，因此 reflect 接收 -L。若把其中一根方向反过来，程序仍可能编译并画出高光，却已经在计算另一个角度。位置可以含平移，方向不能把平移当作自身分量；非均匀缩放下法线还必须采用逆转置，而不是照抄位置的变换。

## 上游源码与附加资源

- [两种高光模型的切换示例](https://learnopengl.com/code_viewer_gh.php?code=src/5.advanced_lighting/1.advanced_lighting/advanced_lighting.cpp)

## 本仓库示例

源码：[main.cpp](../../apps/05_advanced_lighting/01_advanced_lighting/main.cpp)，目标 `05_advanced_lighting__01_advanced_lighting`。helper 保留在各文件匿名命名空间，不依赖共享源码；GLSL 为内嵌字符串。必需 uniform 在初始化时检查并缓存，资源由上下文有效期内的 RAII 守卫释放。

```powershell
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug --target 05_advanced_lighting__01_advanced_lighting
.\build\mingw-gcc-debug\apps\05_advanced_lighting\01_advanced_lighting\05_advanced_lighting__01_advanced_lighting.exe
```

依赖安装与其他 preset 见[构建指南](../build.md)。直接启动，第 1 页开始左右对照，窗口标题列出两侧设置。按 **空格** 翻页，最后一页回到首页。WASD 移动，鼠标转向，滚轮调整视野，**R** 恢复初始视角和视野，**Esc** 退出。

| 页 | 左侧 | 右侧 |
| --- | --- | --- |
| 1 | Phong 1 | Blinn-Phong 4 |
| 2 | Phong 0.5 | Blinn-Phong 0.5 |
| 3 | Phong 8 | Blinn-Phong 32 |
| 4 | Phong 8 | Blinn-Phong 16 |

## 本章整体回顾

先统一 L/V/N 的空间，再比较 R 与 H 的镜面曲线；指数的经验对应不能代替材质与能量模型。

图片和示例资源见[图片记录](../img/05/README.md)与[资源来源](../../assets/chapter05_resources.md)。

技术核校：[英文原文](https://learnopengl.com/Advanced-Lighting/Advanced-Lighting)、[OpenGL 3.3 Core 规范](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)、[GLSL 3.30 规范](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)。

下一节：[Gamma 校正](02_gamma_correction.md)。
