# 实例化

| 项目 | 信息 |
| --- | --- |
| 原文 | [Instancing](https://learnopengl.com/Advanced-OpenGL/Instancing) |
| 作者 | Joey de Vries |
| 翻译 | Krasjet |
| 校对 | 暂未校对 |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/04%20Advanced%20OpenGL/10%20Instancing/) |
| 本仓库示例 | [`apps/04_advanced_opengl/10_instancing/main.cpp`](../../apps/04_advanced_opengl/10_instancing/main.cpp) |

假设你有一个绘制了很多模型的场景，而大部分的模型包含的是同一组顶点数据，只不过进行的是不同的世界空间变换。想象一个长满草的场景。每根草都是一个包含几个三角形的小模型。你可能需要绘制很多根草，最终每帧要渲染上千甚至上万根草。绘制一根草的几何工作量很小，但如果我们每次都要设置一次变换，再调用一次绘制函数，成千上万次重复提交的开销就可能成为瓶颈。

如果我们需要渲染大量物体，代码看起来会像这样。下面以第 1 页左侧的四边形为例。对每个物体，我们都要告诉着色器该取哪一个偏移，再单独发出绘制命令。

```cpp
                    for (std::size_t index{0U}; index < offsets.size(); ++index) {
                        glUniform1i(direct_index, static_cast<GLint>(index));
                        // OpenGL: 每次普通绘制的实例 ID 都是零，单独传入数组下标。
                        glDrawArrays(GL_TRIANGLES, 0, 6);
                    }
```

即使所有顶点数据都已经保存在显存中，应用和驱动仍要处理这些重复的调用。每个物体只有几个三角形时，提交命令所花的时间可能比绘制它们还长。

如果我们能够将数据一次性发送给 GPU，然后使用一个绘制函数让 OpenGL 利用这些数据绘制多个物体，就会更方便了。这就是**实例化**（Instancing）。

**一次绘制调用可以用同一组顶点数据绘制多个实例。** 每个实例可以通过自己的编号或实例属性取得位置、颜色和变换。

`glDrawArraysInstanced` 和 `glDrawElementsInstanced` 在普通绘制参数后增加实例数。OpenGL 规定属性推进与编号，驱动执行，应用上传实例数据并选择批次。GLFW 只提供窗口与上下文，GLAD 只提供函数入口；减少调用不会让每个实例的顶点和片段工作凭空消失。

```mermaid
flowchart LR
    A[一个网格的位置/索引] --> C[实例化绘制]
    B[每实例偏移或 mat4] --> C
    C --> D[gl_InstanceID / divisor 属性]
    D --> E[顶点变换]
    E --> F[每实例真实几何与片段工作]
```

如果不改变变换，渲染同一个物体一千次对我们并没有什么用处，每个物体都是完全相同的，而且还在同一个位置。我们只能看见一个物体！出于这个原因，GLSL在顶点着色器中嵌入了另一个内建变量，`gl_InstanceID`。

在使用实例化渲染调用时，`gl_InstanceID`会从0开始，在每个实例被渲染时递增1。比如说，我们正在渲染第43个实例，那么顶点着色器中它的`gl_InstanceID`将会是42。因为每个实例都有唯一的ID，我们可以建立一个数组，将ID与位置值对应起来，将每个实例放置在世界的不同位置。

为了体验一下实例化绘制，我们将会在标准化设备坐标系中使用一个渲染调用，绘制100个2D四边形。我们会索引一个包含100个偏移向量的uniform数组，将偏移值加到每个实例化的四边形上。最终的结果是一个排列整齐的四边形网格。

![上游教学图：instancing_quads.png](../img/04/10/instancing_quads.png)

每个四边形由 2 个三角形组成，一共有 6 个顶点。图中每个顶点还带有颜色，插值后得到渐变。本例把颜色改由编号生成，便于观察每个实例的位置。

```cpp
    constexpr std::array<float, 18> quad_vertices{-0.06F, -0.06F, 0.0F, 0.06F,  -0.06F, 0.0F,
                                                  0.06F,  0.06F,  0.0F, -0.06F, -0.06F, 0.0F,
                                                  0.06F,  0.06F,  0.0F, -0.06F, 0.06F,  0.0F};
    const GLuint vao{create_vertex_array(resources, quad_vertices.data(), sizeof(quad_vertices))};
```

片段着色器会从顶点着色器接收颜色向量，并将其设置为它的颜色输出，来实现四边形的颜色。

```glsl
#version 330 core
in vec3 vertex_color;
out vec4 frag_color;
void main()
{
    frag_color = vec4(vertex_color, 1.0);
}
```

到现在都没有什么新内容，但从顶点着色器开始就变得很有趣了。第 1 页右侧将 `direct_index` 设为 -1，用 `gl_InstanceID` 索引 `offsets`，左侧则使用循环传入的下标。

```glsl
#version 330 core
layout (location = 0) in vec3 a_pos;
layout (location = 1) in vec2 a_offset;
uniform vec2 offsets[100];
uniform bool uniform_offsets;
uniform bool scale_instances;
uniform int direct_index;
out vec3 vertex_color;
void main()
{
    int id = direct_index >= 0 ? direct_index : gl_InstanceID;
    vec2 position = a_pos.xy * (scale_instances ? float(id) / 100.0 : 1.0);
    gl_Position = vec4(position + (uniform_offsets ? offsets[id] : a_offset), a_pos.z, 1.0);
    vertex_color = vec3(float(id % 10) / 9.0, float(id / 10) / 9.0, 0.7);
}
```

这里我们定义了一个叫做 `offsets` 的 uniform 数组，它包含 100 个偏移向量。一个实例的 6 个顶点使用同一个下标，在局部位置上加上同一个偏移，整个四边形就移动到了新的位置。

在进入渲染循环之前，先计算每个四边形的中心。你可以用两层循环遍历行和列，或者像本例这样用余数取列号、整数除法取行号。中心坐标从 -0.9 开始，步长为 0.2。

```cpp
    std::array<glm::vec2, 100> offsets{};
    for (std::size_t index{0U}; index < offsets.size(); ++index) {
        offsets[index] = {-0.9F + static_cast<float>(index % 10U) * 0.2F,
                          -0.9F + static_cast<float>(index / 10U) * 0.2F};
    }
```

这里，我们创建100个位移向量，表示10x10网格上的所有位置。除了生成`offsets`数组之外，我们还需要将数据转移到顶点着色器的uniform数组中。逐项上传时，可以将循环下标转为字符串，拼成 `offsets[0]` 到 `offsets[99]`，分别查询位置并设置对应的偏移。这里直接从首元素开始，一次上传 100 个连续的 `vec2`。

```cpp
    const GLint offsets_uniform{uniform_location(program, "offsets[0]")};
```

```cpp
    // OpenGL: 后续 uniform 更新和绘制使用此程序。
    glUseProgram(program);
    // OpenGL: 将连续 vec2 数组上传到 uniform 数组。
    glUniform2fv(offsets_uniform, 100, glm::value_ptr(offsets[0]));
```

现在所有的准备工作都做完了，我们可以开始渲染四边形了。对于实例化渲染，我们使用`glDrawArraysInstanced`或`glDrawElementsInstanced`。因为我们使用的不是索引缓冲，这里调用 `glDrawArraysInstanced`。

```cpp
                const bool direct{page_index == 0U && side == 0};
                const bool from_uniform{page_index == 0U || (page_index == 1U && side == 0)};
                glUniform1i(uniform_offsets, from_uniform ? GL_TRUE : GL_FALSE);
                glUniform1i(scale_instances, page_index == 2U && side == 1 ? GL_TRUE : GL_FALSE);
                if (direct) {
                    for (std::size_t index{0U}; index < offsets.size(); ++index) {
                        glUniform1i(direct_index, static_cast<GLint>(index));
                        // OpenGL: 每次普通绘制的实例 ID 都是零，单独传入数组下标。
                        glDrawArrays(GL_TRIANGLES, 0, 6);
                    }
                } else {
                    glUniform1i(direct_index, -1);
                    // OpenGL: 一次提交 100 个实例，顶点着色器使用 gl_InstanceID。
                    glDrawArraysInstanced(GL_TRIANGLES, 0, 6, static_cast<GLsizei>(offsets.size()));
                }
```

`glDrawArraysInstanced`的参数和`glDrawArrays`完全一样，除了最后多了个参数用来设置需要绘制的实例数量。因为我们想要在10x10网格中显示100个四边形，我们将它设置为100。运行代码之后，你应该能得到熟悉的100个五彩的四边形。

![本仓库第 1 页实测，100 次普通绘制与一次实例化绘制](../img/04/10/10_instancing.png)

## 实例化数组

虽然之前的实现在目前的情况下能够正常工作，但是如果要渲染远超过 100 个实例的时候，我们会遇到一个问题。随着数组不断变大，最终可能会超过顶点着色器可用的 uniform 资源上限。有没有办法把这些偏移量也当作顶点属性传进去呢？

默认情况下，OpenGL 按顶点索引读取顶点属性。而当我们将顶点属性定义为一个除数为 1 的**实例化数组**时，顶点着色器就只需要对每个实例，而不是每个顶点，更新顶点属性的内容了。这允许我们对逐顶点的数据使用普通的顶点属性，而对逐实例的数据使用实例化数组。

为了给你一个实例化数组的例子，我们将使用之前的例子，并把偏移量放进一个实例化数组。我们需要在顶点着色器中再添加一个顶点属性，也就是上面程序中的 `a_offset`。第 2 页右侧将 `uniform_offsets` 设为假，位置偏移直接取自这个属性。

本例 `a_offset` 放在 location 1，单独的 instance buffer 保存 100 个 vec2。先绑定 VAO，再绑定该 VBO，设置格式、步长、偏移并开启属性，最后设置 divisor：

```cpp
    GLuint instance_buffer{0U};
    glGenBuffers(1, &instance_buffer);
    resources.buffers.push_back(instance_buffer);
    glBindBuffer(GL_ARRAY_BUFFER, instance_buffer);
    glBufferData(GL_ARRAY_BUFFER, sizeof(offsets), offsets.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(glm::vec2), nullptr);
    glEnableVertexAttribArray(1);
    // OpenGL: 除数 1 表示每个实例推进一次此属性。
    glVertexAttribDivisor(1, 1);
```

这段代码很有意思的地方在于最后一行，我们调用了`glVertexAttribDivisor`。这个函数告诉了OpenGL该**什么时候**更新顶点属性的内容至新一组数据。它的第一个参数是顶点属性的位置索引，第二个参数是**属性除数**(Attribute Divisor)。divisor 为 0 时按顶点推进，是普通属性的默认状态；为 1 时每实例推进；为 2 时每两个实例推进，同一属性元素被相邻两个实例共享。它属于 VAO 属性状态，只对指定 location 生效，设置一次不代表所有属性或其他 VAO 都已配置。

如果我们现在使用`glDrawArraysInstanced`，再次渲染四边形，会得到以下输出。

![上游教学图：instancing_quads.png](../img/04/10/instancing_quads.png)

这和之前的例子是完全一样的，但这次是使用实例化数组实现的。现在偏移量的数量不再受顶点阶段普通 uniform 容量的限制。

![本仓库第 2 页实测，uniform 数组与实例属性](../img/04/10/offsets.png)

为了更有趣一点，我们也可以使用`gl_InstanceID`，从右上到左下逐渐缩小四边形。第 3 页右侧启用 `scale_instances`，先把顶点的局部位置乘以 `float(id) / 100.0`，再加上偏移。左下角第一个实例缩到零，最后一个达到原尺寸的 99%。

![上游教学图：instancing_quads_arrays.png](../img/04/10/instancing_quads_arrays.png)

![本仓库第 3 页实测，固定大小与按编号缩放](../img/04/10/scale.png)

> **常见误解：** `glVertexAttribDivisor` 不会复制 VBO，也不会自动读取模型矩阵。它只改变一个已配置属性的元素选择频率，数据格式和存储仍由其他 API 配置。

虽然很有趣，但是这些例子并不是实例化的好例子。是的，它们的确让你知道实例化是怎么工作的，但是我们还没接触到它最有用的一点：绘制巨大数量的相似物体。出于这个原因，我们将会在下一部分进入太空探险，见识实例化渲染真正的威力。

## 小行星带

想象这样一个场景，在宇宙中有一颗很大的行星，它位于小行星带的中央。这样的小行星带可能包含成千上万的岩块。实例化渲染正是适用于这样的场景，因为所有的小行星都可以使用一个模型来表示。每个小行星可以再使用不同的变换矩阵来进行少许的变化。

为了展示实例化渲染的作用，我们首先会**不使用**实例化渲染，来渲染小行星环绕行星的场景。

上游的[行星资源](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/data/planet.rar)与[岩石资源](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/data/rock.rar)保留为附加资源。我们沿用[模型加载](../03_model_loading/01_assimp.md)一章的处理方法。本仓库使用自制 `planet.obj` 和 `rock.obj`，通过 Assimp 读取索引网格、递归处理节点并上传法线。行星和岩石的颜色由着色器计算，因此本例无需读取纹理。几何外观较简单，实例化步骤与多 mesh 的 VAO 配置都保留。

两份模型分别加载。和[几何着色器的木箱](09_geometry_shader.md)一样，程序先按图元类型拆分，只给三角形网格创建 VAO，复制顶点前检查法线。即使岩石能正常加载，只有点或线的行星文件也会使初始化失败。下文计算绘制次数时，只计入实际上传的网格。

```cpp
    const GLuint asteroid_program{
        create_program(resources, asteroid_vertex_source, fragment_shader_source)};
    const auto rocks{load_model(resources, "models/asteroid/rock.obj")};
    const auto planet{load_model(resources, "models/asteroid/planet.obj")};
    if (asteroid_program == 0U || rocks.empty() || planet.empty()) {
        return EXIT_FAILURE;
    }
```

为了得到想要的效果，我们将会为每个小行星生成一个变换矩阵，用作它们的模型矩阵。变换矩阵首先将小行星位移到小行星带中的某处，我们还会加一个小的随机偏移值到这个偏移量上，让这个圆环看起来更自然一点。接下来，我们应用一个随机的缩放，并且以一个旋转向量为轴进行一个随机的旋转。最终的变换矩阵不仅能将小行星变换到行星的周围，而且会让它看起来更自然，与其它小行星不同。最终的结果是一个布满小行星的圆环，其中每一个小行星都与众不同。

每块岩石的变换分三步构造：先按圆周角计算 x/z，再加有限随机位移；y 随机范围压小，形成扁平环；最后随机缩放、绕单位轴随机旋转。圆周角和 `glm::rotate` 都用弧度，不能把 0–360 的角度直接传给 `sin/cos`。固定随机种子便于普通绘制与实例化一一对照。

$$
\theta_i=2\pi\frac{i\bmod 1000}{1000},\quad x_i=r\sin\theta_i+\delta_x,\quad
z_i=r\cos\theta_i+\delta_z,\quad y_i=0.25\delta_y.
$$

本例半径 10、位移范围 ±1.6、比例 0.08–0.3。GLM 连乘形成 $T\,S\,R$，作用到列向量时从右向左执行；不要把代码调用顺序等同顶点实际受变换顺序。矩阵数组使用 `std::vector` 管理堆存储，十万个 `mat4` 约占 6.4 MB，不占用同等大小的线程栈。上传长度应按 `matrices.size() * sizeof(glm::mat4)` 计算，不能使用容器对象自身的 `sizeof`。完整生成代码：

```cpp
    constexpr std::size_t amount{1000U};
    constexpr std::size_t dense_amount{100000U};
    // 实例数量可提高到十万；矩阵存储放在堆上，避免耗尽 Windows 线程栈。
    std::vector<glm::mat4> matrices(dense_amount, glm::mat4{1.0F});
    std::mt19937 generator{42U};
    std::uniform_real_distribution<float> displacement{-1.6F, 1.6F};
    std::uniform_real_distribution<float> scale_range{0.08F, 0.3F};
    std::uniform_real_distribution<float> rotation_range{0.0F, 360.0F};
    for (std::size_t index{0U}; index < dense_amount; ++index) {
        // GLM: 每组 1000 块岩石绕行一周，截取前一组时也能看到整圈。
        const float angle{static_cast<float>(index % amount) / static_cast<float>(amount) *
                          glm::radians(360.0F)};
        const glm::vec3 position{std::sin(angle) * 10.0F + displacement(generator),
                                 displacement(generator) * 0.25F,
                                 std::cos(angle) * 10.0F + displacement(generator)};
        glm::mat4 model{glm::translate(glm::mat4{1.0F}, position)};
        model = glm::scale(model, glm::vec3{scale_range(generator)});
        matrices[index] = glm::rotate(model, glm::radians(rotation_range(generator)),
                                      glm::normalize(glm::vec3{0.4F, 0.6F, 0.8F}));
    }
```

这里我们每 1000 个模型矩阵绕行一周，随机偏移继续变化。这样即使只绘制前 1000 块岩石，也能看到完整的圆环。

**先普通绘制。** 第 4 页左侧先画放大后的行星，再对每个岩石更新 model uniform 并调用 `draw_model`。当岩石模型有 $M$ 个 mesh、行星有 $P$ 个 mesh 时，这一侧每帧的调用数为 $P+NM$；上游所述 1001 次只适用于两模型各单 mesh 的情形。

```cpp
                const glm::mat4 planet_model{glm::scale(glm::mat4{1.0F}, glm::vec3{2.5F})};
                glUniform1i(instanced_uniform, GL_FALSE);
                glUniformMatrix4fv(model_uniform, 1, GL_FALSE, glm::value_ptr(planet_model));
                draw_model(planet);
```

```cpp
                    for (std::size_t index{0U}; index < amount; ++index) {
                        glUniformMatrix4fv(model_uniform, 1, GL_FALSE,
                                           glm::value_ptr(matrices[index]));
                        draw_model(rocks);
                    }
```

![上游教学图：instancing_asteroids.png](../img/04/10/instancing_asteroids.png)

这时逐物体更新和提交可能成为瓶颈。不能照搬底本旧机器的“2000 块必卡”作为当前硬件事实；模型复杂度、驱动、同步、可见像素数都会改变结果。比较性能时也要控制垂直同步、构建类型和测量方法，本章只记录功能检查，不虚报 FPS。

现在，我们来尝试使用实例化渲染来渲染相同的场景。我们首先对顶点着色器进行一点修改。用 `use_instances` 选择普通的 `model` 或矩阵属性 `a_instance_model`，法线变换也使用所选矩阵。

```glsl
#version 330 core
layout (location=0) in vec3 a_pos;
layout (location=1) in vec3 a_normal;
layout (location=2) in vec2 a_tex_coord;
layout (location=3) in mat4 a_instance_model;
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform bool use_instances;
out vec3 vertex_color;
void main() {
    mat4 transform = use_instances ? a_instance_model : model;
    vec3 normal = normalize(mat3(transpose(inverse(transform))) * a_normal);
    vertex_color = vec3(0.55,0.48,0.36)*(0.3+0.7*max(dot(normal,normalize(vec3(1,2,3))),0.0));
    gl_Position = projection*view*transform*vec4(a_pos,1);
}
```

**再用实例矩阵。** `mat4` 顶点属性占四个连续 location。普通模型已有位置 0、法线 1、UV 2，因此从 3 开始使用 3、4、5、6。矩阵列主序，每列一个 vec4，步长为 `sizeof(glm::mat4)`，偏移依次为 0、`sizeof(vec4)`、两倍和三倍；每列都必须启用并设置 divisor 1。

对岩石的每一个 mesh VAO 分别执行同一配置，四列共享同一个矩阵 VBO。只配置第一个 mesh 会让其他网格使用错误或常量矩阵。源码包含布局断言：

```cpp
    GLuint matrix_buffer{0U};
    glGenBuffers(1, &matrix_buffer);
    resources.buffers.push_back(matrix_buffer);
    glBindBuffer(GL_ARRAY_BUFFER, matrix_buffer);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(matrices.size() * sizeof(glm::mat4)),
                 matrices.data(), GL_STATIC_DRAW);
    static_assert(sizeof(glm::mat4) == 4U * sizeof(glm::vec4));
    for (const render_mesh& mesh : rocks) {
        glBindVertexArray(mesh.vao);
        for (GLuint column{0U}; column < 4U; ++column) {
            const GLuint location{3U + column};
            glEnableVertexAttribArray(location);
            glVertexAttribPointer(location, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4),
                                  reinterpret_cast<const void*>(static_cast<std::size_t>(column) *
                                                                sizeof(glm::vec4)));
            glVertexAttribDivisor(location, 1);
        }
    }
```

底本通过公开 Mesh 的 VAO 方便演示。本仓库的局部 `render_mesh` 直接保存 VAO 与索引数，GPU 对象由当前文件的资源守卫集中释放，不抽取公共库；矩阵 VBO 必须活到全部实例绘制结束，不能在配置完属性后就按普通 CPU 临时数组的思路释放。

接下来，我们再次使用网格的 VAO，但这次对每个岩石网格只调用一次 `glDrawElementsInstanced`。前四个参数仍是图元类型、索引数、索引类型和索引缓冲中的字节偏移，最后一个参数才是实例数量。

```cpp
                    const GLsizei count{static_cast<GLsizei>(
                        page_index == 4U && side == 1 ? dense_amount : amount)};
                    glUniform1i(instanced_uniform, GL_TRUE);
                    for (const render_mesh& mesh : rocks) {
                        glBindVertexArray(mesh.vao);
                        // OpenGL: 对当前索引网格重复绘制实例，实例属性由 divisor 推进。
                        glDrawElementsInstanced(GL_TRIANGLES, mesh.count, GL_UNSIGNED_INT, nullptr,
                                                count);
                    }
```

这里，我们绘制与之前相同数量的小行星（`amount`），但是使用的是实例渲染。结果应该是非常相似的，但如果你开始增加`amount`变量，你就能看见实例化渲染的效果了。岩石部分从 $NM$ 次调用降到了 $M$ 次。

![本仓库第 4 页实测，相同的 1000 块岩石逐个提交与按网格实例化](../img/04/10/rocks.png)

![上游教学图：instancing_asteroids_quantity.png](../img/04/10/instancing_asteroids_quantity.png)

上面这幅图渲染了10万个小行星，半径为`150.0f`，偏移量等于`25.0f`。你可以在[这里](https://learnopengl.com/code_viewer_gh.php?code=src/4.advanced_opengl/10.3.asteroids_instanced/asteroids_instanced.cpp)找到实例化渲染的代码。本仓库第 5 页沿用第 4 页的半径 10 和位移范围 ±1.6。两侧都按网格实例化，左侧取前 1000 个矩阵，右侧使用全部 100000 个矩阵。两边的绘制调用数都是 $P+M$，右侧每次绘制岩石时处理的实例数是左侧的 100 倍。

![本仓库第 5 页实测，1000 与 100000 个实例](../img/04/10/dense.png)

> **原提示与修订：** 十万实例可能超过一些机器的可接受帧率，应逐步调整到合适负载。实例化减少命令提交，不保证“5700 万顶点也没有性能影响”；顶点、三角形、片段、存储和带宽消耗仍随场景增长。

这也是为什么实例化渲染通常会用于绘制草、植被、粒子，以及上面这样的场景。

> **进阶（批次边界）：** **实例化批次仍受网格、程序和材质状态约束。** 不是场景里所有对象都能合进同一次调用。相同几何且可共享状态的物体适合分批；不同纹理可进一步考虑数组纹理等方案，但要设计明确索引。还应先做可见性剔除，避免仅为减少 draw 次数就把大量完全不可见实例也送去处理。

## 上游源码与附加资源

- [上限](https://www.khronos.org/opengl/wiki/GLSL_Uniform#Implementation_limits)
- [上游源码或资源对照](https://learnopengl.com/code_viewer_gh.php?code=src/4.advanced_opengl/10.1.instancing_quads/instancing_quads.cpp)
- [上游源码或资源对照](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/data/planet.rar)
- [上游源码或资源对照](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/data/rock.rar)
- [上游源码或资源对照](https://learnopengl.com/code_viewer_gh.php?code=src/4.advanced_opengl/10.2.asteroids/asteroids.cpp)
- [上游源码或资源对照](https://learnopengl.com/code_viewer_gh.php?code=src/4.advanced_opengl/10.3.asteroids_instanced/asteroids_instanced.cpp)

## 本仓库示例

源码：[`main.cpp`](../../apps/04_advanced_opengl/10_instancing/main.cpp)，目标：`04_advanced_opengl__10_instancing`。正文标为源码的 C++/GLSL 均直接摘取此文件；标为概念说明的独立片段用于说明规范或未启用的更高版本功能。

初始化时按各 program 查询并缓存必需 uniform，任一位置为 -1 就报告失败并返回非零；渲染循环只使用已经检查的位置。位置属于具体 program，不能跨程序复用；也不能仅等待帧末 OpenGL 错误检查，因为 `glUniform*` 对位置 -1 会静默忽略更新。

```powershell
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug --target 04_advanced_opengl__10_instancing
.\build\mingw-gcc-debug\apps\04_advanced_opengl\10_instancing\04_advanced_opengl__10_instancing.exe
```

依赖准备、多配置生成器与其他工具链见[构建指南](../build.md)。直接启动，按 **空格** 翻页，按 **Esc** 退出。三维场景用 WASD 移动、鼠标转向、滚轮缩放，按 **R** 复位。前三页为固定网格，后两页可移动相机。

| 页 | 左侧 | 右侧 |
| --- | --- | --- |
| 1 | 100 次普通绘制 | 一次实例化绘制 |
| 2 | uniform 偏移数组 | 实例化数组 |
| 3 | 固定大小 | 按实例编号缩放 |
| 4 | 逐个绘制 1000 块岩石 | 实例化 1000 块岩石 |
| 5 | 实例化 1000 块岩石 | 实例化 100000 块岩石 |

## 本章整体回顾

实例化减少重复提交同一网格的命令。uniform 数组适合小示例，实例属性可承载大量变换；mat4 占四个连续属性位置，并且每个 mesh 的 VAO 都要配置 divisor。

图片出处见[资源记录](../img/04/README.md)，对应关系与验证边界见[覆盖清单](coverage.md)。

技术核校：[英文原文](https://learnopengl.com/Advanced-OpenGL/Instancing)、[OpenGL 3.3 Core 规范](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)、[GLSL 3.30 规范](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)。

下一节：[抗锯齿](11_anti_aliasing.md)。
