/**
 * @file main.cpp
 * @brief 在 OpenGL 3.3 Core 下定位 API 错误，检查着色器和离屏法线。
 * @details 支持调试输出时使用同步回调。故意出错的指令只在按键后执行，
 *          每步取走预期错误，不让它们混入正常绘制的检查。
 */
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include <glad/glad.h>

#include <GLFW/glfw3.h>

#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#ifndef OPENGL_LAB_ASSET_ROOT
#define OPENGL_LAB_ASSET_ROOT "."
#endif

namespace {

/** @brief 为两个并排视口预留宽度，实际渲染尺寸取自帧缓冲。 */
constexpr int window_width{1080};
constexpr int window_height{600};

/** @brief GLAD 3.3 未生成这些扩展声明。数值取自 KHR_debug 和 ARB_debug_output。 */
namespace debug {
constexpr GLenum output{0x92E0U};  // 仅核心 4.3 和 KHR 路径有此开关。
constexpr GLenum synchronous{0x8242U};
constexpr GLenum api{0x8246U};
constexpr GLenum application{0x824AU};
constexpr GLenum error{0x824CU};
constexpr GLenum high{0x9146U};
constexpr GLenum medium{0x9147U};
constexpr GLint context_bit{0x00000002};

using listener = void(APIENTRY*)(GLenum, GLenum, GLuint, GLenum, GLsizei, const GLchar*,
                                 const void*);
using callback_fn = void(APIENTRY*)(listener, const void*);
using control_fn = void(APIENTRY*)(GLenum, GLenum, GLenum, GLsizei, const GLuint*, GLboolean);
using insert_fn = void(APIENTRY*)(GLenum, GLenum, GLuint, GLenum, GLsizei, const GLchar*);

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

/** @brief 只有三个入口齐全才能演示过滤、回调和插入消息。 */
struct channel {
    const char* name{"glGetError"};
    callback_fn callback{};
    control_fn control{};
    insert_fn insert{};
    bool has_output_switch{};
};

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

/** @brief 切换过滤规则时先覆盖全部类别，避免沿用上次的开关。 */
void filter(const channel& log, bool high_only) {
    // OpenGL: count 为 0 表示按类别筛选，不指定消息 ID。
    log.control(GL_DONT_CARE, GL_DONT_CARE, GL_DONT_CARE, 0, nullptr,
                high_only ? GL_FALSE : GL_TRUE);
    if (high_only) {
        log.control(api, error, high, 0, nullptr, GL_TRUE);
    }
}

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

/** @brief 切换路径前移除回调，恢复消息类别和同步开关。 */
void disconnect(const channel& log) {
    if (log.callback) {
        log.callback(nullptr, nullptr);
        filter(log, false);
        // OpenGL: 停用同步输出，轮询路径不依赖任何回调。
        glDisable(synchronous);
        if (log.has_output_switch) {
            glDisable(output);
        }
    }
}
}  // namespace debug

#ifdef GLAD_DEBUG
/** @brief 让示例亲自读取错误，避免 GLAD 的默认后置回调先取走它。 */
void leave_errors_pending(const char*, void*, int, ...) {}
#endif

/** @brief 错误标记与调试消息 ID 属于两套不同的编号。 */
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

/** @brief 在有界的测试中分别读取错误，不能让预期错误掩盖其他失败。 */
void expect(GLenum actual, GLenum expected) {
    std::cout << "[poll] " << actual << " " << error_name(actual) << '\n';
    if (actual != expected) {
        throw std::runtime_error{"Unexpected OpenGL error code"};
    }
}

/** @brief D 键重放底本案例和排错练习。绘制程序不会在此处被替换。 */
void diagnose(const debug::channel& log, GLuint texture, GLuint vbo, GLint matrix_location) {
    if (CHECK_ERRORS() != GL_NO_ERROR) {
        throw std::runtime_error{"Pending error before demonstration"};
    }
    if (log.insert) {
        // OpenGL: 插入应用消息不设置 GL 错误标记，过滤条件同样适用。
        log.insert(debug::application, debug::error, 0U, debug::medium, -1, "error message here");
    }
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

    // OpenGL: GL_VERTEX_ARRAY 不是缓冲目标，合法的顶点缓冲目标是 GL_ARRAY_BUFFER。
    glBindBuffer(GL_VERTEX_ARRAY, vbo);
    expect(CHECK_ERRORS(), GL_INVALID_ENUM);

    // OpenGL: 复现练习中的错误纹理目标，以及未选中程序就写入矩阵。
    glTexImage2D(GL_FRAMEBUFFER, 0, GL_RGB, 1, 1, 0, GL_RGB, GL_UNSIGNED_BYTE, nullptr);
    expect(CHECK_ERRORS(), GL_INVALID_ENUM);
    // OpenGL: 解除程序绑定，下一次绘制会重新选中正确程序。
    glUseProgram(0U);
    const glm::mat4 identity{1.0F};
    // GLM/OpenGL: 矩阵本身有效，但此时没有接受更新的当前程序。
    glUniformMatrix4fv(matrix_location, 1, GL_FALSE, glm::value_ptr(identity));
    expect(CHECK_ERRORS(), GL_INVALID_OPERATION);
    std::cout << "[poll] done\n" << std::flush;
}

/** @brief Assimp 已把节点变换应用到顶点，这里的模型矩阵为单位矩阵。 */
constexpr const char* model_vertex_source{R"glsl(#version 330 core
layout (location = 0) in vec3 a_pos;
layout (location = 1) in vec3 a_normal;
uniform mat4 view_projection;
out vec3 normal_world;

void main()
{
    normal_world = a_normal;
    gl_Position = view_projection * vec4(a_pos, 1.0);
}
)glsl"};

/** @brief 同一份插值法线可直接输出，也可先编码为可见颜色。 */
constexpr const char* model_fragment_source{R"glsl(#version 330 core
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
)glsl"};

/** @brief C 键专用反例，未声明的变量应导致编译失败。 */
constexpr const char* broken_vertex_source{R"glsl(#version 330 core
void main()
{
    gl_Position = vec4(missing_position, 1.0);
}
)glsl"};

/** @brief 矩形覆盖当前视口，右上角预览由视口的位置决定。 */
constexpr const char* quad_vertex_source{R"glsl(#version 330 core
layout (location = 0) in vec2 a_pos;
layout (location = 1) in vec2 a_tex_coord;
out vec2 uv;

void main()
{
    gl_Position = vec4(a_pos, 0.0, 1.0);
    uv = a_tex_coord;
}
)glsl"};

/** @brief 主画面从法线贴图计算光照，小窗原样展示同一颜色附件。 */
constexpr const char* quad_fragment_source{R"glsl(#version 330 core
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
)glsl"};

/** @brief 编译单个着色阶段，失败时打印日志并返回 0。 */
GLuint compile_shader(GLenum shader_type, const char* source) {
    // OpenGL: 创建对应阶段的着色器对象。
    const GLuint shader{glCreateShader(shader_type)};
    if (!shader) {
        std::cerr << "Cannot create shader\n";
        return 0U;
    }
    // OpenGL: 驱动复制源码，最后一个参数为空表示源字符串以零结尾。
    glShaderSource(shader, 1, &source, nullptr);
    // OpenGL: 编译错误需要单独查询，不能靠返回值判断。
    glCompileShader(shader);

    GLint success{GL_FALSE};
    // OpenGL: 检查当前阶段能否参与链接。
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (success == GL_TRUE) {
        return shader;
    }

    std::array<char, 1024> info_log{};
    // OpenGL: 读取编译诊断，保留源码行号便于定位。
    glGetShaderInfoLog(shader, static_cast<GLsizei>(info_log.size()), nullptr, info_log.data());
    std::cerr << "Failed to compile shader:\n" << info_log.data() << '\n';
    // OpenGL: 释放编译失败的对象，不能把它交给链接器。
    glDeleteShader(shader);
    return 0U;
}

/** @brief 链接一对着色器，调用方负责释放成功返回的句柄。 */
GLuint create_shader_program(const char* vertex_source, const char* fragment_source) {
    const GLuint vertex_shader{compile_shader(GL_VERTEX_SHADER, vertex_source)};
    if (vertex_shader == 0U) {
        return 0U;
    }

    const GLuint fragment_shader{compile_shader(GL_FRAGMENT_SHADER, fragment_source)};
    if (fragment_shader == 0U) {
        glDeleteShader(vertex_shader);
        return 0U;
    }

    // OpenGL: 程序对象负责链接不同着色阶段。
    const GLuint shader_program{glCreateProgram()};
    if (!shader_program) {
        glDeleteShader(vertex_shader);
        glDeleteShader(fragment_shader);
        return 0U;
    }
    // OpenGL: 将刚才编译的各阶段接入同一程序。
    glAttachShader(shader_program, vertex_shader);
    glAttachShader(shader_program, fragment_shader);
    // OpenGL: 链接时检查阶段接口，并决定活动 uniform 的位置。
    glLinkProgram(shader_program);

    glDeleteShader(vertex_shader);
    glDeleteShader(fragment_shader);

    GLint success{GL_FALSE};
    // OpenGL: 编译成功的阶段也可能因接口不匹配而链接失败。
    glGetProgramiv(shader_program, GL_LINK_STATUS, &success);
    if (success == GL_TRUE) {
        return shader_program;
    }

    std::array<char, 1024> info_log{};
    // OpenGL: 获取程序链接诊断，区别于单个阶段的编译日志。
    glGetProgramInfoLog(shader_program, static_cast<GLsizei>(info_log.size()), nullptr,
                        info_log.data());
    std::cerr << "Failed to link shader program:\n" << info_log.data() << '\n';
    // OpenGL: 回收链接失败的程序，避免继续使用无效接口。
    glDeleteProgram(shader_program);
    return 0U;
}

/** @brief 初始化时就检查位置，避免把缺少的 uniform 误当作有效输入。 */
GLint location(GLuint program, const char* name) {
    // OpenGL: 位置只属于本次成功链接的程序。
    const GLint value{glGetUniformLocation(program, name)};
    if (value < 0) {
        throw std::runtime_error{std::string{"Inactive uniform: "} + name};
    }
    return value;
}

struct vertex {
    glm::vec3 position;
    glm::vec3 normal;
};

/** @brief 只取背包的几何数据，避免纹理颜色掩盖法线方向。 */
std::vector<vertex> load_pack() {
    const auto path{std::filesystem::path{OPENGL_LAB_ASSET_ROOT} /
                    "models/trail_pack/trail_pack.obj"};
    Assimp::Importer importer{};
    // Assimp: 三角化保留点线。按图元分组后，只对要绘制的三角形检查法线。
    constexpr unsigned int flags{aiProcess_Triangulate | aiProcess_SortByPType |
                                 aiProcess_PreTransformVertices};
    const aiScene* scene{importer.ReadFile(path.string(), flags)};
    if (!scene || !scene->HasMeshes()) {
        throw std::runtime_error{"Cannot load " + path.string() + ": " + importer.GetErrorString()};
    }
    std::vector<vertex> vertices{};
    for (unsigned int i{0U}; i < scene->mNumMeshes; ++i) {
        const aiMesh& mesh{*scene->mMeshes[i]};
        if ((mesh.mPrimitiveTypes & aiPrimitiveType_TRIANGLE) == 0U)
            continue;
        if (!mesh.HasNormals()) {
            throw std::runtime_error{"Missing normals in " + path.string()};
        }
        for (unsigned int j{0U}; j < mesh.mNumFaces; ++j) {
            const aiFace& face{mesh.mFaces[j]};
            if (face.mNumIndices != 3U) {
                throw std::runtime_error{"Expected triangles in " + path.string()};
            }
            for (unsigned int k{0U}; k < 3U; ++k) {
                const unsigned int index{face.mIndices[k]};
                const auto& p{mesh.mVertices[index]};
                const auto& n{mesh.mNormals[index]};
                vertices.push_back({{p.x, p.y, p.z}, {n.x, n.y, n.z}});
            }
        }
    }
    if (vertices.empty())
        throw std::runtime_error{"No triangle faces in " + path.string()};
    if (vertices.size() > static_cast<std::size_t>(std::numeric_limits<GLsizei>::max())) {
        throw std::runtime_error{"Invalid vertex count in " + path.string()};
    }
    return vertices;
}

/** @brief 初始化中途抛出异常也在当前上下文销毁前回收已取得的对象。 */
struct resources {
    GLuint model{};
    GLuint quad{};
    GLint matrix{};
    GLint mode{};
    GLint preview{};
    GLsizei count{};
    std::array<GLuint, 2> vaos{};
    std::array<GLuint, 2> buffers{};
    GLuint fbo{};
    GLuint normal_texture{};
    GLuint depth{};
    int width{};
    int height{};

    resources() = default;
    resources(const resources&) = delete;
    resources& operator=(const resources&) = delete;
    ~resources() {
        glUseProgram(0U);
        // OpenGL: 先释放引用附件和缓冲的容器，再回收实际存储。
        glDeleteFramebuffers(1, &fbo);
        glDeleteRenderbuffers(1, &depth);
        glDeleteTextures(1, &normal_texture);
        // OpenGL: 先释放保存属性绑定的 VAO，再删除两组 VBO。
        glDeleteVertexArrays(2, vaos.data());
        glDeleteBuffers(2, buffers.data());
        if (model)
            glDeleteProgram(model);
        if (quad)
            glDeleteProgram(quad);
    }
};

/** @brief 为模型和预览共用两组 attribute 格式，分别使用独立 VAO。 */
void upload(GLuint vao, GLuint buffer, const void* data, GLsizeiptr bytes, GLint components,
            GLsizei stride, std::size_t offset) {
    // OpenGL: VAO 记录下方的属性格式与各自引用的 VBO。
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, buffer);
    // OpenGL: 一次性复制顶点，绘制期间不再修改。
    glBufferData(GL_ARRAY_BUFFER, bytes, data, GL_STATIC_DRAW);
    // OpenGL: 模型使用两个 vec3，矩形使用两个 vec2。
    glVertexAttribPointer(0U, components, GL_FLOAT, GL_FALSE, stride, nullptr);
    glVertexAttribPointer(1U, components, GL_FLOAT, GL_FALSE, stride,
                          reinterpret_cast<const void*>(offset));
    // OpenGL: 启用数组后才按顶点取值。
    glEnableVertexAttribArray(0U);
    glEnableVertexAttribArray(1U);
    glBindVertexArray(0U);
}

/** @brief 只在实际像素尺寸改变时重新分配离屏附件。 */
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

/** @brief 只创建一次程序、顶点数组与附件名称。 */
void initialize(resources& gpu) {
    const auto vertices{load_pack()};
    gpu.model = create_shader_program(model_vertex_source, model_fragment_source);
    gpu.quad = create_shader_program(quad_vertex_source, quad_fragment_source);
    if (!gpu.model || !gpu.quad)
        throw std::runtime_error{"Cannot build scene programs"};
    gpu.matrix = location(gpu.model, "view_projection");
    gpu.mode = location(gpu.model, "mode");
    gpu.preview = location(gpu.quad, "preview");
    glUseProgram(gpu.quad);
    // OpenGL: sampler2D 取纹理单元编号，不是纹理对象名称。
    glUniform1i(location(gpu.quad, "fbo_attachment"), 0);
    glUseProgram(0U);

    // OpenGL: 第一组绘制背包，第二组绘制带 UV 的矩形。
    glGenVertexArrays(2, gpu.vaos.data());
    glGenBuffers(2, gpu.buffers.data());
    gpu.count = static_cast<GLsizei>(vertices.size());
    upload(gpu.vaos[0], gpu.buffers[0], vertices.data(),
           static_cast<GLsizeiptr>(vertices.size() * sizeof(vertex)), 3, sizeof(vertex),
           offsetof(vertex, normal));
    constexpr std::array<float, 24> quad{-1.0F, -1.0F, 0.0F, 0.0F, 1.0F,  -1.0F, 1.0F, 0.0F,
                                         1.0F,  1.0F,  1.0F, 1.0F, -1.0F, -1.0F, 0.0F, 0.0F,
                                         1.0F,  1.0F,  1.0F, 1.0F, -1.0F, 1.0F,  0.0F, 1.0F};
    upload(gpu.vaos[1], gpu.buffers[1], quad.data(), sizeof(quad), 2, 4 * sizeof(float),
           2U * sizeof(float));

    // OpenGL: 颜色附件只用第 0 级，最近邻便于核对各像素。
    glGenTextures(1, &gpu.normal_texture);
    glBindTexture(GL_TEXTURE_2D, gpu.normal_texture);
    // OpenGL: 不使用 mip 过滤，只有一级的附件也能完整采样。
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    // OpenGL: 按首次取得的帧缓冲大小分配附件存储。
    glGenFramebuffers(1, &gpu.fbo);
    glGenRenderbuffers(1, &gpu.depth);
    if (CHECK_ERRORS() != GL_NO_ERROR)
        throw std::runtime_error{"Scene initialization failed"};
}

/** @brief 模型固定，切换观察方向可以检查背面的负法线分量。 */
void draw_model(const resources& gpu, GLint mode, bool back, int x, int width) {
    // OpenGL: 两侧使用各自的实际宽度，奇数宽度不会遗漏最后一列。
    glViewport(x, 0, width, gpu.height);
    // GLM/OpenGL: 只改变观察方向，不把世界空间法线随相机旋转。
    const glm::vec3 eye{back ? glm::vec3{-1.65F, 0.94F, -3.85F} : glm::vec3{1.65F, 0.94F, 3.85F}};
    const auto view{glm::lookAt(eye, glm::vec3{0.0F, 0.06F, 0.0F}, glm::vec3{0.0F, 1.0F, 0.0F})};
    const float aspect{static_cast<float>(width) / static_cast<float>(gpu.height)};
    const auto view_projection{glm::perspective(glm::radians(41.0F), aspect, 0.1F, 100.0F) * view};
    glUseProgram(gpu.model);
    glUniformMatrix4fv(gpu.matrix, 1, GL_FALSE, glm::value_ptr(view_projection));
    glUniform1i(gpu.mode, mode);
    glBindVertexArray(gpu.vaos[0]);
    // OpenGL: 顶点已经按三角形展开，不需要索引缓冲。
    glDrawArrays(GL_TRIANGLES, 0, gpu.count);
}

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

/** @brief 第三页先存法线，再分别绘制光照和右上角的诊断小窗。 */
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

/** @brief 按键回调只记录请求，避免在 GLFW 处理事件时执行出错演示。 */
struct controls {
    int page{};
    bool back{};
    bool next_channel{};
    bool filter{};
    bool probe{};
    bool compile{};
    bool changed{true};
};

/** @brief 每次按下只执行一次，忽略系统重复消息。 */
void key_callback(GLFWwindow* window, int key, int, int action, int) {
    if (action != GLFW_PRESS)
        return;
    // GLFW: 用户指针指向主循环存活期间的输入状态。
    auto& input{*static_cast<controls*>(glfwGetWindowUserPointer(window))};
    switch (key) {
        // GLFW: 通知主循环结束，保留清理 OpenGL 对象的机会。
        case GLFW_KEY_ESCAPE:
            glfwSetWindowShouldClose(window, GLFW_TRUE);
            return;
        case GLFW_KEY_SPACE:
            input.page = (input.page + 1) % 3;
            break;
        case GLFW_KEY_R:
            input.back = !input.back;
            break;
        case GLFW_KEY_M:
            input.next_channel = true;
            break;
        case GLFW_KEY_F:
            input.filter = true;
            break;
        case GLFW_KEY_D:
            input.probe = true;
            return;
        case GLFW_KEY_C:
            input.compile = true;
            return;
        default:
            return;
    }
    input.changed = true;
}

/** @brief M 依次选择可用的扩展路径和纯 3.3 轮询路径。 */
void run(GLFWwindow* window) {
    controls input{};
    // GLFW: 注册回调前先提供属于当前窗口的状态。
    glfwSetWindowUserPointer(window, &input);
    glfwSetKeyCallback(window, key_callback);
    const bool core_or_khr{debug::has_core_or_khr()};
    std::vector<debug::channel> channels{};
    for (const bool arb : {false, true}) {
        const auto candidate{debug::load(arb, core_or_khr)};
        if (candidate.callback) {
            channels.push_back(candidate);
        }
    }
    channels.emplace_back();
    std::size_t selected{0U};
    bool high_only{false};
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
    debug::connect(channels[selected], high_only);
    resources gpu{};
    initialize(gpu);
    constexpr std::array pages{"1/3 Lighting", "2/3 Raw | Mapped", "3/3 FBO + preview"};
    // GLFW: 渲染前处理上一次事件轮询收到的按键。
    while (!glfwWindowShouldClose(window)) {
        if (input.next_channel) {
            debug::disconnect(channels[selected]);
            selected = (selected + 1U) % channels.size();
            high_only = false;
            debug::connect(channels[selected], high_only);
            input.next_channel = false;
        }
        const auto& log{channels[selected]};
        if (input.filter) {
            if (log.callback) {
                high_only = !high_only;
                debug::filter(log, high_only);
            }
            input.filter = false;
        }
        if (input.changed) {
            const std::string title{
                std::string{"Debug "} + pages[input.page] +
                (input.back ? " Back | " : " Front | ") + log.name +
                (log.callback ? (high_only ? " High" : " All") : " Only") +
                " | Space: next  D: errors  F: filter  M: mode  C: GLSL  R: turn  Esc: exit"};
            // GLFW: 暴露当前路径，不能把无回调误解成没有 API 错误。
            glfwSetWindowTitle(window, title.c_str());
            std::cout << title << std::endl;
            input.changed = false;
        }
        if (input.probe) {
            diagnose(log, gpu.normal_texture, gpu.buffers[0], gpu.matrix);
            input.probe = false;
        }
        if (input.compile) {
            std::cout << "[expected] invalid vertex shader" << std::endl;
            const GLuint broken{compile_shader(GL_VERTEX_SHADER, broken_vertex_source)};
            if (broken) {
                glDeleteShader(broken);
                throw std::runtime_error{"Invalid shader unexpectedly compiled"};
            }
            input.compile = false;
        }
        int width{};
        int height{};
        // GLFW: 使用实际像素数，最小化或不足两个视口时等待尺寸恢复。
        glfwGetFramebufferSize(window, &width, &height);
        if (width < 2 || height < 1) {
            // GLFW: 无需在最小化期间忙等。
            glfwWaitEvents();
            continue;
        }
        resize(gpu, width, height);
        render(gpu, input.page, input.back);
        if (CHECK_ERRORS() != GL_NO_ERROR)
            throw std::runtime_error{"Unexpected rendering error"};
        // GLFW: 交换前已经合成预览，随后收取窗口与键盘事件。
        glfwSwapBuffers(window);
        glfwPollEvents();
    }
    debug::disconnect(channels[selected]);
}

/** @brief 请求 3.3 Core 调试上下文。失败时只撤销调试请求。 */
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
}  // namespace

/** @brief 先建立当前上下文，再加载函数并进入教学案例。 */
int main() {
    // GLFW: 平台初始化成功后才能请求窗口。
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW\n";
        return EXIT_FAILURE;
    }
    GLFWwindow* window{create_window()};
    int result{EXIT_FAILURE};
    if (window) {
        // GLFW: 入口地址与当前线程上的上下文相关。
        glfwMakeContextCurrent(window);
        // GLAD: 加载本项目生成的 3.3 函数表。
        if (gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress)) &&
            GLAD_GL_VERSION_3_3) {
#ifdef GLAD_DEBUG
            // GLAD: 关闭默认后置错误查询，保留驱动的调试输出回调。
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
