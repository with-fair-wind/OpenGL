/**
 * @file main.cpp
 * @brief 第 07 章 · 渲染精灵。比较旋转支点和颜色乘数。
 * @details 从文件加载着色器和 RGBA 纹理，所有精灵复用单位四边形。
 */
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>

#include <glad/glad.h>

#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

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

    /** @brief 将 GLM 的列主序矩阵上传给当前程序。 */
    void set_matrix(GLint position, const glm::mat4& matrix) const {
        // GLM/OpenGL: GL_FALSE 表示不转置，矩阵在本次调用中被复制。
        glUniformMatrix4fv(position, 1, GL_FALSE, glm::value_ptr(matrix));
    }

    /** @brief 改变 RGB 乘数，透明度仍由纹理决定。 */
    void set_color(GLint position, const glm::vec3& color) const {
        // GLM/OpenGL: 上传一组连续的 RGB 分量。
        glUniform3fv(position, 1, glm::value_ptr(color));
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
        // stb_image: 统一输出四通道，保留精灵的透明边缘。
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

/** @brief 精灵共享一套单位四边形和程序，每次绘制单独设置模型矩阵和颜色。 */
class sprite_renderer {
public:
    /** @brief 缓存 uniform 位置。资源管理器中的程序必须比渲染器活得久。 */
    explicit sprite_renderer(const shader& program);
    sprite_renderer(const sprite_renderer&) = delete;
    sprite_renderer& operator=(const sprite_renderer&) = delete;
    ~sprite_renderer();

    /**
     * @brief position 是旋转前的左上角。角度以度为单位，正角在画布上顺时针旋转。
     * @param pivot 相对于未旋转四边形的比例坐标，默认在中心。
     */
    void draw_sprite(const texture_2d& texture, glm::vec2 position, glm::vec2 size = {10.0F, 10.0F},
                     float degrees = 0.0F, glm::vec3 color = glm::vec3{1.0F},
                     glm::vec2 pivot = {0.5F, 0.5F}) const;

private:
    void init_render_data();

    const shader& program;
    const GLint model_location;
    const GLint color_location;
    GLuint quad_vao{};
    GLuint vbo{};
};

sprite_renderer::sprite_renderer(const shader& program)
    : program{program},
      model_location{program.location("model")},
      color_location{program.location("sprite_color")} {
    init_render_data();
}

sprite_renderer::~sprite_renderer() {
    // OpenGL: 先删除记录属性的 VAO，再释放它引用的顶点缓冲。
    glDeleteVertexArrays(1, &quad_vao);
    glDeleteBuffers(1, &vbo);
}

void sprite_renderer::init_render_data() {
    // OpenGL: 位置 xy 与纹理坐标 uv 共用属性 0，图片第一行对应左上方。
    // clang-format off
    constexpr std::array<float, 24> vertices{
        // x     y     u     v
        0.0F, 1.0F, 0.0F, 1.0F,
        1.0F, 0.0F, 1.0F, 0.0F,
        0.0F, 0.0F, 0.0F, 0.0F,

        0.0F, 1.0F, 0.0F, 1.0F,
        1.0F, 1.0F, 1.0F, 1.0F,
        1.0F, 0.0F, 1.0F, 0.0F,
    };
    // clang-format on

    // OpenGL: 创建本渲染器唯一的顶点数组和缓冲。
    glGenVertexArrays(1, &quad_vao);
    glGenBuffers(1, &vbo);
    // OpenGL: 单位四边形只上传一次，位置、大小和旋转由模型矩阵决定。
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices.data(), GL_STATIC_DRAW);
    // OpenGL: 在这个 VAO 中启用属性 0，记录它的格式和当前 VBO。
    glBindVertexArray(quad_vao);
    glEnableVertexAttribArray(0U);
    glVertexAttribPointer(0U, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), nullptr);
    glBindBuffer(GL_ARRAY_BUFFER, 0U);
    glBindVertexArray(0U);
    if (glGetError() != GL_NO_ERROR || !quad_vao || !vbo) {
        // OpenGL: 构造尚未完成，失败时需要就地清理。
        glDeleteVertexArrays(1, &quad_vao);
        glDeleteBuffers(1, &vbo);
        throw std::runtime_error{"Cannot initialize sprite vertex data"};
    }
}

void sprite_renderer::draw_sprite(const texture_2d& texture, glm::vec2 position, glm::vec2 size,
                                  float degrees, glm::vec3 color, glm::vec2 pivot) const {
    program.use();
    // GLM/OpenGL: 对列向量而言，最右侧的矩阵先作用。先缩放，再围绕指定点旋转，最后定位。
    const glm::vec2 origin{pivot * size};
    glm::mat4 model{1.0F};
    model = glm::translate(model, glm::vec3{position, 0.0F});
    model = glm::translate(model, glm::vec3{origin, 0.0F});
    model = glm::rotate(model, glm::radians(degrees), glm::vec3{0.0F, 0.0F, 1.0F});
    model = glm::translate(model, glm::vec3{-origin, 0.0F});
    model = glm::scale(model, glm::vec3{size, 1.0F});
    program.set_matrix(model_location, model);
    program.set_color(color_location, color);

    // OpenGL: image 采样器在初始化时已指向纹理单元 0。
    glActiveTexture(GL_TEXTURE0);
    texture.bind();
    glBindVertexArray(quad_vao);
    // OpenGL: 复用同样的六个顶点绘制两个三角形。
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0U);
}

/** @brief 在左上角为原点的逻辑画布中展示原例和两组对照。 */
class game {
public:
    /** @brief 加载程序和纹理，在当前上下文内准备渲染器。 */
    void init();
    /** @brief 按当前页绘制，所有页都使用同一个渲染器。 */
    void render() const;
    ~game() {
        glUseProgram(0U);
    }

    int page{1};
    int angle{45};

private:
    void draw_pivot_example(glm::vec2 position, glm::vec2 pivot) const;
    void draw_tint_example(glm::vec2 position, glm::vec3 color) const;

    // OpenGL: 按声明逆序销毁，保证程序在 renderer 析构后才释放。
    resource_manager resources;
    std::optional<sprite_renderer> renderer;
    std::optional<texture_2d> white;
};

void game::init() {
    const std::filesystem::path dir{OPENGL_LAB_SHADER_DIR};
    const auto& program{
        resources.load_shader(dir / "sprite.vs", dir / "sprite.fs", nullptr, "sprite")};
    // GLM/OpenGL: bottom 大于 top，画布上的 y 从上向下增加。
    const glm::mat4 projection{glm::ortho(0.0F, 800.0F, 600.0F, 0.0F, -1.0F, 1.0F)};
    program.use();
    program.set_integer(program.location("image"), 0);
    program.set_matrix(program.location("projection"), projection);
    renderer.emplace(program);
    const std::filesystem::path assets{OPENGL_LAB_ASSET_ROOT};
    resources.load_texture(assets / "textures/in_practice/awesomeface.png", "face");

    // OpenGL: 对照页的参考框、支点和棋盘格也用同一个四边形绘制。
    constexpr std::array<unsigned char, 4> pixel{255U, 255U, 255U, 255U};
    white.emplace(1, 1, pixel.data());
}

void game::render() const {
    if (page == 1) {
        renderer->draw_sprite(resources.get_texture("face"), {200.0F, 200.0F}, {300.0F, 400.0F},
                              45.0F, {0.0F, 1.0F, 0.0F});
    } else if (page == 2) {
        draw_pivot_example({194.0F, 204.0F}, {0.0F, 0.0F});
        draw_pivot_example({528.0F, 204.0F}, {0.5F, 0.5F});
    } else {
        draw_tint_example({72.0F, 172.0F}, {1.0F, 1.0F, 1.0F});
        draw_tint_example({472.0F, 172.0F}, {0.0F, 1.0F, 0.0F});
    }
}

/** @brief 灰框表示零度的位置，青色十字标记旋转中保持不动的点。 */
void game::draw_pivot_example(glm::vec2 position, glm::vec2 pivot) const {
    const glm::vec2 size{144.0F, 192.0F};
    const glm::vec3 frame{0.34F, 0.45F, 0.58F};
    const glm::vec3 marker{0.0F, 0.95F, 1.0F};
    for (const float side : {0.0F, 1.0F}) {
        renderer->draw_sprite(*white, position + glm::vec2{0.0F, side * size.y - 1.0F},
                              {size.x, 2.0F}, 0.0F, frame);
        renderer->draw_sprite(*white, position + glm::vec2{side * size.x - 1.0F, 0.0F},
                              {2.0F, size.y}, 0.0F, frame);
    }
    renderer->draw_sprite(resources.get_texture("face"), position, size, static_cast<float>(angle),
                          glm::vec3{1.0F}, pivot);
    const glm::vec2 point{position + pivot * size};
    renderer->draw_sprite(*white, point - glm::vec2{12.0F, 2.0F}, {24.0F, 4.0F}, 0.0F, marker);
    renderer->draw_sprite(*white, point - glm::vec2{2.0F, 12.0F}, {4.0F, 24.0F}, 0.0F, marker);
}

/** @brief 先画背景，再用相同的纹理和不同的颜色乘数检查透明区域。 */
void game::draw_tint_example(glm::vec2 position, glm::vec3 color) const {
    for (int y{0}; y < 8; ++y) {
        for (int x{0}; x < 8; ++x) {
            const glm::vec3 shade{(x + y) % 2 == 0 ? 0.28F : 0.42F};
            const glm::vec2 offset{32.0F * x, 32.0F * y};
            renderer->draw_sprite(*white, position + offset, {32.0F, 32.0F}, 0.0F, shade);
        }
    }
    renderer->draw_sprite(resources.get_texture("face"), position, {256.0F, 256.0F}, 0.0F, color);
}

/** @brief 标题说明当前对照和适用按键。 */
void update_title(GLFWwindow* window, const game& scene) {
    // GLFW: 旋转对照时同步显示实际角度，回调无需分配动态字符串。
    if (scene.page == 2) {
        std::array<char, 128> title{};
        std::snprintf(title.data(), title.size(),
                      "Sprites | 2/3 Top left vs center: %d deg | A/D: angle | R: reset | Space: "
                      "next | Esc: exit",
                      scene.angle);
        glfwSetWindowTitle(window, title.data());
    } else {
        glfwSetWindowTitle(window,
                           scene.page == 1
                               ? "Sprites | 1/3 Hello sprite: 45 degrees | Space: next | Esc: exit"
                               : "Sprites | 3/3 Original vs green | Space: next | Esc: exit");
    }
}

/** @brief 每次按下调整 15 度，忽略系统按键重复。 */
void on_key(GLFWwindow* window, int key, int, int event, int) {
    if (event != GLFW_PRESS)
        return;
    // GLFW: 用户指针指向本次事件循环持有的游戏对象。
    auto& scene{*static_cast<game*>(glfwGetWindowUserPointer(window))};
    if (key == GLFW_KEY_ESCAPE) {
        // GLFW: 退出事件循环后再释放资源。
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    } else if (key == GLFW_KEY_SPACE) {
        scene.page = scene.page % 3 + 1;
        scene.angle = 45;
        update_title(window, scene);
    } else if (scene.page == 2) {
        if (key == GLFW_KEY_A)
            scene.angle = std::max(0, scene.angle - 15);
        if (key == GLFW_KEY_D)
            scene.angle = std::min(90, scene.angle + 15);
        if (key == GLFW_KEY_R)
            scene.angle = 45;
        update_title(window, scene);
    }
}

/** @brief 以像素为单位居中放置 4:3 视口，窗口缩放不改变游戏坐标。 */
void resize_viewport(GLFWwindow*, int width, int height) {
    const int unit{std::min(width / 4, height / 3)};
    // OpenGL: 留边也会由整帧清屏覆盖。
    glViewport((width - 4 * unit) / 2, (height - 3 * unit) / 2, 4 * unit, 3 * unit);
}

/** @brief 窗口变化时重绘，静止时等待输入，画布尺寸始终为 800 × 600。 */
void run(GLFWwindow* window) {
    game scene;
    // GLFW: 回调使用当前窗口的状态，首次绘制前取得实际像素尺寸。
    glfwSetWindowUserPointer(window, &scene);
    glfwSetKeyCallback(window, on_key);
    glfwSetFramebufferSizeCallback(window, resize_viewport);
    int width{}, height{};
    glfwGetFramebufferSize(window, &width, &height);
    resize_viewport(window, width, height);
    update_title(window, scene);

    // OpenGL: y 轴翻转后两个三角形在窗口坐标中为逆时针，保留背面剔除。
    glEnable(GL_CULL_FACE);
    // OpenGL: 纹理的 RGB 未预乘 alpha。先画背景，再叠放透明精灵。
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    // OpenGL: 同层图形由绘制顺序决定覆盖关系。
    glDisable(GL_DEPTH_TEST);
    scene.init();

    // GLFW: 退出键与窗口关闭按钮共用退出标记。
    while (!glfwWindowShouldClose(window)) {
        // OpenGL: 原例使用黑底，对照页用深色背景衬托黑色轮廓。
        if (scene.page == 1)
            glClearColor(0.0F, 0.0F, 0.0F, 1.0F);
        else
            glClearColor(0.065F, 0.1F, 0.16F, 1.0F);
        glClear(GL_COLOR_BUFFER_BIT);
        scene.render();
        if (glGetError() != GL_NO_ERROR)
            throw std::runtime_error{"Sprite rendering failed"};
        // GLFW: 交换前后缓冲，随后等候键盘或窗口事件。
        glfwSwapBuffers(window);
        glfwWaitEvents();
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
    GLFWwindow* window{glfwCreateWindow(window_width, window_height, "Sprites", nullptr, nullptr)};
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
