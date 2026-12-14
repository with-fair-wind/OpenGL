# 点光源阴影

| 项目 | 信息 |
| --- | --- |
| 原文 | [Point-Shadows](https://learnopengl.com/Advanced-Lighting/Shadows/Point-Shadows) |
| 作者 | Joey de Vries |
| 翻译 | [Django](http://bullteacher.com/) |
| 校对 | 暂无 |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/05%20Advanced%20Lighting/03%20Shadows/02%20Point%20Shadows/) |
| 本仓库示例 | [main.cpp](../../apps/05_advanced_lighting/04_point_shadows/main.cpp) |

> **译注**　中文站提示本节暂未完全重写，建议对照[英文原文](https://learnopengl.com/Advanced-Lighting/Shadows/Point-Shadows)阅读。

上个教程我们学到了如何使用阴影映射技术创建动态阴影。效果不错，但我们只从一个方向观察了场景。一个有一定照射范围的聚光灯也可以使用一张透视深度贴图。现在想象一下，如果我们在房间中央放置一个向所有方向发光的点光源，会发生什么呢？

> **重要**　本节我们的焦点是在各种方向生成动态阴影。这个技术可以适用于点光源，生成所有方向上的阴影。

一张普通的 2D 深度贴图无法同时看到光源前后、左右和上下的物体。如果我们使用立方体贴图会怎么样？我们可以从点光源的位置朝六个方向渲染场景，将结果写到立方体贴图的六个面，再用一个方向向量来采样点光源四周的深度值。

这项技术叫做**点光源阴影**，也称**全向阴影映射**（Omnidirectional Shadow Mapping）。

本节代码基于前面的阴影映射教程，所以如果你对传统阴影映射不熟悉，还是建议先读一读[阴影映射](03_shadow_mapping.md)。

算法和平行光的阴影映射差不多。我们从光源的视角生成一张深度贴图，然后比较当前片段和深度贴图中的深度值，决定这个片段是否在阴影中。不同之处在于这次我们要看到光源四周的整个场景。

> **补充**　**点光源阴影用六张方向相邻的深度图覆盖光源周围，并用统一的光源距离比较遮挡。** 上一篇的一张投影图只覆盖一个视域，并非阴影映射技术只能处理平行光；把六个 90° 透视视域组织成立方体贴图，就能处理点光源。

![上游教学图：point_shadows_diagram.png](../img/05/04/point_shadows_diagram.png)

> **译注**　这里的“全向”指覆盖光源周围的所有方向。深度立方体贴图的分辨率仍然有限，每个面的投影还受到近、远裁剪面的限制。

生成后的深度立方体贴图被传递到光照片段着色器。它会用一个方向向量来采样立方体贴图，从而得到光源在这个方向上看到的最近深度。

应用建立六面视图并选择深度编码，OpenGL 提供立方体纹理、分层附件和几何阶段输出语义，驱动执行两遍渲染；GLFW 不参与阴影比较。采样器沿方向选择面，返回的是纹理里保存的数值，不会自动替我们判断遮挡。

```mermaid
flowchart LR
    A[光源位置与六个视图] --> B[六面透视投影]
    C[场景世界位置] --> B
    B --> D[距离除 far 写入深度立方体图]
    C --> E[片段减光源得到采样方向]
    D --> F[最近距离乘 far]
    E --> F
    F --> G[同单位距离比较与 PCF]
    G --> H[直接光可见性]
```

## 生成深度立方体贴图

为了创建一个光源周围的深度立方体贴图，最直接的办法就是将场景渲染六次。每次把一个不同的面附加到帧缓冲上，用对应的观察矩阵朝这个方向看去，清除深度缓冲，再把整个场景画一遍。这就是第 6 页左侧的做法。

下面摘自 `04_point_shadows/main.cpp`。先绑定深度帧缓冲，启用逐面的深度程序，设置光源位置和远平面距离。接下来这个循环每次只更换一个面和对应的矩阵。

```cpp
                for (unsigned int face{0U}; face < 6U; ++face) {
                    // OpenGL: 将纹理的一张二维图像作为当前 FBO 的附件。
                    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                                           GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, depth_cubemap, 0);
                    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
                        return EXIT_FAILURE;
                    // OpenGL: 清除当前绘制目标的所选缓冲，仍受写掩码约束。
                    glClear(GL_DEPTH_BUFFER_BIT);
                    set_mat4(face_program, "shadow_face", shadow_matrices[face]);
                    draw_room(face_program, cube, false);
                }
```

如果场景中有很多物体，我们就要为它们重复提交六遍绘制命令。有没有办法只提交一次，让同一个三角形出现在六个面上？还记得几何着色器吗？我们可以把六个面作为分层附件一次绑定，再由几何着色器指定每个输出图元要写入的层。

首先，我们需要创建一个立方体贴图，然后生成立方体贴图的每个面，将它们作为二维深度纹理图像。注意我们只有一个纹理对象，六次 `glTexImage2D` 的目标从 `GL_TEXTURE_CUBE_MAP_POSITIVE_X` 依次变到 `GL_TEXTURE_CUBE_MAP_NEGATIVE_Z`。不要忘记设置合适的纹理参数。

立方体图的六面必须具有相同尺寸和格式。本例分配六个 512² 的 `GL_DEPTH_COMPONENT24` 图像，最近过滤，三个环绕方向均钳到边缘。它是深度纹理，不是上一章天空盒的 RGB 环境照片。

```cpp
bool make_depth_cubemap(gpu_resources& resources, GLuint& framebuffer, GLuint& texture) {
    glGenTextures(1, &texture);
    // OpenGL: 创建组织附件的 FBO 名称，不隐含分配颜色或深度存储。
    glGenFramebuffers(1, &framebuffer);
    resources.textures.push_back(texture);
    resources.framebuffers.push_back(framebuffer);
    bind_texture(0, texture, GL_TEXTURE_CUBE_MAP);
    for (unsigned int face{0U}; face < 6U; ++face) {
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, 0, GL_DEPTH_COMPONENT24, 512, 512, 0,
                     GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    }
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    // OpenGL: GL_FRAMEBUFFER 同时选择读目标与绘制目标。
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
    // OpenGL: 整个 mip 级别作为分层附件，几何阶段以 gl_Layer 选择面。
    glFramebufferTexture(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, texture, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    // OpenGL: 绘制前验证附件、读写选择等完整性条件。
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "Layered depth framebuffer incomplete\n";
        return false;
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return true;
}
```

`glFramebufferTexture` 接入整个级别，产生分层附件；`glFramebufferTexture2D` 接入一个面，是逐面目标。两种附件组织不能与输出的 gl_Layer 含义混用。纯深度 FBO 明确设置颜色读写为 `GL_NONE`，并在切换附件后检查完整性。

全向阴影映射也有两个渲染阶段。第一遍将视口调到一个面的大小，清除深度并生成深度立方体贴图。第二遍切回默认帧缓冲，恢复当前半边的方形视口，设置摄像机矩阵，绑定木纹和深度立方体贴图，正常绘制房间与箱子。窗口的颜色和深度在画两侧之前统一清除一次。

### 光空间的变换

设置好了帧缓冲和立方体贴图，我们需要把场景中的几何体变换到六个不同的光源空间。每个光源空间的变换矩阵都包含一个投影矩阵和一个观察矩阵。

非常重要的一点是，这里 `glm::perspective` 的垂直视野设为 90°，传给函数前要转换成弧度。每个面都是正方形，宽高比为 1，水平视野也就恰好是 90°。从面中心往两侧各看 45°，相邻面的视野就能在边缘对齐。

因为投影矩阵在每个方向上并不会改变，我们可以在六个变换矩阵中重复使用它。不同的是观察矩阵。我们把光源位置作为观察点，给它加上要看的方向向量，得到 `glm::lookAt` 的目标点。

```cpp
    constexpr float far_plane{25.0F};
    constexpr glm::vec3 light_position{0.0F, 3.0F, 0.0F};
    const glm::mat4 shadow_projection{glm::perspective(glm::radians(90.0F), 1.0F, 0.1F, far_plane)};
    const std::array<glm::mat4, 6> shadow_matrices{
        shadow_projection * glm::lookAt(light_position,
                                        light_position + glm::vec3{1.0F, 0.0F, 0.0F},
                                        glm::vec3{0.0F, -1.0F, 0.0F}),
        shadow_projection * glm::lookAt(light_position,
                                        light_position + glm::vec3{-1.0F, 0.0F, 0.0F},
                                        glm::vec3{0.0F, -1.0F, 0.0F}),
        shadow_projection * glm::lookAt(light_position,
                                        light_position + glm::vec3{0.0F, 1.0F, 0.0F},
                                        glm::vec3{0.0F, 0.0F, 1.0F}),
        shadow_projection * glm::lookAt(light_position,
                                        light_position + glm::vec3{0.0F, -1.0F, 0.0F},
                                        glm::vec3{0.0F, 0.0F, -1.0F}),
        shadow_projection * glm::lookAt(light_position,
                                        light_position + glm::vec3{0.0F, 0.0F, 1.0F},
                                        glm::vec3{0.0F, -1.0F, 0.0F}),
        shadow_projection * glm::lookAt(light_position,
                                        light_position + glm::vec3{0.0F, 0.0F, -1.0F},
                                        glm::vec3{0.0F, -1.0F, 0.0F})};
```

视线依次为 +X、−X、+Y、−Y、+Z、−Z。观察水平方向的四个面时，我们取 −Y 作为上方向。看向 +Y 和 −Y 时，要分别改用 +Z 和 −Z，才能和立方体贴图的面朝向一致。把这六个观察矩阵分别左乘同一个投影矩阵，就可以把得到的六个变换矩阵传给着色器了。

这里 near=0.1，far=25。far 既限定捕获范围，又作为径向距离的归一化尺度，写入和采样恢复时必须一致。六面投影的裁剪发生在写自定义深度之前，因此离光源太近或超出捕获范围的物体仍会遗漏。

### 深度着色器

为了把值渲染到分层深度立方体贴图，我们将需要三个着色器。除了顶点和片段着色器，还有一个几何着色器，它负责将世界空间的顶点变换到六个不同的光源空间。

顶点程序先把位置变到世界空间，再把齐次位置交给几何阶段。这个阶段间的 gl_Position 暂存世界坐标，几何阶段输出给光栅化之前才变成真正的光源裁剪坐标。

```glsl
#version 330 core
layout(location=0) in vec3 a_pos;
uniform mat4 model;
void main() { gl_Position = model * vec4(a_pos,1.0); }
```

几何程序一次输入一个三角形，而不是三个三角形；最多输出 18 个顶点，即六个三角形。每面三个顶点输出完调用 `EndPrimitive`。

几何着色器有一个内建输出变量叫做 `gl_Layer`，它指定输出图元被送到分层附件的哪一层。这里第 0 层是 +X 面，第 1 层是 −X 面，依此类推。把同一个三角形的三个世界坐标分别乘上当前面的矩阵，就能得到这个面上的裁剪坐标。

```glsl
#version 330 core
layout(triangles) in;
layout(triangle_strip, max_vertices=18) out;
uniform mat4 shadow_matrices[6];
out vec4 world_position;
void main() {
    for (int face = 0; face < 6; ++face) {
        for (int i = 0; i < 3; ++i) {
            gl_Layer = face;
            world_position = gl_in[i].gl_Position;
            gl_Position = shadow_matrices[face] * world_position;
            EmitVertex();
        }
        EndPrimitive();
    }
}
```

`EmitVertex` 后输出变量值不应继续假设有效，所以本例把 gl_Layer、world_position 和 gl_Position 都放在每次输出前赋值。修正上游在内循环之外只赋一次 gl_Layer 的写法；同一个输出图元的顶点还必须选择一致的层。

上一节中，我们让 OpenGL 把投影后的深度写到深度贴图里。现在，给定一个片段的位置和一个点光源的位置，有没有一个在六个方向上都很容易比较的量呢？把两个位置相减，得到的向量长度正好就是它们之间的距离。

片段程序保存径向距离除以 far，而不是该面的透视窗口深度：

```glsl
#version 330 core
in vec4 world_position;
uniform vec3 light_pos;
uniform float far_plane;
void main() {
    gl_FragDepth = length(world_position.xyz - light_pos) / far_plane;
}
```

这使六个面上的查询具有相同的世界距离单位。写 `gl_FragDepth` 是这套编码的必要步骤，代价是可能限制提前深度测试优化；不能把它省掉后仍按线性距离恢复。

例如，离光源 5 个单位的表面在本例中写入 $5/25=0.2$。即使查询方向从一个面跨到另一个面，距离为 5 的表面仍采用这个值。注意，投影裁剪用的是各面观察轴上的深度，而本例按半径 25 限制比较范围。

## 全向阴影贴图

所有准备工作都做好了，是时候来渲染全向阴影了。这里的 `draw_room` 函数在一个大立方体房间中渲染几个立方体。由于我们站在房间里面，要把房间的法线反过来，让它们朝内。绘制其它立方体之前，再把这个开关关掉。两遍使用同样的模型矩阵。

```cpp
void draw_room(const shader_program& program, const mesh& cube, bool shading) {
    if (shading)
        set_int(program, "reverse_normals", 1);
    draw_object(program, cube, model_matrix({0.0F, 3.0F, 0.0F}, {12.0F, 12.0F, 12.0F}));
    if (shading)
        set_int(program, "reverse_normals", 0);
    draw_object(program, cube, model_matrix({0.0F, -2.0F, 0.0F}, {2.0F, 2.0F, 2.0F}));
    draw_object(program, cube, model_matrix({2.5F, -1.5F, -2.0F}, {1.5F, 3.0F, 1.5F}, 0.3F));
    draw_object(program, cube, model_matrix({-2.0F, 0.0F, -2.5F}, {1.5F, 1.5F, 1.5F}, 0.7F));
}
```

顶点着色器和片段着色器与原来的阴影映射着色器大部分都一样。现在我们不需要传递光源裁剪坐标，保留片段的世界位置、法线和纹理坐标就够了。

```glsl
#version 330 core
layout(location=0) in vec3 a_pos;
layout(location=1) in vec3 a_normal;
layout(location=2) in vec2 a_tex_coord;
out VertexData { vec3 position; vec3 normal; vec2 tex_coord; } vertex_out;
uniform mat4 model;
uniform int reverse_normals;
uniform mat4 view;
uniform mat4 projection;
void main() {
    vec4 world = model * vec4(a_pos, 1.0);
    vertex_out.position = world.xyz;
    vertex_out.normal = transpose(inverse(mat3(model))) * a_normal;
    if (reverse_normals != 0) vertex_out.normal = -vertex_out.normal;
    vertex_out.tex_coord = a_tex_coord;
    gl_Position = projection * view * world;
}
```

片段着色器的 Blinn-Phong 光照计算也和之前一样。仔细看一看 `calculate_shadow`，这里的采样器换成了 `samplerCube`。还记得怎样从[立方体贴图](../04_advanced_opengl/06_cubemaps.md)中取样吗？

我们需要做的第一件事是获取立方体贴图的深度。将片段位置减去光源位置，得到从光源指向片段的向量 `ray`。用它取样，读出的值仍在 0 到 1 之间。我们曾经把距离除以远平面值，所以现在要乘回来。

下一步我们获取当前片段和光源之间的距离。直接取 `ray` 的长度就可以了。取样只用到方向，但如果把 `ray` 事先归一化再取长度，就丢失了我们需要的距离。

颜色遍用 $\mathbf d=\mathbf p-\mathbf l$ 采样 `samplerCube`。它是从光源指向片段的方向，不必归一化；采样只关心方向，当前片段距离取 $\lVert\mathbf d\rVert$。保存的最近深度乘 far 后恢复为世界距离，再比较 $d_{current}-bias>d_{nearest}$。

例如，采样得到 0.2，最近表面到光源的距离就是 5 个单位。如果当前片段离光源 7 个单位，$7-0.05>5$，它就在阴影中。偏移 0.05 的单位也是世界距离，不能直接沿用上一篇投影深度空间的常量。在阴影里只削减直接漫反射与镜面项，环境近似继续保留。

下面的实际片段程序包含硬比较、距离显示、64 次采样和 20 方向采样。房间及内部箱子的法线由顶点阶段统一传入；颜色只在最终输出近似编码一次。

```glsl
#version 330 core
in VertexData { vec3 position; vec3 normal; vec2 tex_coord; } vertex_in;
out vec4 frag_color;
uniform sampler2D diffuse_texture;
uniform samplerCube depth_cubemap;
uniform vec3 light_pos;
uniform vec3 camera_pos;
uniform float far_plane;
uniform bool shadows;
uniform int depth_view;
uniform int sample_count;
uniform bool fixed_radius;
const vec3 offsets[20] = vec3[](
    vec3(1,1,1),vec3(1,-1,1),vec3(-1,-1,1),vec3(-1,1,1),
    vec3(1,1,-1),vec3(1,-1,-1),vec3(-1,-1,-1),vec3(-1,1,-1),
    vec3(1,1,0),vec3(1,-1,0),vec3(-1,-1,0),vec3(-1,1,0),
    vec3(1,0,1),vec3(-1,0,1),vec3(1,0,-1),vec3(-1,0,-1),
    vec3(0,1,1),vec3(0,-1,1),vec3(0,-1,-1),vec3(0,1,-1));
float calculate_shadow(vec3 ray) {
    float distance_to_light = length(ray);
    if (distance_to_light >= far_plane) return 0.0;
    float bias = 0.05;
    if (sample_count == 1) return distance_to_light - bias > texture(depth_cubemap, ray).r * far_plane ? 1.0 : 0.0;
    float shadow = 0.0;
    if (sample_count == 64) {
        for (int x=0; x<4; ++x) for (int y=0; y<4; ++y) for (int z=0; z<4; ++z) {
            vec3 offset = (vec3(x,y,z) - vec3(1.5)) * 0.04;
            shadow += distance_to_light - bias > texture(depth_cubemap, ray + offset).r * far_plane ? 1.0 : 0.0;
        }
        return shadow / 64.0;
    }
    float view_distance = length(camera_pos - vertex_in.position);
    float disk_radius = fixed_radius ? 0.05 : (1.0 + view_distance / far_plane) / 25.0;
    for (int i=0; i<20; ++i) {
        float closest = texture(depth_cubemap, ray + offsets[i] * disk_radius).r * far_plane;
        shadow += distance_to_light - bias > closest ? 1.0 : 0.0;
    }
    return shadow / 20.0;
}
void main() {
    vec3 ray = vertex_in.position - light_pos;
    if (depth_view != 0) {
        float depth = depth_view == 1 ? texture(depth_cubemap, ray).r : length(ray) / far_plane;
        frag_color = vec4(vec3(depth), 1.0);
        return;
    }
    vec3 normal = normalize(vertex_in.normal);
    vec3 light_dir = normalize(-ray);
    vec3 view_dir = normalize(camera_pos - vertex_in.position);
    float diffuse = max(dot(normal, light_dir),0.0);
    float specular = diffuse > 0.0 ? pow(max(dot(normal,normalize(light_dir+view_dir)),0.0),32.0) : 0.0;
    float shadow = shadows ? calculate_shadow(ray) : 0.0;
    vec3 albedo = texture(diffuse_texture,vertex_in.tex_coord * 3.0).rgb;
    vec3 color = 0.12 * albedo + (1.0-shadow) * (diffuse * albedo + vec3(0.15 * specular));
    frag_color = vec4(pow(max(color,vec3(0.0)),vec3(1.0/2.2)),1.0);
}
```

有了这些着色器，我们已经能得到非常好的阴影效果了。这次从点光源的各个方向都能产生阴影。第 1 页左侧关闭阴影，右侧将 `sample_count` 设为 1。

![上游教学图：point_shadows.png](../img/05/04/point_shadows.png)

![本仓库第 1 页实测，关闭阴影与单次比较，观察左侧箱子投到墙面和地板上的阴影](../img/05/04/04_point_shadows.png)

你可以从这里找到这个[demo的源码](http://www.learnopengl.com/code_viewer.php?code=advanced-lighting/point_shadows)、[顶点](http://www.learnopengl.com/code_viewer.php?code=advanced-lighting/point_shadows&type=vertex)和[片段](http://www.learnopengl.com/code_viewer.php?code=advanced-lighting/point_shadows&type=fragment)着色器。

### 显示立方体贴图深度缓冲

如果第一次并没有做对，那么就要进行调试排错了。将深度贴图显示出来是个好办法。一个简单的技巧是把采样到的深度复制到颜色的三个通道。第 2 页左侧直接输出方向采样得到的归一化径向深度。若先乘 far 恢复了世界距离，显示时就需再除以 far；若已经在 [0,1]，不能重复除，否则图像会过暗。

![上游教学图：point_shadows_depth_cubemap.png](../img/05/04/point_shadows_depth_cubemap.png)

这张图显示的是光源在该方向看到的最近表面，而不是相机深度。相机当前看到的表面可能位于遮挡物之后，因此深度灰度不必随相机视距单调变化。检查六面是否存在、方向是否正确和房间是否进入捕获范围，比仅检查画面有没有灰色更有用。

第 2 页右侧直接显示当前片段到光源的距离除以 25。看看左边箱子后面的墙，左图采到了较近的箱子，右图用的是较远的墙面。左图比右图暗得越多，就越容易看出遮挡。

![本仓库第 2 页实测，光源看到的最近距离与当前片段到光源的距离，统一除以 25](../img/05/04/point_distance.png)

## PCF

由于全向阴影映射基于传统阴影映射的原理，它也继承了由分辨率限制产生的锯齿。还记得上一节我们是怎样解决这个问题的吗？我们在原来的坐标附近多取几次样，对每个样本单独比较深度，然后求这些比较结果的平均值。

如果我们用和前面教程同样的简单 PCF 过滤器，并加入第三个维度，就得到了下面的循环。第 3 页右侧让 x、y、z 各取四个值，三个方向的偏移分量都是 −0.06、−0.02、0.02、0.06。

```glsl
    float shadow = 0.0;
    if (sample_count == 64) {
        for (int x=0; x<4; ++x) for (int y=0; y<4; ++y) for (int z=0; z<4; ++z) {
            vec3 offset = (vec3(x,y,z) - vec3(1.5)) * 0.04;
            shadow += distance_to_light - bias > texture(depth_cubemap, ray + offset).r * far_plane ? 1.0 : 0.0;
        }
        return shadow / 64.0;
    }
```

现在阴影看起来更加柔和平滑了。

![上游教学图：point_shadows_soft.png](../img/05/04/point_shadows_soft.png)

![本仓库第 3 页实测，单次比较与 4×4×4 网格 PCF](../img/05/04/point_grid.png)

然而，每个轴取 4 个样本，每个片段就要取 $4\times4\times4=64$ 个样本。每个轴只取 3 个样本的话，得到的就是 27 个。再想一想，如果仅仅改变向量的长度，立方体贴图的采样位置会改变吗？

原始三维立方采样里，不少点投向几乎相同的立方体方向，增加了重复工作。第 4 页右侧使用 20 个分散的偏移向量，分别指向立方体的八个角和十二条棱的中点。它们不是全都垂直于主射线，也不是严格均匀的球面采样；这里只是成本较低的实用采样集合。

```glsl
const vec3 offsets[20] = vec3[](
    vec3(1,1,1),vec3(1,-1,1),vec3(-1,-1,1),vec3(-1,1,1),
    vec3(1,1,-1),vec3(1,-1,-1),vec3(-1,-1,-1),vec3(-1,1,-1),
    vec3(1,1,0),vec3(1,-1,0),vec3(-1,-1,0),vec3(-1,1,0),
    vec3(1,0,1),vec3(-1,0,1),vec3(1,0,-1),vec3(-1,0,-1),
    vec3(0,1,1),vec3(0,-1,1),vec3(0,-1,-1),vec3(0,1,-1));
```

接下来，我们把数组中的每个向量乘上 `disk_radius`，加到从光源到片段的向量上，再进行采样和比较。最后除以 20，得到阴影分量。

```glsl
    float view_distance = length(camera_pos - vertex_in.position);
    float disk_radius = fixed_radius ? 0.05 : (1.0 + view_distance / far_plane) / 25.0;
    for (int i=0; i<20; ++i) {
        float closest = texture(depth_cubemap, ray + offsets[i] * disk_radius).r * far_plane;
        shadow += distance_to_light - bias > closest ? 1.0 : 0.0;
    }
    return shadow / 20.0;
```

![本仓库第 4 页实测，64 次网格采样与 20 方向采样](../img/05/04/point_directions.png)

另一个有意思的技巧是，根据片段离观察者的距离来改变采样半径。第 5 页左侧把系数固定在 0.05，右侧根据观察距离来调节。偏移半径设为 $(1+d_{view}/far)/25$，随相机到表面的距离增加。它控制方向扰动的尺度，不等于一个真实面积光源的半径。更大的值会柔化边缘，也可能把错误遮挡混在一起，需要与 bias、图分辨率和场景尺度一起调节。数组中的向量长度并不相等，这里的“半径”指共同的缩放系数。

![上游教学图：point_shadows_soft_better.png](../img/05/04/point_shadows_soft_better.png)

![本仓库第 5 页实测，固定系数与随视距变化的系数，移动相机观察墙上阴影的边缘](../img/05/04/point_radius.png)

最后回到开始时的两种做法。第 6 页左侧省去了几何着色器，每次绘制前单独传入当前面的矩阵。它的深度顶点着色器如下，和右侧共用写入径向距离的片段着色器。

```glsl
#version 330 core
layout(location=0) in vec3 a_pos;
out vec4 world_position;
uniform mat4 model;
uniform mat4 shadow_face;
void main() {
    world_position = model * vec4(a_pos,1.0);
    gl_Position = shadow_face * world_position;
}
```

两条深度生成路径的运行代码如下。逐面方法清除每个面；分层方法在整个立方体附件绑定后清除并提交，不能清完一个面就以为六面已经更新。

```cpp
            bind_texture(1, 0U, GL_TEXTURE_CUBE_MAP);
            glBindFramebuffer(GL_FRAMEBUFFER, depth_framebuffer);
            // OpenGL: 立方体每个面都需要正方形的视口。
            glViewport(0, 0, 512, 512);
            glEnable(GL_DEPTH_TEST);
            if (current == technique::six_pass) {
                // OpenGL: 后续 uniform 更新和绘制使用当前绑定的程序。
                glUseProgram(face_program.id);
                set_vec3(face_program, "light_pos", light_position);
                set_float(face_program, "far_plane", far_plane);
                for (unsigned int face{0U}; face < 6U; ++face) {
                    // OpenGL: 将纹理的一张二维图像作为当前 FBO 的附件。
                    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                                           GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, depth_cubemap, 0);
                    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
                        return EXIT_FAILURE;
                    // OpenGL: 清除当前绘制目标的所选缓冲，仍受写掩码约束。
                    glClear(GL_DEPTH_BUFFER_BIT);
                    set_mat4(face_program, "shadow_face", shadow_matrices[face]);
                    draw_room(face_program, cube, false);
                }
            } else {
                glFramebufferTexture(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, depth_cubemap, 0);
                if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
                    return EXIT_FAILURE;
                glClear(GL_DEPTH_BUFFER_BIT);
                glUseProgram(depth_program.id);
                // OpenGL: 六个矩阵连续上传；mat4 的列主序布局与 GLSL 一致。
                glUniformMatrix4fv(depth_program.uniforms.at("shadow_matrices[0]"), 6, GL_FALSE,
                                   glm::value_ptr(shadow_matrices[0]));
                set_vec3(depth_program, "light_pos", light_position);
                set_float(depth_program, "far_plane", far_plane);
                draw_room(depth_program, cube, false);
            }
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            // OpenGL: 窗口在循环外清除一次，避免后画的一侧擦掉前一侧。
            glViewport(left + side * size, bottom, size, size);
            glUseProgram(program.id);
            set_mat4(program, "view", view);
            set_mat4(program, "projection", projection);
            set_vec3(program, "camera_pos", camera_position);
            set_vec3(program, "light_pos", light_position);
            set_float(program, "far_plane", far_plane);
            set_int(program, "shadows", current != technique::unshadowed);
            set_int(program, "depth_view",
                    current == technique::stored_depth    ? 1
                    : current == technique::current_depth ? 2
                                                          : 0);
            set_int(program, "sample_count",
                    current == technique::hard   ? 1
                    : current == technique::grid ? 64
                                                 : 20);
            set_int(program, "fixed_radius", current == technique::fixed_disk);
            set_int(program, "diffuse_texture", 0);
            set_int(program, "depth_cubemap", 1);
            bind_texture(0, wood);
            bind_texture(1, depth_cubemap, GL_TEXTURE_CUBE_MAP);
            draw_room(program, cube, true);
```

两侧都使用随视距变化的 20 方向 PCF。观察墙面上的投影，切换深度图的生成方式时，阴影仍应落在同一个地方。

![本仓库第 6 页实测，逐面绘制六遍与几何着色器分层绘制](../img/05/04/point_six_pass.png)

> **原性能提示：** 一次几何阶段提交仍复制并光栅化六份三角形，并不把工作量变为一份；六遍方法可能增加 CPU 提交，但避免某些几何阶段瓶颈。谁更快取决于场景和实现，本仓库只验证两条路径的结果，不以绘制调用数量代替 GPU 性能测试。

> **常见误解：** 全向阴影不是“无限范围阴影”，也不会自动处理所有光源。每盏点光都需要自己的捕获或明确的更新策略，内存和六方向光栅化成本仍需预算。

> **进阶（距离编码）：** **阴影比较的两边必须共享同一个度量。** 本例使用径向线性距离，因此跨立方体面仍可直接比较；若改用硬件透视深度，就需要按各面的投影一致处理，不能简单乘 far。调试时同时记录 near/far、写深度公式和采样恢复公式，可以避免“画出了六面纹理，阴影仍全黑”的常见错误；这和画天空盒时只需颜色方向采样不同。

## 附加资源

- [demo的源码](http://www.learnopengl.com/code_viewer.php?code=advanced-lighting/point_shadows)
- [顶点](http://www.learnopengl.com/code_viewer.php?code=advanced-lighting/point_shadows&type=vertex)
- [片段](http://www.learnopengl.com/code_viewer.php?code=advanced-lighting/point_shadows&type=fragment)
- [Shadow Mapping for point light sources in OpenGL](http://www.sunandblackcat.com/tipFullView.php?l=eng&topicid=36)
- [Multipass Shadow Mapping With Point Lights](http://ogldev.atspace.co.uk/www/tutorial43/tutorial43.html)
- [Omni-directional Shadows](http://www.cg.tuwien.ac.at/~husky/RTR/OmnidirShadows-whyCaps.pdf)

## 本仓库示例

源码：[main.cpp](../../apps/05_advanced_lighting/04_point_shadows/main.cpp)，目标 `05_advanced_lighting__04_point_shadows`。helper 保留在各文件匿名命名空间，不依赖共享源码；GLSL 为内嵌字符串。必需 uniform 在初始化时检查并缓存，资源由上下文有效期内的 RAII 守卫释放。

```powershell
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug --target 05_advanced_lighting__04_point_shadows
.\build\mingw-gcc-debug\apps\05_advanced_lighting\04_point_shadows\05_advanced_lighting__04_point_shadows.exe
```

依赖安装与其他 preset 见[构建指南](../build.md)。直接启动，第 1 页开始左右对照，窗口标题列出两侧设置。按 **空格** 翻页，最后一页回到首页。WASD 移动，鼠标转向，滚轮调整视野，**R** 恢复初始视角和视野，**Esc** 退出。

| 页 | 左侧 | 右侧 |
| --- | --- | --- |
| 1 | 关闭阴影 | 硬阴影 |
| 2 | 最近径向深度 | 当前片段到光源的距离（同尺度） |
| 3 | 硬阴影 | 64 次网格采样 |
| 4 | 64 次网格采样 | 20 方向采样 |
| 5 | 20 方向固定半径 | 20 方向随视距调整半径 |
| 6 | 逐面六遍 | 分层绘制 |

## 本章整体回顾

六面捕获与径向距离编码共同建立点光源阴影；六遍和分层路径都保留相同的比较单位。

图片和示例资源见[图片记录](../img/05/README.md)与[资源来源](../../assets/chapter05_resources.md)。

技术核校：[英文原文](https://learnopengl.com/Advanced-Lighting/Shadows/Point-Shadows)、[OpenGL 3.3 Core 规范](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)、[GLSL 3.30 规范](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)。

下一节：[法线贴图](05_normal_mapping.md)。
