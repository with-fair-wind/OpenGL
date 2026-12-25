# 调试

| 项目 | 信息 |
| --- | --- |
| 原文 | [Debugging](https://learnopengl.com/In-Practice/Debugging) |
| 作者 | Joey de Vries |
| 翻译 | Krasjet |
| 校对 | [AoZhang](https://github.com/SuperAoao) |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/06%20In%20Practice/01%20Debugging/) |
| 本仓库示例 | [`07_in_practice__01_debugging`](../../apps/07_in_practice/01_debugging/main.cpp) |

图形编程可以带来很多的乐趣，然而如果什么东西渲染错误，或者甚至根本就没有渲染，它同样可以给你带来大量的沮丧感！由于我们大部分时间都在与像素打交道，当出现错误的时候寻找错误的源头可能会非常困难。调试(Debug)这样的**视觉**错误与往常熟悉的CPU调试不同。在 OpenGL 3.3 的 GLSL 代码中，我们没有一个可以像 CPU 程序那样直接输出文本的控制台。要设置着色器断点或检查 GPU 的运行状态，往往需要借助专门的工具。

在这篇教程中，我们来见识几个调试OpenGL程序的技巧。OpenGL中的调试并不是很难，掌握这些技巧对之后的学习会有非常大的帮助。

**一句话核心：** **先看 OpenGL 是否接受了这条指令，再看着色器算出了什么，最后看结果写到了哪里。** GLFW 负责创建上下文和处理窗口事件。OpenGL 规范规定哪些调用会产生错误，驱动实现这些检查，应用负责在合适的地方读取信息。

```mermaid
flowchart TD
    A[画面不对] --> B{API 调用有没有报错}
    B -->|有| C[缩小 glGetError 检查区间或在同步回调中设置断点]
    B -->|没有| D[查看编译与链接日志]
    D --> E[把着色器中间量输出为颜色]
    E --> F[检查离屏附件与最终画面]
    F --> G[捕获一帧并逐次检查绘制状态]
```

下文的 C++ 和 GLSL 摘录均来自 [`07_in_practice__01_debugging` 的 main.cpp](../../apps/07_in_practice/01_debugging/main.cpp)。按空格翻页。第 1 页先观察正常光照，再按 **D** 重放错误。**D、F、M、C** 在三页都可以使用，诊断信息写到启动程序的终端。

## glGetError()

当你不正确使用OpenGL的时候（比如说没有绑定数组缓冲就对这个目标调用 `glBufferData`），它会检测到这类规范规定的错误，并在幕后设置错误标记。我们可以使用一个叫做`glGetError`的函数查询这些错误标记，它会检测错误标记集，并且在OpenGL确实出错的时候返回一个错误值。

它的函数原型是 `GLenum glGetError(void)`。这个函数不需要参数。请先确保调用线程上有当前上下文。

当`glGetError`被调用时，它要么会返回错误标记之一，要么返回无错误。`glGetError`会返回的错误值如下：

| 标记 | 代码 | 描述 |
| :--- | ---: | :--- |
| `GL_NO_ERROR` | 0 | 没有待取的错误标记 |
| `GL_INVALID_ENUM` | 1280 | 枚举参数不合法 |
| `GL_INVALID_VALUE` | 1281 | 值参数不合法 |
| `GL_INVALID_OPERATION` | 1282 | 当前状态下不允许执行这条指令，或参数组合不合法 |
| `GL_STACK_OVERFLOW` | 1283 | 压栈操作造成栈上溢（Overflow） |
| `GL_STACK_UNDERFLOW` | 1284 | 栈已在最低点，仍执行弹栈操作（译注：即栈下溢，Underflow） |
| `GL_OUT_OF_MEMORY` | 1285 | 没有足够的内存执行指令 |
| `GL_INVALID_FRAMEBUFFER_OPERATION` | 1286 | 对不完整的帧缓冲执行要求完整性的读写操作 |

表中保留了两种栈错误，便于阅读旧代码。OpenGL 3.3 Core 已经没有旧的矩阵栈操作。对照 [3.3 Core 规范 §2.5 和表 2.3](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)，这两项不在该版本的核心错误表中。支持 [KHR_debug](https://registry.khronos.org/OpenGL/extensions/KHR/KHR_debug.txt) 时，调试组的压栈和弹栈也能产生这两种错误。

在OpenGL的函数文档中你可以找到函数在错误时生成的错误代码。比如说，如果你看一下[glBindTexture](https://registry.khronos.org/OpenGL-Refpages/gl4/html/glBindTexture.xhtml)函数的文档，在 *Errors* 部分中你可以看到它可能生成的错误代码。

当一个错误标记被返回的时候，这次调用不会报告其它的错误标记。对于只保存一个错误标记的实现，在你读取它之前，后续的错误可能不会被记录。这也就是说如果你在每一帧之后调用 `glGetError` 一次，它返回一个错误，但你不能确定这就是唯一的错误，并且错误的来源可能在这一帧的任意地方。

> **重要：** 注意当 OpenGL 分布式运行的时候，如在一些 X11 系统上，可能存在多个错误标记。每次调用 `glGetError` 只会返回并清除其中一个，顺序也不保证。由于这一点，我们通常会建议在一个循环中调用 `glGetError`，直到返回 `GL_NO_ERROR`。不要把这些标记当成一份按时间排好的错误记录。

先在第 1 页按 **M** 切到 `glGetError Only`，再按 **D**。如果只有轮询路径，直接按 **D** 即可。`diagnose` 在开始前检查没有遗留的错误，`expect` 打印实际返回值，并和第二个参数比较。

```cpp
void expect(GLenum actual, GLenum expected) {
    std::cout << "[poll] " << actual << " " << error_name(actual) << '\n';
    if (actual != expected) {
        throw std::runtime_error{"Unexpected OpenGL error code"};
    }
}
```

```cpp
    std::array<GLuint, 1> textures{};
    // OpenGL: 先验证合法绑定，再分别传入错误的目标和负数量。
    glBindTexture(GL_TEXTURE_2D, texture);
    expect(glGetError(), GL_NO_ERROR);
    glTexImage2D(GL_TEXTURE_3D, 0, GL_RGB, 512, 512, 0, GL_RGB, GL_UNSIGNED_BYTE, nullptr);
    expect(glGetError(), GL_INVALID_ENUM);
    // OpenGL: 负数量会产生 GL_INVALID_VALUE，不会向数组写入新名称。
    glGenTextures(-5, textures.data());
    expect(glGetError(), GL_INVALID_VALUE);
    expect(glGetError(), GL_NO_ERROR);
```

第一条绑定合法，得到 0。`glTexImage2D` 不能以 `GL_TEXTURE_3D` 为目标，得到 1280。接下来让 `glGenTextures` 生成负数个纹理，得到 1281。这个标记已经取走了，所以最后再查一次得到 0。试想如果把这几次查询都挪到最后，你还能把数值和刚才的调用一一对应起来吗？

`glGetError`非常棒的一点就是它能够非常简单地定位错误可能的来源，并且检查OpenGL的用法。比如说你获得了一个黑屏的结果但是不知道什么造成了它：是不是帧缓冲设置错误？是不是我忘记绑定纹理了？通过在整个代码库中调用`glGetError`，你可以快速捕获OpenGL错误开始出现的第一个地方。

`glGetError` 只会返回错误码。如果直接打印这个数字，又没有记住它的含义，会非常难以理解。通常我们会写一个助手函数来简便地打印出错误字符串以及错误检测函数调用的位置。

```cpp
const char* error_name(GLenum code) {
    switch (code) {
        case GL_NO_ERROR:
            return "GL_NO_ERROR";
        case GL_INVALID_ENUM:
            return "GL_INVALID_ENUM";
        case GL_INVALID_VALUE:
            return "GL_INVALID_VALUE";
        case GL_INVALID_OPERATION:
            return "GL_INVALID_OPERATION";
        case GL_STACK_OVERFLOW:
            return "GL_STACK_OVERFLOW";
        case GL_STACK_UNDERFLOW:
            return "GL_STACK_UNDERFLOW";
        case GL_OUT_OF_MEMORY:
            return "GL_OUT_OF_MEMORY";
        case GL_INVALID_FRAMEBUFFER_OPERATION:
            return "GL_INVALID_FRAMEBUFFER_OPERATION";
        default:
            return "unknown";
    }
}

/** @return 本次检查取出的第一个错误，若全部正常则返回 GL_NO_ERROR。 */
GLenum check_errors(const char* file, int line) {
    GLenum first{GL_NO_ERROR};
    // OpenGL: 每次查询只取一个标记，读到 GL_NO_ERROR 才停止。
    for (GLenum code{glGetError()}; code != GL_NO_ERROR; code = glGetError()) {
        if (first == GL_NO_ERROR) {
            first = code;
        }
        std::cout << error_name(code) << " (" << code << ") | " << file << ':' << line << '\n';
    }
    return first;
}
#define CHECK_ERRORS() check_errors(__FILE__, __LINE__)
```

如果你还不知道 `__FILE__` 和 `__LINE__` 这两个预定义宏是什么，它们会在预处理时被替换成相应的文件名与行号。如果我们在代码中大量调用 `glGetError`，这就能让我们更加准确地知道哪个检查点读到了错误（译注：记得把检查点放得近一些，两次调用的间隔太大，需要检查的地方就太多了）。

```cpp
    // OpenGL: GL_VERTEX_ARRAY 不是缓冲目标，合法的顶点缓冲目标是 GL_ARRAY_BUFFER。
    glBindBuffer(GL_VERTEX_ARRAY, vbo);
    expect(CHECK_ERRORS(), GL_INVALID_ENUM);
```

这会给我们以下这样的输出。注意这里错把 `GL_VERTEX_ARRAY` 当成了缓冲目标。绑定顶点缓冲应该用 `GL_ARRAY_BUFFER`。行号指向检查点，先往上看紧邻的那条调用。

![错误名称、检查点所在文件与行号](../img/07/01/debugging_glgeterror.png)

`glGetError`并不能帮助你很多，因为它返回的信息非常简单，但不可否认它经常能帮助你检查笔误或者快速定位错误来源。总而言之，是一个非常简单但有效的工具。

> **进阶（谁取走了错误）：** **错误标记一经读取就会被清除。** 本仓库的 GLAD Debug 构建会在调用后做检查。如果它先读到了错误，示例再查就可能只得到 0。这里在加载入口后用 `glad_set_post_callback` 安装空的后置回调，把读取的机会留给示例。这只改变加载器的检查方式，不影响驱动发来的调试消息。

## 调试输出

虽然没有`glGetError`普遍，但一个叫做**调试输出**(Debug Output)的OpenGL扩展是一个非常有用的工具，它从 OpenGL 4.3 起成为核心功能。通过使用调试输出扩展，OpenGL自身会直接发送一个比起`glGetError`更为完善的错误或警告信息给用户。它不仅提供了更多的信息，也能够帮助你使用调试器(Debugger)捕捉错误源头。

> **重要：** 调试输出自 OpenGL 4.3 起成为核心功能。如果上下文低于这一版本，可以查询 `GL_KHR_debug`、`GL_ARB_debug_output` 或 `GL_AMD_debug_output`。这些扩展的接口并不完全相同，不能仅凭操作系统或显卡品牌判断。本例使用前两种接口，只有 AMD 的旧接口或缺少所需入口时，仍可用 `glGetError`。

要想开始使用调试输出，我们先在初始化时请求一个调试上下文。这个过程根据你的窗口系统会有所不同，这里我们只会讨论在GLFW中配置，但你可以在教程最后的附加资源处找到其它系统的相关资料。

### GLFW中的调试输出

在GLFW中请求一个调试上下文非常简单，我们只需要传递一个窗口提示给GLFW，告诉它我们需要一个调试上下文即可。我们需要在调用`glfwCreateWindow`之前完成这一请求。

```cpp
GLFWwindow* create_window() {
    // GLFW: 版本和配置文件约束在两次创建中保持不变。
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_CONTEXT_DEBUG, GLFW_TRUE);
    // GLFW: 提示作用于下一次窗口创建，实际属性在创建后查询。
    GLFWwindow* window{glfwCreateWindow(window_width, window_height, "Debug", nullptr, nullptr)};
    if (!window) {
        std::cerr << "Retrying OpenGL 3.3 Core without debug hint\n";
        glfwWindowHint(GLFW_CONTEXT_DEBUG, GLFW_FALSE);
        window = glfwCreateWindow(window_width, window_height, "Debug", nullptr, nullptr);
    }
    return window;
}
```

一旦窗口创建完成，我们还要让它的上下文在当前线程上成为当前上下文，并用 GLAD 加载入口。[GLFW 3.4](https://www.glfw.org/docs/3.4/window_guide.html#GLFW_CONTEXT_DEBUG_hint) 把这个提示叫作 `GLFW_CONTEXT_DEBUG`，仍保留旧名 `GLFW_OPENGL_DEBUG_CONTEXT`。第一次创建失败时，本例取消调试请求再试一次，仍然要求 3.3 Core。

> **重要：** 在调试上下文中使用 OpenGL 可能带来额外开销。做性能测试或发布应用之前，通常应该取消调试请求。这个示例的 Release 版本也保留了请求，方便比较两种构建下的错误处理。

要检查我们是否成功地初始化了调试上下文，我们可以对OpenGL进行查询：

```cpp
    GLint flags{};
    // OpenGL: 先查上下文标志，仅在核心 4.3 或 KHR 路径解释调试位。
    glGetIntegerv(GL_CONTEXT_FLAGS, &flags);
    // GLFW: 3.3 不保证有 KHR 的调试位；同时打印 GLFW 的实际上下文属性。
    const bool debug_context{glfwGetWindowAttrib(window, GLFW_CONTEXT_DEBUG) == GLFW_TRUE};
    // OpenGL: 记录当前驱动报告的实际版本，便于复验。
    std::cout << "OpenGL " << glGetString(GL_VERSION) << " | GLFW debug=" << debug_context;
    if (core_or_khr) {
        std::cout << " | GL debug bit=" << ((flags & debug::context_bit) != 0);
    }
    std::cout << '\n';
```

调试上下文、调试输出功能和函数地址是三件事。前者由创建结果决定。OpenGL 4.3 或 KHR 路径可以查看 `GL_CONTEXT_FLAGS` 中的 `GL_CONTEXT_FLAG_DEBUG_BIT`。非调试上下文即使提供了入口，也不能指望收到同样多的消息。示例中 `core_or_khr` 来自下面的能力检查。

```cpp
/** @brief 总开关属于上下文，同时提供两套入口时也会影响 ARB 回调。 */
bool has_core_or_khr() {
    GLint major{};
    GLint minor{};
    // OpenGL: 取创建所得的版本，不能从请求版本推断支持哪些入口。
    glGetIntegerv(GL_MAJOR_VERSION, &major);
    glGetIntegerv(GL_MINOR_VERSION, &minor);
    // GLFW: 函数地址非空不保证支持对应扩展。
    return major > 4 || (major == 4 && minor >= 3) || glfwExtensionSupported("GL_KHR_debug");
}
```

本仓库的 GLAD 只生成了 3.3 的入口。为了不改变其它示例，下面在已有当前上下文时，按 [GLFW 的扩展加载方法](https://www.glfw.org/docs/3.4/context_guide.html#context_glext) 取得所需的三个入口。桌面版 KHR 和核心接口使用无后缀的名称，ARB 使用带 `ARB` 后缀的名称。只拿到非空地址还不够。下面将入口保存到 `channel` 里，任一入口缺失就跳过这条路径。

```cpp
/** @brief 按实际能力选择扩展入口。
 * @pre 调用线程已有当前上下文，并已加载 OpenGL 3.3。
 */
channel load(bool arb, bool core_or_khr) {
    if (arb ? !glfwExtensionSupported("GL_ARB_debug_output") : !core_or_khr) {
        return {};
    }
    // GLFW: 桌面 KHR 使用无后缀入口，ARB 使用带 ARB 后缀的入口。
    channel result{arb ? "ARB" : "core/KHR",
                   reinterpret_cast<callback_fn>(glfwGetProcAddress(
                       arb ? "glDebugMessageCallbackARB" : "glDebugMessageCallback")),
                   reinterpret_cast<control_fn>(glfwGetProcAddress(arb ? "glDebugMessageControlARB"
                                                                       : "glDebugMessageControl")),
                   reinterpret_cast<insert_fn>(glfwGetProcAddress(arb ? "glDebugMessageInsertARB"
                                                                      : "glDebugMessageInsert")),
                   core_or_khr};
    if (!result.callback || !result.control || !result.insert) {
        return {};
    }
    return result;
}
```

调试输出工作的方式是这样的，我们首先将一个记录消息的回调函数（类似于GLFW输入的回调）传递给OpenGL。在这个回调函数中我们可以处理OpenGL提供的数据，在这里我们将输出一些有用的信息到控制台中。下面是回调函数的类型和三个入口的类型。它们和前面的 `channel` 都在 `debug` 命名空间内。

```cpp
using listener = void(APIENTRY*)(GLenum, GLenum, GLuint, GLenum, GLsizei, const GLchar*,
                                 const void*);
using callback_fn = void(APIENTRY*)(listener, const void*);
using control_fn = void(APIENTRY*)(GLenum, GLenum, GLenum, GLsizei, const GLuint*, GLboolean);
using insert_fn = void(APIENTRY*)(GLenum, GLenum, GLuint, GLenum, GLsizei, const GLchar*);
```

```cpp
/** @brief 只有三个入口齐全才能演示过滤、回调和插入消息。 */
struct channel {
    const char* name{"glGetError"};
    callback_fn callback{};
    control_fn control{};
    insert_fn insert{};
    bool has_output_switch{};
};
```

有了这一大堆的数据，我们可以创建一个非常有用的错误打印工具。这里先列出本例使用的扩展常量，接着把回调提供的来源、类型和严重程度翻译成可读的文字。

```cpp
constexpr GLenum output{0x92E0U};  // 仅核心 4.3 和 KHR 路径有此开关。
constexpr GLenum synchronous{0x8242U};
constexpr GLenum api{0x8246U};
constexpr GLenum application{0x824AU};
constexpr GLenum error{0x824CU};
constexpr GLenum high{0x9146U};
constexpr GLenum medium{0x9147U};
constexpr GLint context_bit{0x00000002};
```

```cpp
/** @brief 将来源、类型和严重程度解码。保留数值，便于辨认更新的驱动消息。 */
const char* label(GLenum value) {
    switch (value) {
        case api:
            return "API";
        case 0x8247U:
            return "window system";
        case 0x8248U:
            return "shader compiler";
        case 0x8249U:
            return "third party";
        case application:
            return "application";
        case 0x824BU:
            return "other source";
        case error:
            return "error";
        case 0x824DU:
            return "deprecated behavior";
        case 0x824EU:
            return "undefined behavior";
        case 0x824FU:
            return "portability";
        case 0x8250U:
            return "performance";
        case 0x8251U:
            return "other type";
        case 0x8268U:
            return "marker";
        case 0x8269U:
            return "push group";
        case 0x826AU:
            return "pop group";
        case high:
            return "high";
        case medium:
            return "medium";
        case 0x9148U:
            return "low";
        case 0x826BU:
            return "notification";
        default:
            return "unknown";
    }
}

/** @brief 在这里下断点，沿同步回调的调用栈返回引发消息的那条指令。 */
void APIENTRY on_message(GLenum source, GLenum type, GLuint id, GLenum severity, GLsizei length,
                         const GLchar* message, const void*) {
    // OpenGL: 回调只读取本次消息，不重入 GL 或窗口系统。
    std::cout << "[callback] " << label(source) << " / " << label(type) << " / " << label(severity)
              << " #" << id << " | " << std::string_view{message, static_cast<std::size_t>(length)}
              << '\n';
}
```

前四个参数分别表示来源、类型、消息 ID 和严重程度。接下来是消息长度、消息文本以及注册时传入的用户指针。`APIENTRY` 用来匹配调用约定。回调中的 `length` 不包括末尾的空字符。

当驱动生成的错误消息通过了过滤，它就会调用这个已注册的回调函数，我们就可以打印出非常多的OpenGL错误信息。原例忽略了 `131169`、`131185`、`131218` 和 `131204` 等消息 ID，比如某些 NVIDIA 驱动的 `131185` 仅告诉我们缓冲使用的存储位置。消息 ID 要结合来源和类型理解。本例先全部显示，以免在别的驱动上误删有用的信息。

既然我们已经有了回调函数，那么是时候初始化调试输出了：

```cpp
/** @brief 只有 ARB 扩展时不能使用 GL_DEBUG_OUTPUT 总开关。 */
void connect(const channel& log, bool high_only) {
    if (!log.callback) {
        return;
    }
    if (log.has_output_switch) {
        // OpenGL: 启用核心或 KHR 提供的消息输出。
        glEnable(output);
    }
    // OpenGL: 同步后可从回调断点沿当前线程的调用栈回溯。
    glEnable(synchronous);
    log.callback(on_message, nullptr);
    filter(log, high_only);
}
```

在这里，我们用 `glDebugMessageCallback` 对应的入口注册回调，并启用调试输出。代码中的 `output` 和 `synchronous` 分别对应 `GL_DEBUG_OUTPUT` 和 `GL_DEBUG_OUTPUT_SYNCHRONOUS`。后者让回调在触发消息的调用返回前、在同一线程执行。只支持 [ARB_debug_output](https://registry.khronos.org/OpenGL/extensions/ARB/ARB_debug_output.txt) 时没有前一个总开关，但支持同步输出。两套接口同时可用时，切换到 ARB 也要留意上下文的总开关。

### 过滤调试输出

有了 `glDebugMessageControl`，你可以过滤出你需要的消息类型。在这里我们一开始不打算过滤任何来源、类型或者严重等级。如果我们仅希望显示 OpenGL API 的高严重等级错误消息，可以设置为以下这样：

```cpp
/** @brief 切换过滤规则时先覆盖全部类别，避免沿用上次的开关。 */
void filter(const channel& log, bool high_only) {
    // OpenGL: count 为 0 表示按类别筛选，不指定消息 ID。
    log.control(GL_DONT_CARE, GL_DONT_CARE, GL_DONT_CARE, 0, nullptr,
                high_only ? GL_FALSE : GL_TRUE);
    if (high_only) {
        log.control(api, error, high, 0, nullptr, GL_TRUE);
    }
}
```

先按 **M** 选择 `core/KHR All` 或 `ARB All`，按 **D** 观察输出。再按 **F** 切到 `High`，重复按 **D**。第一条控制指令用三个 `GL_DONT_CARE` 覆盖所有类别，数量为 0 表示不按具体 ID 筛选。只打开所需类别不会自动关闭原来已启用的其它类别，所以这里先全部关闭，再开启 API、错误、高严重等级这个组合。

有了我们的配置，如果你的上下文支持调试输出的话，被选中的消息就会打印出一大堆有用的数据。具体文本和严重程度由实现决定。

![驱动报告的消息 ID、来源、类型和严重程度](../img/07/01/debugging_debug_output.png)

### 回溯调试错误源

使用调试输出另一个很棒的技巧就是你可以很容易找出错误发生的准确行号或者调用。通过在 `on_message` 中对特定的错误类型设置一个断点（或者在函数的顶部，如果你不关心类型的话），调试器将会在收到消息时停下来，你可以往上查找调用栈直到找到消息发出的源头。

![从同步回调的断点沿调用栈定位错误指令](../img/07/01/debugging_debug_output_breakpoint.png)

这需要一些手动操作，但如果你大致知道你在寻找什么，这会非常有用，能够帮助你快速定位错误。

用 Debug 构建启动本例，在回调的输出语句上设置条件断点 `source == 0x8246 && type == 0x824C`，按 **D**。从驱动栈帧回到 `diagnose`，检查传入的纹理目标。这次实测中，GDB 在回调暂停后，沿着驱动和 GLAD 的栈帧回到了把 `GL_TEXTURE_3D` 传给 `glTexImage2D` 的那一行。若停在应用自己插入的消息上，先检查断点条件。异步回调没有这样的调用栈保证。

### 自定义错误输出

除了仅仅是阅读信息，我们也可以使用`glDebugMessageInsert`将信息推送到调试输出系统：

```cpp
    if (log.insert) {
        // OpenGL: 插入应用消息不设置 GL 错误标记，过滤条件同样适用。
        log.insert(debug::application, debug::error, 0U, debug::medium, -1, "error message here");
    }
```

把上面的 `log.insert` 与 `filter` 对照起来看。下表采用 [KHR_debug](https://registry.khronos.org/OpenGL/extensions/KHR/KHR_debug.txt) 的枚举名，括号中是示例里的常量。

| 筛选字段 | `High` 要求 | 应用插入的消息 |
| --- | --- | --- |
| 来源 | `GL_DEBUG_SOURCE_API`（`api`） | `GL_DEBUG_SOURCE_APPLICATION`（`application`） |
| 类型 | `GL_DEBUG_TYPE_ERROR`（`error`） | `GL_DEBUG_TYPE_ERROR`（`error`） |
| 严重程度 | `GL_DEBUG_SEVERITY_HIGH`（`high`） | `GL_DEBUG_SEVERITY_MEDIUM`（`medium`） |

三个字段要同时符合筛选条件。这条消息只符合类型要求，即使把严重程度提高到 `high`，来源仍然不符。这里的 ID 为 0，长度为 -1 表示消息以空字符结尾。切到 `All` 再按 **D**，会看到 `error message here`。切到 `High` 时这条消息被过滤掉。两次的第一个轮询结果都应该是 0，因为插入消息本身不会产生它所描述的 API 错误。

如果你正在利用其它使用调试输出的程序或OpenGL代码进行开发，这会非常有用。其它的开发者能快速了解你的 OpenGL 代码中**报告出来的**问题。

总而言之，调试输出（如果你能使用它）对于快速捕捉错误是非常有用的，完全值得你花一点时间来配置，它能够省下你非常多的开发时间。你可以在[这里](https://learnopengl.com/code_viewer_gh.php?code=src/7.in_practice/1.debugging/debugging.cpp)找到源码，里面`glGetError`和调试输出都有配置。看看你是否能够修复所有的错误。

在本例中，按 **D** 还会重现这份练习的两个问题。先看最后两次检查分别报告什么，再对照 `resize` 和 `draw_model` 中成功的调用。试着解释为什么即使 uniform 位置有效，写入仍会失败。

```cpp
    // OpenGL: 复现练习中的错误纹理目标，以及未选中程序就写入矩阵。
    glTexImage2D(GL_FRAMEBUFFER, 0, GL_RGB, 1, 1, 0, GL_RGB, GL_UNSIGNED_BYTE, nullptr);
    expect(CHECK_ERRORS(), GL_INVALID_ENUM);
    // OpenGL: 解除程序绑定，下一次绘制会重新选中正确程序。
    glUseProgram(0U);
    const glm::mat4 identity{1.0F};
    // GLM/OpenGL: 矩阵本身有效，但此时没有接受更新的当前程序。
    glUniformMatrix4fv(matrix_location, 1, GL_FALSE, glm::value_ptr(identity));
    expect(CHECK_ERRORS(), GL_INVALID_OPERATION);
```

核对答案时，先把纹理目标改为 `GL_TEXTURE_2D`，再在设置投影矩阵和采样器之前用 `glUseProgram` 选中相应的程序。这里的反例有意保留，`expect` 检查的是**错误**结果。自行修改时要同步改期望值，并避免用练习数据覆盖正在使用的离屏纹理。

## 调试着色器输出

对于GLSL来说，我们不能访问像是`glGetError`这样的函数，也不能单靠 OpenGL 3.3 API 单步运行着色器代码。如果你得到一个黑屏或者完全错误的视觉效果，通常想要知道着色器代码是否有误会非常困难。是的，我们是有编译错误报告来报告语法错误，但是捕捉语义错误又是一大难题。

一个经常使用的技巧就是将着色器程序中所有相关的变量直接发送到片段着色器的输出通道，以评估它们。通过直接输出着色器变量到输出颜色通道，我们通常可以通过观察视觉结果来获取有用的信息。比如说，如果我们想要检查一个模型的法向量是否正确，我们可以把它们（可以是变换过的也可以是没有变换过的）从顶点着色器传递到片段着色器中，在片段着色器中我们会用以下这种方式输出法向量：

切到第 2 页。这里显示的是仓库自制的[徒步背包](../../assets/models/trail_pack/README.md)。Assimp 已把节点变换应用到顶点，模型没有再做额外的变换。

**排查法线之前，先确定哪些图元会被绘制。** 如果 OBJ 中还保存了辅助点线，[Assimp 的三角化步骤](https://github.com/assimp/assimp/blob/v5.4.3/include/assimp/postprocess.h)会保留它们。`load_pack` 用 `aiProcess_SortByPType` 将不同图元分组，跳过点线，再检查三角形网格有没有法线。这样，辅助线缺少法线不会妨碍观察背包。如果文件中只有点线，程序会明确报告找不到三角形。若三角形本身没有法线，程序报告缺少法线和模型路径，方便回到模型文件检查。

两边使用同一对着色器，下面先看顶点阶段。

```glsl
#version 330 core
layout (location = 0) in vec3 a_pos;
layout (location = 1) in vec3 a_normal;
uniform mat4 view_projection;
out vec3 normal_world;

void main()
{
    normal_world = a_normal;
    gl_Position = view_projection * vec4(a_pos, 1.0);
}
```

片段着色器的 `mode` 为 1 时直接输出法线，对应左侧。为 2 时映射到颜色范围，对应右侧。第 1 页使用的是同一段代码里 `mode` 为 0 的光照分支。

```glsl
#version 330 core
in vec3 normal_world;
out vec4 frag_color;
uniform int mode;

void main()
{
    vec3 n = normalize(normal_world);
    if (mode == 0) {
        float diffuse = max(dot(n, normalize(vec3(0.6, 0.8, 0.5))), 0.0);
        frag_color = vec4(vec3(0.18, 0.68, 0.58) * (0.22 + diffuse), 1.0);
    } else if (mode == 1) {
        frag_color = vec4(n, 1.0);
    } else {
        frag_color = vec4(n * 0.5 + 0.5, 1.0);
    }
}
```

通过输出一个（非颜色）变量到这样的颜色通道中，我们可以快速检查变量是否显示着正确的值。举例来说，如果最后的视觉效果完全是黑色的，先检查法向量有没有正确地传递至着色器中。不过，正确传递的法线也可能显示成黑色。当它们都显示出来的时候，检查它们（大概）正确与否就会变得非常简单。

![原例中背包模型的世界空间法线](../img/07/01/debugging_glsl_output.png)

从视觉效果来看，我们可以看见世界空间的法向量应该是正确的，因为背包模型的右侧大部分都是红色的（这表明法线大致指向正 X 轴），同样的，背包的前方大部分都为蓝色，即正 Z 轴方向。

看一下本仓库示例的正面。左边的蓝色在右边变成了浅蓝色。想一想，如果把背包转过来，蓝色会变成什么颜色？

![本仓库实测，第 2 页正面，左侧直接输出法线，右侧映射到颜色范围](../img/07/01/lab_normals.png)

按 **R** 从另一侧观察。左侧背面有一大片黑色，而右侧仍然能看出背包的轮廓和表面朝向。

![本仓库实测，第 2 页背面，左侧负分量被截断，右侧保留方向差别](../img/07/01/lab_rear.png)

> **常见误解：** 黑色就表示没有法线吗？假设法线是 $(0,0,-1)$，直接写入普通的无符号归一化颜色缓冲，负分量会被截到 0，最后得到黑色。先用 $c=0.5n+0.5$ 把各分量从 $[-1,1]$ 映射到 $[0,1]$，同一法线就得到 $(0.5,0.5,0)$。正面法线 $(0,0,1)$ 则得到 $(0.5,0.5,1)$。

这一方法可以很容易扩展到你想要测试的任何变量。一旦你卡住了或者怀疑你的着色器有问题，尝试显示多个变量和/或中间结果，看看哪一步漏掉了，或者从哪一步开始出错。

## OpenGL GLSL参考编译器

每一个驱动都有它自己的怪癖。比如说，有的驱动会更宽容一点，而另一些驱动则会严格执行OpenGL规范。问题是在一台机器上的着色器到另一台机器上可能就由于驱动差异不能正常工作了。不要把个别版本的表现当成 NVIDIA、AMD 或 Intel 的固定区别。

通过多年的经验你会逐渐了解不同 GPU 供应商之间的细微差别。如果你想按照官方标准检查着色器代码，可以使用 Khronos 的 GLSL [参考编译器](https://github.com/KhronosGroup/glslang)（Reference Compiler）。你可以从[发布页](https://github.com/KhronosGroup/glslang/releases)查找发布版本，或者从[这里](https://github.com/KhronosGroup/glslang/tree/main/StandAlone)找到命令行工具的源码。工具的名称是 `glslang`，也有一些安装包提供 `glslangValidator` 这个名称。

有了这个GLSL语言校验器，你可以很方便地检查你的着色器代码，只需要把着色器文件作为程序的第一个参数即可。注意GLSL语言校验器是通过下列后缀名来决定着色器的类型的：

- **.vert**：顶点着色器(Vertex Shader)
- **.frag**：片段着色器(Fragment Shader)
- **.geom**：几何着色器(Geometry Shader)
- **.tesc**：细分控制着色器(Tessellation Control Shader)
- **.tese**：细分求值着色器(Tessellation Evaluation Shader)
- **.comp**：计算着色器(Compute Shader)

前面三种着色阶段在本例要求的 3.3 Core 中可用。细分阶段从 OpenGL 4.0 起进入核心，计算着色器从 4.3 起进入核心。识别文件后缀与当前上下文支持哪个着色阶段是两回事。

运行GLSL参考编译器非常简单：

```powershell
glslang shaderFile.vert
```

这里假定工具在 PATH 中。将上面完整的模型顶点着色器另存为 `shaderFile.vert`，把下面的反例另存为 `broken.vert`。不要把 Markdown 围栏或 C++ 原始字符串的定界符也复制进去。这段反例就是本仓库按 **C** 时交给驱动的 `broken_vertex_source`。

```glsl
#version 330 core
void main()
{
    gl_Position = vec4(missing_position, 1.0);
}
```

```powershell
glslang broken.vert
```

只校验单个着色器时，如果没有检测到错误，通常没有输出。还可以在 PowerShell 中查看 `$LASTEXITCODE`，0 表示成功。对一个不正确的顶点着色器使用GLSL参考编译器进行测试会输出以下结果：

![参考编译器检查错误顶点着色器时的诊断](../img/07/01/debugging_glsl_reference_compiler.png)

在本例中，第 4 行的 `missing_position` 没有声明。按 **C** 后，驱动的编译日志也会指出这个问题。新着色器没有参与链接，背包仍然可见。语法或类型错误要查 `GL_COMPILE_STATUS` 和着色器日志，阶段接口不匹配要查 `GL_LINK_STATUS` 和程序日志。仅查询 `glGetError` 无法代替这两项检查。

它不会显示 AMD、NVIDIA 和 Intel 的 GLSL 编译器之间的细微差别，也不能保证你的着色器完全没有Bug，但它至少能够帮你按照 [GLSL 3.30 规范](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)进行检查。

## 帧缓冲输出

你的调试工具箱中另外一个技巧就是在OpenGL程序中一块特定区域显示帧缓冲的内容。你可能会比较频繁地使用[帧缓冲](../04_advanced_opengl/05_framebuffers.md)，但由于帧缓冲的操作通常在后台进行，有时候想要知道出什么问题会非常困难。在你的程序中显示帧缓冲的内容是一个很有用的技巧，帮助你快速检查错误。

> **重要：** 注意，这里讨论的显示方法直接采样的是纹理附件，不能把渲染缓冲对象直接绑定给 `sampler2D`。如果颜色存在渲染缓冲中，可以先把颜色拷贝或解析到适合采样的纹理里。这里用的是普通的单样本二维颜色纹理。

通过使用一个非常简单，只显示纹理的着色器，我们可以写一个助手函数快速在屏幕右上角显示这样的二维纹理。

切到第 3 页。几何阶段先把映射后的法线写到 `GL_RGBA8` 纹理，并用深度渲染缓冲判断遮挡。调整窗口大小时，`resize` 重新分配两个附件的存储，检查帧缓冲是否完整。

```cpp
void resize(resources& gpu, int width, int height) {
    if (gpu.width == width && gpu.height == height)
        return;
    glBindTexture(GL_TEXTURE_2D, gpu.normal_texture);
    // OpenGL: 颜色存储映射后的法线，alpha 区分背景与几何体。
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    // OpenGL: 深度只参与遮挡判断，不从着色器采样。
    glBindRenderbuffer(GL_RENDERBUFFER, gpu.depth);
    // OpenGL: 深度存储与颜色纹理使用相同的像素尺寸。
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, width, height);
    // OpenGL: 后面按名称附加深度缓冲，无需保持渲染缓冲绑定。
    glBindRenderbuffer(GL_RENDERBUFFER, 0U);
    // OpenGL: 重新建立读写目标并检查附件是否完整。
    glBindFramebuffer(GL_FRAMEBUFFER, gpu.fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, gpu.normal_texture,
                           0);
    // OpenGL: 深度附件只用于测试，不参与后续的纹理采样。
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, gpu.depth);
    // OpenGL: 分配错误与附件不完整要分别检查。
    const GLenum status{glCheckFramebufferStatus(GL_FRAMEBUFFER)};
    glBindFramebuffer(GL_FRAMEBUFFER, 0U);
    if (CHECK_ERRORS() != GL_NO_ERROR || status != GL_FRAMEBUFFER_COMPLETE) {
        throw std::runtime_error{"Cannot allocate framebuffer, status " + std::to_string(status)};
    }
    gpu.width = width;
    gpu.height = height;
}
```

先看显示矩形用的顶点着色器。这里让矩形覆盖整个视口，稍后再把视口缩到窗口右上角。

```glsl
#version 330 core
layout (location = 0) in vec2 a_pos;
layout (location = 1) in vec2 a_tex_coord;
out vec2 uv;

void main()
{
    gl_Position = vec4(a_pos, 0.0, 1.0);
    uv = a_tex_coord;
}
```

片段着色器从纹理单元 0 采样。主画面把颜色解码为法线，用它计算光照。右上角的小窗只显示采样得到的颜色。两个分支使用同一张纹理。

```glsl
#version 330 core
in vec2 uv;
out vec4 frag_color;
uniform sampler2D fbo_attachment;
uniform bool preview;

void main()
{
    vec4 sample_value = texture(fbo_attachment, uv);
    if (preview) {
        frag_color = vec4(sample_value.rgb, 1.0);
    } else if (sample_value.a == 0.0) {
        frag_color = vec4(0.05, 0.07, 0.11, 1.0);
    } else {
        vec3 n = normalize(sample_value.rgb * 2.0 - 1.0);
        float diffuse = max(dot(n, normalize(vec3(0.6, 0.8, 0.5))), 0.0);
        frag_color = vec4(vec3(0.18, 0.68, 0.58) * (0.22 + diffuse), 1.0);
    }
}
```

矩形由两个三角形组成。着色器、VAO 和顶点数据都在 `initialize` 中准备一次。下面的助手函数按需改变视口，绑定纹理并绘制 6 个顶点，最后恢复全窗口视口。

```cpp
/** @pre 已经切回默认帧缓冲，避免同时读写同一附件。 */
void display_texture(const resources& gpu, bool preview) {
    const int width{preview ? std::max(1, gpu.width / 3) : gpu.width};
    const int height{preview ? std::max(1, gpu.height / 3) : gpu.height};
    glViewport(gpu.width - width, gpu.height - height, width, height);
    // OpenGL: 选择与 sampler2D 一致的单元，绑定刚刚写完的颜色附件。
    glActiveTexture(GL_TEXTURE0);
    glUseProgram(gpu.quad);
    glUniform1i(gpu.preview, preview ? 1 : 0);
    glBindTexture(GL_TEXTURE_2D, gpu.normal_texture);
    glBindVertexArray(gpu.vaos[1]);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0U);
    glBindTexture(GL_TEXTURE_2D, 0U);
    glUseProgram(0U);
    glViewport(0, 0, gpu.width, gpu.height);
}
```

什么时候调用这个函数呢？先看 `render` 的最后一个分支。画完背包之后，重新绑定默认帧缓冲，关掉深度测试，然后先画主画面，再画右上角的预览。前两页直接绘制到默认帧缓冲。

从第 3 页按空格回到第 1 页，为什么可以直接清屏？`resize` 在检查完附件后恢复默认帧缓冲，第 3 页也在显示纹理前切回默认帧缓冲。因此前两页不需要每帧再绑定一次 0。如果在调试回调中反复看到重复绑定的性能提示，可以先检查每次绘制结束时留下的状态。是否报告这类提示取决于驱动。

```cpp
void render(const resources& gpu, int page, bool back) {
    // OpenGL: resize 和上一帧结束时都已恢复默认帧缓冲，只有第三页需要切换目标。
    if (page == 2)
        glBindFramebuffer(GL_FRAMEBUFFER, gpu.fbo);
    glEnable(GL_DEPTH_TEST);
    // OpenGL: 离屏背景的 alpha 为 0，不能拿背景去解码法线。
    glClearColor(0.05F, 0.07F, 0.11F, page == 2 ? 0.0F : 1.0F);
    // OpenGL: 清除当前绘制目标，不受当前视口大小限制。
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if (page == 0) {
        draw_model(gpu, 0, back, 0, gpu.width);
    } else if (page == 1) {
        const int half{gpu.width / 2};
        draw_model(gpu, 1, back, 0, half);
        draw_model(gpu, 2, back, half, gpu.width - half);
    } else {
        draw_model(gpu, 2, back, 0, gpu.width);
        glBindFramebuffer(GL_FRAMEBUFFER, 0U);
        glDisable(GL_DEPTH_TEST);
        display_texture(gpu, false);
        display_texture(gpu, true);
    }
}
```

下面是渲染循环中从调整附件大小到交换缓冲的部分。两次显示都在交换缓冲之前完成。

```cpp
        resize(gpu, width, height);
        render(gpu, input.page, input.back);
        if (CHECK_ERRORS() != GL_NO_ERROR)
            throw std::runtime_error{"Unexpected rendering error"};
        // GLFW: 交换前已经合成预览，随后收取窗口与键盘事件。
        glfwSwapBuffers(window);
        glfwPollEvents();
```

这将在屏幕右上角给你一个小窗口，用来调试帧缓冲的输出。比如你想要检查延迟渲染器的几何渲染阶段中的法向量是否正确，使用这个会非常方便：

![原例在右上角显示延迟渲染中间结果](../img/07/01/debugging_fbo_output.png)

下面是本仓库第 3 页的实测画面。按 **R** 切换观察方向，检查小窗和主画面是否一起变化。如果小窗中的法线已经错了，就先回到几何阶段。如果小窗正确而主画面有问题，再看采样、解码和光照。

![本仓库实测，第 3 页右上角显示几何阶段写入的法线附件](../img/07/01/lab_fbo.png)

你当然可以拓展这个函数以支持渲染更多的纹理。这个方法能够非常快速地让你对帧缓冲内容有着持续的反馈。

> **进阶（读写同一附件）：** **先切换绘制目标，再从刚写完的纹理采样。** 如果当前绘制的帧缓冲仍把该纹理图像用作附件，而片段着色器又从同一图像读数据，可能形成纹理反馈循环，得到未定义的结果。即使帧缓冲完整性检查通过，也不能说明这样的读写是安全的。参见 [OpenGL 3.3 Core §4.4.3](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)。

## 外部调试软件

当上面所有介绍到的技巧都不能使用的时候，我们仍可以使用一个第三方的工具来帮助我们调试。这类工具可以在应用和驱动之间记录 OpenGL 调用，给你大量有用的数据。这些工具可以在很多方面帮助到你：对OpenGL函数使用进行性能测试，寻找瓶颈，检查缓冲区内容，显示纹理和帧缓冲附件。如果你正在写（大规模）产品代码，这类的工具在开发过程中是非常有用的。

我在下面列出了一些流行的调试工具，选几个尝试一下，看看哪个最适合你。

### RenderDoc

RenderDoc是一个很棒的（完全[开源](https://github.com/baldurk/renderdoc)的）独立调试工具。你只需要设置要捕捉的程序以及工作目录就行了。你的程序会正常运行，当你想要检查一个特定的帧的时候，你只需要让RenderDoc在程序当前状态下捕捉一个或多个帧即可。在捕捉的帧当中，你可以观察管线状态，记录下来的 OpenGL 指令、缓冲区内容以及使用的纹理。

![RenderDoc 的帧捕获与纹理查看器](../img/07/01/debugging_external_renderdoc.png)

可以试着捕获本例的第 3 页。从事件列表的最后一次矩形绘制往回找，检查纹理单元 0 绑定的对象，再找到写入它的那次背包绘制。对照两次绘制的帧缓冲绑定和视口，就能看清小窗的图像来自哪里。

### CodeXL

[CodeXL](https://github.com/GPUOpen-Archive/CodeXL) 是由 AMD 开发的一款 GPU 调试工具，它有独立版本也有 Visual Studio 插件版本。CodeXL 可以给你非常多的信息，对于图形程序的性能测试也非常有用。原文提到，当时 CodeXL 在 NVIDIA 与 Intel 的显卡上也能运行，不过不支持在这些显卡上调试 OpenCL。

![CodeXL 历史版本的调试界面](../img/07/01/debugging_external_codexl.png)

原作者觉得 RenderDoc 会更容易使用一点，但也列出了当时可用的 CodeXL。AMD 已在 2020 年归档这个项目并停止支持。这里保留它的使用背景和界面，阅读旧项目时仍可能遇到它。

### NVIDIA Nsight

NVIDIA 的 [Nsight](https://developer.nvidia.com/nvidia-nsight-visual-studio-edition) 工具曾提供 Visual Studio 或 Eclipse IDE 的集成方式，也有[独立的 Nsight Graphics](https://developer.nvidia.com/nsight-graphics)。这些工具可以给出 GPU 使用情况、逐帧 GPU 状态和运行时统计信息。

原文演示的是从 Visual Studio（或 Eclipse）使用 Nsight 的调试或者性能测试指令启动程序。当时的 Nsight 可以在程序中渲染一套 GUI，让你获取运行时信息或进行逐帧分析。

![原教程演示的 NVIDIA Nsight 界面](../img/07/01/debugging_external_nsight.png)

原作者很喜欢 Nsight 的表现。如果你正在使用 NVIDIA 显卡（并且使用 Visual Studio），Nsight 是非常值得一试的。使用前先核对所选工具版本支持的 GPU、驱动、图形 API 和调试功能。

我知道我可能遗漏了一些其它的调试工具（比如我还能想到有Valve的[VOGL](https://github.com/ValveSoftware/vogl)和[APItrace](https://apitrace.github.io/)），但我觉得这个列表已经给你足够多的工具来实验了。

## 附加资源

- [为什么你的代码会产生一个黑色窗口](https://retokoradi.com/2014/04/21/opengl-why-is-your-code-producing-a-black-window/)：Reto Koradi列举了你的屏幕没有产生任何输出的可能原因。
- [调试输出](https://vallentin.dev/blog/post/debug-output)：Christian Vallentin写的一份非常详细的调试输出教程，里面有在多个窗口系统中配置调试上下文的详细信息。

## 本仓库示例

[示例目录](../../apps/07_in_practice/01_debugging/) · [完整源码](../../apps/07_in_practice/01_debugging/main.cpp) · [构建环境](../build.md)

在仓库根目录使用 PowerShell。首次使用时先按构建指南安装依赖。保留终端窗口，观察每次按键后的日志。

```powershell
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug --target 07_in_practice__01_debugging
.\build\mingw-gcc-debug\apps\07_in_practice\01_debugging\07_in_practice__01_debugging.exe
```

| 按键 | 看什么 |
| --- | --- |
| 空格 | 正常光照 → 左右法线对照 → 光照与法线附件预览 → 正常光照 |
| R | 在正面和背面两个观察位置之间切换 |
| M | 在本机可用的核心或 KHR、ARB、纯轮询路径之间循环，切换路径时恢复全部消息 |
| F | 有回调时切换全部消息与高严重等级 API 错误 |
| D | 重放错误，比较终端中的 `[callback]` 与 `[poll]`。程序会检查预期错误码 |
| C | 单独编译有意写错的顶点着色器，查看编译日志，保留正在绘制的程序 |
| Esc | 退出 |

## 本章整体回顾

黑屏时，先把一帧分成几个检查区间，找到首次读到错误的地方。有同步调试输出时，还能从回调回溯到具体调用。程序没有报告 API 错误，仍要检查着色器的编译与链接结果，再把可疑的中间量画出来。最后沿着帧缓冲附件追踪这份数据在哪一次绘制中发生了变化。

下一节：[文本渲染](02_text_rendering.md)。
