# 你好，窗口

| 项目 | 内容 |
| --- | --- |
| 原文 | [Hello Window](https://learnopengl.com/Getting-started/Hello-Window) |
| 作者 | JoeyDeVries |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/01%20Getting%20started/03%20Hello%20Window/) |
| 本仓库示例 | `apps/01_getting_started/01_hello_window/` |
| 翻译 | Geequlim, Krasjet |
| 校对 | 暂未校对 |

让我们试试能不能让 GLFW 正常工作。首先，新建一个 `.cpp` 文件，然后把下面的代码粘贴到该文件的最前面。

> **本仓库示例**　这里使用 `apps/01_getting_started/01_hello_window/main.cpp`。

## 包含头文件

先来看示例开头包含的头文件：

```c++
#include <cstdlib>
#include <iostream>

#include <glad/glad.h>

#include <GLFW/glfw3.h>
```

> **注意：** 请确认在包含 GLFW 的头文件之前包含了 GLAD 的头文件。GLAD 已经提供所需的 OpenGL 声明，按这个顺序可以避免 GLFW 引入的系统 OpenGL 头文件与它冲突。[GLFW 头文件指南](https://www.glfw.org/docs/3.4/build_guide.html#build_include)

前两个是标准库头文件。`<cstdlib>` 提供 `EXIT_SUCCESS` 与 `EXIT_FAILURE`，`<iostream>` 提供用于报告错误的 `std::cerr`。

## main 函数：初始化 GLFW 与上下文请求

接下来我们创建 `main` 函数，并在这里初始化 GLFW，准备创建窗口。下面是 `int main()` 函数开头的初始化代码。

```c++
    // GLFW: 初始化窗口系统，成功后才能创建窗口。
    if (glfwInit() != GLFW_TRUE) {
        std::cerr << "Failed to initialize GLFW\n";
        return EXIT_FAILURE;
    }
```

首先，我们在 `main` 函数中调用 `glfwInit` 来初始化 GLFW。初始化失败时，本例会打印错误，返回 `EXIT_FAILURE`。

初始化成功后，我们使用 `glfwWindowHint` 函数来配置 GLFW，告诉它"下一次创建窗口时，我要一个什么样的 OpenGL 上下文"：

```c++
    // GLFW/OpenGL: window hint 会影响“下一次”创建窗口时请求的 OpenGL 上下文。
    // 这里请求 OpenGL 3.3，是 LearnOpenGL 常用的入门版本。
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);

    // OpenGL: Core Profile 会移除旧版固定管线 API，强制使用现代 OpenGL 路线。
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#if defined(__APPLE__)
    // OpenGL/macOS: macOS 创建 Core Profile 上下文时要求开启 forward-compatible。
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif
```

`glfwWindowHint` 的第一个参数代表选项的名称，可以从以 `GLFW_` 开头的常量中选择。第二个参数接受一个整数，用来设置这个选项的值。如果此时编译后出现 `glfwInit` 等未解析符号，请先检查是否顺利链接了 GLFW 库。[GLFW 窗口提示](https://www.glfw.org/docs/3.4/window_guide.html#window_hints)

由于教程是基于 OpenGL 3.3 讨论的，我们先告诉 GLFW 要使用 OpenGL 3.3。将主版本号（Major）和次版本号（Minor）都设为 3，同时指定核心配置（Core Profile）。GLFW 会据此创建满足要求的上下文，也可能提供兼容该要求的更高版本。macOS 上启用的额外提示见上面代码中的条件分支。

> **注意（macOS）：** GLFW 在 macOS 上创建 3.2 或更高版本的 OpenGL 上下文时要求核心配置和 forward-compatible 提示。示例在 `__APPLE__` 分支设置它。[GLFW 兼容性说明](https://www.glfw.org/docs/3.4/compat_guide.html#compat_osx)

> **重要：** 当前系统若无法提供满足请求的上下文，`glfwCreateWindow` 会失败，本例会给出诊断并退出。Linux 的 GLX 环境可用 `glxinfo -B` 查看 OpenGL 信息。Windows 可用版本查看工具，或在能创建上下文的程序中查询 OpenGL 版本。排查时也要确认应用使用的驱动。

## 创建窗口对象

接下来我们创建一个窗口对象。这个窗口对象存放了所有和窗口相关的数据，而且会被 GLFW 的其他函数频繁地用到：

```c++
    // GLFW: 创建窗口及其 OpenGL 上下文，失败时没有窗口可销毁。
    GLFWwindow* window{
        glfwCreateWindow(window_width, window_height, window_title, nullptr, nullptr)};
    if (window == nullptr) {
        std::cerr << "Failed to create GLFW window\n";
        // GLFW: 释放初始化所得资源。
        glfwTerminate();
        return EXIT_FAILURE;
    }
```

`glfwCreateWindow` 的前两个参数是以屏幕坐标表示的客户区宽高。第三个参数给出 UTF-8 标题。第四个参数选择全屏时使用的显示器，`nullptr` 表示窗口模式。第五个参数可指定共享对象的另一个窗口，本例传 `nullptr`。

这个函数将会返回一个 `GLFWwindow*`，我们会在其它 GLFW 操作中用到它。如果创建失败，函数返回空指针。本例打印错误，调用 `glfwTerminate` 清理，再返回 `EXIT_FAILURE`。

创建完窗口，我们就可以通知 GLFW 把窗口的 OpenGL 上下文设为当前线程的当前上下文：

```c++
    // OpenGL: 大多数 OpenGL API 都作用于“当前上下文”。
    // 在调用 GLAD 或任何 gl* 函数之前，必须先把窗口的上下文设为当前上下文。
    glfwMakeContextCurrent(window);
```

**一句话核心：`glfwMakeContextCurrent` 将窗口的 OpenGL 上下文设为调用线程的当前上下文。** 本例的函数加载和渲染都在这个线程进行。

英文原文用 “main context”，GLFW 的术语是**当前上下文**（current context）。每个线程同一时刻最多持有一个当前上下文。[GLFW 上下文接口](https://www.glfw.org/docs/3.4/group__context.html)

> **进阶（线程与当前上下文）：** **同一个上下文同一时刻只能在一个线程上处于当前状态。** 要把上下文交给其它线程，先在原线程用 `glfwMakeContextCurrent(nullptr)` 解除，再在目标线程设为当前。工作线程可以先解码图片，再将数据交给持有上下文的渲染线程。多上下文可通过 `share` 共享部分对象，各自的绑定和状态仍独立。[GLFW 上下文接口](https://www.glfw.org/docs/3.4/group__context.html)

## 初始化 GLAD

在之前的教程中已经提到过：GLAD 是用来管理 OpenGL 函数指针的，所以在调用任何 OpenGL 的函数之前我们需要初始化 GLAD：

```c++
    // GLAD/OpenGL: 通过 load_gl_function 批量填充当前上下文支持的入口。
    if (gladLoadGLLoader(load_gl_function) == 0) {
        std::cerr << "Failed to initialize GLAD\n";
        // GLFW: 窗口也持有它的上下文，失败时一并释放。
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_FAILURE;
    }
```

**一句话核心：`gladLoadGLLoader` 接受一个按名字查地址的回调，用它填充当前上下文支持的 OpenGL 函数指针。**

我们给 GLAD 传入一个用来查询 OpenGL 函数地址的函数。GLFW 提供的是 `glfwGetProcAddress`，它会根据当前上下文与平台查询入口。本例用下面的辅助函数把它的返回类型适配到 GLAD 1 所需的 `GLADloadproc`：

```c++
void* load_gl_function(const char* name) {
    // GLFW: 地址由平台和当前上下文决定。这里适配 GLFW 和 GLAD 的返回类型。
    return reinterpret_cast<void*>(glfwGetProcAddress(name));
}
```

> **重要顺序：** 先创建上下文，将它设为当前，再用 GLAD 加载入口。加载失败时销毁窗口并结束程序。加载成功后才注册会调用 `glViewport` 的尺寸回调。[GLFW 函数地址查询](https://www.glfw.org/docs/3.4/group__context.html)

## 视口

**一句话核心：视口（Viewport）把标准化设备坐标（NDC）映射到帧缓冲的一块区域。**

在开始渲染之前还有一件事要做：设置视口（Viewport），让 OpenGL 知道要把图元坐标映射到帧缓冲的哪块区域。可以调用 `glViewport` 来设置它的位置和尺寸。前两个参数控制视口左下角的位置，第三、第四个参数控制宽高（像素）。本例用帧缓冲尺寸覆盖整个客户区。

我们实际上也可以将视口的宽度和高度设置得比帧缓冲小，这样就可以把场景画在窗口的一部分，在其余区域显示一些其它元素。例如，应用可以对同一帧设置两个视口，让分别提交的图元落在左右两块区域。需要限制清除或片段写入的范围时，可用裁剪测试。[OpenGL 3.3 核心规范 §2.13.1、§4.1.2、§4.2.3](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)

> **重要：** 当视口的左下角为 `(0, 0)`，宽高为 800×600 时，NDC 中的 `(-0.5, 0.5)` 映射到窗口坐标 `(200, 450)`。默认裁剪体对应 NDC 的 `[-1, 1]`，视口变换把 x、y 轴的这个范围分别映射到 `[0, 800]` 和 `[0, 600]`。[OpenGL 3.3 核心规范 §2.13.1](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)

然而，当用户改变窗口的大小的时候，视口也应该被调整。我们可以给窗口注册一个回调函数（Callback Function），让 GLFW 在帧缓冲尺寸改变时调用它。

```c++
void framebuffer_size_callback(GLFWwindow*, int width, int height) {
    // OpenGL: glViewport 设置从标准化设备坐标到帧缓冲内窗口坐标的映射。
    // 这里从左下角 (0, 0) 开始，覆盖整个 GLFW 报告的帧缓冲。
    glViewport(0, 0, width, height);
}
```

这个回调函数接收一个 `GLFWwindow*` 和两个整数，分别表示帧缓冲的新宽高。本例无需访问窗口，所以省略了第一个参数名。接下来注册回调，并为第一次绘制显式查询尺寸，调用同一函数设置初始视口：

```c++
    // GLFW: 回调内会调用 glViewport，须等 GLAD 加载成功后注册。
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    int framebuffer_width{};
    int framebuffer_height{};
    // GLFW: 首帧按帧缓冲的实际像素尺寸设置视口。
    glfwGetFramebufferSize(window, &framebuffer_width, &framebuffer_height);
    framebuffer_size_callback(window, framebuffer_width, framebuffer_height);
```

在视网膜（Retina）等一些高 DPI 显示环境中，帧缓冲宽高可能大于创建窗口时传入的宽高。尺寸回调只在收到变化时更新视口，首帧使用上面的查询结果。[GLFW 帧缓冲尺寸](https://www.glfw.org/docs/3.4/window_guide.html#window_fbsize)

> **常见误解：** 有人以为 `glViewport` 是"设置窗口大小"，或者"设置 OpenGL 画布大小"。准确地说：窗口大小由 GLFW/操作系统决定；帧缓冲尺寸由窗口系统报告（可能不等于窗口尺寸，尤其在高 DPI 屏幕上）；`glViewport` 决定的是"渲染结果映射到帧缓冲的哪块矩形"。三者是不同层面的东西。

我们还可以将我们的函数注册到其它很多的回调函数中。比如说，我们可以创建一个回调函数来处理手柄连接事件或处理错误消息等。窗口相关回调通常在创建窗口之后、进入渲染循环之前注册。要接收 GLFW 初始化错误，可以提前设置错误回调。

## 准备好你的引擎

我们可不希望只绘制一个图像之后我们的应用程序就立即退出并关闭窗口。我们希望程序在我们主动关闭它之前不断绘制图像并能够接受用户输入。因此，我们需要在程序中添加一个 `while` 循环，我们可以把它称之为**渲染循环**（Render Loop）。它会一直运行，直到窗口的关闭标志被设置。先看只交换缓冲和处理事件的基本形式：

```text
while (窗口还没有被请求关闭) {
    交换颜色缓冲
    轮询窗口事件
}
```

这是渲染循环的概念示意，加入输入与清屏的实际循环见下文「渲染」。

**一句话核心：渲染循环反复处理输入、清屏、交换缓冲并更新窗口事件，关闭标志决定何时结束循环。**

先解释循环条件与三个关键调用：

- `glfwWindowShouldClose(window)` 函数在我们每次循环的开始前检查一次 GLFW 是否被要求退出，如果是的话，该函数返回 `true`（本仓库写成与 `GLFW_FALSE` 比较，语义更明确），渲染循环将停止运行，之后我们就可以关闭应用程序。
- `process_input(window)` 处理当前帧的输入，我们马上会讲。
- `glClearColor` + `glClear`：清屏，详见下文。
- `glfwSwapBuffers(window)` 函数会交换颜色缓冲（它是一个储存着 GLFW 窗口每一个像素颜色值的大缓冲），它在这一迭代中被用来绘制，并且将会作为输出显示在屏幕上。
- `glfwPollEvents()` 函数检查有没有触发什么事件（比如键盘输入、鼠标移动等）、更新窗口状态，并调用对应的回调函数（可以通过回调方法手动设置）。

本仓库的顺序是先交换缓冲，再轮询事件。底本在不同阶段展示了两种相邻顺序。这里处理到的输入状态和尺寸变化会用于随后的一次循环。

每一帧的流程可以用下图概括：

```text
┌────────────────────────────────────────────────┐
│                  渲染循环 (每帧)                  │
│                                                │
│  ① process_input      检查 Esc，请求关闭窗口     │
│  ② glClearColor       设置清屏颜色 (状态设置)    │
│  ③ glClear            清空颜色缓冲 (状态使用)    │
│  ④ glfwSwapBuffers    交换前后缓冲，显示这一帧   │
│  ⑤ glfwPollEvents     处理系统事件，调用回调     │
└────────────────────────────────────────────────┘
```

> **重要：** **双缓冲（Double Buffer）**
>
> 单缓冲把绘制结果直接写到用于显示的缓冲，显示端可能在绘制进行中读到不完整画面。双缓冲分别提供前缓冲和后缓冲。前缓冲用于显示，普通绘制命令把新的一帧写到后缓冲。调用 `glfwSwapBuffers` 后，窗口系统把这一帧交给显示流程，应用接着绘制下一帧。具体显示时机也与交换间隔和窗口系统有关。

> **进阶（交换间隔与撕裂）：** **双缓冲和垂直同步分别约束写入位置与交换时机。** 显示扫描中途若切换图像，可能在屏幕上看到新旧两帧的接缝。把上下文设为当前后调用 `glfwSwapInterval(1)`，可以请求每次交换相隔至少一次刷新。`0` 请求立即交换，具体行为仍受驱动与合成器影响。本例沿用当前平台的交换设置。[GLFW 缓冲交换](https://www.glfw.org/docs/3.4/window_guide.html#buffer_swap)

### 最后一件事

当渲染循环结束后，我们需要释放之前分配的资源。在 `main` 函数的最后，先销毁窗口，再调用 `glfwTerminate` 终止 GLFW：

```c++
    glfwDestroyWindow(window);
    glfwTerminate();

    return EXIT_SUCCESS;
```

**一句话核心：渲染循环结束后先销毁窗口及其上下文，再终止 GLFW。**

- `glfwDestroyWindow(window)`：销毁窗口并释放其上下文资源（比原教程多了这一步，更加对称完整）。
- `glfwTerminate()`：终止 GLFW，清理所有剩余的 GLFW 资源。
- `return EXIT_SUCCESS;`：向操作系统报告程序正常结束。

这样便能清理资源并正常退出。现在可以编译并运行程序，按一次空格，就会看到与底本这个阶段相同的黑色窗口。本例明确用黑色清除颜色缓冲，以便每次都能复现：

![](../img/01/03/hellowindow.png)

如果看到一个空空的黑色窗口，就说明你做对了！如果结果不同，或还不清楚怎样把前面的步骤连在一起，可以对照完整源码。编译或链接有问题时，先回到上一节检查链接器选项和 IDE 中配置的头文件目录。[创建窗口参考源码](https://learnopengl.com/code_viewer_gh.php?code=src/1.getting_started/1.1.hello_window/hello_window.cpp)

### 输入

我们同样也希望能够在 GLFW 中实现一些输入控制，这可以通过使用 GLFW 的几个输入函数来完成。我们将会使用 GLFW 的 `glfwGetKey` 函数，它需要一个窗口以及一个按键作为输入。这个函数将会返回 GLFW 为该窗口保存的按键状态。本仓库示例把输入逻辑放在匿名命名空间里的 `process_input` 函数中，让所有的输入代码保持整洁：

```c++
void process_input(GLFWwindow* window) {
    // GLFW: 查询由事件处理更新的按键状态，再设置关闭标志。
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    }
}
```

这里我们检查用户是否按下了退出键（Esc）。如果没有按下，`glfwGetKey` 会返回 `GLFW_RELEASE`。如果用户的确按下了退出键，我们将通过 `glfwSetWindowShouldClose` 把窗口的关闭标志设置为 `GLFW_TRUE`。下一次检查 `while` 循环的条件时，循环就会结束。

接下来，在渲染循环的每次迭代中调用 `process_input(window)`。这就给我们一个非常简单的方式来检测特定的键是否被按下，并在每一帧做出处理。

> **补充**　设置关闭标志后，程序会在下一次判断循环条件时退出循环。窗口由循环结束后的清理代码销毁。

> **进阶（轮询与按键回调）：** **轮询适合按当前状态持续更新，回调适合接收每次按键变化。** 本例用 `glfwGetKey` 检查 Esc，用空格从释放变为按下的边沿切换颜色。很短的按键可能在相邻两次查询之间完成。需要逐次接收时可注册 `glfwSetKeyCallback`，它区分按下、释放和长按产生的重复事件。[GLFW 按键输入](https://www.glfw.org/docs/3.4/input_guide.html#input_key)

### 渲染

我们要把所有的渲染（Rendering）操作放到渲染循环中，因为我们想让这些渲染指令在每次渲染循环迭代的时候都能被执行。为了测试一切都正常工作，我们使用一个自定义的颜色清空屏幕。下面是加入输入处理与清屏后，本仓库示例的完整循环：

```c++
    bool use_color{true};
    bool space_was_pressed{false};
    // GLFW: 窗口关闭按钮和 Esc 使用同一个关闭标志。
    while (glfwWindowShouldClose(window) == GLFW_FALSE) {
        process_input(window);

        const bool space_pressed{glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS};
        if (space_pressed && !space_was_pressed) {
            use_color = !use_color;
        }
        space_was_pressed = space_pressed;

        // OpenGL: glClearColor 只是在 OpenGL 状态机中设置“清屏颜色”，
        // 并不会立即绘制；真正写入颜色缓冲的是下面的 glClear。
        if (use_color) {
            glClearColor(0.10F, 0.14F, 0.18F, 1.0F);
        } else {
            glClearColor(0.0F, 0.0F, 0.0F, 1.0F);
        }

        // OpenGL: GL_COLOR_BUFFER_BIT 表示清空颜色缓冲，也就是当前帧要显示
        // 到窗口中的颜色图像。这里会用 glClearColor 设置的颜色填满它。
        glClear(GL_COLOR_BUFFER_BIT);

        // GLFW/OpenGL: 默认使用双缓冲。先绘制到后缓冲，再将这一帧交给窗口系统。
        glfwSwapBuffers(window);

        // GLFW: 处理系统窗口事件，并触发尺寸变化、键鼠输入等回调。
        glfwPollEvents();
    }
```

为了测试一切都正常工作，我们使用一个自定义的颜色清空屏幕。下面单独看一下清屏的代码：

```c++
        // OpenGL: glClearColor 只是在 OpenGL 状态机中设置“清屏颜色”，
        // 并不会立即绘制；真正写入颜色缓冲的是下面的 glClear。
        if (use_color) {
            glClearColor(0.10F, 0.14F, 0.18F, 1.0F);
        } else {
            glClearColor(0.0F, 0.0F, 0.0F, 1.0F);
        }

        // OpenGL: GL_COLOR_BUFFER_BIT 表示清空颜色缓冲，也就是当前帧要显示
        // 到窗口中的颜色图像。这里会用 glClearColor 设置的颜色填满它。
        glClear(GL_COLOR_BUFFER_BIT);
```

在每个新的渲染迭代开始的时候，我们通常希望先清屏。我们可以通过调用 `glClear` 函数来清空屏幕的颜色缓冲，它接受一个缓冲位掩码来指定要清空的缓冲，可能的缓冲位有 `GL_COLOR_BUFFER_BIT`、`GL_DEPTH_BUFFER_BIT` 和 `GL_STENCIL_BUFFER_BIT`。这些位可以按位或组合。由于现在我们只关心颜色值，所以我们只清空颜色缓冲。

注意，除了 `glClear` 之外，我们还调用了 `glClearColor` 来设置清空屏幕所用的颜色。当调用 `glClear` 函数清除颜色缓冲时，本例整个颜色缓冲都会被填充为 `glClearColor` 所设置的颜色。本例用 `0.10F`、`0.14F` 和 `0.18F` 三个 RGB 分量得到深蓝灰色，alpha 设为 1。按空格可切回黑色，再按一次恢复。

> **重要：** 你应该能够回忆起来我们在 *OpenGL* 这节教程的内容：`glClearColor` 函数是一个**状态设置**函数，而 `glClear` 函数则是一个**状态使用**的函数，它使用了当前的状态来获取应该清除为的颜色。这正是 OpenGL 状态机模型在第一个真实程序里的体现。

下图是底本的彩色清屏效果。本仓库把窗口清成深蓝灰色，打开示例即可看到。

![](../img/01/03/hellowindow2.png)

好了，现在我们已经做好在渲染循环中添加更多渲染调用的准备了。不过这是[下一节](04_hello_triangle.md)的内容了，这一节的内容已经够多了。

[彩色清屏参考源码](https://learnopengl.com/code_viewer_gh.php?code=src/1.getting_started/1.2.hello_window_clear/hello_window_clear.cpp)

## 本仓库示例

本节的示例程序位于 `apps/01_getting_started/01_hello_window/`。完整初始化、视口回调、输入与两种清屏效果均由同一个可执行目标演示。

### 示例流程

**一句话核心：** 先初始化 GLFW 并创建窗口和上下文，再让 GLAD 加载入口，最后进入渲染循环。

下面是本仓库示例的完整流程。

```mermaid
graph TD
    A["main() 启动"] --> B["glfwInit()<br/>初始化 GLFW"]
    B --> C["glfwWindowHint()<br/>请求 OpenGL 3.3 Core 上下文"]
    C --> D["glfwCreateWindow()<br/>创建系统窗口 + OpenGL 上下文"]
    D --> E["glfwMakeContextCurrent()<br/>把上下文设为当前线程上下文"]
    E --> F["gladLoadGLLoader()<br/>从驱动加载 OpenGL 函数指针"]
    F --> G["查询帧缓冲大小<br/>设置视口并注册尺寸回调"]
    G --> H["渲染循环<br/>(处理输入 → 清屏 → 交换缓冲 → 轮询事件)"]
    H --> I["glfwDestroyWindow() + glfwTerminate()<br/>清理并退出"]
```

| 常量 | 值 | 含义 |
| --- | --- | --- |
| `window_width` | `800` | 请求的初始客户区宽度，单位为屏幕坐标 |
| `window_height` | `600` | 请求的初始客户区高度，单位为屏幕坐标 |
| `window_title` | `"OpenGL Lab - Hello Window"` | 窗口标题 |

窗口常量和辅助函数都在同一源文件的匿名命名空间内。窗口宽高传给 `glfwCreateWindow`，视口使用创建之后实际查询到的帧缓冲大小。

### 构建与运行

示例与仓库其他示例一样，使用 Conan 2 + CMake Presets 构建。以默认的 MinGW GCC Debug 工具链为例：

```powershell
conan install . -of build/mingw-gcc-debug -pr:h conan/profiles/mingw-gcc -pr:b conan/profiles/mingw-gcc -s build_type=Debug --build=missing
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug
```

构建完成后运行：

```powershell
.\build\mingw-gcc-debug\apps\01_getting_started\01_hello_window\01_getting_started__01_hello_window.exe
```

> 说明：`conan install` 之后，仓库根目录会生成已被 gitignore 的 `CMakeUserPresets.json`，它是 Conan 自动生成的，负责把 Conan 的 toolchain 接入 CMake 配置流程，不需要手动修改。其他工具链（MSYS2 Clang、MSVC、clang-cl、VS2026）的完整命令见 `docs/build.md`。

### 运行效果与操作

- 窗口标题为 **OpenGL Lab - Hello Window**，初始请求的客户区大小为 800×600。
- 启动时显示深蓝灰色。按空格切到黑色，再按一次恢复。
- 按 **Esc（退出键）** 或点击关闭按钮结束程序。拖动窗口边框改变大小时，回调按新的帧缓冲宽高更新视口。即使只设一个较小的视口，`glClear` 也不会按视口剪裁。本例没有开启剪裁测试，因而会清除整个颜色缓冲。
- 本示例还没有任何着色器与几何体，所以画面里没有任何物体——一个能被清屏颜色填满、能响应 Esc 的窗口，就是"你好，窗口"的全部含义。WASD 移动、鼠标视角、滚轮 FOV 等交互将在后面的相机示例中引入。

## 本章整体回顾

走到这里，入门章节的第一条完整链路已经打通了。把前三节放在一起看：

| 章节 | 解决的问题 | 本节的落点 |
| --- | --- | --- |
| 01 OpenGL | 规范、状态机、对象是什么 | `glClearColor`/`glClear` 的设置与使用 |
| 02 创建窗口 | 环境怎么搭、库从哪里来 | Conan 装好 GLFW/GLAD，链接目标就绪 |
| 03 你好，窗口 | 程序怎么真正跑起来 | 六步初始化 + 渲染循环 + Esc 退出 |

**GLFW** 提供窗口、上下文和事件，**GLAD** 负责加载实际的 OpenGL 入口，**OpenGL** 处理渲染状态、视口和缓冲清除。应用按这些接口要求的顺序调用它们。

下一节我们将创建第一个真正的 OpenGL 对象——顶点缓冲（VBO）和顶点数组对象（VAO），并绘制出第一个三角形。

---

下一节：[你好，三角形](04_hello_triangle.md)
