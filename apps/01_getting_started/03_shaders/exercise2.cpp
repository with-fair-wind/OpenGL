/**
 * @file exercise2.cpp
 * @brief 使用 uniform 将三角形移到窗口右半边。
 * @details 所有顶点共用同一个偏移量。这里 w 为 1，X 增加 0.5 对应向右移动四分之一视口宽度。
 */

#include <array>
#include <cstdlib>
#include <iostream>

#include <glad/glad.h>

#include <GLFW/glfw3.h>

namespace {

constexpr int window_width{800};
constexpr int window_height{600};
constexpr const char* window_title{"OpenGL Lab - Shaders 2: Horizontal offset | Esc: exit"};

constexpr const char* vertex_shader_source{
    R"glsl(
#version 330 core
layout (location = 0) in vec3 a_pos;
layout (location = 1) in vec3 a_color;

uniform vec3 horizontal_shift;

out vec3 vertex_color;

void main()
{
    gl_Position = vec4(a_pos + horizontal_shift, 1.0);
    vertex_color = a_color;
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

/**
 * @brief 同步 OpenGL 视口和 GLFW 帧缓冲尺寸。
 *
 * @param width 新帧缓冲宽度，单位为物理像素。
 * @param height 新帧缓冲高度，单位为物理像素。
 */
void framebuffer_size_callback(GLFWwindow*, int width, int height) {
    // OpenGL: 让 NDC 覆盖整个帧缓冲，三角形的像素宽高比随视口变化。
    glViewport(0, 0, width, height);
}

/**
 * @brief 处理退出输入。
 *
 * @param window 需要查询键盘状态的 GLFW 窗口。
 */
void process_input(GLFWwindow* window) {
    // GLFW: Esc 设置关闭标志，循环结束后再释放资源。
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    }
}

/**
 * @brief 编译指定阶段的 GLSL shader。
 *
 * @param shader_type OpenGL shader 阶段枚举。
 * @param source 以 null 结尾的 GLSL 源码。
 *
 * @return 编译成功返回 shader handle；失败返回 0 并输出驱动日志。
 *
 * @pre 已经初始化 GLAD，并且当前线程拥有有效 OpenGL 上下文。
 */
GLuint compile_shader(GLenum shader_type, const char* source) {
    // OpenGL: 按阶段创建对象，复制源码后交给驱动编译。
    const GLuint shader{glCreateShader(shader_type)};
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint success{GL_FALSE};
    // OpenGL: 编译状态与链接状态需要分开检查。
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (success == GL_TRUE) {
        return shader;
    }

    std::array<char, 1024> info_log{};
    // OpenGL: 先读出编译日志，再删除失败的着色器。
    glGetShaderInfoLog(shader, static_cast<GLsizei>(info_log.size()), nullptr, info_log.data());
    std::cerr << "Failed to compile shader:\n" << info_log.data() << '\n';
    glDeleteShader(shader);
    return 0U;
}

/**
 * @brief 链接一个包含顶点阶段和片段阶段的 Shader Program。
 *
 * @return 链接成功返回 Program handle；失败返回 0。
 */
GLuint create_shader_program() {
    const GLuint vertex_shader{compile_shader(GL_VERTEX_SHADER, vertex_shader_source)};
    if (vertex_shader == 0U) {
        return 0U;
    }

    const GLuint fragment_shader{compile_shader(GL_FRAGMENT_SHADER, fragment_shader_source)};
    if (fragment_shader == 0U) {
        // OpenGL: 片段阶段失败时，释放已编译的顶点阶段。
        glDeleteShader(vertex_shader);
        return 0U;
    }

    // OpenGL: 把两个阶段附到同一程序，链接时检查接口。
    const GLuint shader_program{glCreateProgram()};
    glAttachShader(shader_program, vertex_shader);
    glAttachShader(shader_program, fragment_shader);
    glLinkProgram(shader_program);

    // OpenGL: 链接结束即可标记删除，程序仍持有阶段对象的引用。
    glDeleteShader(vertex_shader);
    glDeleteShader(fragment_shader);

    GLint success{GL_FALSE};
    // OpenGL: 两个阶段各自编译成功也可能无法链接。
    glGetProgramiv(shader_program, GL_LINK_STATUS, &success);
    if (success == GL_TRUE) {
        return shader_program;
    }

    std::array<char, 1024> info_log{};
    // OpenGL: 读取链接器日志后清理不可用的程序。
    glGetProgramInfoLog(shader_program, static_cast<GLsizei>(info_log.size()), nullptr,
                        info_log.data());
    std::cerr << "Failed to link shader program:\n" << info_log.data() << '\n';
    glDeleteProgram(shader_program);
    return 0U;
}

}  // namespace

/**
 * @brief 着色器练习 2 的入口。
 *
 * @return 正常运行返回 EXIT_SUCCESS；初始化、编译或链接失败返回 EXIT_FAILURE。
 */
int main() {
    // GLFW: 初始化成功后才能创建窗口和上下文。
    if (glfwInit() != GLFW_TRUE) {
        std::cerr << "Failed to initialize GLFW\n";
        return EXIT_FAILURE;
    }

    // GLFW: 让后续窗口请求 OpenGL 3.3 核心模式。
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#if defined(__APPLE__)
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    // GLFW: 创建窗口及其关联的上下文，失败时释放 GLFW。
    GLFWwindow* window =
        glfwCreateWindow(window_width, window_height, window_title, nullptr, nullptr);
    if (window == nullptr) {
        std::cerr << "Failed to create GLFW window\n";
        glfwTerminate();
        return EXIT_FAILURE;
    }

    // GLFW: 加载函数前先让当前线程拥有该上下文。
    glfwMakeContextCurrent(window);

    // GLAD: 通过 GLFW 查询当前上下文的入口，失败时销毁窗口。
    if (gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress)) == 0) {
        std::cerr << "Failed to initialize GLAD\n";
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_FAILURE;
    }

    // GLFW: 回调内会调用 glViewport，须等 GLAD 加载成功后注册。
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    int framebuffer_width{};
    int framebuffer_height{};
    // GLFW: 首帧按帧缓冲的实际像素尺寸设置视口。
    glfwGetFramebufferSize(window, &framebuffer_width, &framebuffer_height);
    framebuffer_size_callback(window, framebuffer_width, framebuffer_height);

    const GLuint shader_program{create_shader_program()};
    if (shader_program == 0U) {
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_FAILURE;
    }

    // OpenGL: 位置属于当前链接结果，先验证再供整个渲染循环复用。
    const GLint shift_location{glGetUniformLocation(shader_program, "horizontal_shift")};
    if (shift_location == -1) {
        std::cerr << "Failed to get uniform location for 'horizontal_shift'\n";
        glDeleteProgram(shader_program);
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_FAILURE;
    }

    // OpenGL: 先激活程序再设置偏移。值保持到下次修改或重新链接。
    glUseProgram(shader_program);
    glUniform3f(shift_location, 0.5F, 0.0F, 0.0F);

    constexpr std::array<float, 18> vertices{
        // 位置坐标            // 顶点颜色
        -0.5F, -0.5F, 0.0F,  1.0F, 0.15F, 0.15F, 0.5F,  -0.5F, 0.0F,
        0.15F, 0.90F, 0.35F, 0.0F, 0.5F,  0.0F,  0.20F, 0.45F, 1.0F,
    };

    GLuint vertex_array_object{0};
    GLuint vertex_buffer_object{0};

    // OpenGL: 为记录属性状态的 VAO 和存储顶点的 VBO 分配名称。
    glGenVertexArrays(1, &vertex_array_object);
    glGenBuffers(1, &vertex_buffer_object);

    // OpenGL: 选择 VAO，随后绑定 VBO 并按字节上传静态数据。
    glBindVertexArray(vertex_array_object);
    glBindBuffer(GL_ARRAY_BUFFER, vertex_buffer_object);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices.size() * sizeof(float)),
                 vertices.data(), GL_STATIC_DRAW);

    constexpr GLsizei vertex_stride{6 * static_cast<GLsizei>(sizeof(float))};
    constexpr auto color_offset{3 * sizeof(float)};

    // OpenGL: attribute 0 解释顶点位置，layout(location = 0) 与这里的 index 必须一致。
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, vertex_stride, nullptr);
    // OpenGL: 启用位置属性，让绘制从已关联的缓冲取值。
    glEnableVertexAttribArray(0);

    // OpenGL: attribute 1 解释顶点颜色，偏移 3 个 float 后读取同一份 VBO 中的数据。
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, vertex_stride,
                          reinterpret_cast<const void*>(color_offset));
    glEnableVertexAttribArray(1);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    // GLFW: Esc 和系统关闭按钮共用窗口的关闭标志。
    while (glfwWindowShouldClose(window) == GLFW_FALSE) {
        process_input(window);

        // OpenGL: 设置清屏颜色，再用它清除当前颜色缓冲。
        glClearColor(0.08F, 0.10F, 0.14F, 1.0F);
        glClear(GL_COLOR_BUFFER_BIT);

        glBindVertexArray(vertex_array_object);
        // OpenGL: 从属性数组的第 0 项起取三个顶点组成三角形。
        glDrawArrays(GL_TRIANGLES, 0, 3);

        // GLFW: 显示后缓冲的结果，再处理输入及尺寸变化。
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // OpenGL: 在上下文仍为当前上下文时释放缓冲、顶点数组和程序。
    glDeleteBuffers(1, &vertex_buffer_object);
    glDeleteVertexArrays(1, &vertex_array_object);
    glDeleteProgram(shader_program);

    glfwDestroyWindow(window);
    glfwTerminate();

    return EXIT_SUCCESS;
}
