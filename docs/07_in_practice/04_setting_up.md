# 准备工作

| 项目 | 信息 |
| --- | --- |
| 原文 | [Setting up](https://learnopengl.com/In-Practice/2D-Game/Setting-up) |
| 作者 | Joey de Vries |
| 翻译 | [ZMANT](https://github.com/Itanq) |
| 校对 | Krasjet |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/06%20In%20Practice/2D-Game/02%20Setting%20up/) |
| 本仓库示例 | [`07_in_practice__04_setting_up`](../../apps/07_in_practice/04_setting_up/main.cpp) |

> **中文底本原注：** 本节暂未进行完全的重写，错误可能会很多。如果可能的话，请对照原文进行阅读。如果有报告本节的错误，将会延迟至重写之后进行处理。

在开始真正写游戏机制之前，我们首先需要配置一个简单的框架，用来组织这个游戏。这个游戏将会用到几个第三方库，它们的大多数都已经在前面的教程中介绍过了。在需要用到新的库的时候，我会作出适当的介绍。

首先，我们定义一个所谓的**超级**(Uber)游戏类，它会包含所有相关的渲染和游戏代码。这个游戏类的主要作用是（简单）管理你的游戏代码，同时将窗口代码与游戏逻辑解耦。这样子的话，你就可以把相同的类迁移到完全不同的窗口库（比如SDL或SFML）而不需要做太多的工作。

> **重要：** 把游戏或图形代码组织到类与对象中有成千上万种方式。在这个系列教程中你所看到的仅是其中的一种。如果你觉得能有更好的方式进行实现，你可以尝试改进我的这个实现。

这个游戏类封装了一个初始化函数、一个更新函数、一个处理输入函数以及一个渲染函数：

以下 C++ 代码都摘自[本例的 `main.cpp`](../../apps/07_in_practice/04_setting_up/main.cpp)。先看 `game` 的声明。两页共用这个对象，第 1 页只清屏，第 2 页用一张纹理来检查输入、更新和绘制。

```cpp
/** @brief 游戏只认识动作，无需知道 GLFW 的键值和窗口类型。 */
enum action { left, right, reset, toggle_preview, action_count };

/** @brief 将输入、状态更新与渲染分开，使窗口和游戏可以分别修改。 */
class game {
public:
    game(int width, int height) : width{width}, height{height} {}
    game(const game&) = delete;
    game& operator=(const game&) = delete;
    ~game();

    game_state state{game_state::active};
    std::array<bool, action_count> keys{};
    bool preview{false};

    void init();
    void process_input();
    void update(float dt);
    void render() const;

private:
    const int width;
    const int height;
    resource_manager resources;
    GLuint vao{};
    GLint center{-1};
    float offset{};
    float direction{};
    /** @brief 预览图半边长，单位为逻辑像素。 */
    static constexpr float half_size{128.0F};
};
```

这个类应该包含了所有在一个游戏类中会出现的东西。我们通过给定一个宽度和高度（对应于游戏画布的逻辑分辨率）来初始化这个游戏，使用`init`函数来加载着色器、纹理，并初始化游戏状态。我们可以通过调用`process_input`函数，并使用存储在`keys`数组里的数据来处理输入。并且在`update`函数里面我们可以更新游戏状态（比如玩家/球的移动）。最后，我们还可以调用`render`函数来对游戏进行渲染。注意，我们将运动逻辑与渲染逻辑分开了。

这个`game`类同样封装了一个叫做`state`的变量，它的类型是**game_state**，定义如下：

```cpp
/** @brief 本节从活动状态开始。菜单和胜利状态留给后续章节。 */
enum class game_state { active, menu, win };
```

这个枚举可以帮助我们跟踪游戏的当前状态。这样的话我们就可以根据当前游戏的状态来决定渲染或处理不同的元素(Item)了（比如当我们在游戏菜单界面的时候就可能需要渲染和处理不同的元素了）。

在原例的这个阶段，游戏类的几个函数体还是空的，因为我们还没有写游戏的实际代码。这里是`Game`类的[头文件](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/game_setting-up.h)和[代码文件](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/game_setting-up)。

**处理输入时记下想做什么，更新时改变游戏状态，渲染时把当前状态画出来。** 例如第 2 页按住 D，按键回调记下向右的动作。`process_input` 得到方向，`update` 用这一帧经过的时间计算位移，`render` 才把位置交给着色器。这里沿用 `active` 初态，`menu` 和 `win` 仅是预留的游戏状态，切换预览不会切换游戏状态。

```mermaid
flowchart TD
    A[建立当前上下文并加载函数] --> B[初始化游戏和资源]
    B --> C[轮询窗口事件]
    C --> D[处理输入]
    D --> E[按帧间隔更新状态]
    E --> F[清屏和渲染]
    F --> G[交换缓冲]
    G --> C
    C -->|退出| H[释放游戏资源]
    H --> I[销毁窗口并终止 GLFW]
```

GLFW 只出现在窗口和输入这一侧。它提供的按键编号在回调里转换为动作，时间也由调用方传入。这样换一个窗口库时，`game` 仍能沿用原来的输入和更新函数。

## 工具类

因为我们正在开发一个大型应用，所以我们将不得不频繁地重用一些OpenGL的概念，比如纹理和着色器等。因此，为这两个元素创建一个更加易用的接口也是情理之中的事了，就像在我们前面教程中创建的那个着色器类一样。

着色器类会接受两个或三个（如果有几何着色器）字符串，编译各阶段并链接出一个着色器程序（如果失败的话则生成错误信息）。这个着色器类也包含很多工具(Utility)函数来帮助快速设置uniform值。纹理类会接受一个字节(Byte)数组以及宽度和高度，并（根据设定的属性）生成一个2D纹理图像。同样，这个纹理类也会封装一些工具函数。

我们并不会深入讨论这些类的实现细节，因为学到这里你应该可以很容易地理解它们是如何工作的了。出于这个原因，你可以在下面找到它们的头文件和代码文件，都有详细的注释：

- **着色器**：[头文件](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/shader.h)，[代码](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/shader)
- **纹理**：[头文件](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/texture.h)，[代码](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/texture)

如果代码查看器无法打开，还可以参阅[英文仓库中的着色器、纹理和资源管理器](https://github.com/JoeyDeVries/LearnOpenGL/tree/master/src/7.in_practice/3.2d_game/0.full_source)。这个目录对应系列完成后的版本，包含后面几节才会用到的代码。

注意当前的纹理类仅是为2D纹理设计的，但你很容易就可以将其扩展至更多的纹理类型。

本例中的 `shader` 接受顶点和片段着色器的源码。有几何阶段时再传入第三段源码。`attach` 负责逐段编译，所有阶段编译成功才请求链接。使用程序之前还要查询链接状态。如果顶点和片段阶段对同名 uniform 的类型声明不一致，即使两个阶段都能编译，链接仍会失败。

```cpp
    shader(const std::string& vertex, const std::string& fragment, const char* geometry) {
        // OpenGL: 先创建程序，任一阶段编译失败时连同已附加的阶段一并释放。
        program = glCreateProgram();
        if (!program)
            throw std::runtime_error{"Cannot create program"};
        try {
            attach(GL_VERTEX_SHADER, vertex.c_str());
            attach(GL_FRAGMENT_SHADER, fragment.c_str());
            if (geometry)
                attach(GL_GEOMETRY_SHADER, geometry);
            // OpenGL: 链接时检查各阶段之间的接口。
            glLinkProgram(program);
            GLint linked{};
            // OpenGL: 链接失败需要单独查询状态和日志。
            glGetProgramiv(program, GL_LINK_STATUS, &linked);
            if (linked != GL_TRUE) {
                std::array<char, 2048> log{};
                // OpenGL: 提供链接器的诊断信息。
                glGetProgramInfoLog(program, static_cast<GLsizei>(log.size()), nullptr, log.data());
                throw std::runtime_error{std::string{"Link failed: "} + log.data()};
            }
        } catch (...) {
            // OpenGL: 构造失败时不会调用本对象的析构函数。
            glDeleteProgram(program);
            throw;
        }
    }
```

`texture_2d` 接受已经解码的像素。资源管理器把输入统一成每个像素四字节的 RGBA，再交给下面的构造函数。这里只有第 0 级纹理，缩小过滤选用 `GL_LINEAR`，不会要求额外的多级渐远纹理。

```cpp
    texture_2d(int width, int height, const unsigned char* pixels) {
        // OpenGL: 创建纹理并将后续操作指向它。
        glGenTextures(1, &id);
        bind();
        // OpenGL: 每像素四字节，与本例的默认解包对齐一致。
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE,
                     pixels);
        // OpenGL: 只使用第 0 级，在图像边缘停止重复。
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        // OpenGL: 上传失败时回收名称，阻止资源进入缓存。
        if (glGetError() != GL_NO_ERROR || !id) {
            glDeleteTextures(1, &id);
            throw std::runtime_error{"Texture upload failed"};
        }
    }
```

## 资源管理

尽管着色器与纹理类的函数本身就很棒了，调用它们时仍然需要一个字节数组或一些字符串。我们可以很容易将文件加载代码嵌入到它们自己的类中，但这稍微有点违反了**单一职责原则**(Single Responsibility Principle)，即这两个类应当分别关注纹理或者着色器本身，而不是它们的文件加载机制。

出于这个原因，我们通常会用一个更加有组织的方法（译注：来实现文件的加载），就是创建一个叫作**资源管理器**的对象，专门加载游戏相关的资源。创建一个资源管理器有多种方法。本节原例选择使用一个静态资源管理器，在整个工程中都可以使用。它封装了所有已加载的资源以及一些相关的加载功能。

使用静态成员来管理资源有很多优点也有很多缺点。好处是调用方便，主要的缺点是各处共享同一份状态，资源的构造与析构时机也更难控制。不过，对于我们这种小项目来说，这些问题也是很容易处理的。

原文把这种做法称为单例（Singleton）。看一下[原例的实现](https://github.com/JoeyDeVries/LearnOpenGL/blob/master/src/7.in_practice/3.2d_game/0.full_source/resource_manager.cpp)，可以看到资源保存在静态映射表里，调用者直接使用静态函数。共享一份缓存并不要求构造一个唯一的管理器对象。本例让 `game` 持有一份 `resource_manager`，同一个游戏里的各处仍然可以按名字取回资源。

和其它类的文件一样，这个资源管理器的代码如下：

- **资源管理器**：[头文件](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/resource_manager.h)，[代码](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/resource_manager)

在本例中，这两个映射表分别保存程序和纹理。名字只在各自的表内有意义。

```cpp
    std::map<std::string, shader> shaders;
    std::map<std::string, texture_2d> textures;
```

**文件中的源码要完整地送到编译器。** 假设在一段正确的着色器后面又写了一行错误的代码，但编译器始终没有报错。排查时可以从文件和内存两端检查这行代码有没有到达驱动。

- 读文件时，Windows 的[文本模式](https://learn.microsoft.com/en-us/cpp/c-runtime-library/file-translation-constants?view=msvc-170)可能把 Ctrl+Z（`0x1A`）当成文件结尾。`read_source` 用二进制模式读取，再把 CRLF 和 LF 行尾统一为换行符。
- 提交源码时，本例调用 `glShaderSource` 的最后一个参数是 `nullptr`。按 [OpenGL 3.3 Core 规范](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)中 `ShaderSource` 的约定，字符串到第一个零字节结束。文件中间的 NUL（`0x00`）会使后面的内容无法送达编译器。

因此，本例的 `read_source` 遇到这两个字节会直接报告文件路径和行号。空文件也会在编译前报错。普通 GLSL 语法错误仍然交给编译器诊断。

```cpp
std::string read_source(const std::filesystem::path& path) {
    // Windows: 用二进制模式读取，避免 Ctrl+Z 被当成文件结尾。
    std::ifstream input{path, std::ios::binary};
    if (!input.is_open()) {
        throw std::runtime_error{"Cannot open shader: " + path.string()};
    }
    std::string source;
    std::string line;
    std::size_t line_number{};
    while (std::getline(input, line)) {
        ++line_number;
        // OpenGL: glShaderSource 使用零结尾字符串，内嵌 NUL 会截断后面的源码。
        if (line.contains('\0') || line.contains('\x1A')) {
            throw std::runtime_error{path.string() + ": invalid shader byte at line " +
                                     std::to_string(line_number)};
        }
        if (line.ends_with('\r'))
            line.pop_back();
        source += line;
        source += '\n';
    }
    if (input.bad() || !input.eof() || source.empty()) {
        throw std::runtime_error{"Empty or unreadable shader: " + path.string()};
    }
    return source;
}
```

先检查名字是否已经使用过。如果有，就返回先前加载的对象。如果没有，就用 `read_source` 读入文件。在映射表里直接构造 `shader`，构造成功才会留下新条目。

```cpp
    /** @brief 首次请求时读文件、编译和链接。传入空指针可省略几何阶段。 */
    const shader& load_shader(const std::filesystem::path& vertex,
                              const std::filesystem::path& fragment,
                              const std::filesystem::path* geometry, const std::string& name) {
        if (const auto it{shaders.find(name)}; it != shaders.end())
            return it->second;
        const auto vs{read_source(vertex)};
        const auto fs{read_source(fragment)};
        const std::string gs{geometry ? read_source(*geometry) : ""};
        try {
            return shaders.try_emplace(name, vs, fs, geometry ? gs.c_str() : nullptr).first->second;
        } catch (const std::exception& error) {
            std::cerr << "Shader " << name << ": " << vertex << ", " << fragment;
            if (geometry)
                std::cerr << ", " << *geometry;
            std::cerr << '\n';
            throw;
        }
    }

    /** @brief 只读取已有程序，避免拼错名字时默认插入空对象。 */
    const shader& get_shader(const std::string& name) const {
        return shaders.at(name);
    }
```

纹理的加载也是一样。这里把图片交给 stb_image 解码。拿到的字节数组由智能指针管理，在 `texture_2d` 上传完像素后就可以释放，映射表里的纹理仍然有效。

```cpp
    /** @brief 解码到统一的 RGBA 布局，同名纹理只上传一次。 */
    const texture_2d& load_texture(const std::filesystem::path& path, const std::string& name) {
        if (const auto it{textures.find(name)}; it != textures.end())
            return it->second;
        int width{}, height{};
        // stb_image: 统一输出四通道，JPEG 缺失的 alpha 会补成不透明。
        const std::unique_ptr<stbi_uc, stbi_image_deleter> pixels{
            stbi_load(path.string().c_str(), &width, &height, nullptr, STBI_rgb_alpha)};
        if (!pixels)
            throw std::runtime_error{"Cannot decode texture: " + path.string()};
        try {
            return textures.try_emplace(name, width, height, pixels.get()).first->second;
        } catch (const std::exception& error) {
            throw std::runtime_error{path.string() + ": " + error.what()};
        }
    }

    /** @brief 取回已上传的纹理。 */
    const texture_2d& get_texture(const std::string& name) const {
        return textures.at(name);
    }
```

通过使用资源管理器，我们可以很容易地把着色器加载到程序里面：

先看 `game::init` 中的用法。原例把程序命名为 `test`，第三个路径传 `nullptr`，表示没有几何着色器。我们也这样做。直接使用返回的引用就可以设置采样器、位置和尺寸。

```cpp
    const std::filesystem::path dir{OPENGL_LAB_SHADER_DIR};
    const auto& program{
        resources.load_shader(dir / "preview.vs", dir / "preview.fs", nullptr, "test")};
    program.use();
    program.set_integer(program.location("image_texture"), 0);
    center = program.location("center");
    program.set_vector(program.location("half_extent"), 2.0F * half_size / width,
                       2.0F * half_size / height);
```

或者像下面的 `game::render` 一样，按名字取出刚才加载的程序，再调用 `use`。两次调用操作的是同一个程序。第 1 页直接返回，切到第 2 页才会执行绘制。

```cpp
void game::render() const {
    if (!preview)
        return;
    const auto& program{resources.get_shader("test")};
    program.use();
    program.set_vector(center, 2.0F * offset / width, 0.0F);
    resources.get_texture("crate").bind();
    // OpenGL: 顶点着色器用顶点序号生成两个逆时针三角形。
    glDrawArrays(GL_TRIANGLES, 0, 6);
}
```

`get_shader` 和 `get_texture` 都用 `at` 查找。拼错名字时会报告查找失败。用同一个名字再次加载则复用已有对象，因而要同时保留两张不同的纹理，应该为它们选两个不同的名字。

`game`类、资源管理器类，以及很容易管理的`shader`和`texture_2d`类一起组成了之后教程的基础，我们之后会广泛使用这些类来实现我们的Breakout游戏。

> **进阶（资源的生命期）：** **释放 OpenGL 对象时，还要有合适的当前上下文。** 原例退出循环后显式调用 `ResourceManager::Clear`。这里的 `game` 是 `run` 中的局部对象，离开函数时先解除程序绑定、删除 VAO，再由资源管理器的成员析构并释放纹理和程序。即使某个文件加载失败，先前成功创建的资源也能在窗口销毁之前按同样的顺序释放。

```cpp
/** @brief 退出时上下文仍为当前，先取消程序绑定再由成员回收缓存。 */
game::~game() {
    glUseProgram(0U);
    // OpenGL: 释放本例的顶点数组，资源管理器稍后自动析构。
    glDeleteVertexArrays(1, &vao);
}
```

## 程序

我们仍然需要为这个游戏创建一个窗口并且设置一些OpenGL的初始状态。我们确保使用OpenGL的[面剔除](../04_advanced_opengl/04_face_culling.md)功能和[混合](../04_advanced_opengl/03_blending.md)功能。我们不需要使用深度测试，因为这里的游戏画面完全是2D的，所有顶点都有相同的z值，我们希望按提交的先后顺序叠放图形。

> **常见误解：** 两个图形的深度相同就一定会闪烁吗？在有深度缓冲、开启深度测试且允许深度写入时，如果先画的片段已经写入深度，后画的片段深度值与它完全相等，默认的 `GL_LESS` 比较就会失败。两个表面非常接近，深度精度和计算误差使遮挡关系不稳定时，才可能看到深度冲突。参见 [OpenGL 3.3 Core §4.1.5](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)。

这个Breakout游戏的起始代码非常简单：我们用GLFW创建一个窗口，创建一个游戏对象，注册一些回调函数，并将所有相关的信息都传到游戏类中。代码如下：

- **程序**：[代码](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/program)

先在 `main` 中请求 OpenGL 3.3 Core。GLFW 创建窗口和上下文。调用 `glfwMakeContextCurrent` 让这个上下文在当前线程上生效之后，才通过 GLAD 加载 OpenGL 函数。原例使用 GLEW，针对旧版 GLEW 初始化的额外错误查询在这里不需要。

```cpp
int main() {
    // GLFW: 平台初始化成功后才能请求窗口。
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW\n";
        return EXIT_FAILURE;
    }
    // GLFW: 本例只使用 OpenGL 3.3 Core 和 GLSL 330。
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    // GLFW: 创建游戏窗口和 OpenGL 上下文。
    GLFWwindow* window{glfwCreateWindow(window_width, window_height, "2D Setup", nullptr, nullptr)};
    int result{EXIT_FAILURE};
    if (window) {
        // GLFW: 入口地址与当前线程上的上下文相关。
        glfwMakeContextCurrent(window);
        // GLAD: 加载本项目生成的 3.3 函数表。
        if (gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress)) &&
            GLAD_GL_VERSION_3_3) {
#ifdef GLAD_DEBUG
            // GLAD: 关闭默认后置错误查询，由应用检查上传和绘制结果。
            glad_set_post_callback(leave_errors_pending);
#endif
            try {
                run(window);
                result = EXIT_SUCCESS;
            } catch (const std::exception& error) {
                std::cerr << error.what() << '\n';
            }
        } else {
            std::cerr << "Cannot load OpenGL 3.3\n";
        }
        // GLFW: 此时 run 的局部资源已全部释放。
        glfwDestroyWindow(window);
    } else {
        std::cerr << "Cannot create OpenGL 3.3 Core window\n";
    }
    // GLFW: 最后释放平台资源。
    glfwTerminate();
    return result;
}
```

下面是 `run` 的完整循环。我们把游戏对象的地址交给窗口，注册按键和帧缓冲尺寸回调。游戏对象初始化时加载资源，随后每帧轮询事件、处理输入、更新、清屏、渲染并交换缓冲。

```cpp
void run(GLFWwindow* window) {
    game scene{window_width, window_height};
    // GLFW: 注册键盘和帧缓冲回调，首次绘制前主动读取实际像素尺寸。
    glfwSetWindowUserPointer(window, &scene);
    glfwSetKeyCallback(window, on_key);
    glfwSetFramebufferSizeCallback(window, resize_viewport);
    int width{}, height{};
    glfwGetFramebufferSize(window, &width, &height);
    resize_viewport(window, width, height);
    // GLFW: 请求垂直同步，运动速度仍由实测帧间隔决定。
    glfwSwapInterval(1);
    update_title(window, scene.preview);

    // OpenGL: 采用默认的逆时针正面和背面剔除。
    glEnable(GL_CULL_FACE);
    // OpenGL: 对非预乘颜色启用源 alpha 混合，同层图形按提交顺序绘制。
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_DEPTH_TEST);
    // OpenGL: 保留起始页的黑色背景。
    glClearColor(0.0F, 0.0F, 0.0F, 1.0F);
    scene.init();

    // GLFW: 从初始化完成后开始计时，时间单位是秒。
    double last{glfwGetTime()};
    // GLFW: 系统关闭请求和 Esc 使用同一个退出条件。
    while (!glfwWindowShouldClose(window)) {
        // GLFW: 分发按键与尺寸变化，再消费当前输入。
        glfwPollEvents();
        if (glfwWindowShouldClose(window))
            break;
        // GLFW: 检查最小化状态，避免无效交换。
        if (glfwGetWindowAttrib(window, GLFW_ICONIFIED)) {
            // GLFW: 最小化时等待事件，恢复后跳过停留的时间。
            glfwWaitEvents();
            last = glfwGetTime();
            continue;
        }
        const double now{glfwGetTime()};
        const float dt{static_cast<float>(std::clamp(now - last, 0.0, 0.1))};
        last = now;
        const bool previous{scene.preview};
        scene.process_input();
        if (previous != scene.preview)
            update_title(window, scene.preview);
        scene.update(dt);
        // OpenGL: 先清除颜色缓冲，再交给游戏绘制这一帧。
        glClear(GL_COLOR_BUFFER_BIT);
        scene.render();
        if (glGetError() != GL_NO_ERROR)
            throw std::runtime_error{"Frame rendering failed"};
        // GLFW: 交换前后缓冲，显示完整画面。
        glfwSwapBuffers(window);
    }
    glfwSetKeyCallback(window, nullptr);
    glfwSetWindowUserPointer(window, nullptr);
}
```

英文正文提到了混合，配套程序还启用了面剔除。这里保留两项设置。默认情况下，窗口坐标中逆时针排列的三角形是正面，启用剔除时默认剔除背面。以后改变投影矩阵的 y 轴方向时，也要检查变换后的顶点绕序。普通非预乘透明色采用源 alpha 混合。木箱是没有透明通道的 JPEG，解码时补上了不透明的 alpha。

第 2 页的[顶点着色器](../../apps/07_in_practice/04_setting_up/preview.vs)用 `gl_VertexID` 取出六个顶点。`glDrawArrays` 从 0 开始绘制，六个序号组成两个逆时针三角形。[片段着色器](../../apps/07_in_practice/04_setting_up/preview.fs)从纹理取色。这里不需要从 VBO 读取属性，Core 模式下仍要绑定有效的 VAO。下面是 `game::init` 中设置好程序之后的步骤。

```cpp
    // OpenGL: 选择采样器指向的第 0 号纹理单元。
    glActiveTexture(GL_TEXTURE0);
    // OpenGL: Core 模式下即使只用 gl_VertexID 生成顶点，也要绑定有效的 VAO。
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    if (glGetError() != GL_NO_ERROR || !vao)
        throw std::runtime_error{"Preview setup failed"};
    const std::filesystem::path assets{OPENGL_LAB_ASSET_ROOT};
    resources.load_texture(assets / "textures/getting_started/container.jpg", "crate");
```

在 `on_key` 中，我们区分按下和释放。A、D 要记住是否一直按住，空格和 R 只在按下时记一次。这里不直接用按键编号作为下标，遇到 `GLFW_KEY_UNKNOWN` 也不会越界。

```cpp
void on_key(GLFWwindow* window, int key, int, int event, int) {
    if (event == GLFW_REPEAT)
        return;
    // GLFW: 用户指针由事件循环设置，仅在游戏对象生存期内访问。
    auto& keys{static_cast<game*>(glfwGetWindowUserPointer(window))->keys};
    const bool pressed{event == GLFW_PRESS};
    if (key == GLFW_KEY_A)
        keys[left] = pressed;
    if (key == GLFW_KEY_D)
        keys[right] = pressed;
    if (pressed && key == GLFW_KEY_SPACE)
        keys[toggle_preview] = true;
    if (pressed && key == GLFW_KEY_R)
        keys[reset] = true;
    if (pressed && key == GLFW_KEY_ESCAPE) {
        // GLFW: 只设置请求，退出循环后再销毁资源。
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    }
}
```

`process_input` 读取动作，`update` 再使用时间间隔。假定移动速度为每秒 360 个逻辑像素，一帧经过 $1/60$ 秒就移动 6 个像素，经过 $1/30$ 秒就移动 12 个像素。图像宽 256，画布宽 800，中心最多向一边移动 $800/2-256/2=272$ 个像素。

```cpp
void game::process_input() {
    if (keys[toggle_preview]) {
        preview = !preview;
        keys[toggle_preview] = false;
        offset = 0.0F;
    }
    if (keys[reset]) {
        offset = 0.0F;
        keys[reset] = false;
    }
    direction = static_cast<float>(keys[right]) - static_cast<float>(keys[left]);
}

/** @brief 按经过的秒数移动，确保预览图的两边都在画布内。 */
void game::update(float dt) {
    if (!preview || state != game_state::active)
        return;
    constexpr float speed{360.0F};
    const float limit{0.5F * width - half_size};
    offset = std::clamp(offset + direction * speed * dt, -limit, limit);
}
```

> **进阶（帧间隔）：** **连续移动要看按住了多久。** [GLFW 的重复按键事件](https://www.glfw.org/docs/3.4/input_guide.html#input_key)受系统键盘设置影响，不能拿它的次数来计算移动距离。本例用 `glfwGetTime` 测量秒数。为了避免拖动窗口时预览图突然跳到边缘，单次更新最多计 0.1 秒。这样会舍弃过长的停顿时间，后续需要精确模拟时应另外安排时间步长。

运行这个代码，你应该能得到下面的输出：

![原教程的起始窗口，客户区只有黑色清屏](../img/07/04/setting-up.png)

本例第 1 页的标题显示 `1/2 Clear only`。这时着色器和纹理已经加载完毕，只是还没有提交三角形。按空格看第 2 页，就可以确认它们确实能用。

![本仓库第 2 页实测，复用入门章的木箱纹理检查绘制](../img/07/04/lab_preview.png)

现在我们已经为之后的教程构建了一个坚实的框架，我们将不断地拓展这个游戏类，封装新的功能。如果你准备好了，就可以开始[下一节《渲染精灵》](05_rendering_sprites.md)的学习了。

## 本仓库示例

[`apps/07_in_practice/04_setting_up/main.cpp`](../../apps/07_in_practice/04_setting_up/main.cpp) 复用 [`container.jpg`](../../assets/textures/getting_started/container.jpg)，从示例目录读取 `preview.vs` 和 `preview.fs`。路径由 CMake 提供，无需命令行参数。按[构建指南](../build.md)安装好依赖后，在仓库根目录执行以下命令。

```powershell
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug --target 07_in_practice__04_setting_up
.\build\mingw-gcc-debug\apps\07_in_practice\04_setting_up\07_in_practice__04_setting_up.exe
```

| 操作 | 结果 |
| --- | --- |
| 空格 | 在黑色起始页与资源预览之间切换。重新进入预览时木箱居中 |
| A、D | 在预览页按住时向左、向右移动，松开停止 |
| R | 在预览页将木箱移回中央 |
| Esc | 退出并释放资源 |

## 本章整体回顾

从按下 D 到木箱向右移动，中间经过了按键回调、输入处理、位置更新和绘制。窗口只管传入事件，游戏只需知道往哪儿走和走了多久。程序和纹理在初始化时加载，绘制时按名字取回，退出时在上下文仍有效的情况下释放。

下一节：[渲染精灵](05_rendering_sprites.md)。
