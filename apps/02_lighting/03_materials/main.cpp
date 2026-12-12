/**
 * @file main.cpp
 * @brief 分别比较材质的镜面响应与光源的三个分量。
 * @details 光源位置、观察点和网格固定，空格切换对照组，最后一组演示动态光色。
 */

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <initializer_list>
#include <iostream>

#include <glad/glad.h>

#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

namespace {

constexpr int window_width{1000};
constexpr int window_height{500};
/** @brief 箱子着色和光源标记使用同一世界位置。 */
constexpr glm::vec3 light_position{1.2F, 1.0F, 2.0F};
/** @brief 从斜下方看向箱子，使正面的高光与右上方的灯都落在视口内。 */
constexpr glm::vec3 view_position{-2.5F, -1.9F, 4.25F};
constexpr glm::vec3 light_color{1.0F};

/** @brief 保持反光度指数不变，分别控制光照强度和材质对高光的响应。 */
struct settings {
    float ambient;
    float diffuse;
    float material_specular;
    bool animated{false};
};

struct comparison {
    const char* title;
    settings left;
    settings right;
};

constexpr settings full_light{1.0F, 1.0F, 0.50F};
constexpr settings balanced{0.20F, 0.50F, 0.50F};
constexpr std::array pages{
    comparison{"Materials 1/4 | Full light vs Ambient 0.1 | Space: next, Esc: exit",
               full_light,
               {0.10F, 1.0F, 0.50F}},
    comparison{"Materials 2/4 | Full light vs Balanced | Space: next, Esc: exit", full_light,
               balanced},
    comparison{
        "Materials 3/4 | Matte vs Glossy | Space: next, Esc: exit", {0.20F, 0.50F, 0.0F}, balanced},
    comparison{"Materials 4/4 | White vs Animated RGB | Space: next, Esc: exit",
               {0.10F, 0.50F, 0.50F},
               {0.10F, 0.50F, 0.50F, true}},
};
std::size_t page_index{0U};

constexpr const char* object_vertex_shader_source{R"glsl(
#version 330 core
layout (location = 0) in vec3 a_pos;
layout (location = 1) in vec3 a_normal;

out vec3 frag_pos;
out vec3 normal;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    frag_pos = vec3(model * vec4(a_pos, 1.0));
    normal = mat3(transpose(inverse(model))) * a_normal;
    gl_Position = projection * view * vec4(frag_pos, 1.0);
}
)glsl"};

constexpr const char* object_fragment_shader_source{R"glsl(
#version 330 core
struct Material {
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float shininess;
};

struct Light {
    vec3 position;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

in vec3 frag_pos;
in vec3 normal;
out vec4 frag_color;

uniform vec3 view_pos;
uniform Material material;
uniform Light light;

void main()
{
    vec3 ambient = light.ambient * material.ambient;

    vec3 norm = normalize(normal);
    vec3 light_dir = normalize(light.position - frag_pos);
    float diff = max(dot(norm, light_dir), 0.0);
    vec3 diffuse = light.diffuse * diff * material.diffuse;

    vec3 view_dir = normalize(view_pos - frag_pos);
    vec3 reflect_dir = reflect(-light_dir, norm);
    float spec = pow(max(dot(view_dir, reflect_dir), 0.0), material.shininess);
    vec3 specular = diff > 0.0 ? light.specular * spec * material.specular : vec3(0.0);

    frag_color = vec4(ambient + diffuse + specular, 1.0);
}
)glsl"};

constexpr const char* light_vertex_shader_source{R"glsl(
#version 330 core
layout (location = 0) in vec3 a_pos;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    gl_Position = projection * view * model * vec4(a_pos, 1.0);
}
)glsl"};

constexpr const char* light_fragment_shader_source{R"glsl(
#version 330 core
out vec4 frag_color;
uniform vec3 light_color;

void main()
{
    frag_color = vec4(light_color, 1.0);
}
)glsl"};

/** @brief 每次按下空格只翻一页，不处理长按产生的重复事件。 */
void key_callback(GLFWwindow* window, int key, int, int action, int) {
    if (action != GLFW_PRESS) {
        return;
    }
    if (key == GLFW_KEY_ESCAPE) {
        // GLFW: 请求关闭，留给主循环释放图形资源。
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    } else if (key == GLFW_KEY_SPACE) {
        page_index = (page_index + 1U) % pages.size();
        // GLFW: 标题中的两项依次对应左、右视口。
        glfwSetWindowTitle(window, pages[page_index].title);
    }
}

/** @brief 绘制前检查所有必需的活动 uniform，避免拼写错误导致静默跳过更新。 */
bool check_uniforms(GLuint program, std::initializer_list<const char*> names) {
    for (const char* name : names) {
        // OpenGL: 同名变量的位置也由各自的链接结果决定，必须逐个程序查询。
        if (glGetUniformLocation(program, name) == -1) {
            std::cerr << "Missing uniform: " << name << '\n';
            return false;
        }
    }
    return true;
}

/** @brief 编译单个着色阶段，失败时打印日志并返回 0。 */
GLuint compile_shader(GLenum shader_type, const char* source) {
    // OpenGL: 创建对应阶段的着色器对象。
    const GLuint shader{glCreateShader(shader_type)};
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

/** @brief 链接物体或灯的程序，调用方负责释放成功返回的句柄。 */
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

}  // namespace

int main() {
    // GLFW: 初始化窗口系统，成功后再设置上下文属性。
    if (glfwInit() != GLFW_TRUE) {
        std::cerr << "Failed to initialize GLFW\n";
        return EXIT_FAILURE;
    }

    // GLFW: 请求 OpenGL 3.3 核心上下文。
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#if defined(__APPLE__)
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    // GLFW: 同时创建窗口和关联的上下文。
    GLFWwindow* window =
        glfwCreateWindow(window_width, window_height, pages.front().title, nullptr, nullptr);
    if (window == nullptr) {
        std::cerr << "Failed to create GLFW window\n";
        // GLFW: 结束本次 GLFW 会话，释放平台资源。
        glfwTerminate();
        return EXIT_FAILURE;
    }

    // GLFW: 在加载 OpenGL 函数前先让上下文在当前线程生效。
    glfwMakeContextCurrent(window);
    // GLFW: 请求与显示器刷新同步，实际节奏取决于驱动。
    glfwSwapInterval(1);
    // GLFW: 按键事件由回调处理，避免把长按当成连续翻页。
    glfwSetKeyCallback(window, key_callback);

    // GLAD: 从当前上下文加载 OpenGL 入口，失败时不能继续绘制。
    if (gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress)) == 0) {
        std::cerr << "Failed to initialize GLAD\n";
        // GLFW: 销毁窗口及其关联的上下文。
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_FAILURE;
    }

    // OpenGL: 深度测试保留每个像素前方的表面。
    glEnable(GL_DEPTH_TEST);

    const GLuint object_program{
        create_shader_program(object_vertex_shader_source, object_fragment_shader_source)};
    const GLuint light_program{
        create_shader_program(light_vertex_shader_source, light_fragment_shader_source)};
    if (object_program == 0U || light_program == 0U ||
        !check_uniforms(object_program,
                        {"model", "view", "projection", "material.ambient", "material.diffuse",
                         "material.specular", "material.shininess", "light.position",
                         "light.ambient", "light.diffuse", "light.specular", "view_pos"}) ||
        !check_uniforms(light_program, {"model", "view", "projection", "light_color"})) {
        glDeleteProgram(object_program);
        glDeleteProgram(light_program);
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_FAILURE;
    }

    // clang-format off
    constexpr std::array<float, 216> vertices{
        -0.5F,-0.5F,-0.5F,0.0F,0.0F,-1.0F, 0.5F,-0.5F,-0.5F,0.0F,0.0F,-1.0F, 0.5F,0.5F,-0.5F,0.0F,0.0F,-1.0F,
        0.5F,0.5F,-0.5F,0.0F,0.0F,-1.0F, -0.5F,0.5F,-0.5F,0.0F,0.0F,-1.0F, -0.5F,-0.5F,-0.5F,0.0F,0.0F,-1.0F,
        -0.5F,-0.5F,0.5F,0.0F,0.0F,1.0F, 0.5F,-0.5F,0.5F,0.0F,0.0F,1.0F, 0.5F,0.5F,0.5F,0.0F,0.0F,1.0F,
        0.5F,0.5F,0.5F,0.0F,0.0F,1.0F, -0.5F,0.5F,0.5F,0.0F,0.0F,1.0F, -0.5F,-0.5F,0.5F,0.0F,0.0F,1.0F,
        -0.5F,0.5F,0.5F,-1.0F,0.0F,0.0F, -0.5F,0.5F,-0.5F,-1.0F,0.0F,0.0F, -0.5F,-0.5F,-0.5F,-1.0F,0.0F,0.0F,
        -0.5F,-0.5F,-0.5F,-1.0F,0.0F,0.0F, -0.5F,-0.5F,0.5F,-1.0F,0.0F,0.0F, -0.5F,0.5F,0.5F,-1.0F,0.0F,0.0F,
        0.5F,0.5F,0.5F,1.0F,0.0F,0.0F, 0.5F,0.5F,-0.5F,1.0F,0.0F,0.0F, 0.5F,-0.5F,-0.5F,1.0F,0.0F,0.0F,
        0.5F,-0.5F,-0.5F,1.0F,0.0F,0.0F, 0.5F,-0.5F,0.5F,1.0F,0.0F,0.0F, 0.5F,0.5F,0.5F,1.0F,0.0F,0.0F,
        -0.5F,-0.5F,-0.5F,0.0F,-1.0F,0.0F, 0.5F,-0.5F,-0.5F,0.0F,-1.0F,0.0F, 0.5F,-0.5F,0.5F,0.0F,-1.0F,0.0F,
        0.5F,-0.5F,0.5F,0.0F,-1.0F,0.0F, -0.5F,-0.5F,0.5F,0.0F,-1.0F,0.0F, -0.5F,-0.5F,-0.5F,0.0F,-1.0F,0.0F,
        -0.5F,0.5F,-0.5F,0.0F,1.0F,0.0F, 0.5F,0.5F,-0.5F,0.0F,1.0F,0.0F, 0.5F,0.5F,0.5F,0.0F,1.0F,0.0F,
        0.5F,0.5F,0.5F,0.0F,1.0F,0.0F, -0.5F,0.5F,0.5F,0.0F,1.0F,0.0F, -0.5F,0.5F,-0.5F,0.0F,1.0F,0.0F,
    };
    // clang-format on

    GLuint cube_vao{0U};
    GLuint light_vao{0U};
    GLuint vbo{0U};
    // OpenGL: 为箱子和灯分别申请顶点数组名称。
    glGenVertexArrays(1, &cube_vao);
    glGenVertexArrays(1, &light_vao);
    // OpenGL: 两套顶点数组共用一个顶点缓冲。
    glGenBuffers(1, &vbo);

    // OpenGL: 选择这次上传的目标缓冲。
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    // OpenGL: 一次上传静态顶点，大小参数以字节计。
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices.size() * sizeof(float)),
                 vertices.data(), GL_STATIC_DRAW);

    constexpr GLsizei stride{6 * static_cast<GLsizei>(sizeof(float))};
    constexpr auto normal_offset{3 * sizeof(float)};
    // OpenGL: 后续属性配置记录在当前 VAO 中。
    glBindVertexArray(cube_vao);
    // OpenGL: 记录当前位置属性的格式、字节步长和 VBO 关联。
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, nullptr);
    // OpenGL: 允许绘制时从缓冲读取位置属性。
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride,
                          reinterpret_cast<const void*>(normal_offset));
    glEnableVertexAttribArray(1);

    glBindVertexArray(light_vao);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, nullptr);
    glEnableVertexAttribArray(0);

    const glm::mat4 view{
        glm::lookAt(view_position, glm::vec3{0.72F, 0.48F, 0.40F}, glm::vec3{0.0F, 1.0F, 0.0F})};
    // GLM/OpenGL: 左右视口始终为正方形，投影的宽高比固定为 1。
    const glm::mat4 projection{glm::perspective(glm::radians(39.0F), 1.0F, 0.1F, 100.0F)};
    const glm::mat4 model{1.0F};
    glm::mat4 light_model{1.0F};
    light_model = glm::translate(light_model, light_position);
    light_model = glm::scale(light_model, glm::vec3{0.2F});

    // GLFW: 关闭请求在下一轮循环开始前生效。
    while (glfwWindowShouldClose(window) == GLFW_FALSE) {
        int width{};
        int height{};
        // GLFW: 视口的单位是帧缓冲像素，在高 DPI 屏幕上可能不同于窗口尺寸。
        glfwGetFramebufferSize(window, &width, &height);
        const int size{std::min(width / 2, height)};
        if (size == 0) {
            // GLFW: 窗口最小化或不足两个像素宽时休眠，直到下一条事件。
            glfwWaitEvents();
            continue;
        }

        // OpenGL: 设置两侧共用的背景色。
        glClearColor(0.05F, 0.07F, 0.10F, 1.0F);
        // OpenGL: 两个视口互不重叠，绘制前清空整帧的颜色和深度即可。
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        const comparison& page{pages[page_index]};
        // GLFW: 时钟单位是秒。三条正弦曲线使用同一时刻，映射到非负强度。
        const float time{static_cast<float>(glfwGetTime())};
        const glm::vec3 wave{std::sin(time * 2.0F), std::sin(time * 0.7F), std::sin(time * 1.3F)};
        const glm::vec3 animated_color{0.50F + 0.50F * wave};
        for (int side{0}; side < 2; ++side) {
            // OpenGL: 居中放置两个等大的正方形视口，奇数宽度时可能空出一列。
            glViewport((width - 2 * size) / 2 + side * size, (height - size) / 2, size, size);
            const settings& parameters{side == 0 ? page.left : page.right};
            // 只有最后一页右侧使用动态光色，镜面光与灯标记始终为白色。
            const glm::vec3 source_color{parameters.animated ? animated_color : light_color};
            const glm::vec3 ambient_color{source_color * parameters.ambient};
            const glm::vec3 diffuse_color{source_color * parameters.diffuse};

            // OpenGL: 下面的 uniform 更新作用于当前程序。
            glUseProgram(object_program);
            // OpenGL/GLSL: 结构体 uniform 用 "material.diffuse" 这种字段路径逐个设置。
            // OpenGL: 按 RGB 分量写入当前材质参数。
            glUniform3f(glGetUniformLocation(object_program, "material.ambient"), 1.0F, 0.50F,
                        0.31F);
            glUniform3f(glGetUniformLocation(object_program, "material.diffuse"), 1.0F, 0.50F,
                        0.31F);
            const float specular{parameters.material_specular};
            glUniform3f(glGetUniformLocation(object_program, "material.specular"), specular,
                        specular, specular);
            // OpenGL: 反光度指数控制高光集中程度。
            glUniform1f(glGetUniformLocation(object_program, "material.shininess"), 32.0F);
            // OpenGL: 从连续的三个浮点数更新一个 vec3。
            glUniform3fv(glGetUniformLocation(object_program, "light.position"), 1,
                         glm::value_ptr(light_position));
            glUniform3fv(glGetUniformLocation(object_program, "light.ambient"), 1,
                         glm::value_ptr(ambient_color));
            glUniform3fv(glGetUniformLocation(object_program, "light.diffuse"), 1,
                         glm::value_ptr(diffuse_color));
            glUniform3f(glGetUniformLocation(object_program, "light.specular"), 1.0F, 1.0F, 1.0F);
            glUniform3fv(glGetUniformLocation(object_program, "view_pos"), 1,
                         glm::value_ptr(view_position));
            // OpenGL: 按 GLM 列主序上传一张矩阵，不转置。
            glUniformMatrix4fv(glGetUniformLocation(object_program, "model"), 1, GL_FALSE,
                               glm::value_ptr(model));
            glUniformMatrix4fv(glGetUniformLocation(object_program, "view"), 1, GL_FALSE,
                               glm::value_ptr(view));
            glUniformMatrix4fv(glGetUniformLocation(object_program, "projection"), 1, GL_FALSE,
                               glm::value_ptr(projection));
            glBindVertexArray(cube_vao);
            // OpenGL: 每三个顶点组成一个三角形，立方体共有十二个三角形。
            glDrawArrays(GL_TRIANGLES, 0, 36);

            glUseProgram(light_program);
            glUniform3fv(glGetUniformLocation(light_program, "light_color"), 1,
                         glm::value_ptr(light_color));
            glUniformMatrix4fv(glGetUniformLocation(light_program, "model"), 1, GL_FALSE,
                               glm::value_ptr(light_model));
            glUniformMatrix4fv(glGetUniformLocation(light_program, "view"), 1, GL_FALSE,
                               glm::value_ptr(view));
            glUniformMatrix4fv(glGetUniformLocation(light_program, "projection"), 1, GL_FALSE,
                               glm::value_ptr(projection));
            glBindVertexArray(light_vao);
            glDrawArrays(GL_TRIANGLES, 0, 36);
        }
        // GLFW: 两侧完成后再交换前后缓冲，保证同帧显示。
        glfwSwapBuffers(window);
        // GLFW: 派发本帧的按键、缩放和关闭事件。
        glfwPollEvents();
    }

    // OpenGL: 标记释放顶点缓冲，随后销毁持有其引用的 VAO。
    glDeleteBuffers(1, &vbo);
    // OpenGL: 在销毁上下文前释放两套顶点属性状态。
    glDeleteVertexArrays(1, &light_vao);
    glDeleteVertexArrays(1, &cube_vao);
    glUseProgram(0U);
    glDeleteProgram(light_program);
    glDeleteProgram(object_program);
    glfwDestroyWindow(window);
    glfwTerminate();
    return EXIT_SUCCESS;
}
