/**
 * @file main.cpp
 * @brief 第 07 章 · 渲染文本。用左上角坐标系排印生命值、选关提示和胜利消息。
 * @details W/S 循环选关，Enter 确认，A/D 移动，空格发射。K 进入最后一砖演示。
 */
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <optional>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <tuple>
#include <utility>
#include <vector>

#include <glad/glad.h>

#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <windows.h>
#include <wrl/client.h>
#include <xaudio2.h>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include <ft2build.h>
#include FT_FREETYPE_H

#ifndef OPENGL_LAB_ASSET_ROOT
#define OPENGL_LAB_ASSET_ROOT "."
#endif
#ifndef OPENGL_LAB_SHADER_DIR
#define OPENGL_LAB_SHADER_DIR "."
#endif

namespace {
/** @brief 缩放只改变像素视口，所有模式共用逻辑画布。 */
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

    /** @brief 精灵、粒子和后期处理共用属性 0。调用者先选好程序，设置 uniform 并绑定纹理。 */
    void draw_quad() const;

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
    draw_quad();
}

void sprite_renderer::draw_quad() const {
    glBindVertexArray(quad_vao);
    // OpenGL: 复用同样的六个顶点绘制两个三角形。
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0U);
}

/** @brief 两种纹理坐标变换互斥。晃动独立作用于顶点位置。 */
enum class screen_effect { normal, confuse, chaos };

/** @brief 先把整个场景画进多重采样颜色附件，再解析到可采样的二维纹理。 */
class post_processor {
public:
    explicit post_processor(const shader& program)
        : program{program},
          time_location{program.location("time")},
          shake_location{program.location("shake")},
          confuse_location{program.location("confuse")},
          chaos_location{program.location("chaos")} {}
    post_processor(const post_processor&) = delete;
    post_processor& operator=(const post_processor&) = delete;
    ~post_processor() {
        // OpenGL: 上下文仍为当前上下文，先删除引用附件的帧缓冲。未生成的名称为 0。
        glDeleteFramebuffers(1, &ms_fbo);
        glDeleteFramebuffers(1, &resolve_fbo);
        glDeleteRenderbuffers(1, &ms_color);
        glDeleteTextures(1, &scene_texture);
    }

    /** @brief 在对象构造完成后分配附件，中途失败也能由析构函数回收。 */
    void init() {
        GLint maximum{};
        // OpenGL: 原例请求 8 个样本，先查询当前实现的渲染缓冲上限。
        glGetIntegerv(GL_MAX_SAMPLES, &maximum);
        if (maximum < 2)
            throw std::runtime_error{"Multisample color storage unavailable"};

        // OpenGL: GL_FRAMEBUFFER 同时设置读、写目标。二维场景不使用深度和模板。
        glGenFramebuffers(1, &ms_fbo);
        glBindFramebuffer(GL_FRAMEBUFFER, ms_fbo);
        // OpenGL: 颜色存储由渲染缓冲提供，两个附件使用相同的尺寸和格式。
        glGenRenderbuffers(1, &ms_color);
        glBindRenderbuffer(GL_RENDERBUFFER, ms_color);
        glRenderbufferStorageMultisample(GL_RENDERBUFFER, std::min(8, maximum), GL_RGBA8,
                                         window_width, window_height);
        // OpenGL: 实际样本数可能高于请求值，确认附件确实提供了多重采样。
        glGetRenderbufferParameteriv(GL_RENDERBUFFER, GL_RENDERBUFFER_SAMPLES, &samples);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, ms_color);
        check_framebuffer("MSAA");
        if (samples < 2)
            throw std::runtime_error{"Invalid multisample attachment"};
        glBindRenderbuffer(GL_RENDERBUFFER, 0U);

        glGenFramebuffers(1, &resolve_fbo);
        glBindFramebuffer(GL_FRAMEBUFFER, resolve_fbo);
        glGenTextures(1, &scene_texture);
        glBindTexture(GL_TEXTURE_2D, scene_texture);
        // OpenGL: 只分配第 0 级，第一次解析写入图像。循环寻址让偏移的画面从对边出现。
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, window_width, window_height, 0, GL_RGBA,
                     GL_UNSIGNED_BYTE, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        // OpenGL: 把单样本纹理的第 0 级作为解析目标。
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, scene_texture,
                               0);
        check_framebuffer("Resolve");
        glBindTexture(GL_TEXTURE_2D, 0U);
        glBindFramebuffer(GL_FRAMEBUFFER, 0U);
        configure_kernels();
    }

    /** @brief 离屏画布总是 800 × 600，不沿用窗口缩放后的视口。 */
    void begin_render() const {
        glBindFramebuffer(GL_FRAMEBUFFER, ms_fbo);
        // OpenGL: 绑定帧缓冲不会自动改变视口，清屏作用于当前绘制目标。
        glViewport(0, 0, window_width, window_height);
        glClear(GL_COLOR_BUFFER_BIT);
    }

    /** @brief 同尺寸解析颜色，再回到窗口。缩放交给最后一遍绘制。 */
    void end_render() const {
        glBindFramebuffer(GL_READ_FRAMEBUFFER, ms_fbo);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, resolve_fbo);
        // OpenGL: 从多重采样附件解析到单样本纹理，GL_NEAREST 不指定取第几个样本。
        glBlitFramebuffer(0, 0, window_width, window_height, 0, 0, window_width, window_height,
                          GL_COLOR_BUFFER_BIT, GL_NEAREST);
        glBindFramebuffer(GL_FRAMEBUFFER, 0U);
    }

    /** @brief 用窗口帧缓冲的实际像素尺寸居中放置 4:3 画面。 */
    void render(const sprite_renderer& renderer, int width, int height, float time,
                screen_effect effect, bool shake) const {
        const int unit{std::min(width / 4, height / 3)};
        glViewport((width - 4 * unit) / 2, (height - 3 * unit) / 2, 4 * unit, 3 * unit);
        // OpenGL: 清掉留边和晃动露出的区域。整幅画面已经合成，直接覆盖窗口颜色。
        glClear(GL_COLOR_BUFFER_BIT);
        glDisable(GL_BLEND);
        program.use();
        // OpenGL: 时间以秒为单位，布尔 uniform 用整数接口上传。
        glUniform1f(time_location, time);
        program.set_integer(shake_location, shake);
        program.set_integer(confuse_location, effect == screen_effect::confuse);
        program.set_integer(chaos_location, effect == screen_effect::chaos);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, scene_texture);
        renderer.draw_quad();
        // OpenGL: 下一帧的精灵与粒子还要使用混合。
        glEnable(GL_BLEND);
    }

private:
    static void check_framebuffer(const char* stage) {
        // OpenGL: 完整性描述附件组合，分配或绑定失败还需要检查错误标志。
        const GLenum status{glCheckFramebufferStatus(GL_FRAMEBUFFER)};
        const GLenum error{glGetError()};
        if (status != GL_FRAMEBUFFER_COMPLETE || error != GL_NO_ERROR) {
            throw std::runtime_error{std::string{stage} + " framebuffer failed, status " +
                                     std::to_string(status) + ", error " + std::to_string(error)};
        }
    }

    /** @brief 九个偏移按左上到右下排列，两个卷积核都使用这个顺序。 */
    void configure_kernels() const {
        program.use();
        program.set_integer(program.location("scene"), 0);
        constexpr float offset{1.0F / 300.0F};
        // clang-format off
        constexpr std::array<GLfloat, 18> offsets{
            -offset,  offset, 0.0F,  offset, offset,  offset,
            -offset,    0.0F, 0.0F,    0.0F, offset,    0.0F,
            -offset, -offset, 0.0F, -offset, offset, -offset,
        };
        constexpr std::array<GLint, 9> edge_kernel{
            -1, -1, -1,
            -1,  8, -1,
            -1, -1, -1,
        };
        constexpr std::array<GLfloat, 9> blur_kernel{
            1.0F / 16, 2.0F / 16, 1.0F / 16,
            2.0F / 16, 4.0F / 16, 2.0F / 16,
            1.0F / 16, 2.0F / 16, 1.0F / 16,
        };
        // clang-format on
        // OpenGL: count 是数组元素个数，分别上传 9 对坐标、9 个整数和 9 个浮点数。
        glUniform2fv(program.location("offsets[0]"), 9, offsets.data());
        glUniform1iv(program.location("edge_kernel[0]"), 9, edge_kernel.data());
        glUniform1fv(program.location("blur_kernel[0]"), 9, blur_kernel.data());
    }

    const shader& program;
    const GLint time_location;
    const GLint shake_location;
    const GLint confuse_location;
    const GLint chaos_location;
    GLuint ms_fbo{};
    GLuint resolve_fbo{};
    GLuint ms_color{};
    GLuint scene_texture{};
    GLint samples{};
};

/** @brief 砖块与挡板共用的位置、运动状态和绘制参数。纹理由资源管理器持有。 */
struct game_object {
    glm::vec2 position;
    glm::vec2 size;
    // 道具会在 vector 内移动赋值。包装引用让贴图随对象一起移动，资源仍由管理器持有。
    std::reference_wrapper<const texture_2d> sprite;
    glm::vec3 color{1.0F};
    bool solid{};
    bool destroyed{};
    glm::vec2 velocity{0.0F};
    float rotation{};

    /** @brief 沿用上一节的左上角定位及中心旋转。 */
    void draw(const sprite_renderer& renderer) const {
        renderer.draw_sprite(sprite, position, size, rotation, color);
    }
};

/** @brief 逻辑速度和计时共用每秒 120 步的模拟时钟。 */
constexpr int steps_per_second{120};
const glm::vec2 power_size{60.0F, 20.0F};
const glm::vec2 power_velocity{0.0F, 150.0F};

enum class power_type { speed, sticky, pass_through, pad_size_increase, confuse, chaos };

/** @brief 每种道具独立抽取。seconds 为 0 表示只在拾取时改变一次状态。 */
struct power_spec {
    power_type type;
    const char* texture;
    glm::vec3 color;
    int seconds;
    int chance;
};

/** @brief 掉落物消失后，限时效果仍可用同一个对象继续计时。 */
struct power_up : game_object {
    power_type type;
    int remaining_steps;
    bool activated{false};

    power_up(const power_spec& spec, glm::vec2 start, const texture_2d& texture)
        : game_object{start, power_size, texture, spec.color},
          type{spec.type},
          remaining_steps{spec.seconds * steps_per_second} {
        velocity = power_velocity;
    }
};

/** @brief 配置顺序同时对应数字键 1–6 和灰度标签上的编号。 */
const std::array power_specs{
    power_spec{power_type::speed, "speed", {0.5F, 0.5F, 1.0F}, 0, 75},
    power_spec{power_type::sticky, "sticky", {1.0F, 0.5F, 1.0F}, 20, 75},
    power_spec{power_type::pass_through, "pass", {0.5F, 1.0F, 0.5F}, 10, 75},
    power_spec{power_type::pad_size_increase, "wide", {1.0F, 0.6F, 0.4F}, 0, 75},
    power_spec{power_type::confuse, "confuse", {1.0F, 0.3F, 0.3F}, 15, 15},
    power_spec{power_type::chaos, "chaos", {0.9F, 0.25F, 0.25F}, 15, 15},
};

/** @brief 挡板和道具都用轴对齐的外接矩形，边缘相接也算拾取。 */
bool touches(const game_object& a, const game_object& b) {
    return a.position.x <= b.position.x + b.size.x && b.position.x <= a.position.x + a.size.x &&
           a.position.y <= b.position.y + b.size.y && b.position.y <= a.position.y + a.size.y;
}

/** @brief life 以秒计。透明度可以先降到零，槽位在寿命耗尽后回收。 */
struct particle {
    glm::vec2 position{0.0F};
    glm::vec2 velocity{0.0F};
    glm::vec4 color{1.0F};
    float life{0.0F};
};

/** @brief 复用精灵的单位四边形，只替换程序、纹理和每个粒子的参数。 */
class particle_generator {
public:
    particle_generator(const shader& program, const texture_2d& texture)
        : program{program},
          texture{texture},
          offset_location{program.location("offset")},
          color_location{program.location("color")} {}

    /** @brief 先发射，再推进所有存活的粒子。dt 是一个固定模拟步的秒数。 */
    void update(float dt, const game_object& object, std::size_t nr_new_particles,
                glm::vec2 offset) {
        for (std::size_t i{0U}; i < nr_new_particles; ++i) {
            const auto index{first_unused_particle()};
            respawn_particle(particles[index], object, offset);
        }

        for (auto& p : particles) {
            if (p.life <= 0.0F)
                continue;
            p.life -= dt;
            if (p.life > 0.0F) {
                p.position -= p.velocity * dt;
                p.color.a = std::max(0.0F, p.color.a - dt * 2.5F);
            }
        }
    }

    /** @brief 只在粒子这一遍切换目标因子，球仍用普通的透明混合。 */
    void draw(const sprite_renderer& renderer) const {
        // OpenGL: 加法混合保留已有的目标颜色，普通混合按源透明度衰减它。
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        program.use();
        glActiveTexture(GL_TEXTURE0);
        texture.bind();
        for (const auto& p : particles) {
            if (p.life <= 0.0F || p.color.a <= 0.0F)
                continue;
            // GLM/OpenGL: 当前程序的位移和 RGBA 乘数分别作用于位置与采样结果。
            glUniform2fv(offset_location, 1, glm::value_ptr(p.position));
            glUniform4fv(color_location, 1, glm::value_ptr(p.color));
            renderer.draw_quad();
        }
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }

    /** @brief 重新发球时清除旧轨迹，并从同一组随机数开始。 */
    void reset() {
        particles.fill(particle{});
        last_used = 0U;
        random_engine.seed(seed);
    }

private:
    const shader& program;
    const texture_2d& texture;
    const GLint offset_location;
    const GLint color_location;
    static constexpr unsigned int seed{31U};
    std::mt19937 random_engine{seed};

    static constexpr std::size_t nr_particles{500U};
    std::array<particle, nr_particles> particles{};
    std::size_t last_used{0U};

    /** @brief 从上次命中的位置开始找，绕回开头后仍无空位才覆盖第一个粒子。 */
    std::size_t first_unused_particle() {
        for (std::size_t i{last_used}; i < particles.size(); ++i) {
            if (particles[i].life <= 0.0F) {
                last_used = i;
                return i;
            }
        }
        for (std::size_t i{0U}; i < last_used; ++i) {
            if (particles[i].life <= 0.0F) {
                last_used = i;
                return i;
            }
        }
        last_used = 0U;
        return last_used;
    }

    /** @brief 两个方向分别采样，让发射点分布在球心附近的一小片区域内。 */
    void respawn_particle(particle& p, const game_object& object, glm::vec2 offset) {
        std::uniform_real_distribution<float> jitter{-5.0F, 5.0F};
        std::uniform_real_distribution<float> brightness{0.5F, 1.5F};
        const float gray{brightness(random_engine)};
        p.position =
            object.position + offset + glm::vec2{jitter(random_engine), jitter(random_engine)};
        p.color = glm::vec4{gray, gray, gray, 1.0F};
        p.life = 1.0F;
        p.velocity = object.velocity * 0.1F;
    }
};

/** @brief 位置和尺寸沿用精灵外接矩形的约定，贴板时只跟随挡板。 */
struct ball_object : game_object {
    float radius;
    bool stuck{true};
    bool sticky{};
    bool pass_through{};

    /** @brief 用直径确定精灵的宽高，保留发射时的初速度。 */
    ball_object(glm::vec2 start, float ball_radius, glm::vec2 speed, const texture_2d& texture)
        : game_object{start, glm::vec2{2.0F * ball_radius}, texture}, radius{ball_radius} {
        velocity = speed;
    }

    /** @brief 自由运动时只处理左右墙和顶边，返回外接矩形左上角。 */
    glm::vec2 move(float dt, float width);
    /** @brief 重新贴板，同时恢复下一次发射的速度。 */
    void reset(glm::vec2 start, glm::vec2 speed) {
        position = start;
        velocity = speed;
        stuck = true;
        sticky = pass_through = false;
        color = glm::vec3{1.0F};
    }
};

glm::vec2 ball_object::move(float dt, float width) {
    if (stuck)
        return position;

    position += velocity * dt;
    const float right_limit{width - size.x};
    if (position.x <= 0.0F && velocity.x < 0.0F) {
        position.x = 0.0F;
        velocity.x = -velocity.x;
    } else if (position.x >= right_limit && velocity.x > 0.0F) {
        position.x = right_limit;
        velocity.x = -velocity.x;
    }
    // 顶角可能同时碰到两条边，纵向判断必须独立。
    if (position.y <= 0.0F && velocity.y < 0.0F) {
        position.y = 0.0F;
        velocity.y = -velocity.y;
    }
    return position;
}

/** @brief 先在以包围盒中心为原点的坐标系内限制偏移，再平移回画布。 */
glm::vec2 closest_point(glm::vec2 center, const game_object& box) {
    const glm::vec2 half_extents{box.size * 0.5F};
    const glm::vec2 aabb_center{box.position + half_extents};
    const glm::vec2 difference{center - aabb_center};
    const glm::vec2 clamped{glm::clamp(difference, -half_extents, half_extents)};
    return aabb_center + clamped;
}

/** @brief 方向指球应离开砖块的方向。画布原点在左上角。 */
enum class direction { up, right, down, left };

/** @brief 找出与非零向量夹角最小的坐标轴方向。相等时保留先遇到的方向。 */
direction vector_direction(glm::vec2 target) {
    const std::array compass{glm::vec2{0.0F, -1.0F}, glm::vec2{1.0F, 0.0F}, glm::vec2{0.0F, 1.0F},
                             glm::vec2{-1.0F, 0.0F}};
    const glm::vec2 unit{glm::normalize(target)};
    float best_dot{-1.0F};
    direction best{direction::up};
    for (std::size_t i{0U}; i < compass.size(); ++i) {
        const float score{glm::dot(unit, compass[i])};
        if (score > best_dot) {
            best_dot = score;
            best = static_cast<direction>(i);
        }
    }
    return best;
}

/** @brief 依次记录是否命中、移出方向、从圆心指向最近点的向量。 */
using collision = std::tuple<bool, direction, glm::vec2>;

/** @brief 圆心在盒内或边界上时，改用最近的面，避免归一化零向量。 */
direction nearest_face(glm::vec2 center, const game_object& box) {
    const glm::vec2 offset{center - box.position};
    const std::array distances{offset.y, box.size.x - offset.x, box.size.y - offset.y, offset.x};
    const auto nearest{std::min_element(distances.begin(), distances.end())};
    return static_cast<direction>(nearest - distances.begin());
}

collision check_collision(const ball_object& ball, const game_object& box) {
    const glm::vec2 center{ball.position + glm::vec2{ball.radius}};
    const glm::vec2 difference{closest_point(center, box) - center};
    const float distance{glm::length(difference)};
    if (distance > ball.radius)
        return {false, direction::up, glm::vec2{0.0F}};
    const direction dir{distance == 0.0F ? nearest_face(center, box)
                                         : vector_direction(-difference)};
    return {true, dir, difference};
}

/** @brief 沿选定轴消除重叠。只有球还在向该面运动时才反转速度。 */
void resolve_brick(ball_object& ball, const game_object& box, direction dir,
                   glm::vec2 diff_vector) {
    const bool horizontal{dir == direction::left || dir == direction::right};
    const int axis{horizontal ? 0 : 1};
    const float sign{dir == direction::left || dir == direction::up ? -1.0F : 1.0F};
    float penetration{ball.radius - std::abs(diff_vector[axis])};
    if (diff_vector == glm::vec2{0.0F}) {
        const float face{box.position[axis] + (sign > 0.0F ? box.size[axis] : 0.0F)};
        const float center{ball.position[axis] + ball.radius};
        penetration += std::abs(center - face);
    }
    ball.position[axis] += sign * penetration;
    if (sign * ball.velocity[axis] < 0.0F)
        ball.velocity[axis] = -ball.velocity[axis];
}

/** @brief 一行文本对应一行格子，包括没有砖块的空位。 */
using tile_grid = std::vector<std::vector<unsigned int>>;

/** @brief 只保留非空格子的对象。原始关卡和活动副本共享纹理。 */
class game_level {
public:
    /** @brief 读取外部矩阵，成功后才替换旧关卡。 */
    void load(const std::filesystem::path& file, float width, float height,
              const resource_manager& resources);
    /** @brief 跳过已销毁的砖块。 */
    void draw(const sprite_renderer& renderer) const;
    /** @brief 坚固砖不参与通关判定。 */
    bool is_completed() const {
        for (const auto& brick : bricks) {
            if (!brick.solid && !brick.destroyed)
                return false;
        }
        return true;
    }
    std::vector<game_object> bricks;

private:
    void init(const tile_grid& tiles, float width, float height, const resource_manager& resources);
};

void game_level::load(const std::filesystem::path& file, float width, float height,
                      const resource_manager& resources) {
    // Windows: 让解析器检查 Ctrl+Z，避免把文件前半段误当成完整关卡。
    std::ifstream input{file, std::ios::binary};
    if (!input)
        throw std::runtime_error{"Cannot open level: " + file.string()};
    tile_grid tiles;
    std::string line;
    while (std::getline(input, line)) {
        std::istringstream stream{line};
        std::vector<unsigned int> row;
        std::string token;
        while (stream >> token) {
            unsigned int code{};
            const auto* end{token.data() + token.size()};
            const auto result{std::from_chars(token.data(), end, code)};
            if (result.ec != std::errc{} || result.ptr != end) {
                throw std::runtime_error{file.string() + ": invalid tile at row " +
                                         std::to_string(tiles.size() + 1U) + ", column " +
                                         std::to_string(row.size() + 1U)};
            }
            row.push_back(code);
        }
        if (row.empty() || (!tiles.empty() && row.size() != tiles.front().size())) {
            throw std::runtime_error{file.string() + ": empty or uneven row " +
                                     std::to_string(tiles.size() + 1U)};
        }
        tiles.push_back(std::move(row));
    }
    if (input.bad() || !input.eof() || tiles.empty()) {
        throw std::runtime_error{"Empty or unreadable level: " + file.string()};
    }
    init(tiles, width, height, resources);
}

void game_level::init(const tile_grid& tiles, float width, float height,
                      const resource_manager& resources) {
    const float unit_width{width / static_cast<float>(tiles.front().size())};
    const float unit_height{height / static_cast<float>(tiles.size())};
    const glm::vec2 size{unit_width, unit_height};
    const auto& solid{resources.get_texture("block_solid")};
    const auto& block{resources.get_texture("block")};
    std::vector<game_object> next;
    for (std::size_t y{0U}; y < tiles.size(); ++y) {
        for (std::size_t x{0U}; x < tiles[y].size(); ++x) {
            const auto code{tiles[y][x]};
            if (code == 0U)
                continue;
            const glm::vec2 position{unit_width * static_cast<float>(x),
                                     unit_height * static_cast<float>(y)};
            if (code == 1U) {
                next.push_back({position, size, solid, {0.8F, 0.8F, 0.7F}, true});
                continue;
            }
            glm::vec3 color{1.0F};
            if (code == 2U)
                color = {0.2F, 0.6F, 1.0F};
            else if (code == 3U)
                color = {0.0F, 0.7F, 0.0F};
            else if (code == 4U)
                color = {0.8F, 0.8F, 0.4F};
            else if (code == 5U)
                color = {1.0F, 0.5F, 0.0F};
            next.push_back({position, size, block, color});
        }
    }
    bricks.swap(next);
}

void game_level::draw(const sprite_renderer& renderer) const {
    for (const auto& brick : bricks) {
        if (!brick.destroyed)
            brick.draw(renderer);
    }
}

/** @brief 用四份布局观察墙面和砖块上的不同反弹方向。 */
constexpr std::array level_files{"one.lvl", "two.lvl", "three.lvl", "four.lvl"};
/** @brief 挡板尺寸以画布单位表示，速率为每秒移动的画布单位数。 */
const glm::vec2 player_size{100.0F, 20.0F};
constexpr float player_speed{500.0F};
const glm::vec2 player_start{(window_width - player_size.x) * 0.5F, window_height - player_size.y};

/** @brief 画布向下为正，初速度指向右上方，单位为画布单位每秒。 */
const glm::vec2 initial_ball_velocity{100.0F, -350.0F};
constexpr float ball_radius{12.5F};

/** @brief 精灵以左上角定位，球的下缘与挡板上缘相切。 */
glm::vec2 on_paddle(const game_object& paddle, float radius) {
    return paddle.position + glm::vec2{paddle.size.x * 0.5F - radius, -2.0F * radius};
}

/** @brief 沿用上节的挡板响应，修正嵌入并让反弹方向朝上。 */
bool bounce_on_paddle(ball_object& ball, const game_object& paddle) {
    if (ball.stuck || !std::get<0>(check_collision(ball, paddle)))
        return false;
    if (ball.velocity.y <= 0.0F ||
        ball.position.y + ball.radius > paddle.position.y + paddle.size.y)
        return false;

    const float half_width{paddle.size.x * 0.5F};
    const float center_board{paddle.position.x + half_width};
    const float distance{ball.position.x + ball.radius - center_board};
    const float percentage{std::clamp(distance / half_width, -1.0F, 1.0F)};
    constexpr float strength{2.0F};
    const glm::vec2 old_velocity{ball.velocity};
    const glm::vec2 candidate{initial_ball_velocity.x * percentage * strength, -old_velocity.y};
    ball.position.y = paddle.position.y - ball.size.y;
    if (glm::length(candidate) > 0.0F)
        ball.velocity = glm::normalize(candidate) * glm::length(old_velocity);
    return true;
}

/** @brief 将 Windows 音频错误连同操作名交给主程序报告。 */
void check_audio(HRESULT result, const char* operation) {
    if (FAILED(result)) {
        std::ostringstream message;
        message << operation << " failed (HRESULT 0x" << std::hex << result << ')';
        throw std::runtime_error{message.str()};
    }
}

using Microsoft::WRL::ComPtr;

/** @brief 声部持有缓冲区的引用。先销毁声部，才能释放 PCM 样本。 */
struct voice_deleter {
    void operator()(IXAudio2Voice* voice) const {
        voice->DestroyVoice();
    }
};

struct sound_clip {
    std::vector<BYTE> pcm;
    std::vector<std::unique_ptr<IXAudio2SourceVoice, voice_deleter>> voices;

    /** @brief 仅在初始化阶段解码。按协商得到的采样率、声道数和位深创建声部。 */
    void load(IXAudio2& engine, const std::filesystem::path& path, std::size_t count) {
        ComPtr<IMFSourceReader> reader;
        check_audio(MFCreateSourceReaderFromURL(path.c_str(), nullptr, &reader), "Open audio");
        ComPtr<IMFMediaType> type;
        check_audio(MFCreateMediaType(&type), "Create media type");
        check_audio(type->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio), "Select audio");
        check_audio(type->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM), "Select PCM");
        constexpr DWORD stream{static_cast<DWORD>(MF_SOURCE_READER_FIRST_AUDIO_STREAM)};
        check_audio(reader->SetCurrentMediaType(stream, nullptr, type.Get()), "Request PCM");
        ComPtr<IMFMediaType> actual;
        check_audio(reader->GetCurrentMediaType(stream, &actual), "Read PCM format");
        WAVEFORMATEX* format{};
        UINT32 size{};
        check_audio(MFCreateWaveFormatExFromMFMediaType(actual.Get(), &format, &size),
                    "Get wave format");
        const std::unique_ptr<WAVEFORMATEX, decltype(&CoTaskMemFree)> wave{format, CoTaskMemFree};

        for (;;) {
            DWORD flags{};
            ComPtr<IMFSample> sample;
            check_audio(reader->ReadSample(stream, 0, nullptr, &flags, nullptr, &sample),
                        "Decode audio");
            if (flags & (MF_SOURCE_READERF_ERROR | MF_SOURCE_READERF_CURRENTMEDIATYPECHANGED))
                throw std::runtime_error{"Invalid stream or changing PCM format"};
            if (sample) {
                ComPtr<IMFMediaBuffer> buffer;
                check_audio(sample->ConvertToContiguousBuffer(&buffer), "Collect PCM samples");
                DWORD length{};
                check_audio(buffer->GetCurrentLength(&length), "Get PCM length");
                // 只预加载本例的小音频，分配内存后才加锁，避免异常跳过 Unlock。
                constexpr std::size_t max_bytes{16U * 1024U * 1024U};
                const auto offset{pcm.size()};
                if (length > max_bytes - offset)
                    throw std::runtime_error{"Decoded clip exceeds 16 MiB"};
                if (length > 0U) {
                    pcm.resize(offset + length);
                    BYTE* data{};
                    check_audio(buffer->Lock(&data, nullptr, nullptr), "Lock PCM");
                    std::copy_n(data, length, pcm.data() + offset);
                    check_audio(buffer->Unlock(), "Unlock PCM");
                }
            }
            if (flags & MF_SOURCE_READERF_ENDOFSTREAM)
                break;
        }
        if (pcm.empty() || !wave->nBlockAlign || pcm.size() % wave->nBlockAlign != 0U)
            throw std::runtime_error{"Empty or incomplete PCM frames"};

        voices.reserve(count);
        for (std::size_t i{0U}; i < count; ++i) {
            IXAudio2SourceVoice* voice{};
            check_audio(engine.CreateSourceVoice(&voice, wave.get()), "Create source voice");
            voices.emplace_back(voice);
            // XAudio2: 声部可先启动。队列为空时无声，提交数据后异步播放。
            check_audio(voice->Start(), "Start source voice");
        }
    }

    /** @brief 复用空闲声部。都在播放时略过本次触发，不打断上一声或积压过时的反馈。 */
    void play(bool loop = false) const {
        for (const auto& voice : voices) {
            XAUDIO2_VOICE_STATE state{};
            voice->GetState(&state, XAUDIO2_VOICE_NOSAMPLESPLAYED);
            if (state.BuffersQueued != 0U)
                continue;
            XAUDIO2_BUFFER buffer{};
            buffer.AudioBytes = static_cast<UINT32>(pcm.size());
            buffer.pAudioData = pcm.data();
            buffer.Flags = XAUDIO2_END_OF_STREAM;
            buffer.LoopCount = loop ? XAUDIO2_LOOP_INFINITE : 0U;
            check_audio(voice->SubmitSourceBuffer(&buffer), "Queue sound");
            return;
        }
    }
};

enum class cue { brick, solid, pickup, paddle };

/** @brief 同一条音乐跨关卡循环。四类事件各有独立声部，互不抢占。 */
class audio_engine {
public:
    audio_engine() = default;
    audio_engine(const audio_engine&) = delete;
    audio_engine& operator=(const audio_engine&) = delete;

    ~audio_engine() {
        for (auto& clip : effects)
            clip.voices.clear();
        music.voices.clear();
        master.reset();
        engine.Reset();
        if (media_started)
            MFShutdown();
        if (owns_com)
            CoUninitialize();
    }

    /** @brief 只在游戏启动时调用一次。无默认输出时仍可观察事件和画面。 */
    void init() {
        const HRESULT result{CoInitializeEx(nullptr, COINIT_MULTITHREADED)};
        // 线程可能已按另一种模型初始化 COM，只有成功的调用才需要配对释放。
        if (result != RPC_E_CHANGED_MODE) {
            check_audio(result, "Initialize COM");
            owns_com = true;
        }
        check_audio(XAudio2Create(&engine, 0U, XAUDIO2_DEFAULT_PROCESSOR), "Create XAudio2");
        IXAudio2MasteringVoice* output{};
        const HRESULT status{engine->CreateMasteringVoice(&output)};
        if (FAILED(status)) {
            std::cerr << "No audio output (HRESULT 0x" << std::hex << status << std::dec
                      << "), continuing silently\n";
            return;
        }
        master.reset(output);
        check_audio(MFStartup(MF_VERSION), "Start Media Foundation");
        media_started = true;
        load(music, "orbit.mp3", 1U);
        constexpr std::array files{"brick.mp3", "solid.wav", "pickup.wav", "paddle.wav"};
        for (std::size_t i{0U}; i < files.size(); ++i)
            load(effects[i], files[i], 4U);
        music.play(true);
    }

    /** @brief 暂停时保留队列和读指针，再次按 M 从原处继续。 */
    void toggle_music() {
        if (!master)
            return;
        const auto& voice{music.voices.front()};
        check_audio(paused ? voice->Start() : voice->Stop(), "Toggle music");
        paused = !paused;
    }

    /** @brief 触发一次事件音。无输出设备时声部列表为空。 */
    void play(cue event) const {
        effects[static_cast<std::size_t>(event)].play();
    }

    /** @brief 音乐状态与最近一次触发的事件分开显示。 */
    const char* status() const {
        if (!master)
            return "No output";
        return paused ? "Music paused" : "Music on";
    }

private:
    void load(sound_clip& clip, const char* file, std::size_t count) {
        const auto path{std::filesystem::path{OPENGL_LAB_ASSET_ROOT} / "audio" / "in_practice" /
                        file};
        try {
            clip.load(*engine.Get(), path, count);
        } catch (const std::exception& error) {
            throw std::runtime_error{path.string() + ": " + error.what()};
        }
    }

    bool owns_com{};
    bool media_started{};
    bool paused{};
    ComPtr<IXAudio2> engine;
    std::unique_ptr<IXAudio2MasteringVoice, voice_deleter> master;
    sound_clip music;
    std::array<sound_clip, 4> effects;
};

/** @brief 缓存独立纹理和像素度量。 */
struct character {
    GLuint texture{};
    glm::ivec2 size{};
    glm::ivec2 bearing{};
    FT_Pos advance{};  // 26.6 定点数，单位是 1/64 像素
};

/** @brief 先释放字体面，再释放它所属的库。加载中途出错也走同一路径。 */
struct font {
    FT_Library library{};
    FT_Face face{};
    font() = default;
    font(const font&) = delete;
    font& operator=(const font&) = delete;

    ~font() {
        if (face)
            FT_Done_Face(face);
        if (library)
            FT_Done_FreeType(library);
    }
};

/** @brief 仅在上传紧密排列的单通道位图期间改变行对齐。 */
struct unpack_scope {
    GLint previous{};
    unpack_scope() {
        // OpenGL: 保存调用前的解包状态，不能假定调用方一定使用默认值。
        glGetIntegerv(GL_UNPACK_ALIGNMENT, &previous);
        // OpenGL: 下一行从紧挨上一行的字节开始。
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    }
    ~unpack_scope() {
        glPixelStorei(GL_UNPACK_ALIGNMENT, previous);
    }
};

/** @brief 每个 texel 存一个归一化覆盖率。句柄直接写入资源所有者。 */
void upload(GLuint& texture, int width, int height, const unsigned char* pixels) {
    // OpenGL: 分配名称并绑定为二维纹理。
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    // OpenGL: 输入的单字节红色通道存入 R8，行对齐由调用方设置。
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, width, height, 0, GL_RED, GL_UNSIGNED_BYTE, pixels);
    // OpenGL: 边缘不重复，缩小时只用第 0 级。
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    // OpenGL: 上传出错时停止构建缓存，避免把不完整纹理交给绘制阶段。
    if (glGetError() != GL_NO_ERROR || !texture) {
        throw std::runtime_error{"Cannot upload glyph coverage"};
    }
}

/** @brief 复制当前字形槽，下一次 FT_Load_Char 会覆盖其中的数据。 */
void cache_glyph(character& ch, FT_GlyphSlot slot) {
    const FT_Bitmap& bitmap{slot->bitmap};
    ch.bearing = {slot->bitmap_left, slot->bitmap_top};
    ch.advance = slot->advance.x;
    if (bitmap.width == 0U || bitmap.rows == 0U)
        return;  // 空格只推进笔尖
    if (!bitmap.buffer || bitmap.pixel_mode != FT_PIXEL_MODE_GRAY || bitmap.num_grays != 256U ||
        bitmap.pitch < static_cast<int>(bitmap.width)) {
        throw std::runtime_error{"Expected a top-down grayscale glyph"};
    }
    const int width{static_cast<int>(bitmap.width)};
    const int height{static_cast<int>(bitmap.rows)};
    ch.size = {width, height};
    std::vector<unsigned char> pixels(static_cast<std::size_t>(width * height));
    for (int row{0}; row < height; ++row) {
        // FreeType: pitch 含行末填充，上传前把每行有效字节紧密排好。
        const auto* src{bitmap.buffer + static_cast<std::ptrdiff_t>(row) * bitmap.pitch};
        std::copy_n(src, width, pixels.data() + row * width);
    }
    upload(ch.texture, width, height, pixels.data());
}

/** @brief 按 H 的顶边对齐一行文字。着色器由资源管理器持有，字形纹理由本对象持有。 */
class text_renderer {
public:
    explicit text_renderer(const shader& program)
        : program{program}, color_location{program.location("text_color")} {}
    text_renderer(const text_renderer&) = delete;
    text_renderer& operator=(const text_renderer&) = delete;
    ~text_renderer() {
        for (const auto& ch : characters)
            glDeleteTextures(1, &ch.texture);
        glDeleteVertexArrays(1, &vao);
        glDeleteBuffers(1, &vbo);
    }

    /** @brief 当前上下文中只初始化一次。字形加载失败时已分配的资源随对象释放。 */
    void init(const glm::mat4& projection) {
        program.use();
        program.set_matrix(program.location("projection"), projection);
        program.set_integer(program.location("glyph"), 0);
        glGenVertexArrays(1, &vao);
        glBindVertexArray(vao);
        glGenBuffers(1, &vbo);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        // OpenGL: 每次只需容纳一个字形的两个三角形。
        glBufferData(GL_ARRAY_BUFFER, sizeof(quad), nullptr, GL_DYNAMIC_DRAW);
        glEnableVertexAttribArray(0U);
        glVertexAttribPointer(0U, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), nullptr);
        glBindVertexArray(0U);
        if (!vao || !vbo || glGetError() != GL_NO_ERROR)
            throw std::runtime_error{"Cannot initialize text geometry"};
        font ft;
        const auto path{std::filesystem::path{OPENGL_LAB_ASSET_ROOT} /
                        "fonts/lato/Lato-Regular.ttf"};
        if (FT_Init_FreeType(&ft.library) != 0) {
            throw std::runtime_error{"Cannot initialize FreeType"};
        }
        if (FT_New_Face(ft.library, path.string().c_str(), 0, &ft.face) != 0) {
            throw std::runtime_error{"Cannot load font: " + path.string()};
        }
        if (FT_Set_Pixel_Sizes(ft.face, 0U, 24U) != 0) {
            throw std::runtime_error{"Cannot set font size"};
        }

        const unpack_scope unpack;
        for (unsigned char code{32U}; code < 127U; ++code) {
            if (!FT_Get_Char_Index(ft.face, code) ||
                FT_Load_Char(ft.face, code, FT_LOAD_RENDER) != 0)
                throw std::runtime_error{"Cannot load ASCII " + std::to_string(code)};
            cache_glyph(characters[code], ft.face->glyph);
        }
        glBindTexture(GL_TEXTURE_2D, 0U);
    }

    /** @brief 在左上角原点的逻辑画布上排印一行可打印 ASCII。 */
    void render_text(std::string_view line, float x, float y, float scale, glm::vec3 color) const {
        program.use();
        program.set_color(color_location, color);
        glActiveTexture(GL_TEXTURE0);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        for (const unsigned char code : line) {
            const auto& ch{characters.at(code)};
            const float left{x + ch.bearing.x * scale};
            const float top{y + (characters['H'].bearing.y - ch.bearing.y) * scale};
            const float right{left + ch.size.x * scale};
            const float bottom{top + ch.size.y * scale};
            x += static_cast<float>(ch.advance) / 64.0F * scale;
            if (!ch.texture)
                continue;
            // OpenGL: 投影翻转 y，位图顶行仍对应 v = 0。
            // clang-format off
            const quad vertices{
                left,  bottom, 0.0F, 1.0F,
                right, top,    1.0F, 0.0F,
                left,  top,    0.0F, 0.0F,
                left,  bottom, 0.0F, 1.0F,
                right, bottom, 1.0F, 1.0F,
                right, top,    1.0F, 0.0F,
            };
            // clang-format on
            glBindTexture(GL_TEXTURE_2D, ch.texture);
            // OpenGL: 更新当前字形的顶点，VAO 和顶点格式保持不变。
            glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices.data());
            glDrawArrays(GL_TRIANGLES, 0, 6);
        }
        glBindVertexArray(0U);
    }

    /** @brief 用同一组水平步进计算居中起点，背景变化时用阴影保持对比度。 */
    void centered(std::string_view line, float y, float scale, glm::vec3 color) const {
        float width{};
        for (const unsigned char code : line)
            width += static_cast<float>(characters.at(code).advance) / 64.0F * scale;
        const float x{std::round((window_width - width) * 0.5F)};
        render_text(line, x + 1.0F, y + 2.0F, scale, glm::vec3{0.0F});
        render_text(line, x, y, scale, color);
    }

private:
    using quad = std::array<float, 24>;
    const shader& program;
    const GLint color_location;
    std::array<character, 128> characters{};
    GLuint vao{};
    GLuint vbo{};
};

enum class game_state { menu, active, win };

/** @brief A/D 保留按键状态，其他动作只在按下时触发一次。 */
struct controls {
    bool left{};
    bool right{};
    bool launch{};
    bool flip{};
    bool pause{};
    bool reset{};
    bool step{};
    bool vertical{};
    std::size_t level_offset{};
    bool confirm{};
    bool last_brick{};
    bool gallery{};
    bool music{};
    std::optional<cue> preview{};
    std::array<bool, power_specs.size()> drops{};
};

/** @brief 把输入、运动和绘制分开。失球时根据余命决定是否恢复砖块。 */
class game {
public:
    /** @brief 先加载纹理，再构造引用它们的对象。 */
    void init();
    /** @brief 先更新挡板和贴板位置，再决定是否发射。 */
    void process_input(float dt);
    /** @brief 每帧传入以秒为单位的时间间隔。 */
    void update(float dt);
    /** @brief 合成整个场景，最后按窗口实际像素尺寸呈现。 */
    void render(int width, int height);
    /** @brief 标题显示声音事件、音乐状态与道具效果。 */
    void update_title(GLFWwindow* window);
    ~game() {
        glUseProgram(0U);
    }

    controls input;

private:
    void reset_demo();
    void reset_level();
    void reset_player();
    void hit_bricks();
    void do_collisions();

    static constexpr unsigned initial_lives{3U};
    unsigned lives{initial_lives};
    game_state state{game_state::menu};

    void draw_overlay() const;
    void prepare_last_brick();

    resource_manager resources;
    std::optional<text_renderer> text;
    std::optional<texture_2d> panel;
    audio_engine audio;
    const char* last_event{"-"};

    /** @brief 标题记录触发事件，即使没有输出设备也可以核对触发点。 */
    void sound(cue event) {
        constexpr std::array names{"Brick", "Solid", "Pickup", "Paddle"};
        last_event = names[static_cast<std::size_t>(event)];
        title_dirty = true;
        audio.play(event);
    }
    std::vector<power_up> power_ups;
    void spawn_power_ups(const game_object& block);
    bool activate_power_up(const power_up& item);
    void update_power_ups(float dt);
    bool is_other_power_up_active(power_type type) const;

    bool advance(float dt);

    std::mt19937 random_engine{std::random_device{}()};

    std::optional<post_processor> effects;
    screen_effect effect{screen_effect::normal};
    double effect_time{};

    /** @brief 0.05 秒恰好是六个模拟步，用整数倒计时避免浮点相减残留。 */
    static constexpr int shake_duration{steps_per_second * 50 / 1000};
    int shake_steps{};

    game_level level;
    double elapsed{};
    std::optional<sprite_renderer> renderer;
    std::optional<particle_generator> particles;
    std::array<game_level, level_files.size()> levels;
    std::size_t current{0U};
    std::optional<game_object> player;
    std::optional<ball_object> ball;
    bool paused{};
    bool scene_dirty{true};
    bool title_dirty{true};
};

void game::init() {
    const std::filesystem::path dir{OPENGL_LAB_SHADER_DIR};
    const auto& program{
        resources.load_shader(dir / "sprite.vs", dir / "sprite.fs", nullptr, "sprite")};
    program.use();
    program.set_integer(program.location("image"), 0);
    const auto projection{glm::ortho(0.0F, 800.0F, 600.0F, 0.0F, -1.0F, 1.0F)};
    program.set_matrix(program.location("projection"), projection);
    renderer.emplace(program);

    const auto& text_shader{
        resources.load_shader(dir / "text.vs", dir / "text.fs", nullptr, "text")};
    text.emplace(text_shader);
    text->init(projection);
    // 复用精灵绘制一块半透明底色，使文字在亮色砖块和混沌效果上仍清晰可读。
    constexpr std::array<unsigned char, 4> shade{9U, 19U, 39U, 225U};
    panel.emplace(1, 1, shade.data());

    const auto& post_shader{resources.load_shader(
        dir / "postprocessing.vs", dir / "postprocessing.fs", nullptr, "postprocessing")};
    effects.emplace(post_shader);
    effects->init();

    const auto dir_textures{std::filesystem::path{OPENGL_LAB_ASSET_ROOT} / "textures/in_practice"};
    const auto& particle_shader{
        resources.load_shader(dir / "particle.vs", dir / "particle.fs", nullptr, "particle")};
    particle_shader.use();
    particle_shader.set_integer(particle_shader.location("sprite"), 0);
    particle_shader.set_matrix(particle_shader.location("projection"), projection);
    const auto& glow{resources.load_texture(dir_textures / "glow.png", "glow")};
    particles.emplace(particle_shader, glow);

    for (const auto& spec : power_specs) {
        const auto path{dir_textures / "powerups" / (std::string{spec.texture} + ".png")};
        resources.load_texture(path, spec.texture);
    }

    resources.load_texture(dir_textures / "background.png", "background");
    resources.load_texture(dir_textures / "awesomeface.png", "face");
    resources.load_texture(dir_textures / "block.png", "block");
    resources.load_texture(dir_textures / "block_solid.png", "block_solid");
    for (std::size_t i{0U}; i < levels.size(); ++i)
        levels[i].load(std::filesystem::path{OPENGL_LAB_ASSET_ROOT} / "levels" / level_files[i],
                       window_width, window_height * 0.5F, resources);

    const auto& paddle{resources.load_texture(dir_textures / "paddle.png", "paddle")};
    player.emplace(game_object{player_start, player_size, paddle});
    const auto start{on_paddle(*player, ball_radius)};
    ball.emplace(start, ball_radius, initial_ball_velocity, resources.get_texture("face"));
    reset_demo();
    audio.init();
}

void game::reset_level() {
    // 重载已经解析好的原始砖块，不把上一次演示的销毁标记带入下一次。
    level = game_level{levels[current]};
    lives = initial_lives;
}

void game::reset_player() {
    power_ups.clear();
    effect = screen_effect::normal;
    player->size = player_size;
    player->color = glm::vec3{1.0F};
    player->position = player_start;
    player->velocity = glm::vec2{0.0F};
    ball->reset(on_paddle(*player, ball->radius), initial_ball_velocity);
    elapsed = 0.0;
    particles->reset();
    scene_dirty = true;
    shake_steps = 0;
    effect_time = 0.0;
    paused = false;
    title_dirty = true;
}

void game::reset_demo() {
    last_event = "-";
    reset_level();
    reset_player();
}

/** @brief 在闭区间 [1, chance] 等概率取整数，避免对随机数直接取模的偏差。
 * @pre chance 为正数。
 */
bool should_spawn(std::mt19937& engine, int chance) {
    std::uniform_int_distribution<int> roll{1, chance};
    return roll(engine) == 1;
}

void game::spawn_power_ups(const game_object& block) {
    for (const auto& spec : power_specs) {
        if (should_spawn(random_engine, spec.chance))
            power_ups.emplace_back(spec, block.position, resources.get_texture(spec.texture));
    }
}

/** @brief 限时道具返回 true 以保留计时记录。本轮的一次性改动和被互斥规则拒绝的效果无需计时。 */
bool game::activate_power_up(const power_up& item) {
    switch (item.type) {
        case power_type::speed: {
            // 连续拾取时限制每步位移不超过一个半径，减轻离散检测的穿透问题。
            const float speed{glm::length(ball->velocity)};
            const float limit{ball->radius * steps_per_second};
            if (speed > 0.0F)
                ball->velocity *= std::min(1.2F, limit / speed);
            return false;
        }
        case power_type::sticky:
            ball->sticky = true;
            player->color = {1.0F, 0.5F, 1.0F};
            break;
        case power_type::pass_through:
            ball->pass_through = true;
            ball->color = {1.0F, 0.5F, 0.5F};
            break;
        case power_type::pad_size_increase: {
            const float center{player->position.x + player->size.x * 0.5F};
            player->size.x = std::min(player->size.x + 50.0F, static_cast<float>(window_width));
            player->position.x =
                std::clamp(center - player->size.x * 0.5F, 0.0F, window_width - player->size.x);
            if (ball->stuck)
                ball->position = on_paddle(*player, ball->radius);
            return false;
        }
        case power_type::confuse:
            if (effect == screen_effect::chaos)
                return false;
            effect = screen_effect::confuse;
            break;
        case power_type::chaos:
            if (effect == screen_effect::confuse)
                return false;
            effect = screen_effect::chaos;
            break;
    }
    return true;
}

/** @brief 调用前已取消当前道具的激活标记，只检查其余同类记录。 */
bool game::is_other_power_up_active(power_type type) const {
    return std::any_of(power_ups.begin(), power_ups.end(), [type](const power_up& item) {
        return item.activated && item.type == type;
    });
}

void game::update_power_ups(float dt) {
    for (auto& item : power_ups) {
        if (!item.destroyed)
            item.position += item.velocity * dt;
        if (!item.activated)
            continue;
        --item.remaining_steps;
        if (item.remaining_steps % steps_per_second == 0)
            title_dirty = true;
        if (item.remaining_steps > 0)
            continue;

        item.activated = false;
        if (is_other_power_up_active(item.type))
            continue;
        switch (item.type) {
            case power_type::sticky:
                ball->sticky = false;
                player->color = glm::vec3{1.0F};
                break;
            case power_type::pass_through:
                ball->pass_through = false;
                ball->color = glm::vec3{1.0F};
                break;
            case power_type::confuse:
            case power_type::chaos:
                effect = screen_effect::normal;
                break;
            case power_type::speed:
            case power_type::pad_size_increase:
                break;
        }
    }

    const auto end{std::remove_if(power_ups.begin(), power_ups.end(), [](const power_up& item) {
        return item.destroyed && !item.activated;
    })};
    power_ups.erase(end, power_ups.end());
}

/** @brief 穿透只跳过普通砖的反弹和重定位。检测、销毁和掉落仍然发生。 */
void game::hit_bricks() {
    for (auto& brick : level.bricks) {
        if (brick.destroyed)
            continue;
        const auto [hit, dir, diff_vector]{check_collision(*ball, brick)};
        if (!hit)
            continue;
        if (!brick.solid) {
            brick.destroyed = true;
            spawn_power_ups(brick);
            sound(cue::brick);
        } else {
            shake_steps = shake_duration;
            sound(cue::solid);
        }
        if (!(ball->pass_through && !brick.solid))
            resolve_brick(*ball, brick, dir, diff_vector);
    }
}

void game::do_collisions() {
    if (!ball->stuck) {
        hit_bricks();
        if (bounce_on_paddle(*ball, *player)) {
            ball->stuck = ball->sticky;
            sound(cue::paddle);
            if (ball->stuck)
                ball->position = on_paddle(*player, ball->radius);
            title_dirty = true;
        }
    }

    for (auto& item : power_ups) {
        if (item.destroyed)
            continue;
        if (item.position.y >= window_height) {
            item.destroyed = true;
            continue;
        }
        if (touches(*player, item)) {
            item.activated = activate_power_up(item);
            sound(cue::pickup);
            item.destroyed = true;
            title_dirty = true;
        }
    }
}

/** @brief 一次固定时间步。返回 false 表示演示已停下，丢弃剩余时间。 */
bool game::advance(float dt) {
    effect_time += dt;
    scene_dirty = true;
    if (shake_steps > 0)
        --shake_steps;
    // 先更新已有道具，再检查新的拾取，让刚激活的效果获得完整时长。
    update_power_ups(dt);
    ball->move(dt, window_width);
    do_collisions();
    if (ball->position.y >= window_height) {
        --lives;
        if (lives == 0U) {
            reset_level();
            state = game_state::menu;
        }
        reset_player();
        return false;
    }
    if (level.is_completed()) {
        reset_level();
        reset_player();
        effect = screen_effect::chaos;
        state = game_state::win;
        return false;
    }

    // 粒子按左上角定位。将 10 × 10 四边形的中心对准球心，再施加随机偏移。
    constexpr float half_particle_size{5.0F};
    const glm::vec2 offset{ball->radius - half_particle_size};
    particles->update(dt, *ball, ball->stuck ? 0U : 2U, offset);
    return true;
}

void game::update(float dt) {
    if (state == game_state::win)
        effect_time += dt;
    if (state != game_state::active)
        return;
    const bool single{std::exchange(input.step, false)};
    constexpr double step{1.0 / steps_per_second};
    if (single) {
        paused = true;
        title_dirty = true;
        advance(static_cast<float>(step));
        return;
    }
    if (paused)
        return;
    elapsed += dt;
    while (elapsed >= step) {
        elapsed -= step;
        if (!advance(static_cast<float>(step)) || paused) {
            elapsed = 0.0;
            break;
        }
    }
}

/** @brief 教学捷径只改变开局布局，最后一次碰撞和胜利判定沿用正常流程。 */
void game::prepare_last_brick() {
    current = 0U;
    reset_demo();
    // 第 1 关按行存储。倒序找到正对发球点的最下方普通砖，保留所有坚固砖。
    const float center{window_width * 0.5F};
    bool kept{};
    for (auto it{level.bricks.rbegin()}; it != level.bricks.rend(); ++it) {
        if (it->solid)
            continue;
        const bool aligned{it->position.x <= center && center < it->position.x + it->size.x};
        it->destroyed = kept || !aligned;
        kept = kept || aligned;
    }
    if (!kept)
        throw std::runtime_error{"Expected a central breakable brick in one.lvl"};
}

void game::process_input(float dt) {
    if (std::exchange(input.music, false)) {
        audio.toggle_music();
        title_dirty = true;
    }
    if (const auto event{std::exchange(input.preview, std::nullopt)})
        sound(*event);
    // 先消费菜单按键，避免本帧失球或过关时已按下的 Enter 被下一状态误用。
    const bool confirm{std::exchange(input.confirm, false)};
    const auto offset{std::exchange(input.level_offset, 0U)};
    if (state == game_state::win) {
        if (confirm) {
            effect = screen_effect::normal;
            state = game_state::menu;
            title_dirty = true;
        }
        input = controls{input.left, input.right};
        return;
    }
    if (state == game_state::menu) {
        if (offset != 0U) {
            current = (current + offset) % levels.size();
            reset_demo();
        }
        if (confirm) {
            state = game_state::active;
            title_dirty = true;
        }
        input = controls{input.left, input.right};
        return;
    }
    if (input.reset || input.last_brick) {
        if (input.last_brick)
            prepare_last_brick();
        else
            reset_demo();
        input = controls{input.left, input.right};
        return;
    }
    const bool launch{std::exchange(input.launch, false)};
    const bool flip{std::exchange(input.flip, false)};
    const bool vertical{std::exchange(input.vertical, false)};
    if (std::exchange(input.pause, false)) {
        paused = !paused;
        title_dirty = true;
    }

    // 窗口演示只指定生成位置和类型，仍须实际接住，沿用正常的计时和清理逻辑。
    const bool gallery{std::exchange(input.gallery, false)};
    for (std::size_t i{0U}; i < power_specs.size(); ++i) {
        const auto& spec{power_specs[i]};
        if (gallery) {
            const glm::vec2 position{70.0F + static_cast<float>(i) * 120.0F, 340.0F};
            power_ups.emplace_back(spec, position, resources.get_texture(spec.texture));
            scene_dirty = true;
        }
        if (std::exchange(input.drops[i], false)) {
            const float x{player->position.x + (player->size.x - power_size.x) * 0.5F};
            power_ups.emplace_back(spec, glm::vec2{x, 410.0F}, resources.get_texture(spec.texture));
            scene_dirty = true;
        }
    }
    if (paused)
        return;

    const float direction_x{static_cast<float>(input.right) - static_cast<float>(input.left)};
    player->velocity.x = direction_x * player_speed;
    const float next_x{player->position.x + player->velocity.x * dt};
    player->position.x = std::clamp(next_x, 0.0F, window_width - player->size.x);
    if (ball->stuck) {
        ball->position = on_paddle(*player, ball->radius);
        if (flip) {
            if (ball->velocity.x == 0.0F)
                ball->velocity =
                    glm::normalize(initial_ball_velocity) * glm::length(ball->velocity);
            ball->velocity.x = -ball->velocity.x;
        }
        if (vertical)
            ball->velocity = {0.0F, -glm::length(ball->velocity)};
        if (launch || vertical)
            ball->stuck = false;
        if (flip || launch || vertical)
            title_dirty = true;
    }
}

void game::render(int width, int height) {
    // 暂停时复用前一张解析结果，单步或放入新道具后才需要重绘。
    if (!paused || scene_dirty) {
        effects->begin_render();
        renderer->draw_sprite(resources.get_texture("background"), {0.0F, 0.0F},
                              {window_width, window_height});
        level.draw(*renderer);
        player->draw(*renderer);
        for (const auto& item : power_ups) {
            if (!item.destroyed)
                item.draw(*renderer);
        }
        particles->draw(*renderer);
        ball->draw(*renderer);
        effects->end_render();
        scene_dirty = false;
    }
    effects->render(*renderer, width, height, static_cast<float>(effect_time), effect,
                    shake_steps > 0);
    // OpenGL: 后期处理已恢复混合并设置居中的视口，文字不参与反色、晃动和卷积。
    draw_overlay();
}

void game::draw_overlay() const {
    const glm::vec3 white{1.0F};
    const glm::vec3 mint{0.40F, 1.0F, 0.78F};
    const glm::vec3 gold{1.0F, 0.85F, 0.36F};
    if (state == game_state::active) {
        renderer->draw_sprite(*panel, {0.0F, 0.0F}, {100.0F, 30.0F});
        text->render_text("Lives: " + std::to_string(lives), 5.0F, 5.0F, 1.0F, white);
        if (paused)
            text->centered("Paused   /   P to resume", 380.0F, 1.0F, gold);
        return;
    }

    renderer->draw_sprite(*panel, {160.0F, 332.0F}, {480.0F, 144.0F});
    if (state == game_state::menu) {
        text->centered("LEVEL  0" + std::to_string(current + 1U) + "  /  04", 355.0F, 0.8F, mint);
        text->centered("Press ENTER to start", 393.0F, 1.3F, white);
        text->centered("W / S   Select level", 438.0F, 0.85F, gold);
    } else {
        text->centered("You won!", 365.0F, 1.6F, mint);
        text->centered("ENTER   Level select      ESC   Quit", 425.0F, 0.9F, gold);
    }
}

void game::update_title(GLFWwindow* window) {
    if (!title_dirty)
        return;
    std::array<char, 180> title{};
    const char* status{state == game_state::menu  ? "Menu: W/S Enter"
                       : state == game_state::win ? "Win: Enter"
                       : paused                   ? "Paused"
                       : !ball->stuck             ? "Flying"
                       : ball->velocity.x > 0.0F  ? "Right: Space"
                       : ball->velocity.x < 0.0F  ? "Left: Space"
                                                  : "Up: Space"};
    const auto seconds{[this](power_type type) {
        int longest{};
        for (const auto& item : power_ups) {
            if (item.activated && item.type == type)
                longest = std::max(longest, item.remaining_steps);
        }
        return (longest + steps_per_second - 1) / steps_per_second;
    }};
    std::snprintf(
        title.data(), title.size(),
        "Text %zu/4 | %s | Lives %u | %s | %s | M 7890 | Speed %.0f Width %.0f | Hold %d Pass %d "
        "Flip %d Edge %d | "
        "A/D Space F 1-6 G K V P N R Esc",
        current + 1U, status, lives, audio.status(), last_event, glm::length(ball->velocity),
        player->size.x, seconds(power_type::sticky), seconds(power_type::pass_through),
        seconds(power_type::confuse), seconds(power_type::chaos));
    // GLFW: 拾取和剩余整秒数变化时刷新标题。
    glfwSetWindowTitle(window, title.data());
    title_dirty = false;
}

/** @brief 分开处理连续移动与单次操作，忽略系统的按键重复事件。 */
void on_key(GLFWwindow* window, int key, int, int event, int) {
    if (event == GLFW_REPEAT)
        return;
    // GLFW: 从当前窗口取回本实例的输入状态。
    auto& input{static_cast<game*>(glfwGetWindowUserPointer(window))->input};
    const bool pressed{event == GLFW_PRESS};
    if (key == GLFW_KEY_A)
        input.left = pressed;
    if (key == GLFW_KEY_D)
        input.right = pressed;
    if (!pressed)
        return;
    if (key == GLFW_KEY_ESCAPE) {
        // GLFW: 让主循环退出后在当前上下文中释放资源。
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    }
    if (key >= GLFW_KEY_1 && key <= GLFW_KEY_6)
        input.drops[static_cast<std::size_t>(key - GLFW_KEY_1)] = true;
    if (key == GLFW_KEY_M)
        input.music = true;
    if (key >= GLFW_KEY_7 && key <= GLFW_KEY_9)
        input.preview = static_cast<cue>(key - GLFW_KEY_7);
    if (key == GLFW_KEY_0)
        input.preview = cue::paddle;
    if (key == GLFW_KEY_G)
        input.gallery = true;
    // GLFW: 一帧内可能收到多次独立按下。按顺序累计选关，确认后不再改变本次选择。
    if (!input.confirm && (key == GLFW_KEY_W || key == GLFW_KEY_S)) {
        const auto count{level_files.size()};
        const auto delta{key == GLFW_KEY_W ? 1U : count - 1U};
        input.level_offset = (input.level_offset + delta) % count;
    }
    if (key == GLFW_KEY_ENTER)
        input.confirm = true;
    if (key == GLFW_KEY_K)
        input.last_brick = true;
    if (key == GLFW_KEY_V)
        input.vertical = true;
    if (key == GLFW_KEY_SPACE)
        input.launch = true;
    if (key == GLFW_KEY_F)
        input.flip = true;
    if (key == GLFW_KEY_P)
        input.pause = true;
    if (key == GLFW_KEY_N)
        input.step = true;
    if (key == GLFW_KEY_R)
        input.reset = true;
}

/** @brief 按帧处理输入和绘制，画布尺寸始终为 800 × 600。 */
void run(GLFWwindow* window) {
    game scene;
    // GLFW: 按键回调使用当前窗口的状态。
    glfwSetWindowUserPointer(window, &scene);
    glfwSetKeyCallback(window, on_key);
    int width{}, height{};

    // OpenGL: y 轴翻转后两个三角形在窗口坐标中为逆时针，保留背面剔除。
    glEnable(GL_CULL_FACE);
    // OpenGL: 纹理的 RGB 未预乘 alpha。先画背景，再叠放透明精灵。
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    // OpenGL: 同层图形由绘制顺序决定覆盖关系。
    glDisable(GL_DEPTH_TEST);
    scene.init();

    // OpenGL: 用黑色清除视口外的留边。
    glClearColor(0.0F, 0.0F, 0.0F, 1.0F);
    // GLFW: 请求随显示器刷新交换缓冲，移动距离由实际帧间隔决定。
    glfwSwapInterval(1);
    // GLFW: 计时器以秒为单位，资源加载时间不计入第一帧。
    double previous{glfwGetTime()};
    // GLFW: 退出键与窗口关闭按钮共用退出标记。
    while (!glfwWindowShouldClose(window)) {
        // GLFW: 分发按键和尺寸变化，在当前帧使用最新状态。
        glfwPollEvents();
        // GLFW: 每帧读取实际像素尺寸，用于最后一遍显示。
        glfwGetFramebufferSize(window, &width, &height);
        if (width == 0 || height == 0) {
            // GLFW: 最小化时等待恢复或关闭，跳过暂停期间的位移。
            if (!glfwWindowShouldClose(window))
                glfwWaitEvents();
            previous = glfwGetTime();
            continue;
        }
        const double now{glfwGetTime()};
        const float dt{static_cast<float>(std::clamp(now - previous, 0.0, 0.1))};
        previous = now;
        scene.process_input(dt);
        scene.update(dt);
        scene.update_title(window);
        scene.render(width, height);
        if (glGetError() != GL_NO_ERROR)
            throw std::runtime_error{"Text rendering failed"};
        // GLFW: 呈现绘制完成的一帧。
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
    GLFWwindow* window{
        glfwCreateWindow(window_width, window_height, "Render text", nullptr, nullptr)};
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
