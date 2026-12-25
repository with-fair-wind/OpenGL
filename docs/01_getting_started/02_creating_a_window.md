# 创建窗口：准备环境与 OpenGL 上下文

| 项目 | 内容 |
| --- | --- |
| 原文 | [Creating a window](https://learnopengl.com/Getting-started/Creating-a-window) |
| 作者 | JoeyDeVries |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/01%20Getting%20started/02%20Creating%20a%20window/) |
| 翻译 | gjy_1992, Krasjet |
| 校对 | 暂未校对 |

> **译注：** 注意，由于作者更新了教程，之前本节使用的 GLEW 库改为了 GLAD。原来的 GLEW 配置步骤仍保留在历史存档中，有需要的读者可以查阅。[编译和链接 GLEW](https://learnopengl-cn.github.io/legacy/#glew)

在我们画出出色的效果之前，首先要做的就是创建一个 OpenGL 上下文（Context）和一个用于显示的窗口。然而，这些操作在每个系统上都是不一样的，OpenGL 有意将这些操作抽象（Abstract）出去。这意味着我们不得不自己处理创建窗口、创建 OpenGL 上下文以及处理用户输入。

幸运的是，有一些库已经提供了我们所需的功能，其中一部分是特别针对 OpenGL 的。这些库节省了我们书写操作系统相关代码的时间，提供给我们一个窗口和一个 OpenGL 上下文用来渲染。常见的几个库有 GLUT、SDL、SFML 和 GLFW。在教程里我们将使用 **GLFW**。你可以随意选用其他类似的库，并按照它的文档配置。

**一句话核心：GLFW 是一个 C 库，提供创建窗口和上下文、设置窗口属性、读取输入等入门所需的接口。**

### 职责边界：谁负责什么

窗口、上下文的创建和输入事件由各平台的窗口系统接口处理。OpenGL 核心 API 从已有上下文中的渲染状态讲起，GLFW 把各平台的窗口和上下文操作封装为同一套接口。

| 组件 | 职责 | 属于 |
| --- | --- | --- |
| OpenGL | 规定图形渲染函数的行为（规范） | 一份文档 |
| OpenGL 实现 | 执行 OpenGL 命令 | 驱动或软件实现 |
| GLFW | 创建窗口、创建 OpenGL 上下文、处理输入 | 第三方 C 库 |
| 应用程序 | 调用以上 API 完成渲染 | 你的代码 |

窗口是操作系统相关的资源。Windows 一般用 Win32 创建窗口、用 WGL 管理 OpenGL 上下文。Linux 可用 X11/GLX、X11/EGL 或 Wayland/EGL，具体路径取决于构建和平台。macOS 的 GLFW 后端使用 Cocoa 和 NSOpenGLContext。[GLFW 上下文指南](https://www.glfw.org/docs/3.4/context_guide.html)

```mermaid
graph LR
    A["你的应用程序"] --> B["GLFW<br/>(窗口 / 上下文 / 输入)"]
    B --> C["操作系统<br/>(Win32 / X11 / Cocoa)"]
    A --> D["GLAD<br/>(运行时加载 OpenGL 函数)"]
    D --> E["显卡驱动<br/>(OpenGL 实现)"]
    E --> F["GPU"]
```

## GLFW

GLFW 是一个 C 语言库，它允许用户创建 OpenGL 上下文、定义窗口参数以及处理用户输入，对我们来说这就够了。

> **补充（客户端 API）**　GLFW 也支持 OpenGL ES，还可以为 Vulkan 应用创建不带客户端 API 上下文的窗口。本教程使用桌面 OpenGL。

本节和下一节的目标是把 GLFW 环境配好、能够跑起来，并保证它正确创建了 OpenGL 上下文并显示出一个简单的窗口来让我们随意使用。这篇教程会一步步教你如何获取、编译、链接 GLFW 库。图中使用的是 Microsoft Visual Studio 2019 IDE。如果你用的是其它版本，请选择本机已安装的生成器与工具集，再按相同的顺序配置。

> **进阶（多窗口与共享资源）：** **每个有 OpenGL 上下文的 GLFW 窗口都可以单独渲染。** 新窗口默认可见，可通过 `GLFW_VISIBLE` 创建隐藏窗口。创建时给 `share` 传入已有窗口，可以共享缓冲、纹理等对象，当前绑定和视口仍各自独立。事件可以统一处理，绘制时切换到相应上下文，再为对应窗口交换缓冲。[GLFW 上下文指南](https://www.glfw.org/docs/3.4/context_guide.html)

## 构建 GLFW

GLFW 可以从它官方网站的[下载页](https://www.glfw.org/download.html)上获取。下载页也为部分工具链提供预编译好的二进制版本和相应的头文件，但是为了完整性我们将从编译源代码开始。所以我们需要下载**源代码包**。

> **注意：** 本教程中，我们将采用 64 位构建所有的库。因此如果您使用的是预编译的二进制文件，请确保你下载的是 64 位的二进制文件。

下载源码包之后，将其解压并打开。我们只需要里面的这些内容：

- 编译生成的库
- **include** 文件夹

从源代码编译，可以按自己的操作系统、CPU 架构、编译器和构建配置生成 GLFW。预编译的二进制库并非总是提供；选用时应确认它和应用的工具链与架构匹配。由于大家使用的 IDE 与构建系统不同，同一份项目或解决方案文件可能无法直接使用。过去需要把给定的源文件和头文件手工加到工程中，CMake 可以根据一份构建配置生成所需的工程文件。

### CMake

**一句话核心：CMake 是工程文件生成工具——你用一份 CMake 脚本描述"这个工程需要哪些源文件、链接哪些库"，它帮你生成对应 IDE/构建系统的工程文件。**

CMake 根据项目里的构建脚本和你选择的生成器，生成 Visual Studio 工程文件或 Ninja 构建文件等。早期教程还列举了 Code::Blocks 和 Eclipse。从 CMake 3.27 起，相关的[额外生成器](https://cmake.org/cmake/help/latest/manual/cmake-generators.7.html#extra-generators)已被弃用。下面以 GLFW 源码为例，先生成 Visual Studio 2019 工程，再编译它。首先，我们需要从[这里](https://cmake.org/download/)下载安装 CMake。

当 CMake 安装成功后，你可以选择从命令行或者 GUI 启动 CMake，由于我们不想让事情变得太过复杂，我们选择用 GUI。CMake 需要一个源代码目录和一个存放编译结果的目标文件目录。源代码目录我们选择 GLFW 的源代码的根目录，然后我们新建一个 *build* 文件夹，选中作为目标目录。

![](../img/01/02/cmake.png)

在设置完源代码目录和目标目录之后，点击 **Configure（配置）** 按钮，让 CMake 读取设置和源代码。我们接下来需要选择工程的生成器，由于我们使用的是 Visual Studio 2019，我们选择 **Visual Studio 16 2019**，目标平台选 **x64**。CMake 会显示可选的编译选项用来配置最终生成的库。这里我们编译静态库，保持 `BUILD_SHARED_LIBS=OFF`，再点击 **Configure（配置）** 确认设置。保存之后，点击 **Generate（生成）** 按钮，生成的工程文件会在你的 **build** 文件夹中。[GLFW 编译指南](https://www.glfw.org/docs/3.4/compile_guide.html)

### 编译

在 **build** 文件夹里可以找到 **GLFW.sln** 文件，用 Visual Studio 2019 打开。确认平台是 **x64** 并选中 **Debug** 后，点击 **Build Solution（生成解决方案）**。这套 Visual Studio 静态库配置通常在 `build/src/Debug` 生成 `glfw3.lib`。若切换到 Release，应使用对应配置的库，生成器不同也可能改变输出位置。

库生成完毕之后，我们需要让 IDE 知道库和头文件的位置。有两种方法：

1. 找到 IDE 或者编译器的 **/lib** 和 **/include** 文件夹，添加 GLFW 的 **include** 文件夹里的文件到 IDE 的 **/include** 文件夹里去。用类似的方法，将 **glfw3.lib** 添加到 **/lib** 文件夹里去。虽然这样能工作，但这不是推荐的方式，因为这样会让你很难去管理库和 include 文件，而且重新安装 IDE 或编译器可能会导致这些文件丢失。
2. 推荐的方式是建立一个新的目录包含所有的第三方库文件和头文件，并且在你的 IDE 或编译器中指定这些文件夹。我个人会使用一个单独的文件夹，里面包含 **Libs** 和 **Include** 文件夹，在这里存放 OpenGL 工程用到的所有第三方库和头文件。这样我的所有第三方库都在同一个位置（并且可以共享至多台电脑）。然而这要求你每次新建一个工程时都需要告诉 IDE/编译器在哪能找到这些目录。

完成上面步骤后，我们就可以使用 GLFW 创建我们的第一个 OpenGL 工程了！

## 我们的第一个工程

首先，打开 Visual Studio，创建一个新的项目。如果 VS 提供了多个选项，选择 Visual C++，然后选择 **Empty Project（空项目）**（别忘了给你的项目起一个合适的名字）。由于前面构建的是 64 位的库，如果新项目当前选中了 x86，就在 Debug 旁边的下拉列表把它切换到 x64，再核对构建配置：

![](../img/01/02/x64.png)

现在我们终于有一个空的工作空间了，开始创建我们第一个 OpenGL 程序吧！

## 链接

**一句话核心：头文件让编译器知道接口的声明，链接器根据库中的定义解析调用，生成可执行文件。**

为了使我们的程序使用 GLFW，我们需要把 GLFW 库**链接**（Link）进工程。这可以通过在链接器的设置里指定我们要使用 **glfw3.lib** 来完成，但是由于我们将第三方库放在另外的目录中，我们的工程还不知道在哪寻找这个文件。于是我们首先需要将我们放第三方库的目录添加进设置。

要添加这些目录（需要 VS 搜索库和 include 文件的地方），我们首先进入 Project Properties（工程属性，在解决方案窗口里右键项目），然后选择 **VC++ Directories（VC++ 目录）** 选项卡（如下图）。在下面的两栏添加目录：

![](../img/01/02/vc_directories.png)

这里你可以把自己的目录加进去，让工程知道到哪去搜索。你需要手动把目录加在后面，也可以点击需要的位置字符串，选择 **\<Edit..\>** 选项，之后会出现类似下面这幅图的界面，图是选择 **Include Directories（包含目录）** 时的界面：

![](../img/01/02/include_directories.png)

这里可以添加任意多个目录，IDE 会从这些目录里寻找头文件。所以只要你将 GLFW 的 **Include** 文件夹加进路径中，你就可以使用 `<GLFW/glfw3.h>` 来引用头文件。库文件夹也是一样的。

现在 VS 可以找到所需的所有文件了。最后需要在 **Linker（链接器）** 选项卡里的 **Input（输入）** 选项卡里添加 **glfw3.lib** 这个文件：

![](../img/01/02/linker_input.png)

要链接一个库我们必须告诉链接器它的文件名。库名字是 **glfw3.lib**，我们把它加到 **Additional Dependencies（附加依赖项）** 字段中（手动输入或使用编辑对话框都可以）。这样链接器就能用 GLFW 的库解析程序里的调用。除了 GLFW 之外，还要考虑如何链接系统的 OpenGL 库，但这个库可能因为系统的不同而有一些差别。

> **补充（GLFW 动态库）：** 选择 DLL 版时链接导入库 `glfw3dll.lib`，在包含头文件前定义 `GLFW_DLL`，并让系统能在运行时找到 `glfw3.dll`，例如将它放在可执行文件旁。[GLFW 3.4 应用构建指南](https://www.glfw.org/docs/3.4/build_guide.html)

### Windows 上的 OpenGL 库

如果你使用 Windows，Windows SDK 已经提供 `opengl32.lib`。需要直接链接由系统导出的 OpenGL 函数时，把它添加到链接器的附加依赖项。值得注意的是，64 位和 32 位的导入库名字同样是 `opengl32.lib`，Visual Studio 按目标架构选择相应文件。后面通过 GLFW 和 GLAD 在运行时查询入口，本仓库示例由 CMake 处理依赖。[Windows OpenGL 函数地址查询](https://learn.microsoft.com/en-us/windows/win32/api/wingdi/nf-wingdi-wglgetprocaddress)

### Linux 上的 OpenGL 库

在 Linux 下直接链接桌面 OpenGL 时，可以将 `-lGL` 加到链接器设置里。如果找不到相应的库，需要按发行版安装 OpenGL 开发包。GLFW 还需要哪些窗口系统依赖，取决于构建时启用的后端。

手工验证 GLFW 头文件可见时，可以先在一个独立源文件中写下这条包含指令。下节同时包含 GLAD 时会把 GLAD 放在 GLFW 前面。

```c++
#include <GLFW/glfw3.h>
```

> **重要：** 历史 X11 构建曾手工列出 `-lglfw3 -lGL -lX11 -lpthread -lXrandr -lXi -ldl`。使用安装好的 GLFW 3.4 时，可让 CMake 的 `glfw` 目标提供依赖，或用 `pkg-config --cflags --libs glfw3` 取得编译和链接参数。静态链接时用 `--static` 查询额外依赖。若直接调用系统 OpenGL 导出，链接时另加 `-lGL` 或使用 CMake 的 `OpenGL::GL`。[GLFW 3.4 Unix 链接指南](https://www.glfw.org/docs/3.4/build_guide.html#build_link_pkgconfig)

GLFW 的安装与配置就到此为止。

## GLAD

**一句话核心：GLAD 用平台提供的查询函数取得 OpenGL 入口地址，并填入程序使用的函数指针。**

到这里还没有结束，我们仍然还有一件事要做。OpenGL 规范定义了函数的接口，具体实现由驱动或其它实现提供。许多函数的地址要在运行时查询，应用需要把得到的地址保存为函数指针，供以后调用。查询方法因平台而异。例如，Windows 上通常需要通过 `wglGetProcAddress` 查询较新的 OpenGL 入口。下面用 GLFW 提供的查询函数演示同一过程：

独立概念示例（不是 `apps/` 源码摘录；需结合本节说明的上下文使用）：

```c++
// 前提：当前线程已有有效的 OpenGL 上下文；所需类型由 GLAD/GLFW 头文件声明。
// GLFW 负责处理各平台的函数地址查询，本段仅演示手动加载一个函数。
using gen_buffers_function = void(APIENTRY*)(GLsizei, GLuint*);
const auto generate_buffers{
    reinterpret_cast<gen_buffers_function>(glfwGetProcAddress("glGenBuffers"))};
if (generate_buffers == nullptr) {
    std::cerr << "Cannot load glGenBuffers\n";
    return EXIT_FAILURE;
}
GLuint buffer{};
generate_buffers(1, &buffer);
```

可以看到，为了调用一个函数，我们已经写了不少代码。如果每个要用的 OpenGL 函数都得查地址、核对签名和检查结果，代码就会非常繁琐。幸运的是，GLAD 可以帮我们完成这些重复的工作。[GLFW 上下文接口](https://www.glfw.org/docs/3.4/group__context.html)

### 分层解释：为什么函数地址必须运行时查询

这里用一张图把"规范 → 实现 → 加载"的关系串起来：

```text
规范文档             显卡驱动               你的程序
glGenBuffers         NVIDIA: 0x7FFA...      glGenBuffers 只是声明
应该做什么    ──▶    AMD:   0x6AB2...  ──▶  实际地址要运行时查询
                     Intel:  0x3D19...     ↓
                                           GLAD 用 glfwGetProcAddress
                                           把真实地址填入函数指针
```

- **编译期**：头文件声明函数类型，让编译器检查参数及调用约定。
- **运行期**：GLFW 根据当前上下文选择查询后端。Windows 上可能查 WGL 或系统库的导出，Linux 上可能经 GLX 或 EGL 查询。
- **GLAD**：把上面这套繁琐的查询过程自动化。`gladLoadGLLoader(...)` 按生成配置和当前上下文支持情况填充函数指针。加载成功不表示任意版本、任意扩展的 `gl*` 入口都可用。

> **常见误解：** 引入 `<glad/glad.h>` 后，`glGenBuffers` 就可以调用。头文件提供声明和 GLAD 的入口映射，应用完成运行时加载后才可以通过有效的函数指针调用实现。

### 配置 GLAD

GLAD 是一个[开源](https://github.com/Dav1dde/glad)的加载器生成工具，它能解决我们上面提到的那个繁琐的问题。它的配置方式是通过在线服务选择所用的 API、版本、配置和扩展，然后生成相应的声明与加载代码。下面使用和本仓库示例匹配的 GLAD 1。[GLAD v0.1.36 源码](https://github.com/Dav1dde/glad/tree/v0.1.36)

打开 [GLAD 1 的在线服务](https://glad.dav1d.de/)，将语言（Language）设置为 **C/C++**，在 API 选项中，选择 OpenGL（gl）的 **3.3** 版本。之后将模式（Profile）设置为 **Core**，并且保证选中了 **生成加载器**（Generate a loader）选项。现在可以先（暂时）忽略扩展（Extensions）中的内容。都选择完之后，点击 **生成**（Generate）按钮来生成源文件和头文件。

GLAD 会提供一个压缩包，包含 `glad` 和 `KHR` 头文件目录，以及 `glad.c`。保持压缩包中的目录结构，将同时包含 `glad/` 和 `KHR/` 的上级目录 `include/` 加入工程的头文件搜索路径，再把 `src/glad.c` 加入工程，作为 C 源文件编译并链接。

> **本仓库配置：** Conan 提供 `glad/0.1.36` 的头文件和已编译加载器，通过 `glad::glad` 链接。经核查，当前 MinGW GCC Debug 包的头文件按 OpenGL 3.3 compatibility 生成。应用创建的上下文由 GLFW 的窗口提示决定，本章请求并实际使用 3.3 Core，只依赖其支持的入口。

经过前面这些步骤，就可以在源文件顶部加上下面的包含指令，检查工程能否找到 GLAD 的头文件。

```c++
#include <glad/glad.h>
```

现在单独编译这个源文件，应该不会提示找不到 GLAD 头文件的错误。到这里我们就已经准备好继续学习下一节，去真正使用 GLFW 和 GLAD 来设置 OpenGL 上下文并创建一个窗口了。记得确保你的头文件和库文件的目录设置正确，以及链接器里引用的库文件名正确。如果仍然遇到错误，可以参考附加资源中的例子。

> **补充（编译与链接）**　单独编译这个源文件只能检查头文件是否可用。现在的空工程还没有应用程序入口。如果这时生成整个可执行程序，链接器可能报告[找不到入口点](https://learn.microsoft.com/en-us/cpp/error-messages/tool-errors/linker-tools-error-lnk1561?view=msvc-170)。下一节加入 `main` 后，再生成并运行整个程序。

## 附加资源

- [GLFW: Window Guide](https://www.glfw.org/docs/3.4/window_guide.html)：GLFW 官方的配置 GLFW 窗口的指南。
- [Building applications](http://www.opengl-tutorial.org/miscellaneous/building-your-own-c-application/)：提供了很多编译或链接相关的信息和一大列错误及对应的解决方案。
- [GLFW with Code::Blocks](https://wiki.codeblocks.org/index.php?title=Using_GLFW_with_Code::Blocks) 介绍如何在 Code::Blocks 中配置头文件和链接库。文中使用旧版 `GL/glfw.h`，本章使用 GLFW 3 的 `GLFW/glfw3.h`。
- [Running CMake](https://cmake.org/runningcmake/)：简要的介绍如何在 Windows 和 Linux 上使用 CMake。
- [Writing a build system under Linux](https://learnopengl.com/demo/autotools_tutorial.txt) 由 Wouter Verhelst 撰写，演示在 Linux 上用 Autotools 为教程示例编写 `configure.ac` 和 `Makefile.am`。其中使用 GLEW，本仓库使用 GLAD。
- [Polytonic/Glitter](https://github.com/Polytonic/Glitter)：一个简单的样板项目，它已经提前配置了所有相关的库；如果你想要很方便地搞到一个 LearnOpenGL 教程的范例工程，这也是很不错的。

## 仓库补充：用 Conan 2 统一管理第三方库

上面这套"下载源码 → 用 CMake 生成工程 → 手动配置 include/lib 路径 → 手动写链接器依赖"的流程，是 LearnOpenGL 原教程基于 Visual Studio 手工配置的路线。本仓库把它换成了 **Conan 2 + CMake Presets** 的自动化路线，原理完全一致，只是把"手工下载和链接"这一步交给了工具：

- **Conan 2 负责解析并准备第三方库**。仓库根目录的 `conanfile.py` 声明了 GLFW、GLAD、GLM、stb、Assimp 和 FreeType，其中空窗口目标直接链接 GLFW、GLAD 和 GLM。Conan 可复用可用的二进制包；`--build=missing` 让它在缺少对应配置的包时尝试从源码构建。CMakeDeps 生成供 `find_package` 读取的包配置，CMakeToolchain 提供构建设置。
- **CMake Presets 负责配置与构建**。项目根目录的 `CMakePresets.json` 定义了多种工具链的 preset（MinGW GCC、MSYS2 Clang、MSVC、clang-cl 等，各有 Debug/Release）。仓库的配置预设用 `CMAKE_TOOLCHAIN_FILE` 指向 `conan install` 生成的 `conan_toolchain.cmake`。安装依赖时指定的输出目录必须和预设里的路径一致。Conan 另外生成的 `CMakeUserPresets.json` 用于引入它自己的预设，已被 Git 忽略。
- **CMake 目标负责传递依赖信息**。空窗口的叶子 `CMakeLists.txt` 链接 `glad::glad`、`glfw` 和 `glm::glm-header-only`。目标提供其头文件路径和需要传给链接器的信息，本仓库通过这些目标配置依赖。

以默认的 MinGW GCC Debug preset 为例，完整的构建命令只有三步：

```powershell
conan install . -of build/mingw-gcc-debug -pr:h conan/profiles/mingw-gcc -pr:b conan/profiles/mingw-gcc -s build_type=Debug --build=missing
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug
```

其它工具链和构建配置见[构建指南](../build.md)。把这条流程与手工配置对应起来看：Conan 准备匹配的依赖，CMake 生成构建规则，再按目标声明编译和链接应用。

## 本章整体回顾

这一节解决的是"程序跑起来之前"的所有问题。回顾全章，你其实搭建了这样一条链路：

```text
conan install (下载 / 构建 glfw、glad、glm、stb)
      ↓
cmake --preset (配置：生成工程文件，找到所有库)
      ↓
cmake --build  (编译 + 链接：把代码和库拼成可执行文件)
      ↓
main.cpp       (include glad/glfw3.h，创建窗口与上下文)
```

原教程手工完成的"下载 GLFW 源码 → CMake 生成 VS 工程 → 配置 include/lib 目录 → 链接器添加 glfw3.lib 和 opengl32.lib → 用 GLAD 在线服务生成加载器"，在本仓库中全部由 Conan 2 和 CMake Presets 接管。理解本章的意义在于：**你知道每一步在做什么、为什么需要它**，这样无论工具如何自动化，你都能定位问题——比如 `undefined reference` 是链接问题，`Failed to initialize GLAD` 是运行时加载问题。

下一节，我们将第一次真正写出完整的程序：初始化 GLFW、创建窗口与上下文、初始化 GLAD，并跑起渲染循环。

---

下一节：[你好，窗口](03_hello_window.md)
