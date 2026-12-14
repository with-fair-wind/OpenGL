/**
 * @file main.cpp
 * @brief 阴影映射独立示例。
 * @details 使用 OpenGL 3.3 Core。空格翻页对照，R 复位，Esc 退出。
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
#include <random>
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
        // Camera: 首次事件只记录基准，避免零位移时用角度重新计算复位后的视线。
        return;
    }
    if (x == last_x && y == last_y) {
        return;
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
    // GLFW: 持续移动查询按键状态，单次翻页交给按键回调。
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
    glGenBuffers(1, &vbo);
    resources.arrays.push_back(vao);
    resources.buffers.push_back(vbo);
    // OpenGL: 绑定将用于后续属性配置或绘制的 VAO。
    glBindVertexArray(vao);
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

/** @brief 同一个地面和三个箱子复用于光照与阴影阶段，几何变换必须一致。 */
void draw_scene(const shader_program& program, const mesh& cube, const mesh& quad) {
    const glm::mat4 floor_model{
        glm::scale(glm::rotate(glm::mat4{1.0F}, glm::radians(-90.0F), {1.0F, 0.0F, 0.0F}),
                   {6.0F, 6.0F, 1.0F})};
    draw_object(program, quad, floor_model);
    draw_object(program, cube, model_matrix({0.0F, 0.75F, 0.0F}, {1.5F, 1.5F, 1.5F}));
    draw_object(program, cube, model_matrix({2.0F, 0.5F, 1.0F}, {1.0F, 1.0F, 1.0F}, 0.3F));
    draw_object(program, cube, model_matrix({-1.5F, 1.8F, -1.5F}, {1.0F, 1.0F, 1.0F}, 0.7F));
}

#ifndef OPENGL_LAB_ASSET_ROOT
#define OPENGL_LAB_ASSET_ROOT "."
#endif
/** @brief 上传后自动释放 stb_image 解码的 CPU 像素。 */
struct stbi_image_deleter {
    void operator()(unsigned char* pixels) const {
        stbi_image_free(pixels);
    }
};
/** @brief 资源路径基于编译时仓库资源根，允许从任意目录启动。 */
std::filesystem::path asset_path(const char* relative) {
    return std::filesystem::path{OPENGL_LAB_ASSET_ROOT} / relative;
}
/** @brief 颜色纹理按需采用 sRGB 内部格式；法线与深度数据必须保持线性。 */
GLuint load_texture(gpu_resources& resources, const std::filesystem::path& path, bool srgb) {
    int width{0};
    int height{0};
    int channels{0};
    const std::unique_ptr<unsigned char, stbi_image_deleter> pixels{
        stbi_load(path.string().c_str(), &width, &height, &channels, STBI_rgb_alpha)};
    if (!pixels) {
        std::cerr << "Texture load failed: " << path << '\n';
        return 0U;
    }
    GLuint texture{0U};
    // OpenGL: 创建纹理名称，实际存储由后续图像分配建立。
    glGenTextures(1, &texture);
    resources.textures.push_back(texture);
    // OpenGL: 将纹理绑定到当前活动单元的指定目标。
    glBindTexture(GL_TEXTURE_2D, texture);
    // OpenGL: sRGB 颜色贴图采样时解码 RGB，深度数据使用独立格式。
    glTexImage2D(GL_TEXTURE_2D, 0, srgb ? GL_SRGB8_ALPHA8 : GL_RGBA8, width, height, 0, GL_RGBA,
                 GL_UNSIGNED_BYTE, pixels.get());
    // OpenGL: 设置当前目标纹理的过滤或环绕参数。
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    return texture;
}

/** @brief sampler 中写入零起始纹理单元编号，绑定时使用 GL_TEXTURE0 加编号。 */
void bind_texture(int unit, GLuint texture, GLenum target = GL_TEXTURE_2D) {
    // OpenGL: 激活指定单元之后，目标绑定与其他单元相互独立。
    glActiveTexture(GL_TEXTURE0 + static_cast<GLenum>(unit));
    glBindTexture(target, texture);
}

/** @brief 设置可重复的初始观察位置，同时使鼠标回调角度与视线保持一致。 */
void point_camera(const glm::vec3& position, const glm::vec3& target) {
    camera_position = position;
    camera_front = glm::normalize(target - position);
    yaw = glm::degrees(std::atan2(camera_front.z, camera_front.x));
    pitch = glm::degrees(std::asin(camera_front.y));
}
/** @brief 纯深度目标没有颜色输出，必须显式禁用读/写颜色缓冲。 */
bool make_depth_target(gpu_resources& resources, GLuint& framebuffer, GLuint& texture) {
    // OpenGL: 创建组织附件的 FBO 名称，不隐含分配颜色或深度存储。
    glGenFramebuffers(1, &framebuffer);
    glGenTextures(1, &texture);
    resources.framebuffers.push_back(framebuffer);
    resources.textures.push_back(texture);
    bind_texture(0, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, 1024, 1024, 0, GL_DEPTH_COMPONENT,
                 GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    constexpr std::array<float, 4> border{1.0F, 1.0F, 1.0F, 1.0F};
    // OpenGL: 越过 XY 边界返回深度 1；越过远平面仍需着色器单独处理。
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, border.data());
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
    // OpenGL: 将纹理的一张二维图像作为当前 FBO 的附件。
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, texture, 0);
    // OpenGL: 深度 FBO 不提供颜色附件，禁用其颜色读/写选择。
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    // OpenGL: 绘制前验证附件、读写选择等完整性条件。
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "Depth framebuffer incomplete\n";
        return false;
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return true;
}

/** @brief 地板保持双面；只对闭合箱子试验正面剔除，结束时恢复状态。 */
void draw_depth_scene(const shader_program& program, const mesh& cube, const mesh& quad,
                      bool cull_front) {
    draw_object(program, quad,
                glm::scale(glm::rotate(glm::mat4{1.0F}, glm::radians(-90.0F), {1.0F, 0.0F, 0.0F}),
                           {6.0F, 6.0F, 1.0F}));
    if (cull_front) {
        // OpenGL: 启用指定固定功能状态，离开当前阶段后仍会保留。
        glEnable(GL_CULL_FACE);
        // OpenGL: 闭合物体保留背向光源的表面深度。
        glCullFace(GL_FRONT);
    }
    draw_object(program, cube, model_matrix({0.0F, 0.75F, 0.0F}, {1.5F, 1.5F, 1.5F}));
    draw_object(program, cube, model_matrix({2.0F, 0.5F, 1.0F}, {1.0F, 1.0F, 1.0F}, 0.3F));
    draw_object(program, cube, model_matrix({-1.5F, 1.8F, -1.5F}, {1.0F, 1.0F, 1.0F}, 0.7F));
    glCullFace(GL_BACK);
    // OpenGL: 关闭指定固定功能状态，不影响相关对象的生命周期。
    glDisable(GL_CULL_FACE);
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
uniform sampler2D diffuse_texture;
uniform sampler2D shadow_map;
uniform mat4 light_space;
uniform vec3 light_pos;
uniform vec3 camera_pos;
uniform bool shadows;
uniform bool use_pcf;
uniform bool perspective_light;
uniform bool check_far;
uniform bool use_wrap;
uniform float fixed_bias;
float calculate_shadow(vec3 normal, vec3 light_dir) {
    vec4 light_clip = light_space * vec4(vertex_in.position, 1.0);
    if (light_clip.w <= 0.0) return 0.0;
    vec3 projected = light_clip.xyz / light_clip.w;
    projected = projected * 0.5 + 0.5;
    if (projected.z < 0.0 || (check_far && projected.z > 1.0)) return 0.0;
    if (!use_wrap && (any(lessThan(projected.xy, vec2(0.0))) ||
                      any(greaterThan(projected.xy, vec2(1.0))))) return 0.0;
    float bias = fixed_bias >= 0.0 ? fixed_bias :
        max(0.02 * (1.0 - dot(normal, light_dir)), 0.001);
    if (!use_pcf) {
        float nearest_depth = texture(shadow_map, projected.xy).r;
        return projected.z - bias > nearest_depth ? 1.0 : 0.0;
    }
    vec2 texel_size = 1.0 / vec2(textureSize(shadow_map, 0));
    float shadow = 0.0;
    for (int x = -1; x <= 1; ++x) {
        for (int y = -1; y <= 1; ++y) {
            float nearest_depth = texture(shadow_map, projected.xy + vec2(x,y) * texel_size).r;
            shadow += projected.z - bias > nearest_depth ? 1.0 : 0.0;
        }
    }
    return shadow / 9.0;
}
void main() {
    vec3 normal = normalize(vertex_in.normal);
    vec3 light_dir = normalize(light_pos);
    if (perspective_light) light_dir = normalize(light_pos - vertex_in.position);
    vec3 view_dir = normalize(camera_pos - vertex_in.position);
    float diffuse = max(dot(normal, light_dir), 0.0);
    float specular = diffuse > 0.0 ? pow(max(dot(normal, normalize(light_dir + view_dir)), 0.0), 32.0) : 0.0;
    float shadow = shadows ? calculate_shadow(normal, light_dir) : 0.0;
    vec3 albedo = texture(diffuse_texture, vertex_in.tex_coord * 3.0).rgb;
    vec3 color = 0.12 * albedo + (1.0 - shadow) * (albedo * diffuse + vec3(0.2 * specular));
    frag_color = vec4(pow(max(color, vec3(0.0)), vec3(1.0 / 2.2)), 1.0);
}
)glsl"};

constexpr const char* depth_vertex_source{R"glsl(
#version 330 core
layout(location=0) in vec3 a_pos;
uniform mat4 model;
uniform mat4 light_space;
void main() { gl_Position = light_space * model * vec4(a_pos, 1.0); }
)glsl"};

constexpr const char* depth_fragment_source{R"glsl(
#version 330 core
void main() { }
)glsl"};

constexpr const char* screen_vertex_source{R"glsl(
#version 330 core
layout(location=0) in vec3 a_pos;
layout(location=2) in vec2 a_tex_coord;
out vec2 tex_coord;
void main() {
    tex_coord = a_tex_coord;
    gl_Position = vec4(a_pos.xy, 0.0, 1.0);
}
)glsl"};

constexpr const char* debug_fragment_source{R"glsl(
#version 330 core
in vec2 tex_coord;
out vec4 frag_color;
uniform sampler2D depth_texture;
uniform int perspective_depth;
void main() {
    float depth = texture(depth_texture, tex_coord).r;
    if (perspective_depth != 0) {
        float z = depth * 2.0 - 1.0;
        depth = (2.0 * 0.5 * 15.0) / (15.0 + 0.5 - z * (15.0 - 0.5)) / 15.0;
    }
    frag_color = vec4(vec3(depth), 1.0);
}
)glsl"};

/** @brief 相机所见的结果。正交、透视以及深度可视化共用同一套场景。 */
enum class technique {
    unshadowed,
    hard,
    pcf,
    depth,
    no_bias,
    large_bias,
    small_bias,
    front_cull,
    repeat,
    border,
    unchecked_far,
    perspective_raw,
    perspective_linear,
    perspective_pcf
};

/** @brief 每页两侧共用正交捕获范围，仅在演示越界时缩小。 */
struct comparison {
    const char* title;
    technique left;
    technique right;
    float extent{6.0F};
    float far_plane{15.0F};
};

constexpr std::array<comparison, 11> pages{{
    {"1/11  No shadow | PCF", technique::unshadowed, technique::pcf},
    {"2/11  Light depth | Hard shadow", technique::depth, technique::hard},
    {"3/11  No bias | Slope bias", technique::no_bias, technique::hard},
    {"4/11  Large bias | Slope bias", technique::large_bias, technique::hard},
    {"5/11  No culling | Cull front", technique::small_bias, technique::front_cull},
    {"6/11  Repeat | White border", technique::repeat, technique::border, 2.5F},
    {"7/11  Missing far check | Check far", technique::unchecked_far, technique::hard, 6.0F, 6.0F},
    {"8/11  Hard shadow | 3x3 PCF", technique::hard, technique::pcf},
    {"9/11  Ortho depth | Perspective depth", technique::depth, technique::perspective_raw},
    {"10/11  Raw depth | Linear depth", technique::perspective_raw, technique::perspective_linear},
    {"11/11  Ortho PCF | Perspective PCF", technique::pcf, technique::perspective_pcf},
}};
std::size_t page_index{0U};

/** @brief 不依赖当前页，恢复两个视口共同使用的视线和视野。 */
void reset_camera() {
    point_camera({0.0F, 3.0F, 7.0F}, {0.0F, 0.0F, 0.0F});
    field_of_view = 45.0F;
    first_mouse = true;
}

/** @brief 窗口标题从左到右对应两个视口。 */
void update_title(GLFWwindow* window) {
    const std::string title{std::string{"Shadow Map  "} + pages[page_index].title +
                            "    Space: next    R: reset    Esc: exit"};
    // GLFW: 调用期间标题字符串保持有效。
    glfwSetWindowTitle(window, title.c_str());
}

/** @brief 单击空格翻一页，忽略按住时系统产生的重复事件。 */
void key_callback(GLFWwindow* window, int key, int, int action, int) {
    if (action != GLFW_PRESS) {
        return;
    }
    if (key == GLFW_KEY_SPACE) {
        page_index = (page_index + 1U) % pages.size();
        update_title(window);
    } else if (key == GLFW_KEY_R) {
        reset_camera();
    } else if (key == GLFW_KEY_ESCAPE) {
        // GLFW: 请求退出，资源仍在当前上下文有效时释放。
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    }
}

/** @brief 在当前上下文创建资源、按阶段绘制，OpenGL 错误会使程序以失败状态退出。 */
int run(GLFWwindow* window) {
    gpu_resources resources{};
    const mesh cube{make_cube(resources)};
    const mesh quad{make_quad(resources)};
    const shader_program program{
        make_shader(resources, scene_vertex_source, fragment_shader_source,
                    {"model", "view", "projection", "diffuse_texture", "shadow_map", "light_space",
                     "camera_pos", "light_pos", "shadows", "use_pcf", "perspective_light",
                     "check_far", "use_wrap", "fixed_bias"})};
    const shader_program depth_program{make_shader(
        resources, depth_vertex_source, depth_fragment_source, {"model", "light_space"})};
    const shader_program debug_program{make_shader(resources, screen_vertex_source,
                                                   debug_fragment_source,
                                                   {"depth_texture", "perspective_depth"})};
    GLuint shadow_framebuffer{0U};
    GLuint shadow_texture{0U};
    const GLuint wood{
        load_texture(resources, asset_path("textures/advanced_lighting/wood.png"), true)};
    if (program.id == 0U || depth_program.id == 0U || debug_program.id == 0U || wood == 0U ||
        !make_depth_target(resources, shadow_framebuffer, shadow_texture))
        return EXIT_FAILURE;
    constexpr glm::vec3 light_position{-2.0F, 5.0F, -2.0F};

    reset_camera();
    update_title(window);
    // GLFW: 读取单调计时器的秒数，用于计算帧间隔。
    double last_frame_time{glfwGetTime()};
    // OpenGL: 本章默认在片段程序末尾编码，禁止对中间附件自动重复编码。
    glDisable(GL_FRAMEBUFFER_SRGB);
    // OpenGL: 不透明几何阶段启用深度测试，后处理阶段按需关闭。
    glEnable(GL_DEPTH_TEST);
    while (glfwWindowShouldClose(window) == GLFW_FALSE) {
        const double now{glfwGetTime()};
        process_input(window, static_cast<float>(now - last_frame_time));
        last_frame_time = now;
        int width{0};
        int height{0};
        // GLFW: 查询真实附件像素尺寸，区别于逻辑客户区大小。
        glfwGetFramebufferSize(window, &width, &height);
        if (width < 2 || height < 1) {
            // GLFW: 最小化时不分配零尺寸附件。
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
        // OpenGL: 清除整个窗口，包括两个方形视口之外的留白。
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glClearColor(0.015F, 0.02F, 0.03F, 1.0F);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        const comparison& page{pages[page_index]};
        for (int side{0}; side < 2; ++side) {
            const technique current{side == 0 ? page.left : page.right};
            const bool perspective_light{current == technique::perspective_pcf ||
                                         current == technique::perspective_raw ||
                                         current == technique::perspective_linear};
            const glm::mat4 light_projection{
                perspective_light ? glm::perspective(glm::radians(90.0F), 1.0F, 0.5F, 15.0F)
                                  : glm::ortho(-page.extent, page.extent, -page.extent, page.extent,
                                               1.0F, page.far_plane)};
            const glm::mat4 light_space{light_projection *
                                        glm::lookAt(light_position, glm::vec3{0.0F}, camera_up)};
            bind_texture(1, 0U);
            bind_texture(0, shadow_texture);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S,
                            current == technique::repeat ? GL_REPEAT : GL_CLAMP_TO_BORDER);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T,
                            current == technique::repeat ? GL_REPEAT : GL_CLAMP_TO_BORDER);
            glBindFramebuffer(GL_FRAMEBUFFER, shadow_framebuffer);
            // OpenGL: 捕获分辨率独立于窗口大小。
            glViewport(0, 0, 1024, 1024);
            glEnable(GL_DEPTH_TEST);
            // OpenGL: 清除当前绘制目标的所选缓冲，仍受写掩码约束。
            glClear(GL_DEPTH_BUFFER_BIT);
            glUseProgram(depth_program.id);
            set_mat4(depth_program, "light_space", light_space);
            draw_depth_scene(depth_program, cube, quad, current == technique::front_cull);

            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            // OpenGL: 窗口在循环外清除一次，避免后画的一侧擦掉前一侧。
            glViewport(left + side * size, bottom, size, size);
            if (current == technique::depth || current == technique::perspective_raw ||
                current == technique::perspective_linear) {
                glDisable(GL_DEPTH_TEST);
                glUseProgram(debug_program.id);
                set_int(debug_program, "depth_texture", 0);
                set_int(debug_program, "perspective_depth",
                        current == technique::perspective_linear ? 1 : 0);
                bind_texture(0, shadow_texture);
                draw_mesh(quad);
            } else {
                glUseProgram(program.id);
                set_mat4(program, "view", view);
                set_mat4(program, "projection", projection);
                set_mat4(program, "light_space", light_space);
                set_vec3(program, "camera_pos", camera_position);
                set_vec3(program, "light_pos", light_position);
                set_int(program, "shadows", current != technique::unshadowed);
                set_int(program, "use_pcf",
                        current == technique::pcf || current == technique::perspective_pcf);
                set_int(program, "perspective_light", perspective_light);
                set_int(program, "check_far", current != technique::unchecked_far);
                set_int(program, "use_wrap",
                        current == technique::repeat || current == technique::border);
                // OpenGL: 负值选择角度相关偏移；剔除对照的两侧使用相同的小偏移。
                const float bias{
                    current == technique::no_bias                                          ? 0.0F
                    : current == technique::large_bias                                     ? 0.08F
                    : current == technique::small_bias || current == technique::front_cull ? 0.001F
                                                                                           : -1.0F};
                glUniform1f(program.uniforms.at("fixed_bias"), bias);
                set_int(program, "diffuse_texture", 0);
                set_int(program, "shadow_map", 1);
                bind_texture(0, wood);
                bind_texture(1, shadow_texture);
                draw_scene(program, cube, quad);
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
    // GLFW: 请求 sRGB 能力；实际编码能力由第二篇显式查询。
    glfwWindowHint(GLFW_SRGB_CAPABLE, GLFW_TRUE);
    glfwWindowHint(GLFW_STENCIL_BITS, 8);
#if defined(__APPLE__)
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
#endif
    // GLFW: 创建窗口及其 OpenGL 上下文。
    GLFWwindow* window{glfwCreateWindow(window_width, window_height,
                                        "OpenGL Lab - 03_shadow_mapping", nullptr, nullptr)};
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
    // GLFW: 用按键事件捕获短按和退出请求。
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
