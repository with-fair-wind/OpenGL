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

同一个缓冲对象可以有不同的用途。当我们绑定一个缓冲到 `GL_ARRAY_BUFFER` 时，可以用它提供顶点属性数据，但我们也可以将它绑定到 `GL_ELEMENT_ARRAY_BUFFER`，用它提供索引数据。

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

到目前为止，我们一直用 `glBufferData` 分配存储并填入数据。将它的 `data` 参数设为 `nullptr` 时，函数只分配存储，内容未初始化。需要先预留空间、之后再一点一点填充时，这会很有用。除了用一次调用填充整个缓冲，也可以用 `glBufferSubData(target, offset, size, data)` 从指定偏移开始更新其中一部分。它不会自动扩大缓冲，必须满足非负范围及 $offset+size\le buffer\_size$。

若偏移为 24、长度为 $N$，更新范围是半开区间 $[24,24+N)$，不是包含末字节的闭区间。参数以字节计数，不能直接把顶点数或 float 元素数当字节偏移。本例先给位置和颜色两块预留足够存储，再写位置。

另一条路径是映射：`glMapBuffer` 返回可在 CPU 访问的指针，访问方式如 `GL_WRITE_ONLY`；`glMapBufferRange` 选择范围和标志。映射不意味着应用拿到了显卡物理内存地址，实现可能使用可见映射或中转存储。

本例给 staging 缓冲预留了一段前缀，颜色块从偏移 `color_offset` 开始。启动时只映射颜色块，按空格切到整体映射。前者得到的指针已经指向颜色块，后者得到的是缓冲起点，写入前还要加上偏移。以下摘自 `07_advanced_data/main.cpp` 的 `run`。

使用映射指针前要先检查它是否为空。写完以后调用 `glUnmapBuffer`，这时原指针就失效了。如果解除映射返回 `GL_FALSE`，缓冲数据存储的内容未定义。本例会报告错误并在复制、绘制之前退出。如果应用希望继续运行，需要先重新建立所需的数据。普通映射尚未解除时，也不能让绘制命令读取该缓冲。[OpenGL 3.3 Core §2.9](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)

```cpp
    constexpr GLintptr color_offset{sizeof(positions)};
    glBindBuffer(GL_COPY_READ_BUFFER, staging);
    // OpenGL: 在颜色前保留一段未使用的空间，以演示从非零偏移开始的范围映射。
    glBufferData(GL_COPY_READ_BUFFER, color_offset + sizeof(colors), nullptr, GL_STATIC_DRAW);
    const auto upload_colors = [&](bool map_range) {
        glBindBuffer(GL_COPY_READ_BUFFER, staging);
        // OpenGL: 可映射指定字节范围或整个存储，使用前均须检查指针。
        void* mapped{map_range ? glMapBufferRange(GL_COPY_READ_BUFFER, color_offset, sizeof(colors),
                                                  GL_MAP_WRITE_BIT)
                               : glMapBuffer(GL_COPY_READ_BUFFER, GL_WRITE_ONLY)};
        if (mapped == nullptr) {
            std::cerr << "Buffer mapping failed\n";
            return false;
        }
        // OpenGL: 范围映射返回范围起点，整体映射返回缓冲起点。
        auto* mapped_bytes{static_cast<std::byte*>(mapped)};
        auto* color_destination{map_range ? mapped_bytes : mapped_bytes + color_offset};
        std::memcpy(color_destination, colors.data(), sizeof(colors));
        // OpenGL: 解除映射后指针失效，GL_FALSE 表示内容已损坏。
        if (glUnmapBuffer(GL_COPY_READ_BUFFER) != GL_TRUE) {
            std::cerr << "Mapped buffer contents became invalid\n";
            return false;
        }
        glBindBuffer(GL_COPY_WRITE_BUFFER, vbo);
        // OpenGL: 在两个已分配缓冲的字节区间之间复制数据。
        glCopyBufferSubData(GL_COPY_READ_BUFFER, GL_COPY_WRITE_BUFFER, color_offset, color_offset,
                            sizeof(colors));
        return true;
    };
```

失败分支打印错误并返回失败。映射适合直接生成或读取文件数据到目标区域，但不保证比一次上传更快；同步、复制量和使用模式都影响收益。

## 分批顶点属性

我们可以将每一种属性的数据打包为一个大的区块。假设用 1、2、3 分别表示位置、法线和纹理坐标。以前我们把四个顶点的数据交错储存为 `123123123123`，现在我们将采用分批（Batched）的方式，储存为 `111122223333`。

> **本仓库示例**　此前采用交错布局：`位置0/颜色0/位置1/颜色1/...`，也就是 AoS 风格；分批布局改为 `全部位置/全部颜色`，对应 SoA 风格。法线和 UV 也可各占一个连续块。着色器仍看到每个顶点的位置和颜色，改变的是字节组织和 VAO 解释。

当从文件中加载顶点数据的时候，你可能会得到一个位置数组、一个法线数组和一个纹理坐标数组。我们需要花点力气才能将这些数组转化为一个大的交错数据数组。使用分批的方式就简单多了，我们可以使用 `glBufferSubData` 将每个数组直接复制到缓冲中对应的区块。配置属性时，分别设置各个区块的起点和区块内的步长。

本例预留 `sizeof(positions)+sizeof(colors)`，位置先用 `glBufferSubData` 写入，颜色稍后从 staging 复制到位置块后。属性 0 的起点为 0、步长 `3*sizeof(float)`；属性 1 的起点为 `sizeof(positions)`，步长同样是三个 float，因为颜色块中的相邻颜色紧挨着。

```cpp
    constexpr std::array<float, 9> positions{-0.75F, -0.6F, 0.0F, 0.75F, -0.6F,
                                             0.0F,   0.0F,  0.7F, 0.0F};
    constexpr std::array<float, 9> colors{1.0F, 0.2F, 0.15F, 0.15F, 0.9F, 0.25F, 0.2F, 0.4F, 1.0F};
    const GLuint vao{create_vertex_array(resources, nullptr, sizeof(positions) + sizeof(colors))};
    const GLuint vbo{resources.buffers.back()};
    // OpenGL: 更新已分配存储中的指定字节范围，不能扩大容量。
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(positions), positions.data());
```

颜色属性配置源码：

```cpp
    // OpenGL: 分块布局 [全部位置][全部颜色]；颜色起点是位置块的字节数。
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float),
                          reinterpret_cast<const void*>(sizeof(positions)));
    glEnableVertexAttribArray(1);
```

上面如果需要查找具体颜色块起点，可在代码中看到 `reinterpret_cast<const void*>(sizeof(positions))`。指针参数在这里表达绑定缓冲中的**字节偏移**，不是要解引用的普通 CPU 地址。若再加入法线和 UV，三块可分别从 `0`、`sizeof(positions)`、`sizeof(positions)+sizeof(normals)` 开始，步长分别为单个属性元素大小。

原教程建议交错布局以改善同一顶点所需数据的局部性，这是常见经验，不是所有 GPU 上的强制最优解。只更新位置、只读取某些属性或资源原本分成数组时，分批布局也可能更方便；布局应服从实际数据流与测量。

## 复制缓冲

当你的缓冲已经填充好数据之后，你可能会想与其它的缓冲共享其中的数据，或者想要将缓冲的内容复制到另一个缓冲当中。`glCopyBufferSubData` 能够让我们很容易地从一个缓冲中复制数据到另一个缓冲中。

`glCopyBufferSubData(readtarget,writetarget,readoffset,writeoffset,size)` 复制已经存在的两个存储范围。前两个参数是绑定目标，不是对象名称；真正源/目标由当前绑定决定。后面三个值均为字节单位。复制不会自动分配目标，也不能把同一缓冲中重叠的区间用于这种复制。

但如果我们想读写的两个缓冲都是顶点数组缓冲该怎么办呢？我们不能同时将两个缓冲绑定到同一个 `GL_ARRAY_BUFFER` 绑定点上。正是出于这个原因，OpenGL 提供了另外两个缓冲目标，叫做 `GL_COPY_READ_BUFFER` 和 `GL_COPY_WRITE_BUFFER`。我们可以分别绑定要复制的两个缓冲，将这两个目标作为 `readtarget` 和 `writetarget` 参数。

> **补充**　这样做也能避免为了复制数据而改变当前 VAO 的 `GL_ELEMENT_ARRAY_BUFFER` 绑定。

本例把 staging 中已经写好的颜色段复制到顶点缓冲的颜色块。这里源、目标的颜色偏移恰好一致，两个偏移参数仍分别指定。

```cpp
        glBindBuffer(GL_COPY_WRITE_BUFFER, vbo);
        // OpenGL: 在两个已分配缓冲的字节区间之间复制数据。
        glCopyBufferSubData(GL_COPY_READ_BUFFER, GL_COPY_WRITE_BUFFER, color_offset, color_offset,
                            sizeof(colors));
```

底本还展示保留读源在 `GL_ARRAY_BUFFER`、只把写目标设为 `GL_COPY_WRITE_BUFFER` 的等价方案。要点是两个目标能分别指向两个缓冲，而不是必须选择一对特殊名字。复制由实现执行，不要求应用先 `glGetBufferSubData` 读回 CPU 再重新上传。

> **常见误解：** `glBufferData` 是分配/替换存储，`glBufferSubData` 是写已有子区，`glCopyBufferSubData` 是存储间复制。三个函数都带 size，却有不同的前置条件，不能混用。

> **进阶（映射与同步）：** **CPU 可以访问一个指针，不代表 GPU 已经不再使用对应数据。** 常规映射可能等待前面的 GPU 工作，范围映射标志也有各自同步契约。本例在首次绘制前初始化颜色，每次切换映射方法时再写入一次。持续流式更新应结合多缓冲、孤立存储或明确同步策略设计；不要随意加入 unsynchronized 标志来掩盖等待。

## 本仓库示例

源码：[`main.cpp`](../../apps/04_advanced_opengl/07_advanced_data/main.cpp)，目标：`04_advanced_opengl__07_advanced_data`。正文标为源码的 C++/GLSL 均直接摘取此文件；标为概念说明的独立片段用于说明规范或未启用的更高版本功能。

```powershell
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug --target 04_advanced_opengl__07_advanced_data
.\build\mingw-gcc-debug\apps\04_advanced_opengl\07_advanced_data\04_advanced_opengl__07_advanced_data.exe
```

依赖准备、多配置生成器与其他工具链见[构建指南](../build.md)。按 Esc 退出。按空格在两种映射方法之间切换，窗口标题显示当前方法。两种方法写入相同的顶点颜色，画面应保持一致。

| 模式 | 可观察内容 |
| --- | --- |
| 0 | 范围映射与复制 |
| 1 | 完整缓冲映射与复制 |

![本仓库模式 0 实测截图](../img/04/07/07_advanced_data.png)

## 本章整体回顾

缓冲对象管理字节，绑定目标决定当前操作。分块布局改变属性偏移而不改变顶点着色器语义；映射、子区更新、复制均要检查范围、同步与对象生命周期。

图片出处见[资源记录](../img/04/README.md)，对应关系与验证边界见[覆盖清单](coverage.md)。

技术核校：[英文原文](https://learnopengl.com/Advanced-OpenGL/Advanced-Data)、[OpenGL 3.3 Core 规范](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)、[GLSL 3.30 规范](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)。

下一节：[高级 GLSL](08_advanced_glsl.md)。
