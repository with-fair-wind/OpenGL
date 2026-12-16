# 阴影映射

| 项目 | 信息 |
| --- | --- |
| 原文 | [Shadow-Mapping](https://learnopengl.com/Advanced-Lighting/Shadows/Shadow-Mapping) |
| 作者 | Joey de Vries |
| 翻译 | [Django](http://bullteacher.com/) |
| 校对 | gjy_1992, [1i9h7_b1u3](https://github.com/1012796366/) |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/05%20Advanced%20Lighting/03%20Shadows/01%20Shadow%20Mapping/) |
| 本仓库示例 | [main.cpp](../../apps/05_advanced_lighting/03_shadow_mapping/main.cpp) |

阴影是由于遮挡导致光线无法到达而形成的。当一个光源的光线因为被其它物体阻挡而无法照射到某个表面时，这个表面便处于该光源的阴影之中。阴影为光照场景增添了极强的真实感，让观察者能够更容易感知物体之间的空间关系。例如，观察下方两张图，一张有阴影，另外一张没有阴影。

![上游教学图：shadow_mapping_with_without.png](../img/05/03/shadow_mapping_with_without.png)

你可以看到，有阴影的时候更容易区分出物体之间的位置关系。例如，我们能明显看出其中一个立方体悬浮在其它立方体上方。

然而，实现阴影绝非易事，主要是因为实时光栅化中的阴影算法需要在质量和开销之间取舍。虽然已经有许多优秀的阴影近似算法，但它们都有无法忽略的瑕疵。

电子游戏中常用的一种技术是**阴影映射**(shadow mapping)，效果不错，而且相对容易实现。阴影映射并不难以理解，性能开销不算太高，而且非常容易扩展成更高级的算法（比如[全向阴影贴图](04_point_shadows.md)和[级联阴影贴图](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/08%20Guest%20Articles/2021/01%20CSM.md)）。

![本仓库第 1 页实测，左侧关闭阴影，右侧使用 3×3 PCF，留意悬空箱子在地板上的投影](../img/05/03/03_shadow_mapping.png)

**阴影贴图保存从光源看去最近的深度。** 从摄像机看向场景时，我们可以借助它判断一个片段和光源之间有没有遮挡物。

> **补充（职责分工）**　光栅化阴影是一种近似，会遇到分辨率、偏移、覆盖范围等问题。本篇依次完成深度目标、光源变换、阴影比较，再逐个处理瑕疵。OpenGL 定义附件、投影后的深度测试和采样行为；驱动执行绘制，应用决定光源投影、偏移、过滤方式及超出覆盖范围的策略。GLFW 只提供上下文与窗口。

```mermaid
flowchart LR
    A[同一份场景几何] --> B[光源视图与投影]
    B --> C[深度纹理中的最近表面]
    A --> D[相机视图与投影]
    D --> E[片段世界位置转到光源裁剪空间]
    E --> F[除 w 并映射到纹理坐标/窗口深度]
    C --> G[比较与 PCF]
    F --> G
    G --> H[调制直接光照]
```

## 阴影映射

阴影映射背后的思路非常简单。我们从光源的视角进行渲染。假设有一个地板，在光源和它之间有一个大盒子。从光源处向光线方向看去，可以看到这个盒子，但看不到地板的一部分，这部分就应该在阴影中了。

![上游教学图：shadow_mapping_theory.png](../img/05/03/shadow_mapping_theory.png)

这里的所有蓝线代表光源可以看到的表面。黑线代表被遮挡的部分。如果我们绘制一条从光源出发，到达最右边盒子上某个片段的**射线**（Ray），那么射线会先击中悬浮的盒子，随后才会到达最右侧的盒子。结果就是悬浮的盒子被照亮，而最右侧盒子上被挡住的那个片段将处于阴影之中。

我们希望得到光线首次击中物体时的交点，然后用这个最近的点和同一条射线上的其它点进行对比。如果一个测试点比最近点更远，那么这个点就在阴影中。我们已经有一个很熟悉的办法来找到这个最近的表面了。还记得深度缓冲吗？

你可能记得，在[深度测试](../04_advanced_opengl/01_depth_testing.md)教程中，深度缓冲里的一个值对应于片段在摄像机视角下的深度值，默认范围在 0 到 1 之间。如果我们从光源的视角来渲染场景，并把生成的深度值储存到纹理中会怎样？通过这种方式，我们就能从光源的视角采样最近的深度值。我们将所有的深度值存储到一个纹理中，称之为**深度贴图**（Depth Map）或是**阴影贴图**（Shadow Map）。

![上游教学图：shadow_mapping_theory_spaces.png](../img/05/03/shadow_mapping_theory_spaces.png)

左侧的图片展示了一个平行光源在立方体下的表面投射的阴影。我们使用该光源的观察矩阵和投影矩阵，从光源的角度渲染场景，从而生成深度贴图。这个投影矩阵和观察矩阵一同形成了一个变换矩阵 $T=P_LV_L$，它可以将世界空间的位置变换到光源的裁剪空间。

> **原提示：** 平行光没有唯一位置；用于建立视图矩阵的虚拟观察点只是捕获阴影覆盖区域的工具。其视线必须与光照方向一致。本例正交模式的光照方向采用虚拟位置指向原点这一轴线，透视模式则按点到光源的方向计算。

我们可以看到，右图中的平行光和观察者位置都与左图相同。我们渲染一个在红色的 $P$ 点处的片段，需要确定它是否在阴影中。我们得先使用变换矩阵 $T$ 把点 $P$ 变换到光源的裁剪空间里。经过透视除法和深度范围映射后，这个点的深度值是 0.9。用变换后的 x、y 坐标采样深度贴图，获得的最近深度值却是绿色的 $C$ 点的深度值 0.4。因为 0.4 小于 0.9，我们可以断定 $P$ 被挡住了，它在阴影中。

因此，阴影映射由两个步骤组成。首先，我们从光源的视角渲染深度贴图。然后，我们像往常一样从摄像机的视角渲染场景，使用生成的深度贴图来计算片段是否在阴影之中。听起来有点复杂，但随着我们一步一步地讲解这个技术，就能理解了。

> **补充（两次绘制）**　两次绘制必须使用相互对应的模型变换和光源变换。若只更新颜色阶段的模型矩阵，阴影就会与物体分离。

## 深度贴图

第一步我们需要生成一张深度贴图。因为我们需要将场景的渲染结果储存到一个纹理中，我们将再次用到帧缓冲。

首先，我们要为渲染的深度贴图创建一个帧缓冲对象。然后，创建一个2D纹理，提供给帧缓冲的深度缓冲使用。

生成深度贴图不太复杂。因为我们只关心深度值，我们要把纹理格式指定为 `GL_DEPTH_COMPONENT`。我们还要把纹理的宽高都设置为 1024，这是深度贴图的分辨率。

> **本仓库示例**　创建一个 FBO，再分配 `GL_DEPTH_COMPONENT24` 深度纹理。1024×1024 是阴影图的采样分辨率，与窗口像素数独立。最近过滤方便直接检查逐样本比较，后面的 PCF 由着色器明确完成。

```cpp
bool make_depth_target(gpu_resources& resources, GLuint& framebuffer, GLuint& texture) {
    // OpenGL: 创建组织附件的 FBO 名称，不隐含分配颜色或深度存储。
    glGenFramebuffers(1, &framebuffer);
    glGenTextures(1, &texture);
    resources.framebuffers.push_back(framebuffer);
    resources.textures.push_back(texture);
    bind_texture(0, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, 1024, 1024, 0, GL_DEPTH_COMPONENT,
                 GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    constexpr std::array<float, 4> border{1.0F, 1.0F, 1.0F, 1.0F};
    // OpenGL: 越过 XY 边界返回深度 1；越过远平面仍需着色器单独处理。
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, border.data());
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
    // OpenGL: 将纹理的一张二维图像作为当前 FBO 的附件。
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, texture, 0);
    // OpenGL: 深度 FBO 不提供颜色附件，禁用其颜色读/写选择。
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    // OpenGL: 绘制前验证附件、读写选择等完整性条件。
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "Depth framebuffer incomplete\n";
        return false;
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return true;
}
```

这里的 `GL_FLOAT` 描述传入数据的类型。我们没有绑定像素解包缓冲，传入 `nullptr` 只分配图像，不上传初始数据。真正的内部存储格式由 `GL_DEPTH_COMPONENT24` 指定。

深度纹理通过 `GL_DEPTH_ATTACHMENT` 挂到 FBO；`glDrawBuffer(GL_NONE)` 与 `glReadBuffer(GL_NONE)` 表明此目标不读写颜色。修正原文“不含颜色就不完整”的表述：**只含深度的 FBO 可以完整**，但附件、读写选择和其他完整性条件必须满足；创建后仍应检查 `glCheckFramebufferStatus`。

合理配置将深度值渲染到纹理的帧缓冲后，我们就可以开始第一步了。先切换到深度帧缓冲，清除深度，用光源的矩阵绘制场景。然后切回默认帧缓冲，用摄像机的矩阵再画一次，这次还要绑定第一步生成的深度贴图。

绑定 FBO 决定后续绘制写到哪里，`glViewport` 决定窗口坐标如何映射，二者不会自动跟随对方。深度阶段必须改到 1024×1024，颜色阶段恢复到窗口内对应的方形视口。本例每帧开始时只清一次窗口，左右两侧各自生成深度图并立即使用。`glClear` 不受视口限制，在两侧之间再清一次窗口会擦掉先画的一侧。

### 光源空间的变换

在第二个步骤中，我们和往常一样，设置摄像机的投影矩阵和观察矩阵，并且为每个物体设置相应的模型矩阵。然而，在第一个步骤中，我们需要使用不同的投影矩阵和观察矩阵来从光源的角度渲染场景。

正交投影适合描述平行光的平行射线。它的左右上下边界定义捕获范围，近远裁剪面限制光源视图中的深度区间。正交投影并不保证对象全都入镜，需要根据场景选择这些参数。覆盖太大还会让每个阴影纹素对应过大的世界区域。

为了创建一个观察矩阵，把每个物体变换到光源的观察空间中，我们将使用 `glm::lookAt` 函数。这次从光源的虚拟位置看向场景中央。

> **本仓库示例**　光源的虚拟位置是 `(-2,5,-2)`。正交投影默认左右、上下各到 ±6，近、远平面分别为 1 和 15。第 6 页把左右、上下缩到 ±2.5，第 7 页只把远平面移到 6。透视投影使用 90° 视野，近、远平面分别为 0.5 和 15。下面的代码来自 `03_shadow_mapping/main.cpp` 的左右视口循环。

```cpp
            const technique current{side == 0 ? page.left : page.right};
            const bool perspective_light{current == technique::perspective_pcf ||
                                         current == technique::perspective_raw ||
                                         current == technique::perspective_linear};
            const glm::mat4 light_projection{
                perspective_light ? glm::perspective(glm::radians(90.0F), 1.0F, 0.5F, 15.0F)
                                  : glm::ortho(-page.extent, page.extent, -page.extent, page.extent,
                                               1.0F, page.far_plane)};
            const glm::mat4 light_space{light_projection *
                                        glm::lookAt(light_position, glm::vec3{0.0F}, camera_up)};
```

因为该投影矩阵间接决定可视区域的范围（例如哪些东西不会被裁剪），所以你需要确保投影视锥的尺寸包括了应当出现在深度贴图里面的所有物体。当物体或者片段没有出现在深度贴图中的时候，它们就不会产生阴影。

这个 `light_space` 正是前面我们称为 $T$ 的那个变换矩阵。用它左乘世界空间位置，先应用观察矩阵，再应用投影矩阵。

矩阵乘出的结果仍是光源**裁剪空间**齐次坐标。不能在乘法之后就把 XYZ 当成纹理坐标或世界距离，后续仍要除以 W 并映射。

### 渲染至深度贴图

深度顶点阶段只需将局部位置经 model 和 light_space 变换；它不需要材质颜色、镜面指数或相机位置。

```glsl
#version 330 core
layout(location=0) in vec3 a_pos;
uniform mat4 model;
uniform mat4 light_space;
void main() { gl_Position = light_space * model * vec4(a_pos, 1.0); }
```

没有颜色附件时，片段着色器可以保留空 main。正常的光栅化深度测试仍会产生并写入深度，不需要为了“保存深度”再显式写 `gl_FragDepth`。

```glsl
#version 330 core
void main() { }
```

如果在片段着色器中把 `gl_FragCoord.z` 赋给 `gl_FragDepth`，写入的仍是默认的窗口深度。下一篇将利用这个输出写入另一种深度。

实际深度阶段与恢复窗口目标的代码如下，`draw_depth_scene` 和颜色阶段使用相同的地面与箱子变换。

```cpp
            glBindFramebuffer(GL_FRAMEBUFFER, shadow_framebuffer);
            // OpenGL: 捕获分辨率独立于窗口大小。
            glViewport(0, 0, 1024, 1024);
            glEnable(GL_DEPTH_TEST);
            // OpenGL: 清除当前绘制目标的所选缓冲，仍受写掩码约束。
            glClear(GL_DEPTH_BUFFER_BIT);
            glUseProgram(depth_program.id);
            set_mat4(depth_program, "light_space", light_space);
            draw_depth_scene(depth_program, cube, quad, current == technique::front_cull);

            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            // OpenGL: 窗口在循环外清除一次，避免后画的一侧擦掉前一侧。
            glViewport(left + side * size, bottom, size, size);
```

这里的`draw_depth_scene`函数接受着色器程序(**shader program**)作为参数，它调用所有相关的绘制函数，并在需要的地方设置相应的模型矩阵。

最终的成品是一个填充完整的深度缓冲区，其中存储了从光源视角可见的所有片段的最近深度值。通过将这个纹理渲染到一个2D四边形上（和我们在帧缓冲一节做的后期处理过程类似），就能在屏幕上显示出来下面的效果。

![上游教学图：shadow_mapping_depth_map.png](../img/05/03/shadow_mapping_depth_map.png)

第 2 页左侧将采样所得的红色分量复制到 RGB 三个通道，右侧是用这张图进行一次深度比较的结果。对照看一看，近处的箱子在深度图上比它身后的地板更暗。透视投影下的灰度有些不同，我们会在本节最后给出显示这两种深度的片段着色器。

![本仓库第 2 页实测，正交深度图与硬阴影](../img/05/03/shadow_light_depth.png)

若纹理全白，应依次检查完整性、光源视锥、视口、模型变换、是否真正画了几何和深度写入状态，而不是直接增大光照强度。

你可以在[这里](https://learnopengl.com/code_viewer_gh.php?code=src/5.advanced_lighting/3.1.1.shadow_mapping_depth/shadow_mapping_depth.cpp)获得把场景渲染成深度贴图的源码。

## 渲染阴影

正确地生成深度贴图以后，我们就可以开始生成阴影了。我们需要知道同一个片段在摄像机和光源看来分别在哪里。先看看绘制场景的顶点着色器。

```glsl
#version 330 core
layout(location=0) in vec3 a_pos;
layout(location=1) in vec3 a_normal;
layout(location=2) in vec2 a_tex_coord;
out VertexData { vec3 position; vec3 normal; vec2 tex_coord; } vertex_out;
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
void main() {
    vec4 world = model * vec4(a_pos, 1.0);
    vertex_out.position = world.xyz;
    vertex_out.normal = transpose(inverse(mat3(model))) * a_normal;
    vertex_out.tex_coord = a_tex_coord;
    gl_Position = projection * view * world;
}
```

可以在顶点着色器中把世界位置再乘一次光源变换矩阵，把得到的 `FragPosLightSpace` 作为输出向量传给片段着色器。本例先插值世界位置，再在片段着色器中乘同一个 `light_space`，得到等价的光源裁剪坐标。

我们用来渲染场景的主片段着色器使用了[高级光照](01_advanced_lighting.md)中的 **Blinn-Phong** 光照模型。先从最简单的情况开始。片段处于阴影中时，阴影分量为 1.0，否则为 0.0。我们将漫反射分量和镜面分量乘以一减去阴影分量，保留环境光。

要检查一个片段是否在阴影中，首先要把光源裁剪空间中的片段位置转换为标准化设备坐标。当我们在顶点着色器中把裁剪空间的位置写到 `gl_Position` 时，OpenGL 会在裁剪之后自动进行透视除法，将 x、y、z 分量除以向量的 w 分量。然而，这一次 `gl_Position` 给出的是摄像机视角下的裁剪坐标。用来查询阴影的光源裁剪坐标不会经过这一步，我们必须自己做透视除法。因为深度贴图中的深度范围是 $[0,1]$，我们也打算用变换后的坐标去采样，所以还要将标准化设备坐标从 $[-1,1]$ 映射到 $[0,1]$。

$$
\mathbf p_{ndc}=\mathbf p_{clip}.xyz/p_{clip}.w,\qquad
\mathbf p_{tex}=0.5\mathbf p_{ndc}+0.5.
$$

> **原提示与译注：** 正交投影通常 W=1，除法结果不变；为了兼容透视模式仍保留这一步。XY 映射用于采样，Z 映射用于与深度纹理比较。映射并不会把越界点“限制到”合法区间；光源视锥以外的点仍可能得到小于 0 或大于 1 的坐标，需另外处理。

现在我们可以用 `projected.xy` 从深度贴图中取得光源看到的最近深度 `nearest_depth`。为了得到片段的当前深度，我们简单地取投影向量的 z 坐标。回到开头的例子，0.9 大于 0.4，所以这个片段在阴影中。

若 `projected.z - bias > nearest_depth`，阴影遮挡因子记为 1，否则为 0。最终直接光乘 $1-\mathrm{shadow}$；环境项继续保留，只是一个间接光的经验近似，不表示阴影里真的有同样多的散射光。不要把已经乘过反照率的环境项再乘一次颜色。

下面是本例完整的片段着色器。第 3 页左侧把 `bias` 设为零，并且不启用 PCF，可以先沿着 `!use_pcf` 的分支读一次。后面我们再逐个试验偏移、边界和过滤。

```glsl
#version 330 core
in VertexData { vec3 position; vec3 normal; vec2 tex_coord; } vertex_in;
out vec4 frag_color;
uniform sampler2D diffuse_texture;
uniform sampler2D shadow_map;
uniform mat4 light_space;
uniform vec3 light_pos;
uniform vec3 camera_pos;
uniform bool shadows;
uniform bool use_pcf;
uniform bool perspective_light;
uniform bool check_far;
uniform bool use_wrap;
uniform float fixed_bias;
float calculate_shadow(vec3 normal, vec3 light_dir) {
    vec4 light_clip = light_space * vec4(vertex_in.position, 1.0);
    if (light_clip.w <= 0.0) return 0.0;
    vec3 projected = light_clip.xyz / light_clip.w;
    projected = projected * 0.5 + 0.5;
    if (projected.z < 0.0 || (check_far && projected.z > 1.0)) return 0.0;
    if (!use_wrap && (any(lessThan(projected.xy, vec2(0.0))) ||
                      any(greaterThan(projected.xy, vec2(1.0))))) return 0.0;
    float bias = fixed_bias >= 0.0 ? fixed_bias :
        max(0.02 * (1.0 - dot(normal, light_dir)), 0.001);
    if (!use_pcf) {
        float nearest_depth = texture(shadow_map, projected.xy).r;
        return projected.z - bias > nearest_depth ? 1.0 : 0.0;
    }
    vec2 texel_size = 1.0 / vec2(textureSize(shadow_map, 0));
    float shadow = 0.0;
    for (int x = -1; x <= 1; ++x) {
        for (int y = -1; y <= 1; ++y) {
            float nearest_depth = texture(shadow_map, projected.xy + vec2(x,y) * texel_size).r;
            shadow += projected.z - bias > nearest_depth ? 1.0 : 0.0;
        }
    }
    return shadow / 9.0;
}
void main() {
    vec3 normal = normalize(vertex_in.normal);
    vec3 light_dir = normalize(light_pos);
    if (perspective_light) light_dir = normalize(light_pos - vertex_in.position);
    vec3 view_dir = normalize(camera_pos - vertex_in.position);
    float diffuse = max(dot(normal, light_dir), 0.0);
    float specular = diffuse > 0.0 ? pow(max(dot(normal, normalize(light_dir + view_dir)), 0.0), 32.0) : 0.0;
    float shadow = shadows ? calculate_shadow(normal, light_dir) : 0.0;
    vec3 albedo = texture(diffuse_texture, vertex_in.tex_coord * 3.0).rgb;
    vec3 color = 0.12 * albedo + (1.0 - shadow) * (albedo * diffuse + vec3(0.2 * specular));
    frag_color = vec4(pow(max(color, vec3(0.0)), vec3(1.0 / 2.2)), 1.0);
}
```

激活这个着色器，设置摄像机的投影矩阵和观察矩阵，再把木纹和阴影贴图分别绑定到纹理单元 0 和 1，绘制场景。

```cpp
                glUseProgram(program.id);
                set_mat4(program, "view", view);
                set_mat4(program, "projection", projection);
                set_mat4(program, "light_space", light_space);
                set_vec3(program, "camera_pos", camera_position);
                set_vec3(program, "light_pos", light_position);
                set_int(program, "shadows", current != technique::unshadowed);
                set_int(program, "use_pcf",
                        current == technique::pcf || current == technique::perspective_pcf);
                set_int(program, "perspective_light", perspective_light);
                set_int(program, "check_far", current != technique::unchecked_far);
                set_int(program, "use_wrap",
                        current == technique::repeat || current == technique::border);
                // OpenGL: 负值选择角度相关偏移；剔除对照的两侧使用相同的小偏移。
                const float bias{
                    current == technique::no_bias                                          ? 0.0F
                    : current == technique::large_bias                                     ? 0.08F
                    : current == technique::small_bias || current == technique::front_cull ? 0.001F
                                                                                           : -1.0F};
                glUniform1f(program.uniforms.at("fixed_bias"), bias);
                set_int(program, "diffuse_texture", 0);
                set_int(program, "shadow_map", 1);
                bind_texture(0, wood);
                bind_texture(1, shadow_texture);
                draw_scene(program, cube, quad);
```

![上游教学图：shadow_mapping_shadows.png](../img/05/03/shadow_mapping_shadows.png)

如果你做对了，你会看到地板上有立方体的阴影（尽管还是有不少瑕疵）。你可以从[这里](https://learnopengl.com/code_viewer_gh.php?code=src/5.advanced_lighting/3.1.2.shadow_mapping_base/shadow_mapping_base.cpp)找到demo程序的源码。

如果阴影位置错误，先查看第 2 页左侧的深度图，并对照两遍使用的模型与光源矩阵。如果只有边缘或表面纹路异常，再继续处理精度和过滤问题。

## 改进阴影映射

有限分辨率让同一个阴影纹素覆盖多个接收片段。采样与两次光栅化的误差可能误判自遮挡，而有限捕获范围又可能造成远处错误变黑。下面每种修正针对不同原因，不能用一个很大的偏移把所有问题一起掩盖。

### 阴影失真

前面的图片中明显有不对的地方。放大看会发现明显的摩尔纹。

仔细看看地板。地板本该被照亮的地方怎么也出现了一道道黑色条纹？这种现象通常称为**阴影失真**（Shadow Acne），也叫阴影痤疮。切到第 3 页，左侧的偏移量为零，就可以观察到这种自遮挡现象。

![上游教学图：shadow_mapping_acne.png](../img/05/03/shadow_mapping_acne.png)

斜面上的多个接收片段采样同一个阴影纹素，而它们真实的投影深度并不相同，部分片段会被该纹素保存的近似深度误挡住。

![上游教学图：shadow_mapping_acne_diagram.png](../img/05/03/shadow_mapping_acne_diagram.png)

图片中，每个阶梯代表深度贴图的一个纹素。你可以看到，多个片段会采样相同的深度值。当光线斜着照射地板时，在一个阶梯覆盖的范围内，一部分地板比这个深度值近，另一部分却更远。结果，同一块地板上有些片段通过了比较，紧挨着的另一些却被判成了阴影。

我们可以用一个叫做**阴影偏移**（Shadow Bias）的技巧来缓解这个问题。在比较时减去小偏移，相当于允许一定误差，而不是修改物体的世界位置。正负号需和深度比较方向对应。

![上游教学图：shadow_mapping_acne_bias.png](../img/05/03/shadow_mapping_acne_bias.png)

可以先试试固定的 0.005。但偏移值高度依赖于光线与表面的夹角。对于正对光源的表面，我们只需要很小的偏移。光线越贴近表面，同一纹素覆盖范围内的深度差往往越大。用单位法线和指向光源的单位向量的点积，就可以根据角度调整偏移。

例如 $b=\max(0.05(1-\mathbf N\cdot\mathbf L),0.005)$，对于面向光源的表面，偏移在 0.005 到 0.05 之间。背光面点积可以为负，0.05 并非全局上限。

本例在 `fixed_bias` 为负时使用 $b=\max(0.02(1-\mathbf N\cdot\mathbf L),0.001)$：表面越接近平行于光线，所需容差往往越大。数值取决于投影范围、图分辨率与场景尺度；不是到处通用的常量。第 3 页右侧采用这个公式，左右都只比较一次。

![上游教学图：shadow_mapping_with_bias.png](../img/05/03/shadow_mapping_with_bias.png)

![本仓库第 3 页实测，零偏移与角度相关偏移，观察地板上的条纹](../img/05/03/shadow_acne.png)

### 阴影悬浮

使用了偏移之后，阴影失真减轻了。既然如此，为什么不干脆把偏移量设置得很大呢？试试第 4 页左侧的固定偏移 0.08，仔细看箱子与地面接触的地方。本来应被遮挡的区域也被判为明亮，阴影看起来就和物体分离了。这种现象叫做**阴影悬浮**（Peter Panning）。

![上游教学图：shadow_mapping_peter_panning.png](../img/05/03/shadow_mapping_peter_panning.png)

> **保留译注：** Peter Panning 的名称借用了会飞的彼得·潘，用来描述物体看似浮起的外观，并不是一种真正的几何动画。

![本仓库第 4 页实测，固定偏移 0.08 与角度相关偏移，比较箱底的亮缝](../img/05/03/shadow_panning.png)

还记得[面剔除](../04_advanced_opengl/04_face_culling.md)一节吗？我们可以在生成阴影图时剔除闭合物体的正面，记录较靠后的背面深度。它在部分实心模型上能减少自遮挡及对大偏移的依赖，但不能保证“背面深度总是正确”，也不能普遍消除悬浮；它会改变薄物体和接触区域的遮挡。

![上游教学图：shadow_mapping_culling.png](../img/05/03/shadow_mapping_culling.png)

第 5 页右侧只对箱子启用正面剔除，地板仍正常写深度，并在这一遍结束后恢复剔除状态。地板是单层平面，若一概剔除正面，整个地板可能不再进入阴影图；不能把适用于闭合体的技巧无条件用于所有物体。为单独观察剔除的影响，两侧都用固定偏移 0.001。先画地板，再启用 `GL_CULL_FACE`，指定 `GL_FRONT`，画完箱子后恢复 `GL_BACK` 并关闭剔除。

```cpp
void draw_depth_scene(const shader_program& program, const mesh& cube, const mesh& quad,
                      bool cull_front) {
    draw_object(program, quad,
                glm::scale(glm::rotate(glm::mat4{1.0F}, glm::radians(-90.0F), {1.0F, 0.0F, 0.0F}),
                           {6.0F, 6.0F, 1.0F}));
    if (cull_front) {
        // OpenGL: 启用指定固定功能状态，离开当前阶段后仍会保留。
        glEnable(GL_CULL_FACE);
        // OpenGL: 闭合物体保留背向光源的表面深度。
        glCullFace(GL_FRONT);
    }
    draw_object(program, cube, model_matrix({0.0F, 0.75F, 0.0F}, {1.5F, 1.5F, 1.5F}));
    draw_object(program, cube, model_matrix({2.0F, 0.5F, 1.0F}, {1.0F, 1.0F, 1.0F}, 0.3F));
    draw_object(program, cube, model_matrix({-1.5F, 1.8F, -1.5F}, {1.0F, 1.0F, 1.0F}, 0.7F));
    glCullFace(GL_BACK);
    // OpenGL: 关闭指定固定功能状态，不影响相关对象的生命周期。
    glDisable(GL_CULL_FACE);
}
```

![本仓库第 5 页实测，深度阶段不剔除与只对闭合箱子剔除正面](../img/05/03/shadow_front_cull.png)

### 过采样

还有一个问题。光源视锥范围以外的区域也可能会被判定为处于阴影之中。仔细看看下图，为什么地板上远离箱子的地方也会出现一块阴影呢？当投影后的纹理坐标超出 $[0,1]$ 时，根据纹理的环绕方式，我们可能会采样到另一处的深度值。这个值并不能告诉我们光源在原来的方向上看到了什么。

![上游教学图：shadow_mapping_outside_frustum.png](../img/05/03/shadow_mapping_outside_frustum.png)

如图所示，存在一个虚构的光照范围，超出该区域的部分也可能被阴影覆盖；这个区域实际上代表着深度贴图投影到地板上的范围。第 6 页左侧将深度贴图的环绕方式设置成了 `GL_REPEAT`，可以复现这个问题。

我们更希望让超出深度贴图范围的采样返回深度 1.0。我们可以配置一个纹理边界颜色，然后把深度贴图的纹理环绕选项设置为 `GL_CLAMP_TO_BORDER`。第 6 页两侧都保留深度范围检查，让越界的 XY 坐标直接参与最近过滤。注意左图中重复出现的箱子阴影。

```cpp
            bind_texture(1, 0U);
            bind_texture(0, shadow_texture);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S,
                            current == technique::repeat ? GL_REPEAT : GL_CLAMP_TO_BORDER);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T,
                            current == technique::repeat ? GL_REPEAT : GL_CLAMP_TO_BORDER);
```

![本仓库第 6 页实测，缩小正交投影范围，左侧重复环绕，右侧使用白色边界](../img/05/03/shadow_wrap.png)

把 XY 环绕设为 `GL_CLAMP_TO_BORDER`，边界深度设为 1，可以避免重复花纹，但只改变采样行为，不会限制被比较的 Z。

![上游教学图：shadow_mapping_clamp_edge.png](../img/05/03/shadow_mapping_clamp_edge.png)

图中仍有一部分是阴影区域，那部分区域的坐标超出了光源正交视锥的远平面。经过透视除法和范围映射后，这些片段的 z 大于 1。即使采到的深度是 1，减去偏移后仍大于 1 的片段也会被判为阴影。

解决这个问题也很简单，只要映射后的 z 坐标大于 1.0，我们就让阴影分量为 0。第 7 页把远平面拉近，两侧都采用白色边界并排除 XY 越界，只有左侧漏掉了 `projected.z > 1.0` 这项检查。

![上游教学图：shadow_mapping_over_sampling_fixed.png](../img/05/03/shadow_mapping_over_sampling_fixed.png)

![本仓库第 7 页实测，观察地板上因缺少远平面检查出现的大片伪阴影](../img/05/03/shadow_far_check.png)

![早期单视口实测：未排除远平面外片段的伪阴影](../img/05/03/shadow_far_plane_wrong.png)

![早期单视口实测：相同捕获范围，排除越界后的硬阴影](../img/05/03/shadow_far_plane_fixed.png)

“返回无遮挡”是本例的覆盖策略，意味着范围外没有此阴影图提供的遮挡信息，并不证明那里没有遮挡物。实际引擎可扩大或跟随相机调整捕获范围，也可进一步采用级联阴影图。

## PCF

当前的阴影已经为场景增色不少，但是仍未达到理想水平。如果你放大来看，会发现分辨率对阴影映射造成了非常明显的影响。

![上游教学图：shadow_mapping_zoom.png](../img/05/03/shadow_mapping_zoom.png)

因为深度贴图的分辨率固定，一个纹素可能覆盖多个片段。沿着遮挡物的轮廓，相邻的纹素可能分别记录箱子和地板的深度，于是阴影边缘呈阶梯状。你可以通过增加深度贴图的分辨率的方式来减少锯齿块，也可以尝试尽可能的让光的视锥贴合场景。

有没有办法让阴影的边缘柔和一点呢？一种办法叫做 **PCF**（Percentage-Closer Filtering）。我们不再只对一处深度值进行比较，而是在附近选取多个采样点，每次都判断当前片段是否在阴影中，然后对这些比较结果取平均值。如果九个点中有三个被遮挡，阴影因子就是三分之一。

```glsl
    vec2 texel_size = 1.0 / vec2(textureSize(shadow_map, 0));
    float shadow = 0.0;
    for (int x = -1; x <= 1; ++x) {
        for (int y = -1; y <= 1; ++y) {
            float nearest_depth = texture(shadow_map, projected.xy + vec2(x,y) * texel_size).r;
            shadow += projected.z - bias > nearest_depth ? 1.0 : 0.0;
        }
    }
    return shadow / 9.0;
```

> **本仓库示例**　第 8 页右侧与第 11 页两侧都使用 3×3 共九次比较。`textureSize` 对 `sampler2D` 返回 `ivec2`，代码显式转成 `vec2` 再取倒数，得到单个纹素的 UV 偏移量。先把深度平均再比较，会得出不同的结果。循环让 x、y 各取 −1、0、1，以当前坐标为中心向四周各走一个纹素。

![上游教学图：shadow_mapping_soft_shadows.png](../img/05/03/shadow_mapping_soft_shadows.png)

![本仓库第 8 页实测，单次比较与 3×3 PCF](../img/05/03/shadow_pcf.png)

从稍微远一点的距离看去，阴影效果好多了，也不那么生硬了。如果你放大，仍会看到阴影的不真实感，但通常对于大多数应用来说效果已经很好了。

你可以从[这里](https://learnopengl.com/code_viewer_gh.php?code=src/5.advanced_lighting/3.1.3.shadow_mapping/shadow_mapping.cpp)找到这个例子的全部源码。

PCF 产生 0 到 1 的遮挡比例，使边缘较柔和。扩大核或增加样本会改变过滤宽度和成本，它不是由真实光源面积推导出的软阴影，因此不保证接触处锐利、远处按物理规律变软。

实际上PCF技术体系包含了更多的柔化阴影边缘的方案，但限于本章篇幅，我们将留在以后讨论。

### 正交投影 vs 透视投影

在渲染深度贴图的时候，正交（Orthographic）矩阵和透视（Perspective）矩阵之间存在本质差异。正交投影下所有的投影线都是平行的，透视投影的投影线则会聚于一个点。下图展示了两种投影方式所产生的不同阴影区域。

![上游教学图：shadow_mapping_projection.png](../img/05/03/shadow_mapping_projection.png)

正交捕获对应平行方向；透视捕获对应一个有限视点的一段角域，适合聚光灯或点光源的单个面。单张透视图并不能覆盖点光源全部方向，下一篇使用六面深度图。

另一个细微差别是，使用透视投影矩阵时，将深度缓冲可视化经常会得到一个几乎全白的结果。第 9 页右侧的箱子看起来和地板一样亮，这是因为常规透视投影在近平面附近的深度变化更快，较远处的深度值大都挤在 1 附近。

![本仓库第 9 页实测，正交原始深度与透视原始深度](../img/05/03/shadow_projection_depth.png)

正交深度在其观察深度范围内线性分布；常规透视窗口深度非线性。正如我们在[深度测试](../04_advanced_opengl/01_depth_testing.md)一节中讨论过的那样，显示透视深度时，可用

$$s=\frac{2nf}{f+n-(2d-1)(f-n)}$$

恢复沿光源视线轴的正深度，再除以远平面距离作为灰度。这里 $d$ 是采样到的窗口深度，$n=0.5$、$f=15$，$s$ 是沿观察轴的深度。第 10 页两侧读取相同投影下的深度，仅右侧执行下面的线性化。实际阴影比较仍使用投影深度。

```glsl
#version 330 core
in vec2 tex_coord;
out vec4 frag_color;
uniform sampler2D depth_texture;
uniform int perspective_depth;
void main() {
    float depth = texture(depth_texture, tex_coord).r;
    if (perspective_depth != 0) {
        float z = depth * 2.0 - 1.0;
        depth = (2.0 * 0.5 * 15.0) / (15.0 + 0.5 - z * (15.0 - 0.5)) / 15.0;
    }
    frag_color = vec4(vec3(depth), 1.0);
}
```

![本仓库第 10 页实测，透视原始深度与线性化灰度](../img/05/03/shadow_linear_depth.png)

最后切到第 11 页。左侧用平行光，右侧从固定位置向场景投射，光照方向随片段位置变化。两侧都做九次比较。右侧只演示一个透视视域内的阴影，未另加聚光灯的锥角衰减。

![本仓库第 11 页实测，正交与透视投影下的 PCF 阴影](../img/05/03/shadow_projection_pcf.png)

> **常见误解：** 阴影图的 bias 不能修正错误矩阵，PCF 不能扩大捕获范围，换透视投影也不能自动获得点光源全向阴影。先确认两遍的空间和覆盖关系，再处理误差与过滤。

> **进阶（捕获范围与精度）：** **阴影分辨率应与光源投影一起评估。** 相同的 1024² 纹理覆盖一米或一百米，会有完全不同的世界空间细节。固定视锥还能在相机移动时浪费大量样本，或遗漏远处遮挡物。优化时先确定接收者和可能投影到它们的遮挡者，再调整覆盖；提高分辨率不能代替正确的几何范围，也不能彻底消除所有自遮挡。

## 附加资源

- [全向阴影贴图](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/05%20Advanced%20Lighting/03%20Shadows/02%20Point%20Shadows.md)
- [级联阴影贴图](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/08%20Guest%20Articles/2021/01%20CSM.md)
- [深度测试](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/04%20Advanced%20OpenGL/01%20Depth%20testing.md)
- [深度贴图示例源码](https://learnopengl.com/code_viewer_gh.php?code=src/5.advanced_lighting/3.1.1.shadow_mapping_depth/shadow_mapping_depth.cpp)
- [高级光照](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/05%20Advanced%20Lighting/01%20Advanced%20Lighting.md)
- [基础阴影示例源码](https://learnopengl.com/code_viewer_gh.php?code=src/5.advanced_lighting/3.1.2.shadow_mapping_base/shadow_mapping_base.cpp)
- [面剔除](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/04%20Advanced%20OpenGL/04%20Face%20culling.md)
- [PCF 阴影示例源码](https://learnopengl.com/code_viewer_gh.php?code=src/5.advanced_lighting/3.1.3.shadow_mapping/shadow_mapping.cpp)
- [Tutorial 16 : Shadow mapping](http://www.opengl-tutorial.org/intermediate-tutorials/tutorial-16-shadow-mapping/)
- [Shadow Mapping – Part 1](http://ogldev.atspace.co.uk/www/tutorial23/tutorial23.html)
- [How Shadow Mapping Works](https://www.youtube.com/watch?v=EsccgeUpdsM)
- [Common Techniques to Improve Shadow Depth Maps](https://msdn.microsoft.com/en-us/library/windows/desktop/ee416324%28v=vs.85%29.aspx)
- [How I Implemented Shadows in my Game Engine](https://www.youtube.com/watch?v=uueB2kVvbHo)

## 本仓库示例

源码：[main.cpp](../../apps/05_advanced_lighting/03_shadow_mapping/main.cpp)，目标 `05_advanced_lighting__03_shadow_mapping`。helper 保留在各文件匿名命名空间，不依赖共享源码；GLSL 为内嵌字符串。必需 uniform 在初始化时检查并缓存，资源由上下文有效期内的 RAII 守卫释放。

```powershell
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug --target 05_advanced_lighting__03_shadow_mapping
.\build\mingw-gcc-debug\apps\05_advanced_lighting\03_shadow_mapping\05_advanced_lighting__03_shadow_mapping.exe
```

依赖安装与其他 preset 见[构建指南](../build.md)。直接启动，第 1 页开始左右对照，窗口标题列出两侧设置。按 **空格** 翻页，最后一页回到首页。WASD 移动，鼠标转向，滚轮调整视野，**R** 恢复初始视角和视野，**Esc** 退出。第 2 页左侧和第 9、10 页显示的是光源深度图，移动摄像机不会改变这些图。

| 页 | 左侧 | 右侧 |
| --- | --- | --- |
| 1 | 关闭阴影 | 3×3 PCF |
| 2 | 正交深度图 | 硬阴影 |
| 3 | 零偏移 | 角度相关偏移 |
| 4 | 固定偏移 0.08 | 角度相关偏移 |
| 5 | 不剔除 | 只剔除箱子正面 |
| 6 | 重复环绕 | 白色边界 |
| 7 | 漏查远平面 | 检查远平面 |
| 8 | 硬阴影 | 3×3 PCF |
| 9 | 正交深度 | 透视深度 |
| 10 | 透视原始深度 | 线性化深度 |
| 11 | 正交 PCF | 透视 PCF |

## 本章整体回顾

同一几何先从光源捕获深度，再从相机进行一致空间的比较；偏移、边界和 PCF 分别处理不同误差。

图片和示例资源见[图片记录](../img/05/README.md)与[资源来源](../../assets/chapter05_resources.md)。

技术核校：[英文原文](https://learnopengl.com/Advanced-Lighting/Shadows/Shadow-Mapping)、[OpenGL 3.3 Core 规范](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)、[GLSL 3.30 规范](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)。

下一节：[点光源阴影](04_point_shadows.md)。
