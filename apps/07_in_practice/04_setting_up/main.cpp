/**
 * @file main.cpp
 * @brief 第 07 章 · 二维游戏准备工作。先看清屏结果，再检查资源与输入。
 * @details 窗口层翻译按键并测量帧间隔。游戏对象管理状态，资源在上下文销毁前释放。
 */
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>

#include <glad/glad.h>

#include <GLFW/glfw3.h>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#ifndef OPENGL_LAB_ASSET_ROOT
#define OPENGL_LAB_ASSET_ROOT "."
#endif
#ifndef OPENGL_LAB_SHADER_DIR
#define OPENGL_LAB_SHADER_DIR "."
#endif

namespace {
/** @brief 游戏逻辑坐标取初始窗口尺寸，像素视口随帧缓冲调整。 */
constexpr int window_width{800};
constexpr int window_height{600};

#ifdef GLAD_DEBUG
/** @brief 保留错误供资源上传和主循环检查。 */
void leave_errors_pending(const char*, void*, int, ...) {}
#endif

/** @brief 保留 GLSL 行边界，以便编译日志中的行号能定位到源文件。 */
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

/** @brief 管理链接后的程序。输入是已读入内存的着色器源码。 */
class shader {
public:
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

    shader(const shader&) = delete;
    shader& operator=(const shader&) = delete;
    ~shader() {
        glDeleteProgram(program);
    }

    /** @brief 后续的 glUniform 和绘制使用该程序。 */
    void use() const {
        // OpenGL: 选择当前上下文的活动程序。
        glUseProgram(program);
    }

    /** @brief 链接成功后取得活动 uniform 位置，避免静默忽略错误的名称。 */
    GLint location(const char* name) const {
        // OpenGL: 位置只对这个程序的本次链接结果有效。
        const GLint value{glGetUniformLocation(program, name)};
        if (value == -1)
            throw std::runtime_error{std::string{"Inactive uniform: "} + name};
        return value;
    }

    /** @brief 设置采样器使用的纹理单元。调用前需要 use()。 */
    void set_integer(GLint position, int value) const {
        // OpenGL: 采样器保存单元编号，而非纹理对象名称。
        glUniform1i(position, value);
    }

    /** @brief 给当前程序的二维向量赋值。 */
    void set_vector(GLint position, float x, float y) const {
        // OpenGL: 预览中分别用于位置和半尺寸。
        glUniform2f(position, x, y);
    }

private:
    GLuint program{};

    void attach(GLenum stage, const char* source) const {
        // OpenGL: 每个着色阶段有独立的编译结果。
        const GLuint object{glCreateShader(stage)};
        if (!object)
            throw std::runtime_error{"Cannot create shader"};
        // OpenGL: 从以零结尾的字符串复制源码并请求编译。
        glShaderSource(object, 1, &source, nullptr);
        glCompileShader(object);
        GLint compiled{};
        // OpenGL: 编译状态与程序链接状态分开检查。
        glGetShaderiv(object, GL_COMPILE_STATUS, &compiled);
        if (compiled != GL_TRUE) {
            std::array<char, 2048> log{};
            // OpenGL: 先取出编译日志，再释放失败的阶段对象。
            glGetShaderInfoLog(object, static_cast<GLsizei>(log.size()), nullptr, log.data());
            glDeleteShader(object);
            throw std::runtime_error{"Compile failed at stage " + std::to_string(stage) + ": " +
                                     log.data()};
        }
        // OpenGL: 附加后标记删除，程序仍持有这个阶段直至解除附加。
        glAttachShader(program, object);
        glDeleteShader(object);
    }
};

/** @brief 独占二维纹理。传入的 RGBA 数据只需在构造期间有效。 */
class texture_2d {
public:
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

    texture_2d(const texture_2d&) = delete;
    texture_2d& operator=(const texture_2d&) = delete;
    ~texture_2d() {
        glDeleteTextures(1, &id);
    }

    /** @brief 将二维纹理绑定到当前活动纹理单元。 */
    void bind() const {
        // OpenGL: 纹理目标与采样器类型要匹配。
        glBindTexture(GL_TEXTURE_2D, id);
    }

private:
    GLuint id{};
};

struct stbi_image_deleter {
    void operator()(stbi_uc* pixels) const {
        // stb_image: 上传完成或异常退出时归还解码缓冲。
        stbi_image_free(pixels);
    }
};

/** @brief 按名字缓存资源。生命周期限定在本次游戏及其当前上下文中。 */
class resource_manager {
public:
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

private:
    std::map<std::string, shader> shaders;
    std::map<std::string, texture_2d> textures;
};

/** @brief 本节从活动状态开始。菜单和胜利状态留给后续章节。 */
enum class game_state { active, menu, win };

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

/** @brief 退出时上下文仍为当前，先取消程序绑定再由成员回收缓存。 */
game::~game() {
    glUseProgram(0U);
    // OpenGL: 释放本例的顶点数组，资源管理器稍后自动析构。
    glDeleteVertexArrays(1, &vao);
}

/** @brief 同时演示使用加载结果和按名取回同一程序。 */
void game::init() {
    const std::filesystem::path dir{OPENGL_LAB_SHADER_DIR};
    const auto& program{
        resources.load_shader(dir / "preview.vs", dir / "preview.fs", nullptr, "test")};
    program.use();
    program.set_integer(program.location("image_texture"), 0);
    center = program.location("center");
    program.set_vector(program.location("half_extent"), 2.0F * half_size / width,
                       2.0F * half_size / height);

    // OpenGL: 选择采样器指向的第 0 号纹理单元。
    glActiveTexture(GL_TEXTURE0);
    // OpenGL: Core 模式下即使只用 gl_VertexID 生成顶点，也要绑定有效的 VAO。
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    if (glGetError() != GL_NO_ERROR || !vao)
        throw std::runtime_error{"Preview setup failed"};
    const std::filesystem::path assets{OPENGL_LAB_ASSET_ROOT};
    resources.load_texture(assets / "textures/getting_started/container.jpg", "crate");
}

/** @brief 单次动作处理后清除，连续动作保留到松键。 */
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

/** @brief 起始页保留黑色清屏，预览页从缓存取回程序和纹理。 */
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

/** @brief 由窗口层把按键翻译成动作，未知键不会被用作数组下标。 */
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

/** @brief 以像素为单位居中放置 4:3 视口，窗口缩放不改变游戏坐标。 */
void resize_viewport(GLFWwindow*, int width, int height) {
    const int unit{std::min(width / 4, height / 3)};
    // OpenGL: 留边也会由整帧清屏覆盖。
    glViewport((width - 4 * unit) / 2, (height - 3 * unit) / 2, 4 * unit, 3 * unit);
}

/** @brief 在标题中区分预期的空画面和有绘制调用的预览。 */
void update_title(GLFWwindow* window, bool preview) {
    // GLFW: 标题包含本页可用的操作。
    glfwSetWindowTitle(
        window, preview ? "2D Setup | 2/2 Texture | A/D: move | R: reset | Space: next | Esc: exit"
                        : "2D Setup | 1/2 Clear only | Space: next | Esc: exit");
}

/** @brief 建立窗口到游戏的联系，按输入、更新、绘制的顺序执行一帧。 */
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
}  // namespace

/** @brief 先建立当前上下文，再加载函数并进入教学案例。 */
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
