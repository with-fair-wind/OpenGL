/**
 * @file main.cpp
 * @brief PBR 独立示例：03_diffuse_irradiance。
 * @details 使用 OpenGL 3.3 Core。空格翻页，R 复位相机，Esc 退出。
 */

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <initializer_list>
#include <iostream>
#include <map>
#include <memory>
#include <numbers>
#include <span>
#include <string>
#include <vector>

#include <glad/glad.h>

#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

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
    // GLFW: 连续移动按帧轮询，单次动作交给按键回调。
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
/** @brief 一个 program 的必需参数在初始化时全部检查并缓存。 */
struct shader_program {
    GLuint id{0U};
    std::map<std::string, GLint> uniforms{};
};

/** @brief 缺少活动 uniform 时使初始化失败；GPU 对象仍由资源守卫释放。 */
shader_program make_shader(gpu_resources& resources, const char* vertex, const char* fragment,
                           std::initializer_list<const char*> names,
                           const char* geometry = nullptr) {
    shader_program result{create_program(resources, vertex, fragment, geometry), {}};
    if (result.id == 0U) {
        return result;
    }
    bool valid{true};
    for (const char* name : names) {
        const GLint location{uniform_location(result.id, name)};
        valid = valid && location >= 0;
        result.uniforms.emplace(name, location);
    }
    if (!valid) {
        result.id = 0U;
    }
    return result;
}

/** @brief 更新前要求相应 program 已由 glUseProgram 设为当前程序。 */
void set_int(const shader_program& program, const char* name, int value) {
    // OpenGL: sampler 和布尔参数都通过整型 uniform 更新。
    glUniform1i(program.uniforms.at(name), value);
}
/** @brief 更新当前程序中的三分量世界/观察空间向量。 */
void set_vec3(const shader_program& program, const char* name, const glm::vec3& value) {
    // OpenGL: GLM 向量通过 value_ptr 提供连续分量。
    glUniform3fv(program.uniforms.at(name), 1, glm::value_ptr(value));
}
/** @brief GLM 矩阵按列存储，因此不要求 OpenGL 转置。 */
void set_mat4(const shader_program& program, const char* name, const glm::mat4& value) {
    // GLM/OpenGL: GL_FALSE 保留矩阵的列主序布局。
    glUniformMatrix4fv(program.uniforms.at(name), 1, GL_FALSE, glm::value_ptr(value));
}

/** @brief 明确位置、法线、UV 与切线基的顶点布局。 */
struct vertex {
    glm::vec3 position{};
    glm::vec3 normal{};
    glm::vec2 tex_coord{};
    glm::vec3 tangent{};
    glm::vec3 bitangent{};
};
/** @brief 非拥有型绘制记录；实际 VAO/VBO 生命周期属于 gpu_resources。 */
struct mesh {
    GLuint vao{0U};
    GLsizei count{0};
};

/** @brief 从两条几何边与 UV 差分求解切线基；本例生成的三角形 UV 不退化。 */
void append_triangle(std::vector<vertex>& vertices, const std::array<glm::vec3, 3>& points,
                     const std::array<glm::vec2, 3>& uv) {
    const glm::vec3 edge1{points[1] - points[0]};
    const glm::vec3 edge2{points[2] - points[0]};
    const glm::vec2 delta1{uv[1] - uv[0]};
    const glm::vec2 delta2{uv[2] - uv[0]};
    const float determinant{delta1.x * delta2.y - delta2.x * delta1.y};
    const glm::vec3 tangent{glm::normalize((delta2.y * edge1 - delta1.y * edge2) / determinant)};
    const glm::vec3 bitangent{glm::normalize((-delta2.x * edge1 + delta1.x * edge2) / determinant)};
    const glm::vec3 normal{glm::normalize(glm::cross(edge1, edge2))};
    for (std::size_t index{0U}; index < 3U; ++index) {
        vertices.push_back({points[index], normal, uv[index], tangent, bitangent});
    }
}

/** @brief 交错上传五种属性；offsetof 不依赖 GLM 是否插入填充。 */
mesh upload_mesh(gpu_resources& resources, std::span<const vertex> vertices) {
    GLuint vao{0U};
    GLuint vbo{0U};
    // OpenGL: 创建顶点格式状态和存储对象。
    glGenVertexArrays(1, &vao);
    // OpenGL: 在当前上下文中配置或使用此阶段的资源与状态；失败由初始化检查或帧末错误检查报告。
    glGenBuffers(1, &vbo);
    resources.arrays.push_back(vao);
    resources.buffers.push_back(vbo);
    // OpenGL: 绑定将用于后续属性配置或绘制的 VAO。
    glBindVertexArray(vao);
    // OpenGL: 在当前上下文中配置或使用此阶段的资源与状态；失败由初始化检查或帧末错误检查报告。
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    // OpenGL: 分配缓冲存储并复制输入数据，大小以字节计。
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices.size_bytes()), vertices.data(),
                 GL_STATIC_DRAW);
    constexpr std::array<std::size_t, 5> offsets{
        offsetof(vertex, position), offsetof(vertex, normal), offsetof(vertex, tex_coord),
        offsetof(vertex, tangent), offsetof(vertex, bitangent)};
    for (GLuint index{0U}; index < offsets.size(); ++index) {
        // OpenGL: 记录当前数组缓冲、属性格式、步长和字节偏移。
        glVertexAttribPointer(index, index == 2U ? 2 : 3, GL_FLOAT, GL_FALSE, sizeof(vertex),
                              reinterpret_cast<const void*>(offsets[index]));
        // OpenGL: 使指定属性从 VAO 保存的缓冲布局读取。
        glEnableVertexAttribArray(index);
    }
    return {vao, static_cast<GLsizei>(vertices.size())};
}

/** @brief 立方体六个面采用独立 UV 和逆时针三角形，保持硬边法线。 */
mesh make_cube(gpu_resources& resources) {
    constexpr std::array<glm::vec3, 8> corners{{{-0.5F, -0.5F, -0.5F},
                                                {0.5F, -0.5F, -0.5F},
                                                {0.5F, 0.5F, -0.5F},
                                                {-0.5F, 0.5F, -0.5F},
                                                {-0.5F, -0.5F, 0.5F},
                                                {0.5F, -0.5F, 0.5F},
                                                {0.5F, 0.5F, 0.5F},
                                                {-0.5F, 0.5F, 0.5F}}};
    constexpr std::array<std::array<std::size_t, 4>, 6> faces{{{4U, 5U, 6U, 7U},
                                                               {1U, 0U, 3U, 2U},
                                                               {5U, 1U, 2U, 6U},
                                                               {0U, 4U, 7U, 3U},
                                                               {7U, 6U, 2U, 3U},
                                                               {0U, 1U, 5U, 4U}}};
    std::vector<vertex> vertices{};
    for (const auto& face : faces) {
        append_triangle(vertices, {corners[face[0]], corners[face[1]], corners[face[2]]},
                        {glm::vec2{0.0F, 0.0F}, {1.0F, 0.0F}, {1.0F, 1.0F}});
        append_triangle(vertices, {corners[face[0]], corners[face[2]], corners[face[3]]},
                        {glm::vec2{0.0F, 0.0F}, {1.0F, 1.0F}, {0.0F, 1.0F}});
    }
    return upload_mesh(resources, vertices);
}

/** @brief 朝向 +Z 的平面；既可作为物体，也可在专用屏幕程序中覆盖窗口。 */
mesh make_quad(gpu_resources& resources) {
    std::vector<vertex> vertices{};
    append_triangle(vertices,
                    {glm::vec3{-1.0F, -1.0F, 0.0F}, {1.0F, -1.0F, 0.0F}, {1.0F, 1.0F, 0.0F}},
                    {glm::vec2{0.0F, 0.0F}, {1.0F, 0.0F}, {1.0F, 1.0F}});
    append_triangle(vertices,
                    {glm::vec3{-1.0F, -1.0F, 0.0F}, {1.0F, 1.0F, 0.0F}, {-1.0F, 1.0F, 0.0F}},
                    {glm::vec2{0.0F, 0.0F}, {1.0F, 1.0F}, {0.0F, 1.0F}});
    return upload_mesh(resources, vertices);
}

/** @brief 绘制非索引三角形；当前程序决定如何解释已启用的属性。 */
void draw_mesh(const mesh& geometry) {
    glBindVertexArray(geometry.vao);
    // OpenGL: 按当前 VAO 与程序解释非索引三角形顶点。
    glDrawArrays(GL_TRIANGLES, 0, geometry.count);
}

/** @brief 物体模型矩阵 T R S；旋转参数的单位为弧度。 */
glm::mat4 model_matrix(const glm::vec3& position, const glm::vec3& scale, float angle = 0.0F) {
    return glm::scale(glm::rotate(glm::translate(glm::mat4{1.0F}, position), angle,
                                  glm::normalize(glm::vec3{1.0F, 0.5F, 0.3F})),
                      scale);
}

/** @brief 应用材质前设置当前物体变换。 */
void draw_object(const shader_program& program, const mesh& geometry, const glm::mat4& model) {
    set_mat4(program, "model", model);
    draw_mesh(geometry);
}

#ifndef OPENGL_LAB_ASSET_ROOT
#define OPENGL_LAB_ASSET_ROOT "."
#endif
/** @brief 资源路径基于编译时仓库资源根，允许从任意目录启动。 */
std::filesystem::path asset_path(const char* relative) {
    return std::filesystem::path{OPENGL_LAB_ASSET_ROOT} / relative;
}

/** @brief sampler 中写入零起始纹理单元编号，绑定时使用 GL_TEXTURE0 加编号。 */
void bind_texture(int unit, GLuint texture, GLenum target = GL_TEXTURE_2D) {
    // OpenGL: 激活指定单元之后，目标绑定与其他单元相互独立。
    glActiveTexture(GL_TEXTURE0 + static_cast<GLenum>(unit));
    // OpenGL: 在当前上下文中配置或使用此阶段的资源与状态；失败由初始化检查或帧末错误检查报告。
    glBindTexture(target, texture);
}

/** @brief 设置可重复的初始观察位置，同时使鼠标回调角度与视线保持一致。 */
void point_camera(const glm::vec3& position, const glm::vec3& target) {
    camera_position = position;
    camera_front = glm::normalize(target - position);
    yaw = glm::degrees(std::atan2(camera_front.z, camera_front.x));
    pitch = glm::degrees(std::asin(camera_front.y));
}
/** @brief 更新当前程序中已缓存的浮点参数。 */
void set_float(const shader_program& program, const char* name, float value) {
    // OpenGL: 上传单个浮点参数，位置已在初始化时校验。
    glUniform1f(program.uniforms.at(name), value);
}

/** @brief 球面使用解析法线和 UV；极点不通过退化 UV 三角形求切线。 */
mesh make_sphere(gpu_resources& resources) {
    constexpr int longitude_count{64};
    constexpr int latitude_count{32};
    std::vector<vertex> vertices{};
    const auto sample = [](int x, int y) {
        const float u{static_cast<float>(x) / static_cast<float>(longitude_count)};
        const float v{static_cast<float>(y) / static_cast<float>(latitude_count)};
        const float phi{2.0F * std::numbers::pi_v<float> * u};
        const float theta{std::numbers::pi_v<float> * v};
        const glm::vec3 position{std::cos(phi) * std::sin(theta), std::cos(theta),
                                 std::sin(phi) * std::sin(theta)};
        return vertex{position, position, {u, v}, {}, {}};
    };
    for (int y{0}; y < latitude_count; ++y) {
        for (int x{0}; x < longitude_count; ++x) {
            const vertex a{sample(x, y)};
            const vertex b{sample(x + 1, y)};
            const vertex c{sample(x + 1, y + 1)};
            const vertex d{sample(x, y + 1)};
            if (y > 0)
                vertices.insert(vertices.end(), {a, b, d});
            if (y + 1 < latitude_count)
                vertices.insert(vertices.end(), {b, c, d});
        }
    }
    return upload_mesh(resources, vertices);
}

/** @brief 点光源强度、方向和材质参数在绘制第一个物体前初始化。 */
void setup_surface(const shader_program& program, const glm::mat4& view,
                   const glm::mat4& projection) {
    set_mat4(program, "view", view);
    set_mat4(program, "projection", projection);
    set_vec3(program, "camera_pos", camera_position);
    set_vec3(program, "albedo", {0.5F, 0.0F, 0.0F});
    set_float(program, "ao", 1.0F);
    set_int(program, "emissive", 0);
    constexpr std::array<glm::vec3, 4> positions{glm::vec3{-10.0F, 10.0F, 10.0F},
                                                 {10.0F, 10.0F, 10.0F},
                                                 {-10.0F, -10.0F, 10.0F},
                                                 {10.0F, -10.0F, 10.0F}};
    for (std::size_t index{0U}; index < positions.size(); ++index) {
        const std::string position{"light_positions[" + std::to_string(index) + "]"};
        const std::string color{"light_colors[" + std::to_string(index) + "]"};
        set_vec3(program, position.c_str(), positions[index]);
        set_vec3(program, color.c_str(), {300.0F, 300.0F, 300.0F});
    }
}

/** @brief 横向覆盖粗糙度两端，纵向由底到顶覆盖非金属至金属。 */
void draw_grid(const shader_program& program, const mesh& sphere) {
    constexpr int count{7};
    for (int row{0}; row < count; ++row) {
        set_float(program, "metallic", static_cast<float>(row) / static_cast<float>(count - 1));
        for (int column{0}; column < count; ++column) {
            set_float(program, "roughness",
                      std::clamp(static_cast<float>(column) / static_cast<float>(count - 1), 0.05F,
                                 1.0F));
            draw_object(program, sphere,
                        model_matrix({static_cast<float>(column - 3) * 2.5F,
                                      static_cast<float>(row - 3) * 2.5F, 0.0F},
                                     {1.0F, 1.0F, 1.0F}));
        }
    }
}

/** @brief 光源标记用自发光分支，同样只在输出前色调映射一次。 */
void draw_lights(const shader_program& program, const mesh& sphere) {
    set_int(program, "emissive", 1);
    set_vec3(program, "albedo", {10.0F, 10.0F, 10.0F});
    for (const float x : {-10.0F, 10.0F}) {
        for (const float y : {-10.0F, 10.0F}) {
            draw_object(program, sphere, model_matrix({x, y, 10.0F}, {0.4F, 0.4F, 0.4F}));
        }
    }
    set_int(program, "emissive", 0);
}
constexpr const char* scene_vertex_source{R"glsl(
#version 330 core
layout(location=0) in vec3 a_pos;
layout(location=1) in vec3 a_normal;
layout(location=2) in vec2 a_tex_coord;
out VertexData { vec3 position; vec3 normal; vec2 tex_coord; } vertex_out;
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
void main() {
    vec4 world = model * vec4(a_pos, 1.0);
    vertex_out.position = world.xyz;
    vertex_out.normal = transpose(inverse(mat3(model))) * a_normal;
    vertex_out.tex_coord = a_tex_coord;
    gl_Position = projection * view * world;
}
)glsl"};

constexpr const char* fragment_shader_source{R"glsl(
#version 330 core
in VertexData { vec3 position; vec3 normal; vec2 tex_coord; } vertex_in;
out vec4 frag_color;
uniform vec3 camera_pos;
uniform vec3 albedo;
uniform float metallic;
uniform float roughness;
uniform float ao;
uniform int ambient_enabled;
uniform int direct_enabled;
uniform int roughness_fresnel;
uniform int emissive;
uniform samplerCube irradiance_map;
uniform vec3 light_positions[4];
uniform vec3 light_colors[4];
const float pi = 3.141592653589793;

// GLSL: 参数 r 是感知粗糙度；GGX 的 alpha=r²，公式中的 alpha²=r⁴。
float distribution_ggx(vec3 n, vec3 h, float r) {
    float alpha = r * r;
    float alpha2 = alpha * alpha;
    // GLSL: r 至少为 0.05。保留法向入射处的窄峰，避免两个接近 1 的量相减。
    float nh = clamp(dot(n, h), 0.0, 1.0);
    float nh2 = nh * nh;
    float denominator = (1.0 - nh2) + nh2 * alpha2;
    return alpha2 / (pi * denominator * denominator);
}
float geometry_schlick_ggx(float nx, float k) {
    return nx / max(nx * (1.0 - k) + k, 0.000001);
}
float geometry_smith(vec3 n, vec3 v, vec3 l, float r) {
    float k = (r + 1.0) * (r + 1.0) / 8.0;
    return geometry_schlick_ggx(max(dot(n, v), 0.0), k) *
           geometry_schlick_ggx(max(dot(n, l), 0.0), k);
}
vec3 fresnel_schlick(float cos_theta, vec3 f0) {
    return f0 + (1.0 - f0) * pow(clamp(1.0 - cos_theta, 0.0, 1.0), 5.0);
}
vec3 fresnel_schlick_roughness(float nv, vec3 f0, float r) {
    return f0 + (max(vec3(1.0 - r), f0) - f0) * pow(clamp(1.0 - nv, 0.0, 1.0), 5.0);
}

void main() {
    vec3 n = normalize(vertex_in.normal);
    float r = clamp(roughness, 0.05, 1.0);
    vec3 v = normalize(camera_pos - vertex_in.position);
    vec3 f0 = mix(vec3(0.04), albedo, metallic);
    vec3 outgoing = vec3(0.0);
    for (int index = 0; index < 4 && direct_enabled != 0; ++index) {
        vec3 delta = light_positions[index] - vertex_in.position;
        float distance2 = max(dot(delta, delta), 0.0001);
        vec3 l = delta * inversesqrt(distance2);
        float nl = max(dot(n, l), 0.0);
        float nv = max(dot(n, v), 0.0);
        if (nl <= 0.0 || nv <= 0.0 || dot(v + l, v + l) < 0.000001) continue;
        vec3 h = normalize(v + l);
        vec3 incident = light_colors[index] / distance2;
        vec3 f = fresnel_schlick(max(dot(h, v), 0.0), f0);
        float d = distribution_ggx(n, h, r);
        float g = geometry_smith(n, v, l, r);
        vec3 specular = d * g * f / max(4.0 * nv * nl, 0.0001);
        vec3 kd = (1.0 - f) * (1.0 - metallic);
        outgoing += (kd * albedo / pi + specular) * incident * nl;
    }

    // GLSL: 只有第 3 页左侧忽略粗糙度，便于观察掠射角处剩余的漫反射。
    float nv = max(dot(n, v), 0.0);
    vec3 f_ambient = roughness_fresnel != 0 ? fresnel_schlick_roughness(nv, f0, r)
                                            : fresnel_schlick(nv, f0);
    vec3 kd_ambient = (1.0 - f_ambient) * (1.0 - metallic);
    // GLSL: 预计算贴图已存入 E/pi，不能在这里再除以 pi。
    vec3 diffuse = texture(irradiance_map, n).rgb * albedo;
    vec3 ambient = ambient_enabled != 0 ? kd_ambient * diffuse * ao : vec3(0.0);
    vec3 color = emissive != 0 ? albedo : ambient + outgoing;
    color = color / (color + vec3(1.0));
    frag_color = vec4(pow(max(color, vec3(0.0)), vec3(1.0 / 2.2)), 1.0);
}
)glsl"};

constexpr const char* capture_vertex_source{R"glsl(
#version 330 core
layout(location=0) in vec3 a_pos;
out vec3 local_pos;
uniform mat4 projection;
uniform mat4 view;
void main() { local_pos = a_pos; gl_Position = projection * view * vec4(a_pos, 1.0); }
)glsl"};

constexpr const char* sky_vertex_source{R"glsl(
#version 330 core
layout(location=0) in vec3 a_pos;
out vec3 local_pos;
uniform mat4 projection;
uniform mat4 view;
void main() { local_pos = a_pos; vec4 clip = projection * view * vec4(a_pos, 1.0); gl_Position = clip.xyww; }
)glsl"};

constexpr const char* screen_vertex_source{R"glsl(
#version 330 core
layout(location=0) in vec3 a_pos;
layout(location=2) in vec2 a_tex_coord;
out vec2 tex_coord;
void main() { tex_coord = a_tex_coord; gl_Position = vec4(a_pos.xy, 0.0, 1.0); }
)glsl"};

constexpr const char* convert_fragment_source{R"glsl(
#version 330 core
in vec3 local_pos;
out vec4 frag_color;
uniform sampler2D panorama;
void main() {
    vec3 direction = normalize(local_pos);
    // GLSL: 两极没有唯一的经度，避免计算 atan(0, 0)。
    float longitude = dot(direction.xz, direction.xz) > 0.0 ? atan(direction.z, direction.x) : 0.0;
    vec2 uv = vec2(longitude / (2.0 * 3.141592653589793),
                   asin(clamp(direction.y, -1.0, 1.0)) / 3.141592653589793) + 0.5;
    frag_color = vec4(texture(panorama, uv).rgb, 1.0);
}
)glsl"};

constexpr const char* irradiance_fragment_source{R"glsl(
#version 330 core
in vec3 local_pos;
out vec4 frag_color;
uniform samplerCube environment_map;
const float pi = 3.141592653589793;
void main() {
    vec3 n = normalize(local_pos);
    vec3 up = abs(n.z) < 0.999 ? vec3(0.0, 0.0, 1.0) : vec3(1.0, 0.0, 0.0);
    vec3 tangent = normalize(cross(up, n));
    vec3 bitangent = cross(n, tangent);
    const int phi_count = 128;
    const int theta_count = 64;
    float delta_phi = 2.0 * pi / float(phi_count);
    float delta_theta = 0.5 * pi / float(theta_count);
    vec3 integral = vec3(0.0);
    for (int p = 0; p < phi_count; ++p) {
        float phi = (float(p) + 0.5) * delta_phi;
        for (int t = 0; t < theta_count; ++t) {
            float theta = (float(t) + 0.5) * delta_theta;
            vec3 local_sample = vec3(sin(theta) * cos(phi), sin(theta) * sin(phi), cos(theta));
            vec3 direction = tangent * local_sample.x + bitangent * local_sample.y + n * local_sample.z;
            integral += textureLod(environment_map, direction, 0.0).rgb * cos(theta) * sin(theta);
        }
    }
    // GLSL: 中点求积的角步长与 sin(theta) 一起给出立体角权重，除以 pi 后存储 E/pi。
    frag_color = vec4(integral * delta_phi * delta_theta / pi, 1.0);
}
)glsl"};

constexpr const char* sky_fragment_source{R"glsl(
#version 330 core
in vec3 local_pos;
out vec4 frag_color;
uniform samplerCube environment_map;
uniform float lod;
void main() {
    vec3 color = textureLod(environment_map, normalize(local_pos), lod).rgb;
    color = color / (color + vec3(1.0));
    frag_color = vec4(pow(max(color, vec3(0.0)), vec3(1.0 / 2.2)), 1.0);
}
)glsl"};

constexpr const char* screen_fragment_source{R"glsl(
#version 330 core
in vec2 tex_coord;
out vec4 frag_color;
uniform sampler2D image;
void main() {
    vec3 color = texture(image, tex_coord).rgb;
    color = color / (color + vec3(1.0));
    frag_color = vec4(pow(max(color, vec3(0.0)), vec3(1.0 / 2.2)), 1.0);
}
)glsl"};

/** @brief stbi_loadf 的 HDR 像素同样由 stbi_image_free 释放。 */
struct hdr_deleter {
    void operator()(float* pixels) const {
        stbi_image_free(pixels);
    }
};

/** @brief RGBE 解码为线性浮点数据；翻转只作用于本次 HDR 读取。 */
GLuint load_hdr(gpu_resources& resources, const char* relative) {
    const auto path{asset_path(relative)};
    const auto filename{path.string()};
    // stb_image: stbi_loadf 也会把普通图片转为浮点数，先确认文件有 Radiance HDR 签名。
    if (stbi_is_hdr(filename.c_str()) == 0) {
        std::cerr << "Cannot open or identify Radiance HDR image: " << path << '\n';
        return 0U;
    }
    int width{0};
    int height{0};
    int channels{0};
    stbi_set_flip_vertically_on_load(1);
    const std::unique_ptr<float, hdr_deleter> pixels{
        stbi_loadf(filename.c_str(), &width, &height, &channels, STBI_rgb)};
    stbi_set_flip_vertically_on_load(0);
    if (!pixels) {
        std::cerr << "HDR load failed: " << path << '\n';
        return 0U;
    }
    GLuint texture{0U};
    // OpenGL: 记录句柄，后续由资源守卫在上下文销毁前释放。
    glGenTextures(1, &texture);
    resources.textures.push_back(texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    // OpenGL: 浮点内部格式保留超过 1 的辐亮度，不使用 sRGB 解码。
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB16F, width, height, 0, GL_RGB, GL_FLOAT, pixels.get());
    // OpenGL: 经度首尾相连，纬度在南北两极各自截止。
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    return texture;
}

/** @brief 为每一层和每个面明确分配存储；仅允许采样已渲染的层级。 */
GLuint make_float_cube(gpu_resources& resources, int size, int levels) {
    GLuint texture{0U};
    glGenTextures(1, &texture);
    resources.textures.push_back(texture);
    glBindTexture(GL_TEXTURE_CUBE_MAP, texture);
    for (int level{0}; level < levels; ++level) {
        for (GLuint face{0U}; face < 6U; ++face) {
            glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, level, GL_RGB16F,
                         std::max(size >> level, 1), std::max(size >> level, 1), 0, GL_RGB,
                         GL_FLOAT, nullptr);
        }
    }
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAX_LEVEL, levels - 1);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER,
                    levels > 1 ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    return texture;
}

/** @brief 转换和卷积共用一个 FBO，分别为 512 和 32 像素的面分配深度存储。 */
struct capture_target {
    GLuint framebuffer{0U};
    GLuint depth{0U};
};

/** @brief 不拥有资源；实际对象在 gpu_resources 析构时集中释放。 */
capture_target make_capture(gpu_resources& resources) {
    capture_target result{};
    // OpenGL: FBO 持有附件引用；RBO 提供深度存储。
    glGenFramebuffers(1, &result.framebuffer);
    // OpenGL: 深度只参加测试，无需读作纹理。
    glGenRenderbuffers(1, &result.depth);
    resources.framebuffers.push_back(result.framebuffer);
    resources.renderbuffers.push_back(result.depth);
    // OpenGL: 后续附件操作作用于这个离屏帧缓冲。
    glBindFramebuffer(GL_FRAMEBUFFER, result.framebuffer);
    // OpenGL: 选择随后需要重新分配存储的深度附件。
    glBindRenderbuffer(GL_RENDERBUFFER, result.depth);
    // OpenGL: 先关联深度附件，在每轮捕获时按目标尺寸分配存储。
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, result.depth);
    return result;
}

/** @brief 每次更换颜色面/mip 后检查完整性，失败时停止后续绘制。 */
bool check_capture() {
    // OpenGL: 此查询针对当前绑定的 FBO，而不是纹理本身。
    const GLenum status{glCheckFramebufferStatus(GL_FRAMEBUFFER)};
    if (status != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "Incomplete capture framebuffer: " << status << '\n';
        return false;
    }
    return true;
}

/** @brief 六面顺序与 OpenGL +X/-X/+Y/-Y/+Z/-Z 的朝向约定一致。 */
bool capture_cube(const capture_target& target, const shader_program& program, const mesh& cube,
                  GLuint texture, int size, int level) {
    const glm::mat4 projection{glm::perspective(glm::radians(90.0F), 1.0F, 0.1F, 10.0F)};
    const std::array<glm::mat4, 6> views{
        glm::lookAt(glm::vec3{0.0F}, {1.0F, 0.0F, 0.0F}, {0.0F, -1.0F, 0.0F}),
        glm::lookAt(glm::vec3{0.0F}, {-1.0F, 0.0F, 0.0F}, {0.0F, -1.0F, 0.0F}),
        glm::lookAt(glm::vec3{0.0F}, {0.0F, 1.0F, 0.0F}, {0.0F, 0.0F, 1.0F}),
        glm::lookAt(glm::vec3{0.0F}, {0.0F, -1.0F, 0.0F}, {0.0F, 0.0F, -1.0F}),
        glm::lookAt(glm::vec3{0.0F}, {0.0F, 0.0F, 1.0F}, {0.0F, -1.0F, 0.0F}),
        glm::lookAt(glm::vec3{0.0F}, {0.0F, 0.0F, -1.0F}, {0.0F, -1.0F, 0.0F})};
    // OpenGL: 六个面共用同一程序和投影，只有观察矩阵和输出面不同。
    glUseProgram(program.id);
    set_mat4(program, "projection", projection);
    glBindFramebuffer(GL_FRAMEBUFFER, target.framebuffer);
    glBindRenderbuffer(GL_RENDERBUFFER, target.depth);
    // OpenGL: 按当前捕获层级的像素尺寸分配深度存储。
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, size, size);
    glViewport(0, 0, size, size);
    for (GLuint face{0U}; face < views.size(); ++face) {
        set_mat4(program, "view", views[face]);
        // OpenGL: 把对应面的指定 mip 设为颜色输出；采样输入必须是另一张纹理。
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                               GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, texture, level);
        if (!check_capture())
            return false;
        // OpenGL: 切换到新面后，复用的深度附件也必须清除。
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        draw_mesh(cube);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return true;
}

/** @brief 环境方向辐亮度与归一化漫反射卷积 E/pi；两者不可混用。 */
struct environment_maps {
    GLuint panorama{0U};
    GLuint environment{0U};
    GLuint irradiance{0U};
};

/** @brief 转换一次后生成源图 mip，再对归一化漫反射积分进行卷积。 */
environment_maps bake_diffuse(gpu_resources& resources, const capture_target& target,
                              const mesh& cube, const shader_program& convert,
                              const shader_program& convolution, const char* path) {
    environment_maps result{};
    result.panorama = load_hdr(resources, path);
    if (result.panorama == 0U)
        return {};
    result.environment = make_float_cube(resources, 512, 10);
    glUseProgram(convert.id);
    set_int(convert, "panorama", 0);
    bind_texture(0, result.panorama);
    if (!capture_cube(target, convert, cube, result.environment, 512, 0))
        return {};
    glBindTexture(GL_TEXTURE_CUBE_MAP, result.environment);
    // OpenGL: 这是源环境的普通缩小 mip；输出预过滤图则必须逐层做 GGX 卷积。
    glGenerateMipmap(GL_TEXTURE_CUBE_MAP);
    result.irradiance = make_float_cube(resources, 32, 1);
    glUseProgram(convolution.id);
    set_int(convolution, "environment_map", 0);
    bind_texture(0, result.environment, GL_TEXTURE_CUBE_MAP);
    if (!capture_cube(target, convolution, cube, result.irradiance, 32, 0))
        return {};
    return result;
}

/** @brief 天空盒只保留观察旋转，颜色输出前与物体采用相同显示变换。 */
void draw_sky(const shader_program& sky, const mesh& cube, const glm::mat4& view,
              const glm::mat4& projection, GLuint texture, float lod) {
    // OpenGL: xyww 写入最远深度，允许等于清除深度，且不改写深度缓冲。
    glDepthFunc(GL_LEQUAL);
    // OpenGL: 控制深度写入；天空盒之后恢复写入。
    glDepthMask(GL_FALSE);
    glUseProgram(sky.id);
    set_mat4(sky, "view", glm::mat4{glm::mat3{view}});
    set_mat4(sky, "projection", projection);
    set_int(sky, "environment_map", 7);
    set_float(sky, "lod", lod);
    bind_texture(7, texture, GL_TEXTURE_CUBE_MAP);
    draw_mesh(cube);
    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LESS);
}
enum class comparison { conversion, background, fresnel, add_ibl, add_direct };

struct page {
    const char* title;
    comparison subject;
};

/** @brief 按教程的顺序区分贴图内容、背景显示和球面光照。 */
constexpr std::array<page, 5> pages{{
    {"1/5  HDR panorama | Environment cube", comparison::conversion},
    {"2/5  Sky: environment | E/pi", comparison::background},
    {"3/5  Fresnel: Schlick | Roughness-aware", comparison::fresnel},
    {"4/5  Direct | Direct + diffuse IBL", comparison::add_ibl},
    {"5/5  Diffuse IBL | Diffuse IBL + direct", comparison::add_direct},
}};
std::size_t page_index{0U};

/** @brief 同时恢复视线和鼠标参考点，避免复位后第一次转向跳变。 */
void reset_camera() {
    point_camera({0.0F, 0.0F, 27.0F}, {0.0F, 0.0F, 0.0F});
    field_of_view = 45.0F;
    first_mouse = true;
}

/** @brief 标题由左到右列出两个视口的设置。 */
void update_title(GLFWwindow* window) {
    const std::string title{std::string{"Diffuse IBL  "} + pages[page_index].title +
                            "    Space: next    R: reset    Esc: exit"};
    // GLFW: 字符串只需在设置窗口标题期间保持有效。
    glfwSetWindowTitle(window, title.c_str());
}

/** @brief 只处理首次按下，避免系统的按键重复事件导致连翻多页。 */
void key_callback(GLFWwindow* window, int key, int, int action, int) {
    if (action != GLFW_PRESS)
        return;
    if (key == GLFW_KEY_SPACE) {
        page_index = (page_index + 1U) % pages.size();
        update_title(window);
    } else if (key == GLFW_KEY_R) {
        reset_camera();
    } else if (key == GLFW_KEY_ESCAPE) {
        // GLFW: 先让渲染循环退出，再按顺序释放资源与上下文。
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    }
}

/** @brief 全景图按 2:1 显示；另一侧从外部查看六面转换结果。 */
void draw_conversion(const shader_program& screen, const shader_program& preview, const mesh& quad,
                     const mesh& cube, const environment_maps& environment, const glm::mat4& view,
                     const glm::mat4& projection, int left, int bottom, int size) {
    const int height{std::max(size / 2, 1)};
    glViewport(left, bottom + (size - height) / 2, size, height);
    glUseProgram(screen.id);
    set_int(screen, "image", 0);
    bind_texture(0, environment.panorama);
    draw_mesh(quad);

    glViewport(left + size, bottom, size, size);
    glUseProgram(preview.id);
    // GLM/OpenGL: 转动预览立方体以露出三个面，采样方向仍取模型局部坐标。
    const glm::mat4 tilt{
        glm::rotate(glm::mat4{1.0F}, glm::radians(28.0F), glm::vec3{1.0F, 0.0F, 0.0F})};
    const glm::mat4 model{
        glm::scale(glm::rotate(tilt, glm::radians(40.0F), camera_up), glm::vec3{11.0F})};
    set_mat4(preview, "view", view * model);
    set_mat4(preview, "projection", projection);
    set_int(preview, "environment_map", 0);
    set_float(preview, "lod", 0.0F);
    bind_texture(0, environment.environment, GL_TEXTURE_CUBE_MAP);
    draw_mesh(cube);
}

/** @brief 只改变当前页比较的条件。切换背景不改变物体的光照输入。 */
void draw_scene(const shader_program& program, const shader_program& sky, const mesh& cube,
                const mesh& sphere, const environment_maps& environment, const glm::mat4& view,
                const glm::mat4& projection, comparison subject, bool left_side) {
    const bool single{subject == comparison::fresnel};
    const bool direct{!single && !(subject == comparison::add_direct && left_side)};
    const bool ambient{!(subject == comparison::add_ibl && left_side)};
    glUseProgram(program.id);
    setup_surface(program, view, projection);
    set_int(program, "ambient_enabled", ambient);
    set_int(program, "direct_enabled", direct);
    set_int(program, "roughness_fresnel", !single || !left_side);
    set_int(program, "irradiance_map", 5);
    bind_texture(5, environment.irradiance, GL_TEXTURE_CUBE_MAP);
    if (single) {
        // OpenGL: 中性灰的粗糙非金属便于观察来自环境的色彩和边缘明暗。
        set_vec3(program, "albedo", {0.6F, 0.6F, 0.6F});
        set_float(program, "metallic", 0.0F);
        set_float(program, "roughness", 1.0F);
        draw_object(program, sphere, model_matrix({0.0F, 0.0F, 0.0F}, glm::vec3{9.0F}));
    } else {
        draw_grid(program, sphere);
    }
    if (direct)
        draw_lights(program, sphere);
    const bool show_irradiance{subject == comparison::background && !left_side};
    draw_sky(sky, cube, view, projection,
             show_irradiance ? environment.irradiance : environment.environment, 0.0F);
}

/** @brief 首帧前预计算两张立方体贴图，翻页只改变观察和光照条件。 */
int run(GLFWwindow* window) {
    gpu_resources resources{};
    const mesh sphere{make_sphere(resources)};
    const mesh cube{make_cube(resources)};
    const mesh quad{make_quad(resources)};
    const shader_program program{make_shader(resources, scene_vertex_source, fragment_shader_source,
                                             {"model",
                                              "view",
                                              "projection",
                                              "camera_pos",
                                              "albedo",
                                              "metallic",
                                              "roughness",
                                              "ao",
                                              "ambient_enabled",
                                              "direct_enabled",
                                              "roughness_fresnel",
                                              "emissive",
                                              "light_positions[0]",
                                              "light_colors[0]",
                                              "light_positions[1]",
                                              "light_colors[1]",
                                              "light_positions[2]",
                                              "light_colors[2]",
                                              "light_positions[3]",
                                              "light_colors[3]",
                                              "irradiance_map"})};
    const shader_program convert{make_shader(resources, capture_vertex_source,
                                             convert_fragment_source,
                                             {"projection", "view", "panorama"})};
    const shader_program convolution{make_shader(resources, capture_vertex_source,
                                                 irradiance_fragment_source,
                                                 {"projection", "view", "environment_map"})};
    const shader_program sky{make_shader(resources, sky_vertex_source, sky_fragment_source,
                                         {"projection", "view", "environment_map", "lod"})};
    const shader_program screen{
        make_shader(resources, screen_vertex_source, screen_fragment_source, {"image"})};
    const shader_program preview{make_shader(resources, capture_vertex_source, sky_fragment_source,
                                             {"projection", "view", "environment_map", "lod"})};
    if (program.id == 0U || convert.id == 0U || convolution.id == 0U || sky.id == 0U ||
        screen.id == 0U || preview.id == 0U)
        return EXIT_FAILURE;
    // OpenGL: 显示时着色器已经做输出编码，离屏纹理始终保留线性值。
    glDisable(GL_FRAMEBUFFER_SRGB);
    // OpenGL: 捕获和窗口绘制都要做深度测试，立方体贴图过滤允许跨面。
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);
    const capture_target target{make_capture(resources)};
    const environment_maps environment{bake_diffuse(resources, target, cube, convert, convolution,
                                                    "textures/pbr/newport_loft.hdr")};
    if (environment.environment == 0U)
        return EXIT_FAILURE;

    reset_camera();
    update_title(window);
    // GLFW: 将预计算时间排除在相机的第一帧间隔之外。
    double last_time{glfwGetTime()};
    // GLFW: Esc 和窗口关闭事件均会设置关闭标记。
    while (glfwWindowShouldClose(window) == GLFW_FALSE) {
        const double now{glfwGetTime()};
        process_input(window, static_cast<float>(now - last_time));
        last_time = now;
        int width{0};
        int height{0};
        // GLFW: 使用帧缓冲的实际像素数，两个视口取相同的边长。
        glfwGetFramebufferSize(window, &width, &height);
        if (width < 2 || height < 1) {
            // GLFW: 无法容纳两个视口时等待窗口事件。
            glfwWaitEvents();
            continue;
        }
        const int size{std::min(width / 2, height)};
        const int left{(width - 2 * size) / 2};
        const int bottom{(height - size) / 2};
        const glm::mat4 view{
            glm::lookAt(camera_position, camera_position + camera_front, camera_up)};
        const glm::mat4 projection{
            glm::perspective(glm::radians(field_of_view), 1.0F, 0.1F, 100.0F)};
        // OpenGL: 暗色背景同时覆盖视口之外的留白。
        glClearColor(0.015F, 0.02F, 0.03F, 1.0F);
        // OpenGL: glViewport 不限制清屏范围，每帧只在第一侧绘制前清除。
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        const comparison subject{pages[page_index].subject};
        if (subject == comparison::conversion) {
            draw_conversion(screen, preview, quad, cube, environment, view, projection, left,
                            bottom, size);
        } else {
            for (int side{0}; side < 2; ++side) {
                glViewport(left + side * size, bottom, size, size);
                draw_scene(program, sky, cube, sphere, environment, view, projection, subject,
                           side == 0);
            }
        }
        if (!finish_frame(window))
            return EXIT_FAILURE;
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
    // GLFW: 请求 sRGB 能力；本章在 shader 最后手动编码，避免重复转换。
    glfwWindowHint(GLFW_SRGB_CAPABLE, GLFW_TRUE);
    glfwWindowHint(GLFW_STENCIL_BITS, 8);
#if defined(__APPLE__)
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
#endif
    // GLFW: 创建窗口及其 OpenGL 上下文。
    GLFWwindow* window{glfwCreateWindow(window_width, window_height,
                                        "OpenGL Lab - 03_diffuse_irradiance", nullptr, nullptr)};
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
    // GLFW: 短按即使发生在两帧之间，也会由回调接收。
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
