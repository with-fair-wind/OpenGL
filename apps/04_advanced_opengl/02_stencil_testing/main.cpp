/**
 * @file main.cpp
 * @brief 模板测试独立示例。
 * @details 使用 OpenGL 3.3 Core。Esc 退出。
 */

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <iostream>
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

/** @brief 必需 uniform 应在链接后缓存，避免每帧进行字符串查询。 */
GLint uniform_location(GLuint program, const char* name) {
    // OpenGL: 位置仅在当前链接版本中有效，-1 表示未找到活动变量。
    const GLint location{glGetUniformLocation(program, name)};
    if (location < 0) {
        std::cerr << "Required uniform missing: " << name << '\n';
    }
    return location;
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

// Camera: 复用入门章的键鼠相机；每个示例保留自己的状态与回调。
glm::vec3 camera_position{0.0F, 1.2F, 5.0F};
glm::vec3 camera_front{glm::normalize(glm::vec3{0.0F, -0.2F, -1.0F})};
constexpr glm::vec3 camera_up{0.0F, 1.0F, 0.0F};
float yaw{-90.0F};
float pitch{-11.3099F};
float field_of_view{45.0F};
double last_x{0.0};
double last_y{0.0};
bool first_mouse{true};

/** @brief 标题按左、右视口的顺序标出当前实验。 */
constexpr std::array pages{
    "Stencil 1/3 | Mask vs EQUAL | Space: next, R: reset, Esc: exit",
    "Stencil 2/3 | Objects vs Outlines | Space: next, R: reset, Esc: exit",
    "Stencil 3/3 | Group vs Separate outlines | Space: next, R: reset, Esc: exit",
};
std::size_t page_index{0U};

/** @brief 让位置、朝向角和滚轮视野回到当前页的起点。 */
void reset_camera() {
    camera_position = {0.0F, 1.2F, 5.0F};
    camera_front = glm::normalize(glm::vec3{0.0F, -0.2F, -1.0F});
    yaw = glm::degrees(std::atan2(camera_front.z, camera_front.x));
    pitch = glm::degrees(std::asin(camera_front.y));
    field_of_view = 45.0F;
    first_mouse = true;
}

/** @brief 翻页只处理按下事件，跳过长按时系统发出的重复事件。 */
void key_callback(GLFWwindow* window, int key, int, int action, int) {
    if (action != GLFW_PRESS) {
        return;
    }
    if (key == GLFW_KEY_ESCAPE) {
        // GLFW: 通知主循环退出，先释放上下文中的资源。
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    } else if (key == GLFW_KEY_R) {
        reset_camera();
    } else if (key == GLFW_KEY_SPACE) {
        page_index = (page_index + 1U) % pages.size();
        // GLFW: 让标题与下一帧的对照条件一致。
        glfwSetWindowTitle(window, pages[page_index]);
    }
}

/** @brief 鼠标位移转换为角度，限制俯仰以避免视线与上向量平行。 */
void mouse_callback(GLFWwindow*, double x, double y) {
    if (first_mouse) {
        last_x = x;
        last_y = y;
        first_mouse = false;
    }
    yaw += static_cast<float>(x - last_x) * 0.1F;
    pitch = std::clamp(pitch + static_cast<float>(last_y - y) * 0.1F, -89.0F, 89.0F);
    last_x = x;
    last_y = y;
    camera_front = glm::normalize(glm::vec3{
        glm::cos(glm::radians(yaw)) * glm::cos(glm::radians(pitch)), glm::sin(glm::radians(pitch)),
        glm::sin(glm::radians(yaw)) * glm::cos(glm::radians(pitch))});
}

/** @brief 滚轮改变透视 FOV，单位为度。 */
void scroll_callback(GLFWwindow*, double, double offset) {
    field_of_view = std::clamp(field_of_view - static_cast<float>(offset), 1.0F, 75.0F);
}

/** @brief 以秒计的帧间隔缩放移动量；暂停后限制单帧位移。 */
void process_input(GLFWwindow* window, float delta_time) {
    const float speed{3.0F * std::min(delta_time, 0.1F)};
    const glm::vec3 right{glm::normalize(glm::cross(camera_front, camera_up))};
    // GLFW: 查询 GLFW 缓存的按键状态。
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) {
        camera_position += speed * camera_front;
    }
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) {
        camera_position -= speed * camera_front;
    }
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) {
        camera_position -= speed * right;
    }
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) {
        camera_position += speed * right;
    }
}
/** @brief 从立方体外部观察时，每个三角形均为逆时针环绕。 */
constexpr std::array<float, 108> cube_vertices{
    -0.5F, -0.5F, -0.5F, 0.5F,  0.5F,  -0.5F, 0.5F,  -0.5F, -0.5F, 0.5F,  0.5F, -0.5F, -0.5F, -0.5F,
    -0.5F, -0.5F, 0.5F,  -0.5F, -0.5F, -0.5F, 0.5F,  0.5F,  -0.5F, 0.5F,  0.5F, 0.5F,  0.5F,  0.5F,
    0.5F,  0.5F,  -0.5F, 0.5F,  0.5F,  -0.5F, -0.5F, 0.5F,  -0.5F, 0.5F,  0.5F, -0.5F, 0.5F,  -0.5F,
    -0.5F, -0.5F, -0.5F, -0.5F, -0.5F, -0.5F, -0.5F, -0.5F, 0.5F,  -0.5F, 0.5F, 0.5F,  0.5F,  0.5F,
    0.5F,  0.5F,  -0.5F, -0.5F, 0.5F,  0.5F,  -0.5F, 0.5F,  -0.5F, -0.5F, 0.5F, 0.5F,  0.5F,  0.5F,
    -0.5F, 0.5F,  -0.5F, -0.5F, -0.5F, 0.5F,  -0.5F, -0.5F, 0.5F,  -0.5F, 0.5F, 0.5F,  -0.5F, 0.5F,
    -0.5F, -0.5F, 0.5F,  -0.5F, -0.5F, -0.5F, -0.5F, 0.5F,  -0.5F, 0.5F,  0.5F, 0.5F,  0.5F,  0.5F,
    -0.5F, 0.5F,  0.5F,  0.5F,  -0.5F, 0.5F,  -0.5F, -0.5F, 0.5F,  0.5F,
};
constexpr const char* vertex_shader_source{R"glsl(
#version 330 core
layout (location = 0) in vec3 a_pos;
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
out vec3 local_pos;
void main()
{
    local_pos = a_pos;
    gl_Position = projection * view * model * vec4(a_pos, 1.0);
}
)glsl"};
constexpr const char* fragment_shader_source{R"glsl(
#version 330 core
in vec3 local_pos;
out vec4 frag_color;
uniform vec4 object_color;
void main()
{
    float pattern = mod(floor((local_pos.x + 0.5) * 8.0) +
                        floor((local_pos.z + 0.5) * 8.0), 2.0);
    frag_color = vec4(object_color.rgb * mix(0.72, 1.0, pattern), object_color.a);
}
)glsl"};

/** @brief 轮廓和模板预览都只输出单一颜色，不受表面图案影响。 */
constexpr const char* solid_fragment_shader_source{R"glsl(
#version 330 core
uniform vec4 object_color;
out vec4 frag_color;
void main()
{
    frag_color = object_color;
}
)glsl"};

/** @brief 缓存所有场景 uniform 的位置。 */
struct scene_uniforms {
    GLint model{-1};
    GLint view{-1};
    GLint projection{-1};
    GLint color{-1};
    [[nodiscard]] bool valid() const {
        return model >= 0 && view >= 0 && projection >= 0 && color >= 0;
    }
};

/** @brief 只查询本例实际使用的四个场景参数。 */
scene_uniforms find_scene_uniforms(GLuint program) {
    return {uniform_location(program, "model"), uniform_location(program, "view"),
            uniform_location(program, "projection"), uniform_location(program, "object_color")};
}

/** @brief 上传物体变换与颜色；调用方已绑定场景 program 和立方体 VAO。 */
void draw_cube(const scene_uniforms& uniforms, const glm::vec3& position, const glm::vec3& scale,
               const glm::vec4& color) {
    const glm::mat4 model{glm::scale(glm::translate(glm::mat4{1.0F}, position), scale)};
    // OpenGL: GLM 按列存储矩阵，GL_FALSE 表示不转置。
    glUniformMatrix4fv(uniforms.model, 1, GL_FALSE, glm::value_ptr(model));
    // OpenGL: 从连续四分量数据设置颜色。
    glUniform4fv(uniforms.color, 1, glm::value_ptr(color));
    // OpenGL: 按照当前 VAO 和程序解释顶点并提交图元。
    glDrawArrays(GL_TRIANGLES, 0, 36);
}

/** @brief 用两次局部清除写出空心矩形。调用时裁剪测试已打开。 */
void write_frame_mask(int x, int y, int size) {
    // OpenGL: 先把外矩形清为 1，再把内矩形清回 0，保留一圈模板值 1。
    // OpenGL: glClear 只改写裁剪区域内允许写入的模板位。
    glClearStencil(1);
    glScissor(x + size / 10, y + size / 10, size - 2 * (size / 10), size - 2 * (size / 10));
    // OpenGL: 只清除模板，不影响颜色或深度。
    glClear(GL_STENCIL_BUFFER_BIT);
    glClearStencil(0);
    glScissor(x + size / 3, y + size / 3, size - 2 * (size / 3), size - 2 * (size / 3));
    glClear(GL_STENCIL_BUFFER_BIT);
    glScissor(x, y, size, size);
}

/** @brief 在当前有效上下文内创建资源并运行渲染循环。 */
int run(GLFWwindow* window) {
    gpu_resources resources{};

    const GLuint program{create_program(resources, vertex_shader_source, fragment_shader_source)};
    if (program == 0U) {
        return EXIT_FAILURE;
    }
    const scene_uniforms uniforms{find_scene_uniforms(program)};
    if (!uniforms.valid()) {
        return EXIT_FAILURE;
    }
    const GLuint solid_program{
        create_program(resources, vertex_shader_source, solid_fragment_shader_source)};
    if (solid_program == 0U) {
        return EXIT_FAILURE;
    }
    const scene_uniforms solid{find_scene_uniforms(solid_program)};
    if (!solid.valid()) {
        return EXIT_FAILURE;
    }
    // OpenGL: GLFW 的模板位数是请求值，先确认默认帧缓冲确有模板位。
    GLint stencil_bits{};
    glGetFramebufferAttachmentParameteriv(GL_FRAMEBUFFER, GL_STENCIL,
                                          GL_FRAMEBUFFER_ATTACHMENT_STENCIL_SIZE, &stencil_bits);
    if (stencil_bits < 1) {
        std::cerr << "A stencil buffer is required\n";
        return EXIT_FAILURE;
    }
    const GLuint vao{create_vertex_array(resources, cube_vertices.data(), sizeof(cube_vertices))};
    // OpenGL: 后续 uniform 更新和绘制使用此程序。
    glUseProgram(program);
    // OpenGL: 启用当前示例所需的固定功能状态。
    glEnable(GL_DEPTH_TEST);

    // OpenGL: 模板比较使用当前帧缓冲的模板附件。
    glEnable(GL_STENCIL_TEST);
    // OpenGL: 分别指定模板失败、深度失败和全部通过时的模板操作。
    glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);

    // GLFW: 取得单调计时器秒数，用于计算帧间隔。
    double last_frame_time{glfwGetTime()};
    // GLFW: 检查窗口关闭请求，不在这里销毁上下文。
    while (glfwWindowShouldClose(window) == GLFW_FALSE) {
        const double now{glfwGetTime()};
        process_input(window, static_cast<float>(now - last_frame_time));
        last_frame_time = now;
        int width{0};
        int height{0};
        // GLFW: 取得实际附件像素尺寸，包括高 DPI 比例。
        glfwGetFramebufferSize(window, &width, &height);
        const int size{std::min(width / 2, height)};
        if (size == 0) {
            // GLFW: 最小化时等待事件，避免零尺寸分配和忙循环。
            glfwWaitEvents();
            continue;
        }
        // OpenGL: 清除会受写掩码和裁剪矩形影响，先恢复全窗清除的条件。
        glDisable(GL_SCISSOR_TEST);
        glStencilMask(0xFFU);
        // OpenGL: 先设置两侧共同使用的背景色。
        glClearColor(0.045F, 0.06F, 0.09F, 1.0F);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
        glEnable(GL_SCISSOR_TEST);

        const glm::mat4 view{
            glm::lookAt(camera_position, camera_position + camera_front, camera_up)};
        const glm::mat4 projection{
            glm::perspective(glm::radians(field_of_view), 1.0F, 0.1F, 100.0F)};
        glUseProgram(program);
        glUniformMatrix4fv(uniforms.view, 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(uniforms.projection, 1, GL_FALSE, glm::value_ptr(projection));
        for (int side{0}; side < 2; ++side) {
            // OpenGL: 两个正方形视口互不重叠，左右采用相同的投影。
            const int x{(width - 2 * size) / 2 + side * size};
            const int y{(height - size) / 2};
            glViewport(x, y, size, size);
            glBindVertexArray(vao);
            // OpenGL: glViewport 不限制 glClear，用裁剪测试隔离两侧的模板清除。
            glScissor(x, y, size, size);
            glStencilMask(0xFFU);
            if (page_index == 0U) {
                write_frame_mask(x, y, size);
                // OpenGL: 模板等于 1 的位置可通过，写掩码 0 保留原值。
                glStencilFunc(GL_EQUAL, 1, 0xFFU);
                glStencilMask(0x00U);
                if (side == 0) {
                    // OpenGL: 用覆盖整个视口的白色几何显示通过测试的区域。
                    glUseProgram(solid_program);
                    const glm::mat4 identity{1.0F};
                    glUniformMatrix4fv(solid.view, 1, GL_FALSE, glm::value_ptr(identity));
                    glUniformMatrix4fv(solid.projection, 1, GL_FALSE, glm::value_ptr(identity));
                    draw_cube(solid, glm::vec3{0.0F}, {2.0F, 2.0F, 1.0F}, glm::vec4{1.0F});
                    glUseProgram(program);
                    continue;
                }
            } else {
                glStencilFunc(GL_ALWAYS, 1, 0xFFU);
                glStencilMask(0x00U);
            }
            // OpenGL: 地板参与深度测试，但不为轮廓留下标记。
            draw_cube(uniforms, {0.0F, -0.85F, 0.0F}, {6.0F, 0.1F, 6.0F},
                      {0.3F, 0.35F, 0.4F, 1.0F});
            const float offset{page_index == 2U ? 0.32F : 0.9F};
            const std::array positions{glm::vec3{offset, -0.2F, -1.0F},
                                       glm::vec3{-offset, -0.2F, 0.0F}};
            const bool outline{page_index == 2U || (page_index == 1U && side == 1)};
            const bool separate{page_index == 2U && side == 1};
            const std::size_t group_size{separate ? 1U : positions.size()};
            for (std::size_t first{0U}; first < positions.size(); first += group_size) {
                if (outline) {
                    glStencilMask(0xFFU);
                    if (separate) {
                        glClear(GL_STENCIL_BUFFER_BIT);
                    }
                    glStencilFunc(GL_ALWAYS, 1, 0xFFU);
                }
                for (std::size_t i{first}; i < first + group_size; ++i) {
                    draw_cube(uniforms, positions[i], glm::vec3{1.0F}, {0.15F, 0.65F, 0.8F, 1.0F});
                }
                if (!outline) {
                    continue;
                }

                glStencilFunc(GL_NOTEQUAL, 1, 0xFFU);
                glStencilMask(0x00U);
                // OpenGL: 放大外壳只受模板限制，轮廓可以穿过遮挡物。
                glDisable(GL_DEPTH_TEST);
                glUseProgram(solid_program);
                glUniformMatrix4fv(solid.view, 1, GL_FALSE, glm::value_ptr(view));
                glUniformMatrix4fv(solid.projection, 1, GL_FALSE, glm::value_ptr(projection));
                for (std::size_t i{first}; i < first + group_size; ++i) {
                    draw_cube(solid, positions[i], glm::vec3{1.08F}, {1.0F, 0.65F, 0.1F, 1.0F});
                }
                glUseProgram(program);
                glEnable(GL_DEPTH_TEST);
                glStencilFunc(GL_ALWAYS, 0, 0xFFU);
                glStencilMask(0xFFU);
            }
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
    // GLFW: 在事件分发时接收翻页、复位和退出键。
    glfwSetKeyCallback(window, key_callback);
    // GLFW: 注册鼠标移动回调以更新视角。
    glfwSetCursorPosCallback(window, mouse_callback);
    // GLFW: 注册滚轮回调以修改 FOV。
    glfwSetScrollCallback(window, scroll_callback);
    // GLFW: 捕获鼠标以支持连续第一人称视角。
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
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
