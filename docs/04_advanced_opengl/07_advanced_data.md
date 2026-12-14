# 高级数据

| 项目 | 信息 |
| --- | --- |
| 原文 | [Advanced-Data](https://learnopengl.com/Advanced-OpenGL/Advanced-Data) |
| 作者 | Joey de Vries |
| 翻译 | Krasjet |
| 校对 | 暂未校对 |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/04%20Advanced%20OpenGL/07%20Advanced%20Data/) |
| 本仓库示例 | [`apps/04_advanced_opengl/07_advanced_data/main.cpp`](../../apps/04_advanced_opengl/07_advanced_data/main.cpp) |

我们在 OpenGL 中大量使用缓冲来储存数据已经有很长时间了。这一节中，我们将讨论一些其它操作缓冲的方法。

OpenGL 中的缓冲是一个管理特定内存块的对象。在我们将它绑定到一个**缓冲目标**(Buffer Target)时，我们才赋予了其意义。当我们绑定一个缓冲到 `GL_ARRAY_BUFFER` 时，就可以用它提供顶点属性数据，但我们也可以很容易地将其绑定到`GL_ELEMENT_ARRAY_BUFFER`。OpenGL 会记录各个绑定点所绑定的对象，根据目标以不同的方式处理缓冲。注意，`GL_ELEMENT_ARRAY_BUFFER` 的绑定属于当前 VAO。

> **补充（绑定目标）**　**缓冲对象管理一段字节存储，绑定目标决定这次怎样使用它。** 例如，写入缓冲时可以绑定到 `GL_ARRAY_BUFFER`，复制时可以把同一对象绑定到 `GL_COPY_READ_BUFFER`。驱动决定存储和同步实现，OpenGL 规定可访问范围；应用负责偏移、布局和生命周期，GLFW 不管理这些数据。

```mermaid
flowchart LR
    A[CPU 数组或映射写入] --> B[已分配缓冲存储]
    B --> C[子区更新]
    B --> D[COPY_READ / COPY_WRITE 复制]
    D --> E[最终顶点缓冲]
    C --> E
    E --> F[VAO 的格式与偏移]
    F --> G[顶点着色器]
```

到目前为止，我们一直是调用`glBufferData`函数来填充缓冲对象所管理的内存，这个函数会分配一块由实现管理的存储，并将数据添加到这块内存中。如果我们将它的`data`参数设置为`nullptr`，那么这个函数将只会分配内存，但不进行填充。这在我们需要**预留**(Reserve)特定大小的内存，之后回到这个缓冲一点一点填充的时候会很有用。

除了使用一次函数调用填充整个缓冲之外，我们也可以使用`glBufferSubData`，填充缓冲的特定区域。这个函数需要一个缓冲目标、一个偏移量、数据的大小和数据本身作为它的参数。这个函数不同的地方在于，我们可以提供一个偏移量，指定从**何处**开始填充这个缓冲。这能够让我们写入或者更新缓冲内存的某一部分。要注意的是，缓冲需要有足够的已分配内存，所以对一个缓冲调用`glBufferSubData`之前必须要先调用`glBufferData`。

若偏移为 24、长度为 $N$，更新范围是半开区间 $[24,24+N)$，不是包含末字节的闭区间。参数以字节计数，不能直接把顶点数或 float 元素数当字节偏移。本例先给位置和颜色两块预留足够存储，再写位置。

下面的代码摘自 `07_advanced_data/main.cpp` 的 `run`。`create_vertex_array` 在创建 VAO 的同时绑定 VBO，并用 `glBufferData` 为它预留空间。第二个参数传入 `nullptr`，第三个参数给出两个区块的总大小。

```cpp
    const GLuint vao{create_vertex_array(resources, nullptr, sizeof(positions) + sizeof(original))};
    const GLuint vbo{resources.buffers.back()};
    // OpenGL: 更新已分配存储中的指定字节范围，不能扩大容量。
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(positions), positions.data());
```

将数据导入缓冲的另外一种方法是，请求缓冲内存的指针，直接将数据复制到缓冲当中。通过调用`glMapBuffer`函数，成功时 OpenGL 会返回当前绑定缓冲的内存指针，供我们操作。

另一条路径是映射：`glMapBuffer` 返回可在 CPU 访问的指针，访问方式如 `GL_WRITE_ONLY`；`glMapBufferRange` 选择范围和标志。映射不意味着应用拿到了显卡物理内存地址，实现可能使用可见映射或中转存储。

本例给 staging 缓冲预留了一段前缀，颜色块从偏移 `color_offset` 开始。启动时只映射颜色块，按空格切到整体映射。前者得到的指针已经指向颜色块，后者得到的是缓冲起点，写入前还要加上偏移。以下摘自 `07_advanced_data/main.cpp` 的 `run`。

```cpp
    GLuint staging{0U};
    glGenBuffers(1, &staging);
    resources.buffers.push_back(staging);
    constexpr GLintptr color_offset{sizeof(positions)};
    glBindBuffer(GL_COPY_READ_BUFFER, staging);
    // OpenGL: 在颜色前保留一段未使用的空间，以演示从非零偏移开始的范围映射。
    glBufferData(GL_COPY_READ_BUFFER, color_offset + sizeof(original), nullptr, GL_STATIC_DRAW);
```

```cpp
        // OpenGL: 同一份暂存数据既可绑定到专用复制源，也可沿用数组缓冲目标。
        const GLenum source{static_cast<GLenum>(map_range ? GL_COPY_READ_BUFFER : GL_ARRAY_BUFFER)};
        glBindBuffer(source, staging);
        // OpenGL: 可映射指定字节范围或整个存储，使用前均须检查指针。
        void* mapped{map_range
                         ? glMapBufferRange(source, color_offset, sizeof(colors), GL_MAP_WRITE_BIT)
                         : glMapBuffer(source, GL_WRITE_ONLY)};
        if (mapped == nullptr) {
            std::cerr << "Buffer mapping failed\n";
            return false;
        }
        // OpenGL: 范围映射返回范围起点，整体映射返回缓冲起点。
        auto* mapped_bytes{static_cast<std::byte*>(mapped)};
        auto* color_destination{map_range ? mapped_bytes : mapped_bytes + color_offset};
        std::memcpy(color_destination, colors.data(), sizeof(colors));
        // OpenGL: 解除映射后指针失效，GL_FALSE 表示内容已损坏。
        if (glUnmapBuffer(source) != GL_TRUE) {
            std::cerr << "Mapped buffer contents became invalid\n";
            return false;
        }
```

上面第二段在 `upload_colors` 内部，`map_range` 在第 1 页为真，在第 2 页为假。以这里的 4 字节 `float` 为例，三个顶点的位置共占 36 字节。两条路径写入的都是暂存缓冲的 $[36,72)$，如果给范围映射的结果再加一次 36，就会越过已映射的末尾。

使用映射指针前要先检查它是否为空。写完以后调用 `glUnmapBuffer`，这时原指针就失效了。如果解除映射返回 `GL_FALSE`，缓冲数据存储的内容未定义。本例会报告错误并在复制、绘制之前退出。如果应用希望继续运行，需要先重新建立所需的数据。普通映射尚未解除时，也不能让绘制命令读取该缓冲。[OpenGL 3.3 Core §2.9](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)

如果要直接将数据写到缓冲，而不事先将它存储到临时内存中，`glMapBuffer` 这个函数会很有用。比如说，你可以从文件中读取数据，直接写入映射的缓冲内存中。不过，映射不保证比一次上传更快，同步、复制量和使用方式都会影响收益。

## 分批顶点属性

通过使用`glVertexAttribPointer`，我们能够指定顶点数组缓冲内容的属性布局。在顶点数组缓冲中，我们对属性进行了**交错**(Interleave)处理，也就是说，我们将每一个顶点的位置、法线和/或纹理坐标紧密放置在一起。既然我们现在已经对缓冲有了更多的了解，我们可以采取另一种方式。

我们可以做的是，将每一种属性类型的向量数据打包(Batch)为一个大的区块，而不是对它们进行交错储存。与交错布局 `123123123123` 不同，我们将采用分批(Batched)的方式 `111122223333`。

> **本仓库示例**　左侧采用交错布局：`位置0/颜色0/位置1/颜色1/...`，也就是 AoS 风格；分批布局改为 `全部位置/全部颜色`，对应 SoA 风格。法线和 UV 也可各占一个连续块。着色器仍看到每个顶点的位置和颜色，改变的是字节组织和 VAO 解释。

当从文件中加载顶点数据的时候，你通常获取到的是一个位置数组、一个法线数组和/或一个纹理坐标数组。我们需要花点力气才能将这些数组转化为一个大的交错数据数组。使用分批的方式会是更简单的解决方案，我们可以很容易使用`glBufferSubData`函数实现。

比如说，我们先给位置、法线、纹理坐标三个数组预留足够大的空间。第一次从偏移 0 写入全部位置，第二次从位置块的末尾写入法线，第三次从法线块的末尾写入纹理坐标。三次调用 `glBufferSubData`，每次的长度都取相应数组的字节数。

这样子我们就能直接将属性数组作为一个整体传递给缓冲，而不需要事先处理它们了。我们仍可以将它们合并为一个大的数组，再使用`glBufferData`来填充缓冲，但对于这种工作，使用`glBufferSubData`会更合适一点。

我们还需要更新顶点属性指针来反映这些改变。先看看左侧交错布局的两个属性指针。

```cpp
    std::array<float, 18> interleaved{};
    const GLuint reference_vao{create_vertex_array(resources, nullptr, sizeof(interleaved))};
    const GLuint reference_vbo{resources.buffers.back()};
    // OpenGL: 每个顶点连续存放三个位置分量和三个颜色分量。
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), nullptr);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float),
                          reinterpret_cast<const void*>(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
```

上传时我们将三个顶点的位置和颜色依次交错排列。

```cpp
        const auto& colors{alternate_colors ? alternate : original};
        for (std::size_t i{0U}; i < 3U; ++i) {
            std::copy_n(positions.data() + 3U * i, 3U, interleaved.data() + 6U * i);
            std::copy_n(colors.data() + 3U * i, 3U, interleaved.data() + 6U * i + 3U);
        }
        glBindBuffer(GL_ARRAY_BUFFER, reference_vbo);
        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(interleaved), interleaved.data());
```

再看右侧。本例预留 `sizeof(positions)+sizeof(original)`，位置先用 `glBufferSubData` 写入，颜色稍后从 staging 复制到位置块后。属性 0 的起点为 0、步长 `3*sizeof(float)`；属性 1 的起点为 `sizeof(positions)`，步长同样是三个 float，因为颜色块中的相邻颜色紧挨着。

```cpp
    // OpenGL: 分块布局 [全部位置][全部颜色]；颜色起点是位置块的字节数。
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float),
                          reinterpret_cast<const void*>(sizeof(positions)));
    glEnableVertexAttribArray(1);
```

上面如果需要查找具体颜色块起点，可在代码中看到 `reinterpret_cast<const void*>(sizeof(positions))`。指针参数在这里表达绑定缓冲中的**字节偏移**，不是要解引用的普通 CPU 地址。若再加入法线和 UV，三块可分别从 `0`、`sizeof(positions)`、`sizeof(positions)+sizeof(normals)` 开始，步长分别为单个属性元素大小。

注意，在这种紧密分块的布局中，`stride` 参数等于单个属性向量的大小，因为下一个顶点的同一属性能在 3 个（或 2 个）分量之后找到。

这给了我们设置顶点属性的另一种方法。使用哪种方法都是可行的，它只是设置顶点属性的一种更整洁的方式。

原教程建议交错布局以改善同一顶点所需数据的局部性，这是常见经验，不是所有 GPU 上的强制最优解。只更新位置、只读取某些属性或资源原本分成数组时，分批布局也可能更方便；布局应服从实际数据流与测量。

![本仓库第 1 页实测，交错与分块布局读出相同的位置和颜色](../img/04/07/07_advanced_data.png)

## 复制缓冲

当你的缓冲已经填充好数据之后，你可能会想与其它的缓冲共享其中的数据，或者想要将缓冲的内容复制到另一个缓冲当中。`glCopyBufferSubData` 能够让我们很容易地从一个缓冲中复制数据到另一个缓冲中。

`glCopyBufferSubData(readtarget,writetarget,readoffset,writeoffset,size)` 复制已经存在的两个存储范围。前两个参数是绑定目标，不是对象名称；真正源/目标由当前绑定决定。后面三个值均为字节单位。复制不会自动分配目标，也不能把同一缓冲中重叠的区间用于这种复制。

比如说，可以从绑定在 `GL_ARRAY_BUFFER` 上的缓冲读取，复制到绑定在 `GL_ELEMENT_ARRAY_BUFFER` 上的另一个缓冲。实际复制的是字节，顶点坐标不会自动转换为索引。

但如果我们想读写的两个缓冲都是顶点数组缓冲该怎么办呢？我们不能同时将两个缓冲绑定到同一个 `GL_ARRAY_BUFFER` 绑定点上。正是出于这个原因，OpenGL 提供了另外两个缓冲目标，叫做 `GL_COPY_READ_BUFFER` 和 `GL_COPY_WRITE_BUFFER`。我们可以分别绑定要复制的两个缓冲，将这两个目标作为 `readtarget` 和 `writetarget` 参数。

> **补充**　这样做也能避免为了复制数据而改变当前 VAO 的 `GL_ELEMENT_ARRAY_BUFFER` 绑定。

接下来，`glCopyBufferSubData` 会从 `readtarget` 所绑定缓冲的 `readoffset` 处读取 `size` 字节，将它们写入 `writetarget` 所绑定缓冲的 `writeoffset` 处。第 1 页将暂存缓冲绑定到 `GL_COPY_READ_BUFFER`，下面是 `upload_colors` 解除映射之后的复制步骤。

本例把 staging 中已经写好的颜色段复制到顶点缓冲的颜色块。这里源、目标的颜色偏移恰好一致，两个偏移参数仍分别指定。

```cpp
        glBindBuffer(GL_COPY_WRITE_BUFFER, vbo);
        // OpenGL: 在两个已分配缓冲的字节区间之间复制数据。
        glCopyBufferSubData(source, GL_COPY_WRITE_BUFFER, color_offset, color_offset,
                            sizeof(colors));
```

我们也可以只将写入的缓冲绑定到新的缓冲目标之一。第 2 页的 `source` 取 `GL_ARRAY_BUFFER`，上面这一行复制调用不用改。复制由实现执行，不要求应用先读回 CPU 再重新上传。重新绑定 `GL_ARRAY_BUFFER` 也不会改变两个 VAO 已经记录好的属性来源。

> **本仓库示例**　按空格，窗口标题从范围映射变成整体映射，两个三角形应该保持不变。按 C 换色，先看上方顶点是否都变黄，再翻回第 1 页。两边仍要保持相同的颜色。这样既能验证位置和颜色的步长，也能看出右侧有没有复制新的颜色数据。

![本仓库第 2 页实测，按 C 更新两边的颜色](../img/04/07/data_colors.png)

> **常见误解：** `glBufferData` 是分配/替换存储，`glBufferSubData` 是写已有子区，`glCopyBufferSubData` 是存储间复制。三个函数都带 size，却有不同的前置条件，不能混用。

> **进阶（映射与同步）：** **CPU 可以访问一个指针，不代表 GPU 已经不再使用对应数据。** 常规映射可能等待前面的 GPU 工作，范围映射标志也有各自同步契约。本例在首次绘制前初始化颜色，切换映射方法或按 C 换色时重新写入。持续流式更新应结合多缓冲、孤立存储或明确同步策略设计；不要随意加入 unsynchronized 标志来掩盖等待。

有了这些关于如何操作缓冲的额外知识，我们已经能够以更有意思的方式使用它们了。当你越深入OpenGL时，这些新的缓冲方法将会变得更加有用。在[下一节](08_advanced_glsl.md)中，在我们讨论**Uniform缓冲对象**(Uniform Buffer Object)时，我们将会充分利用`glBufferSubData`。

## 本仓库示例

源码：[`main.cpp`](../../apps/04_advanced_opengl/07_advanced_data/main.cpp)，目标：`04_advanced_opengl__07_advanced_data`。正文标为源码的 C++/GLSL 均直接摘取此文件；标为概念说明的独立片段用于说明规范或未启用的更高版本功能。

```powershell
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug --target 04_advanced_opengl__07_advanced_data
.\build\mingw-gcc-debug\apps\04_advanced_opengl\07_advanced_data\04_advanced_opengl__07_advanced_data.exe
```

依赖准备、多配置生成器与其他工具链见[构建指南](../build.md)。直接启动，按 **空格** 翻页，按 **Esc** 退出。按 **C** 在两套颜色之间切换。窗口标题标明当前映射范围和复制源。

| 页 | 左侧 | 右侧 |
| --- | --- | --- |
| 1 | 交错布局，直接更新 | 分块布局，范围映射，复制源 `GL_COPY_READ_BUFFER` |
| 2 | 交错布局，直接更新 | 分块布局，整体映射，复制源 `GL_ARRAY_BUFFER` |

## 本章整体回顾

缓冲对象管理字节，绑定目标决定当前操作。分块布局改变属性偏移而不改变顶点着色器语义；映射、子区更新、复制均要检查范围、同步与对象生命周期。

图片出处见[资源记录](../img/04/README.md)，对应关系与验证边界见[覆盖清单](coverage.md)。

技术核校：[英文原文](https://learnopengl.com/Advanced-OpenGL/Advanced-Data)、[OpenGL 3.3 Core 规范](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)、[GLSL 3.30 规范](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)。

下一节：[高级 GLSL](08_advanced_glsl.md)。
