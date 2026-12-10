/**
 * @file main.cpp
 * @brief 从文件编译着色器并绘制渐变三角形。
 * @details 源文件读取、各阶段编译和接口链接分别报告失败。程序对象在上下文销毁前释放。
 */
#include <array>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

#include <glad/glad.h>

#include <GLFW/glfw3.h>

namespace {

/** @brief 保留 GLSL 行边界，以便编译日志中的行号能定位到源文件。 */
std::string read_source(const std::filesystem::path& path) {
    std::ifstream input{path};
    if (!input.is_open()) {
        throw std::runtime_error{"Cannot open shader: " + path.string()};
    }
    std::ostringstream source;
    std::string line;
    while (std::getline(input, line)) {
        source << line << '\n';
    }
    if (input.bad() || !input.eof() || !source) {
        throw std::runtime_error{"Cannot read shader: " + path.string()};
    }
    return source.str();
}

/** @brief 编译单个阶段。失败时释放对象并打印对应的源文件路径。 */
GLuint compile_shader(GLenum stage, const char* source, const std::filesystem::path& path) {
    // OpenGL: shader 对象保存一个阶段的源码及编译结果。
    const GLuint shader{glCreateShader(stage)};
    if (shader == 0U) {
        std::cerr << "Cannot create shader: " << path << '\n';
        return 0U;
    }
    // OpenGL: 驱动在调用期间复制以空字符结尾的源码。
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);
    GLint compiled{GL_FALSE};
    // OpenGL: 编译诊断保存在 shader 对象上。
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (compiled == GL_TRUE) {
        return shader;
    }
    std::array<char, 2048> log{};
    glGetShaderInfoLog(shader, static_cast<GLsizei>(log.size()), nullptr, log.data());
    std::cerr << "Compile failed: " << path << '\n' << log.data() << '\n';
    glDeleteShader(shader);
    return 0U;
}

/** @brief 独占已链接的程序。构造、使用与销毁都需要当前 OpenGL 上下文。 */
class shader_program {
public:
    shader_program(const std::filesystem::path& vertex_path,
                   const std::filesystem::path& fragment_path) {
        const std::string vertex_source{read_source(vertex_path)};
        const std::string fragment_source{read_source(fragment_path)};
        const GLuint vertex{compile_shader(GL_VERTEX_SHADER, vertex_source.c_str(), vertex_path)};
        if (vertex == 0U) {
            throw std::runtime_error{"Vertex shader unavailable"};
        }
        const GLuint fragment{
            compile_shader(GL_FRAGMENT_SHADER, fragment_source.c_str(), fragment_path)};
        if (fragment == 0U) {
            glDeleteShader(vertex);
            throw std::runtime_error{"Fragment shader unavailable"};
        }
        // OpenGL: 链接器检查两个阶段的接口，生成供绘制使用的程序。
        program = glCreateProgram();
        if (program != 0U) {
            glAttachShader(program, vertex);
            glAttachShader(program, fragment);
            glLinkProgram(program);
        }
        // OpenGL: 标记两个阶段待删除，程序释放时其附件也会释放。
        glDeleteShader(vertex);
        glDeleteShader(fragment);
        if (program == 0U) {
            throw std::runtime_error{"Cannot create shader program"};
        }
        GLint linked{GL_FALSE};
        glGetProgramiv(program, GL_LINK_STATUS, &linked);
        if (linked != GL_TRUE) {
            std::array<char, 2048> log{};
            glGetProgramInfoLog(program, static_cast<GLsizei>(log.size()), nullptr, log.data());
            glDeleteProgram(program);
            std::cerr << "Link failed: " << vertex_path << " + " << fragment_path << '\n';
            throw std::runtime_error{log.data()};
        }
    }
    shader_program(const shader_program&) = delete;
    shader_program& operator=(const shader_program&) = delete;
    ~shader_program() {
        glDeleteProgram(program);
    }

    /** @brief 激活程序，使后续的 uniform 写入与绘制使用它。 */
    void use() const {
        glUseProgram(program);
    }

    /** @brief 校验并设置必需的 float uniform；调用者先激活本程序。 */
    void set_float(const char* name, float value) const {
        // OpenGL: 位置用于写值，活动 uniform 的索引用于查询声明类型。
        const GLint location{glGetUniformLocation(program, name)};
        if (location == -1) {
            throw std::runtime_error{std::string{"Missing active uniform: "} + name};
        }
        GLuint index{GL_INVALID_INDEX};
        glGetUniformIndices(program, 1, &name, &index);
        if (index == GL_INVALID_INDEX) {
            throw std::runtime_error{std::string{"Cannot query uniform type: "} + name};
        }
        GLint type{};
        glGetActiveUniformsiv(program, 1, &index, GL_UNIFORM_TYPE, &type);
        if (type != static_cast<GLint>(GL_FLOAT)) {
            throw std::runtime_error{std::string{"Expected float uniform: "} + name};
        }
        // OpenGL: 仅在位置和类型都符合约定后向当前程序写值。
        glUniform1f(location, value);
    }

private:
    GLuint program{};
};

/** @brief 窗口缩放后，按帧缓冲的物理像素更新视口。 */
void resize_viewport(GLFWwindow*, int width, int height) {
    glViewport(0, 0, width, height);
}

/** @brief 读取两个 GLSL 文件，按位置和颜色两个顶点属性绘制三角形。 */
void draw_triangle(GLFWwindow* window, const std::filesystem::path& vertex_path,
                   const std::filesystem::path& fragment_path) {
    const shader_program shader{vertex_path, fragment_path};
    shader.use();
    shader.set_float("brightness", 1.0F);

    constexpr std::array<float, 18> vertices{
        -0.5F, -0.5F, 0.0F,  1.0F, 0.15F, 0.15F, 0.5F,  -0.5F, 0.0F,
        0.15F, 0.90F, 0.35F, 0.0F, 0.5F,  0.0F,  0.20F, 0.45F, 1.0F,
    };
    GLuint vao{};
    GLuint vbo{};
    // OpenGL: VAO 保存属性格式和来源，VBO 保存交错排列的位置和颜色。
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices.data(), GL_STATIC_DRAW);
    constexpr GLsizei stride{6 * sizeof(float)};
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, nullptr);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride,
                          reinterpret_cast<const void*>(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // GLFW: Esc 和系统关闭按钮都通过窗口关闭标志结束循环。
    while (glfwWindowShouldClose(window) == GLFW_FALSE) {
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
            glfwSetWindowShouldClose(window, GLFW_TRUE);
        }
        // OpenGL: 清空颜色缓冲，再使用当前程序和 VAO 绘制三个顶点。
        glClearColor(0.08F, 0.10F, 0.14F, 1.0F);
        glClear(GL_COLOR_BUFFER_BIT);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        // GLFW: 展示本帧并分发窗口事件。
        glfwSwapBuffers(window);
        glfwPollEvents();
    }
    glDeleteBuffers(1, &vbo);
    glDeleteVertexArrays(1, &vao);
}

}  // namespace

/** @brief 默认读取随示例提供的源码；也可按顶点、片段顺序传入两个文件路径。 */
int main(int argc, char** argv) {
    if (argc != 1 && argc != 3) {
        std::cerr << "Usage: " << argv[0] << " [vertex.vs fragment.fs]\n";
        return EXIT_FAILURE;
    }
    // GLFW: 创建 OpenGL 3.3 核心上下文并使其在当前线程生效。
    if (glfwInit() != GLFW_TRUE) {
        std::cerr << "Failed to initialize GLFW\n";
        return EXIT_FAILURE;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#if defined(__APPLE__)
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
#endif
    GLFWwindow* window{glfwCreateWindow(800, 600, "OpenGL Lab - Shader files", nullptr, nullptr)};
    if (window == nullptr) {
        std::cerr << "Failed to create GLFW window\n";
        glfwTerminate();
        return EXIT_FAILURE;
    }
    glfwMakeContextCurrent(window);
    int result{EXIT_FAILURE};
    try {
        // OpenGL: 函数指针须在当前上下文内加载。
        if (gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress)) == 0) {
            throw std::runtime_error{"Failed to initialize GLAD"};
        }
        int width{};
        int height{};
        // GLFW: 初始视口和后续调整都使用帧缓冲尺寸。
        glfwGetFramebufferSize(window, &width, &height);
        resize_viewport(window, width, height);
        glfwSetFramebufferSizeCallback(window, resize_viewport);
        const std::filesystem::path directory{OPENGL_LAB_SHADER_DIR};
        draw_triangle(window,
                      argc == 3 ? std::filesystem::path{argv[1]} : directory / "triangle.vs",
                      argc == 3 ? std::filesystem::path{argv[2]} : directory / "triangle.fs");
        result = EXIT_SUCCESS;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
    }
    glfwDestroyWindow(window);
    glfwTerminate();
    return result;
}
