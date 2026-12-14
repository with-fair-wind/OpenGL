/**
 * @file main.cpp
 * @brief 高级数据独立示例。
 * @details 交错与分块布局左右对照。空格切换映射和复制路径，C 换色，Esc 退出。
 */

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <memory>
#include <random>
#include <string>
#include <vector>

#include <glad/glad.h>

#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

namespace {

/** @brief 当前渲染线程是否已发生 API 错误；GLAD 调试回调不可把错误悄悄消费掉。 */
bool api_error{false};
#ifdef GLAD_DEBUG
/** @brief 使用原始函数指针查询，避免递归调用 GLAD 的调试包装层。 */
void after_gl_call(const char* name, void*, int, ...) {
    // OpenGL: 原始查询不再触发 GLAD 回调；保存错误标记，避免查询消费后丢失失败状态。
    for (GLenum error{glad_glGetError()}; error != GL_NO_ERROR; error = glad_glGetError()) {
        std::cerr << "OpenGL call failed: " << name << ": " << error << '\n';
        api_error = true;
    }
}
#endif

/** @brief 初始客户区尺寸；实际绘制使用 GLFW 报告的帧缓冲尺寸。 */
constexpr int window_width{1000};
constexpr int window_height{500};

/** @brief 在有效上下文销毁前释放本示例创建的全部 GPU 对象。 */
struct gpu_resources {
    std::vector<GLuint> buffers{};
    std::vector<GLuint> arrays{};
    std::vector<GLuint> textures{};
    std::vector<GLuint> framebuffers{};
    std::vector<GLuint> renderbuffers{};
    std::vector<GLuint> programs{};

    gpu_resources() = default;
    gpu_resources(const gpu_resources&) = delete;
    gpu_resources& operator=(const gpu_resources&) = delete;
    ~gpu_resources() {
        // OpenGL: 删除缓冲对象；资源守卫在上下文仍有效时执行。
        glDeleteBuffers(static_cast<GLsizei>(buffers.size()), buffers.data());
        // OpenGL: 删除顶点数组状态对象。
        glDeleteVertexArrays(static_cast<GLsizei>(arrays.size()), arrays.data());
        // OpenGL: 删除纹理存储。
        glDeleteTextures(static_cast<GLsizei>(textures.size()), textures.data());
        // OpenGL: 删除 FBO；附件对象由资源守卫分别删除。
        glDeleteFramebuffers(static_cast<GLsizei>(framebuffers.size()), framebuffers.data());
        // OpenGL: 删除渲染缓冲存储。
        glDeleteRenderbuffers(static_cast<GLsizei>(renderbuffers.size()), renderbuffers.data());
        for (const GLuint program : programs) {
            // OpenGL: 释放不再使用的程序对象。
            glDeleteProgram(program);
        }
    }
};

/** @brief 以物理像素同步视口；零尺寸窗口由主循环暂停绘制。 */
void framebuffer_size_callback(GLFWwindow*, int width, int height) {
    // OpenGL: 视口尺寸使用帧缓冲像素，而非逻辑窗口尺寸。
    glViewport(0, 0, width, height);
}

/** @brief 编译一个阶段，失败时打印驱动日志并释放 shader。 */
GLuint compile_shader(GLenum type, const char* source) {
    // OpenGL: 创建一个着色器阶段对象。
    const GLuint shader{glCreateShader(type)};
    // OpenGL: 提交内嵌 GLSL，字符串长度以结尾空字符确定。
    glShaderSource(shader, 1, &source, nullptr);
    // OpenGL: 由当前上下文的驱动编译 GLSL。
    glCompileShader(shader);
    GLint success{GL_FALSE};
    // OpenGL: 查询编译状态，避免使用失败的阶段。
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (success == GL_TRUE) {
        return shader;
    }
    std::array<char, 4096> log{};
    // OpenGL: 读取驱动的编译诊断。
    glGetShaderInfoLog(shader, static_cast<GLsizei>(log.size()), nullptr, log.data());
    std::cerr << "Shader compilation failed:\n" << log.data() << '\n';
    // OpenGL: 释放阶段引用；已附加的阶段由 program 保持到链接结束。
    glDeleteShader(shader);
    return 0U;
}

/** @brief 链接顶点/片段与可选几何阶段；成功后由 resources 持有 program。 */
GLuint create_program(gpu_resources& resources, const char* vertex, const char* fragment,
                      const char* geometry = nullptr) {
    std::array<GLuint, 3> shaders{};
    shaders[0] = compile_shader(GL_VERTEX_SHADER, vertex);
    shaders[1] = compile_shader(GL_FRAGMENT_SHADER, fragment);
    if (geometry != nullptr) {
        shaders[2] = compile_shader(GL_GEOMETRY_SHADER, geometry);
    }
    const bool compiled{shaders[0] != 0U && shaders[1] != 0U &&
                        (geometry == nullptr || shaders[2] != 0U)};
    GLuint program{0U};
    if (compiled) {
        // OpenGL: 创建跨阶段链接的程序对象。
        program = glCreateProgram();
        for (const GLuint shader : shaders) {
            if (shader != 0U) {
                // OpenGL: 将编译后的阶段附加到程序。
                glAttachShader(program, shader);
            }
        }
        // OpenGL: 链接并校验跨阶段输入/输出接口。
        glLinkProgram(program);
    }
    for (const GLuint shader : shaders) {
        if (shader != 0U) {
            glDeleteShader(shader);
        }
    }
    if (!compiled) {
        return 0U;
    }
    GLint success{GL_FALSE};
    // OpenGL: 查询链接状态。
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (success != GL_TRUE) {
        std::array<char, 4096> log{};
        // OpenGL: 读取链接失败的驱动日志。
        glGetProgramInfoLog(program, static_cast<GLsizei>(log.size()), nullptr, log.data());
        std::cerr << "Program link failed:\n" << log.data() << '\n';
        glDeleteProgram(program);
        return 0U;
    }
    resources.programs.push_back(program);
    return program;
}

/** @brief 创建 VAO/VBO；顶点布局由调用方在返回后明确配置。 */
GLuint create_vertex_array(gpu_resources& resources, const float* data, GLsizeiptr bytes) {
    GLuint vao{0U};
    GLuint vbo{0U};
    // OpenGL: 创建保存属性格式和缓冲引用的 VAO 名称。
    glGenVertexArrays(1, &vao);
    // OpenGL: 创建缓冲对象名称。
    glGenBuffers(1, &vbo);
    resources.arrays.push_back(vao);
    resources.buffers.push_back(vbo);
    // OpenGL: 后续属性配置记录到此 VAO。
    glBindVertexArray(vao);
    // OpenGL: 选择后续缓冲操作的目标对象。
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    // OpenGL: 分配数据存储；nullptr 表示内容尚未初始化。
    glBufferData(GL_ARRAY_BUFFER, bytes, data, GL_STATIC_DRAW);
    // OpenGL: 捕获当前 ARRAY_BUFFER，并指定属性格式、步长和字节偏移。
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), nullptr);
    // OpenGL: 使绘制时从缓冲读取该属性。
    glEnableVertexAttribArray(0);
    return vao;
}

/** @brief 检查 OpenGL 错误、展示本帧并分发事件。 */
bool finish_frame(GLFWwindow* window) {
    bool success{!api_error};
    // OpenGL: 检查运行时 API 错误，使程序以非零退出码报告失败。
    for (GLenum error{glGetError()}; error != GL_NO_ERROR; error = glGetError()) {
        std::cerr << "OpenGL error: " << error << '\n';
        success = false;
    }
    // GLFW: 将完成的后缓冲交给窗口系统交换。
    glfwSwapBuffers(window);
    // GLFW: 分发窗口和输入事件，从而触发注册的回调。
    glfwPollEvents();
    return success && !api_error;
}
constexpr const char* vertex_shader_source{R"glsl(
#version 330 core
layout (location = 0) in vec3 a_pos;
layout (location = 1) in vec3 a_color;
out vec3 vertex_color;
void main()
{
    vertex_color = a_color;
    gl_Position = vec4(a_pos, 1.0);
}
)glsl"};
constexpr const char* fragment_shader_source{R"glsl(
#version 330 core
in vec3 vertex_color;
out vec4 frag_color;
void main()
{
    frag_color = vec4(vertex_color, 1.0);
}
)glsl"};

/** @brief 标题依次标出左、右视口与窗口操作。 */
constexpr std::array pages{
    "Buffers 1/2 | Interleaved vs Batched (range, COPY_READ) | Space: next, C: colors, Esc: exit",
    "Buffers 2/2 | Interleaved vs Batched (whole, ARRAY) | Space: next, C: colors, Esc: exit",
};
std::size_t page_index{0U};
bool alternate_colors{false};
bool upload_pending{true};

/** @brief 仅在数据或演示路径改变时重写缓冲，避免每帧映射。 */
void key_callback(GLFWwindow* window, int key, int, int action, int) {
    if (action != GLFW_PRESS) {
        return;
    }
    if (key == GLFW_KEY_ESCAPE) {
        // GLFW: 由主循环在上下文销毁前释放资源。
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    } else if (key == GLFW_KEY_SPACE) {
        page_index = (page_index + 1U) % pages.size();
        // GLFW: 标题区分输出相同的两条缓冲复制路径。
        glfwSetWindowTitle(window, pages[page_index]);
        upload_pending = true;
    } else if (key == GLFW_KEY_C) {
        alternate_colors = !alternate_colors;
        upload_pending = true;
    }
}

/** @brief 在当前有效上下文内创建资源并运行渲染循环。 */
int run(GLFWwindow* window) {
    gpu_resources resources{};

    const GLuint program{create_program(resources, vertex_shader_source, fragment_shader_source)};
    if (program == 0U) {
        return EXIT_FAILURE;
    }
    constexpr std::array<float, 9> positions{-0.75F, -0.6F, 0.0F, 0.75F, -0.6F,
                                             0.0F,   0.0F,  0.7F, 0.0F};
    constexpr std::array<float, 9> original{1.0F,  0.2F, 0.15F, 0.15F, 0.9F,
                                            0.25F, 0.2F, 0.4F,  1.0F};
    constexpr std::array<float, 9> alternate{0.1F,  0.8F, 1.0F,  0.95F, 0.2F,
                                             0.75F, 1.0F, 0.85F, 0.1F};
    std::array<float, 18> interleaved{};
    const GLuint reference_vao{create_vertex_array(resources, nullptr, sizeof(interleaved))};
    const GLuint reference_vbo{resources.buffers.back()};
    // OpenGL: 每个顶点连续存放三个位置分量和三个颜色分量。
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), nullptr);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float),
                          reinterpret_cast<const void*>(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    const GLuint vao{create_vertex_array(resources, nullptr, sizeof(positions) + sizeof(original))};
    const GLuint vbo{resources.buffers.back()};
    // OpenGL: 更新已分配存储中的指定字节范围，不能扩大容量。
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(positions), positions.data());
    GLuint staging{0U};
    glGenBuffers(1, &staging);
    resources.buffers.push_back(staging);
    constexpr GLintptr color_offset{sizeof(positions)};
    glBindBuffer(GL_COPY_READ_BUFFER, staging);
    // OpenGL: 在颜色前保留一段未使用的空间，以演示从非零偏移开始的范围映射。
    glBufferData(GL_COPY_READ_BUFFER, color_offset + sizeof(original), nullptr, GL_STATIC_DRAW);
    const auto upload_colors = [&](bool map_range) {
        const auto& colors{alternate_colors ? alternate : original};
        for (std::size_t i{0U}; i < 3U; ++i) {
            std::copy_n(positions.data() + 3U * i, 3U, interleaved.data() + 6U * i);
            std::copy_n(colors.data() + 3U * i, 3U, interleaved.data() + 6U * i + 3U);
        }
        glBindBuffer(GL_ARRAY_BUFFER, reference_vbo);
        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(interleaved), interleaved.data());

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
        glBindBuffer(GL_COPY_WRITE_BUFFER, vbo);
        // OpenGL: 在两个已分配缓冲的字节区间之间复制数据。
        glCopyBufferSubData(source, GL_COPY_WRITE_BUFFER, color_offset, color_offset,
                            sizeof(colors));
        return true;
    };

    // OpenGL: 分块布局 [全部位置][全部颜色]；颜色起点是位置块的字节数。
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float),
                          reinterpret_cast<const void*>(sizeof(positions)));
    glEnableVertexAttribArray(1);

    // GLFW: 检查窗口关闭请求，不在这里销毁上下文。
    while (glfwWindowShouldClose(window) == GLFW_FALSE) {
        if (upload_pending) {
            if (!upload_colors(page_index == 0U)) {
                return EXIT_FAILURE;
            }
            upload_pending = false;
        }
        int width{0};
        int height{0};
        // GLFW: 取得实际附件像素尺寸，包括高 DPI 比例。
        glfwGetFramebufferSize(window, &width, &height);
        if (width < 2 || height <= 0) {
            // GLFW: 最小化时等待事件，避免零尺寸分配和忙循环。
            glfwWaitEvents();
            continue;
        }
        // OpenGL: 两个等大的正方形视口共享投影，奇数宽度多余的一列留在边缘。
        const int size{std::min(width / 2, height)};
        const int left{(width - 2 * size) / 2};
        const int bottom{(height - size) / 2};
        // OpenGL: 设置之后清除颜色缓冲使用的值。
        glClearColor(0.045F, 0.06F, 0.09F, 1.0F);

        // OpenGL: 清除已绑定绘制帧缓冲；清除受相关写掩码限制。
        glClear(GL_COLOR_BUFFER_BIT);
        // OpenGL: 后续 uniform 更新和绘制使用此程序。
        glUseProgram(program);
        for (int side{0}; side < 2; ++side) {
            glViewport(left + side * size, bottom, size, size);
            glBindVertexArray(side == 0 ? reference_vao : vao);
            // OpenGL: 两个 VAO 的属性来自不同布局，顶点着色器看到的值应相同。
            glDrawArrays(GL_TRIANGLES, 0, 3);
        }
        if (!finish_frame(window)) {
            return EXIT_FAILURE;
        }
    }
    return EXIT_SUCCESS;
}

}  // namespace

/** @brief 初始化 OpenGL 3.3 Core，运行示例后按资源依赖顺序销毁上下文。 */
int main() {
    // GLFW: 初始化窗口系统，失败时不继续创建上下文。
    if (glfwInit() != GLFW_TRUE) {
        std::cerr << "Failed to initialize GLFW\n";
        return EXIT_FAILURE;
    }
    // GLFW: 设置下一次窗口创建的上下文与附件请求。
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_DEPTH_BITS, 24);
    glfwWindowHint(GLFW_STENCIL_BITS, 8);
#if defined(__APPLE__)
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
#endif
    // GLFW: 创建窗口及其 OpenGL 上下文。
    GLFWwindow* window{
        glfwCreateWindow(window_width, window_height, pages[page_index], nullptr, nullptr)};
    if (window == nullptr) {
        std::cerr << "Failed to create GLFW window\n";
        // GLFW: 窗口与 GPU 资源释放后终止 GLFW。
        glfwTerminate();
        return EXIT_FAILURE;
    }
    // GLFW: 将上下文绑定到当前线程，先于加载 OpenGL 函数。
    glfwMakeContextCurrent(window);
    // OpenGL: 通过 GLFW 查询当前上下文可用的 OpenGL 函数地址。
    if (gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress)) == 0) {
        std::cerr << "Failed to initialize GLAD\n";
        // GLFW: GPU 对象销毁后释放窗口及关联上下文。
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_FAILURE;
    }
#ifdef GLAD_DEBUG
    // OpenGL: GLAD 调试版本的回调记录错误到 api_error，使程序以失败状态退出。
    glad_set_post_callback(after_gl_call);
#endif
    // GLFW: 注册物理像素尺寸变化通知。
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    // GLFW: 通过事件捕获两帧之间短暂的按下，回调过滤自动重复。
    glfwSetKeyCallback(window, key_callback);

    // GLFW: 请求与显示刷新同步，避免无界空转。
    glfwSwapInterval(1);
    // OpenGL: 读取当前驱动标识用于诊断。
    std::cout << "Renderer: " << glGetString(GL_RENDERER) << '\n';
    const int result{run(window)};
    // OpenGL: 非调试生成器也检查资源销毁或末次事件回调留下的错误。
    for (GLenum error{glGetError()}; error != GL_NO_ERROR; error = glGetError()) {
        std::cerr << "OpenGL error: " << error << '\n';
        api_error = true;
    }
    glfwDestroyWindow(window);
    glfwTerminate();
    return result == EXIT_SUCCESS && !api_error ? EXIT_SUCCESS : EXIT_FAILURE;
}
