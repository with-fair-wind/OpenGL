/**
 * @file main.cpp
 * @brief 绘制第一个 OpenGL 三角形。
 *
 * @details
 * 本示例在 hello-window 的基础上加入现代 OpenGL 渲染所需的最小对象：
 * 顶点缓冲对象（VBO）、顶点数组对象（VAO）和 Shader Program。
 * 三角形顶点先被上传到 GPU 缓冲区，再由顶点着色器解释为裁剪空间坐标，
 * 最后由片段着色器输出固定颜色。
 */

#include <array>
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <span>

#include <glad/glad.h>

#include <GLFW/glfw3.h>

namespace {

constexpr int window_width{800};
constexpr int window_height{600};
constexpr const char* window_title{"OpenGL Lab - Hello Triangle"};

constexpr const char* vertex_shader_source{R"glsl(
#version 330 core
layout (location = 0) in vec3 a_pos;

void main()
{
    gl_Position = vec4(a_pos, 1.0);
}
)glsl"};

constexpr const char* fragment_shader_source{R"glsl(
#version 330 core
out vec4 frag_color;

void main()
{
    frag_color = vec4(1.0, 0.45, 0.20, 1.0);
}
)glsl"};

/** @brief 可交互切换的绘制顺序。 */
enum class TriangleView {
    triangle,
    rectangle,
    wireframe,
};

constexpr std::array view_titles{
    "OpenGL Lab | Triangle | Space: Rectangle | Esc: Quit",
    "OpenGL Lab | Filled rectangle | Space: Compare | Esc: Quit",
    "OpenGL Lab | Fill (L) / Wireframe (R) | Space: Triangle | Esc: Quit",
};

/** @brief 一个图形的顶点配置及其缓冲对象。 */
struct mesh {
    GLuint vao{};
    GLuint vbo{};
    GLuint ebo{};
};

/**
 * @brief 每次按下空格切换一次，长按产生的重复事件不会切换。
 * @pre 窗口用户指针已关联当前窗口的模式。
 */
void key_callback(GLFWwindow* window, int key, int, int action, int) {
    if (key != GLFW_KEY_SPACE || action != GLFW_PRESS) {
        return;
    }

    // GLFW: 窗口借用主函数中模式变量的地址，回调将它取回。
    auto& view{*static_cast<TriangleView*>(glfwGetWindowUserPointer(window))};
    const auto index{(static_cast<std::size_t>(view) + 1U) % view_titles.size()};
    view = static_cast<TriangleView>(index);
    // GLFW: 标题显示当前图形和下一个操作。
    glfwSetWindowTitle(window, view_titles[index]);
}

/** @brief 当退出键按下时请求关闭当前窗口。 */
void process_input(GLFWwindow* window) {
    // GLFW: 键盘状态用于处理退出，切换模式使用按下事件。
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    }
}

/**
 * @brief 编译一个 GLSL 着色器对象。
 *
 * @param shader_type OpenGL 着色器阶段，例如 GL_VERTEX_SHADER 或 GL_FRAGMENT_SHADER。
 * @param source GLSL 源码字符串，必须在函数调用期间保持有效。
 *
 * @return 编译成功时返回非 0 的 OpenGL shader handle；失败时输出日志并返回 0。
 *
 * @pre 已经初始化 GLAD，并且当前线程拥有有效 OpenGL 上下文。
 */
GLuint compile_shader(GLenum shader_type, const char* source) {
    // OpenGL: glCreateShader 只创建一个“着色器对象”句柄，还没有源码和机器码。
    const GLuint shader{glCreateShader(shader_type)};

    // OpenGL: glShaderSource 把 CPU 侧字符串交给驱动；真正编译发生在 glCompileShader。
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint success{GL_FALSE};
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (success == GL_TRUE) {
        return shader;
    }

    std::array<char, 1024> info_log{};
    glGetShaderInfoLog(shader, static_cast<GLsizei>(info_log.size()), nullptr, info_log.data());
    std::cerr << "Failed to compile shader:\n" << info_log.data() << '\n';
    glDeleteShader(shader);
    return 0U;
}

/**
 * @brief 创建可用于绘制三角形的 Shader Program。
 *
 * @details
 * OpenGL 需要先分别编译各阶段 shader，再把它们链接成一个 Program。
 * Program 链接成功后，单独的 shader object 可以删除；Program 内部已经保留
 * 执行所需的链接结果。
 *
 * @return 链接成功时返回 Program handle；失败时返回 0。
 */
GLuint create_shader_program() {
    const GLuint vertex_shader{compile_shader(GL_VERTEX_SHADER, vertex_shader_source)};
    if (vertex_shader == 0U) {
        return 0U;
    }

    const GLuint fragment_shader{compile_shader(GL_FRAGMENT_SHADER, fragment_shader_source)};
    if (fragment_shader == 0U) {
        glDeleteShader(vertex_shader);
        return 0U;
    }

    // OpenGL: Program 是多个 shader stage 链接后的可执行 GPU 程序。
    const GLuint shader_program{glCreateProgram()};
    glAttachShader(shader_program, vertex_shader);
    glAttachShader(shader_program, fragment_shader);
    glLinkProgram(shader_program);

    glDeleteShader(vertex_shader);
    glDeleteShader(fragment_shader);

    GLint success{GL_FALSE};
    glGetProgramiv(shader_program, GL_LINK_STATUS, &success);
    if (success == GL_TRUE) {
        return shader_program;
    }

    std::array<char, 1024> info_log{};
    glGetProgramInfoLog(shader_program, static_cast<GLsizei>(info_log.size()), nullptr,
                        info_log.data());
    std::cerr << "Failed to link shader program:\n" << info_log.data() << '\n';
    glDeleteProgram(shader_program);
    return 0U;
}

/**
 * @brief 把位置和可选索引上传到各自的 VAO。
 * @pre 当前线程已绑定上下文并初始化 GLAD。
 */
mesh create_mesh(std::span<const float> positions, std::span<const unsigned int> indices) {
    mesh geometry{};

    // OpenGL: VAO 记录顶点配置，之后重新绑定就能恢复它。
    glGenVertexArrays(1, &geometry.vao);
    glBindVertexArray(geometry.vao);

    // OpenGL: 向当前绑定的 VBO 上传这一个图形的位置。
    glGenBuffers(1, &geometry.vbo);
    glBindBuffer(GL_ARRAY_BUFFER, geometry.vbo);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(positions.size_bytes()), positions.data(),
                 GL_STATIC_DRAW);

    if (!indices.empty()) {
        glGenBuffers(1, &geometry.ebo);
        // OpenGL: 元素缓冲绑定保存在当前 VAO 中，绘制时随 VAO 一起恢复。
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, geometry.ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(indices.size_bytes()),
                     indices.data(), GL_STATIC_DRAW);
    }

    constexpr GLsizei vertex_stride{3 * static_cast<GLsizei>(sizeof(float))};

    // OpenGL: location = 0 对应顶点着色器里的 a_pos。
    // 每个顶点由 3 个 float 组成，不需要归一化，数据从当前绑定的 GL_ARRAY_BUFFER 读取。
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, vertex_stride, nullptr);
    glEnableVertexAttribArray(0);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    return geometry;
}

/** @brief 以指定光栅化模式绘制共用 EBO 的两个三角形。 */
void draw_rectangle(const mesh& rectangle, GLsizei index_count, GLenum polygon_mode) {
    // OpenGL: 仍提交三角形，polygon_mode 只改变光栅化的方式。
    glPolygonMode(GL_FRONT_AND_BACK, polygon_mode);
    glBindVertexArray(rectangle.vao);
    // OpenGL: 从当前 VAO 的 EBO 读取索引，nullptr 表示字节偏移为 0。
    glDrawElements(GL_TRIANGLES, index_count, GL_UNSIGNED_INT, nullptr);
}

}  // namespace

/**
 * @brief hello-triangle 示例入口。
 *
 * @return 初始化、资源创建和渲染循环都正常时返回 EXIT_SUCCESS；任一步失败返回 EXIT_FAILURE。
 */
int main() {
    TriangleView view{TriangleView::triangle};

    if (glfwInit() != GLFW_TRUE) {
        std::cerr << "Failed to initialize GLFW\n";
        return EXIT_FAILURE;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#if defined(__APPLE__)
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    GLFWwindow* window =
        glfwCreateWindow(window_width, window_height, window_title, nullptr, nullptr);
    if (window == nullptr) {
        std::cerr << "Failed to create GLFW window\n";
        glfwTerminate();
        return EXIT_FAILURE;
    }

    glfwMakeContextCurrent(window);

    if (gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress)) == 0) {
        std::cerr << "Failed to initialize GLAD\n";
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_FAILURE;
    }

    // GLFW: 关联当前模式，窗口销毁前该变量一直有效。
    glfwSetWindowUserPointer(window, &view);
    glfwSetKeyCallback(window, key_callback);
    glfwSetWindowTitle(window, view_titles.front());

    const GLuint shader_program{create_shader_program()};
    if (shader_program == 0U) {
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_FAILURE;
    }

    constexpr std::array<float, 9> vertices{
        -0.5F, -0.5F, 0.0F, 0.5F, -0.5F, 0.0F, 0.0F, 0.5F, 0.0F,
    };

    // clang-format off
    constexpr std::array<float, 12> rectangle_vertices{
         0.5F,  0.5F, 0.0F,
         0.5F, -0.5F, 0.0F,
        -0.5F, -0.5F, 0.0F,
        -0.5F,  0.5F, 0.0F,
    };
    constexpr std::array<unsigned int, 6> indices{
        0U, 1U, 3U,
        1U, 2U, 3U,
    };
    // clang-format on

    const mesh triangle{create_mesh(vertices, {})};
    const mesh rectangle{create_mesh(rectangle_vertices, indices)};
    const auto index_count{static_cast<GLsizei>(indices.size())};

    while (glfwWindowShouldClose(window) == GLFW_FALSE) {
        process_input(window);

        int width{};
        int height{};
        // GLFW: 以实际帧缓冲像素划分视口，适应高 DPI 和窗口缩放。
        glfwGetFramebufferSize(window, &width, &height);

        glClearColor(0.10F, 0.12F, 0.16F, 1.0F);
        glClear(GL_COLOR_BUFFER_BIT);

        // OpenGL: 后续绘制共用同一组已链接的着色器。
        glUseProgram(shader_program);

        if (view == TriangleView::wireframe) {
            if (width >= 2 && height >= 2) {
                const int pane_width{width / 2};
                const int pane_height{height / 2};
                const int pane_y{(height - pane_height) / 2};
                // OpenGL: 同一帧缓冲中划出等尺寸的两个视口，左右共用一个矩形 VAO。
                glViewport(0, pane_y, pane_width, pane_height);
                draw_rectangle(rectangle, index_count, GL_FILL);
                glViewport(width - pane_width, pane_y, pane_width, pane_height);
                draw_rectangle(rectangle, index_count, GL_LINE);
            }
        } else if (width > 0 && height > 0) {
            glViewport(0, 0, width, height);
            if (view == TriangleView::triangle) {
                // OpenGL: 从三角形 VAO 顺序读取三个顶点，恢复填充模式。
                glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
                glBindVertexArray(triangle.vao);
                glDrawArrays(GL_TRIANGLES, 0, 3);
            } else {
                draw_rectangle(rectangle, index_count, GL_FILL);
            }
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // OpenGL: 在当前上下文有效时删除缓冲和顶点数组，0 号 EBO 会被忽略。
    for (const mesh& geometry : std::array{triangle, rectangle}) {
        glDeleteBuffers(1, &geometry.ebo);
        glDeleteBuffers(1, &geometry.vbo);
        glDeleteVertexArrays(1, &geometry.vao);
    }
    glDeleteProgram(shader_program);

    glfwDestroyWindow(window);
    glfwTerminate();

    return EXIT_SUCCESS;
}
