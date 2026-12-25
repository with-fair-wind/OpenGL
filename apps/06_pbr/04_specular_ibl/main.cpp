/**
 * @file main.cpp
 * @brief PBR 独立示例：04_specular_ibl。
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
#include <string_view>
#include <vector>

#include <glad/glad.h>

#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

// Assimp: 只读取几何、节点变换和材质名，五贴图仍由应用关联。
#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>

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
    // GLFW: 按键持续时间控制移动，翻页和复位使用独立回调。
    const float speed{3.0F * std::min(delta_time, 0.1F)};
    const glm::vec3 right{glm::normalize(glm::cross(camera_front, camera_up))};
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
    // OpenGL: 在当前上下文中配置或使用此阶段的资源与状态；失败由初始化检查或帧末错误检查报告。
    glTexImage2D(GL_TEXTURE_2D, 0, srgb ? GL_SRGB8_ALPHA8 : GL_RGBA8, width, height, 0, GL_RGBA,
                 GL_UNSIGNED_BYTE, pixels.get());
    // OpenGL: 五贴图在远处覆盖许多纹素，构建普通缩小层，避免小球和模型上出现闪点。
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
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

/** @brief 数组下标同时决定贴图加载顺序、材质球排列和雕塑网格的材质索引。 */
constexpr std::array<std::string_view, 5> material_names{"rusted_iron", "gold", "grass", "plastic",
                                                         "wall"};

/** @brief 五张独立纹理分别编码颜色、法线、金属度、粗糙度与 AO。 */
struct material_maps {
    std::array<GLuint, 5> textures{};
};

/** @brief 仅反照率使用硬件 sRGB 解码；其余四张均为线性数据。 */
material_maps load_material(gpu_resources& resources, std::string_view name) {
    constexpr std::array<const char*, 5> files{"albedo.png", "normal.png", "metallic.png",
                                               "roughness.png", "ao.png"};
    material_maps result{};
    for (std::size_t index{0U}; index < files.size(); ++index) {
        const auto path{asset_path("textures/pbr") / name / files[index]};
        result.textures[index] = load_texture(resources, path, index == 0U);
    }
    return result;
}

/** @brief 每个 sampler 使用独立纹理单元，避免与 IBL 立方体采样器类型冲突。 */
void bind_material(const material_maps& material) {
    for (std::size_t index{0U}; index < material.textures.size(); ++index) {
        bind_texture(static_cast<int>(index), material.textures[index]);
    }
}

/** @brief 点光源强度、方向和材质参数在绘制第一个物体前初始化。 */
void setup_surface(const shader_program& program, const glm::mat4& view,
                   const glm::mat4& projection) {
    set_mat4(program, "view", view);
    set_mat4(program, "projection", projection);
    set_vec3(program, "camera_pos", camera_position);
    set_vec3(program, "albedo", {0.5F, 0.0F, 0.0F});
    set_float(program, "metallic", 0.0F);
    set_float(program, "roughness", 0.5F);
    set_float(program, "ao", 1.0F);
    set_int(program, "textured", 0);
    constexpr std::array<const char*, 5> samplers{"albedo_map", "normal_map", "metallic_map",
                                                  "roughness_map", "ao_map"};
    for (std::size_t index{0U}; index < samplers.size(); ++index)
        set_int(program, samplers[index], static_cast<int>(index));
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
uniform int textured;
uniform int use_roughness_fresnel;
uniform int ambient_mode;
uniform int direct_enabled;
uniform sampler2D albedo_map;
uniform sampler2D normal_map;
uniform sampler2D metallic_map;
uniform sampler2D roughness_map;
uniform sampler2D ao_map;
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
vec3 material_normal() {
    vec3 n = normalize(vertex_in.normal);
    if (textured == 0) return n;
    vec3 q1 = dFdx(vertex_in.position);
    vec3 q2 = dFdy(vertex_in.position);
    vec2 st1 = dFdx(vertex_in.tex_coord);
    vec2 st2 = dFdy(vertex_in.tex_coord);
    // GLSL: 在依赖片段数据的退化判断之前完成需要隐式导数的采样。
    vec3 sampled = texture(normal_map, vertex_in.tex_coord).xyz * 2.0 - 1.0;
    float determinant = st1.x * st2.y - st1.y * st2.x;
    // GLSL: 放大时两个 UV 导数一起变小，用较长导数的长度平方衡量相对退化程度。
    float uv_scale_squared = max(dot(st1, st1), dot(st2, st2));
    if (abs(determinant) <= 1e-7 * uv_scale_squared) return n;
    vec3 tangent = (q1 * st2.y - q2 * st1.y) / determinant;
    vec3 bitangent = (-q1 * st2.x + q2 * st1.x) / determinant;
    tangent -= n * dot(n, tangent);
    if (dot(tangent, tangent) < 0.0000001) return n;
    tangent = normalize(tangent);
    float sign_uv = dot(cross(n, tangent), bitangent) < 0.0 ? -1.0 : 1.0;
    bitangent = sign_uv * cross(n, tangent);
    return normalize(mat3(tangent, bitangent, n) * sampled);
}
uniform samplerCube irradiance_map;
uniform samplerCube prefilter_map;
uniform sampler2D brdf_lut;
uniform int specular_enabled;

void main() {
    vec3 base_color = textured != 0 ? texture(albedo_map, vertex_in.tex_coord).rgb : albedo;
    float metal = textured != 0 ? texture(metallic_map, vertex_in.tex_coord).r : metallic;
    float r = clamp(textured != 0 ? texture(roughness_map, vertex_in.tex_coord).r : roughness, 0.05, 1.0);
    float occlusion = textured != 0 ? texture(ao_map, vertex_in.tex_coord).r : ao;
    vec3 n = material_normal();
    vec3 v = normalize(camera_pos - vertex_in.position);
    vec3 f0 = mix(vec3(0.04), base_color, metal);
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
        vec3 kd = (1.0 - f) * (1.0 - metal);
        outgoing += (kd * base_color / pi + specular) * incident * nl;
    }
    vec3 f_ambient = fresnel_schlick_roughness(max(dot(n, v), 0.0), f0, r);
    vec3 kd_ambient = (1.0 - f_ambient) * (1.0 - metal);
    vec3 diffuse = texture(irradiance_map, n).rgb * base_color;
    vec3 ambient = ambient_mode != 0 ? kd_ambient * diffuse * occlusion : vec3(0.0);
    vec3 reflected = reflect(-v, n);
    vec3 prefiltered = textureLod(prefilter_map, reflected, r * 4.0).rgb;
    vec2 coefficients = texture(brdf_lut, vec2(max(dot(n, v), 0.0), r)).rg;
    // GLSL: 查找表按 F0*A+B 推导。第 9 页左侧另试用粗糙度修正的 F 代替 F0。
    vec3 scale = use_roughness_fresnel != 0 ? f_ambient : f0;
    vec3 indirect_specular = prefiltered * (scale * coefficients.x + coefficients.y);
    if (specular_enabled != 0) ambient += indirect_specular * occlusion;

    vec3 color = ambient + outgoing;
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
uniform int show_response;
void main() {
    vec2 ab = texture(image, tex_coord).rg;
    // GLSL: 左侧显示 A/B 两通道，右侧显示 F0=0.04 时的白环境响应，均直接输出数值。
    vec3 result = show_response != 0 ? vec3(0.04 * ab.x + ab.y) : vec3(ab, 0.0);
    frag_color = vec4(result, 1.0);
}
)glsl"};

constexpr const char* difference_fragment_source{R"glsl(
#version 330 core
in vec3 local_pos;
out vec4 frag_color;
uniform samplerCube base_only;
uniform samplerCube filtered;
void main() {
    vec3 direction = normalize(local_pos);
    vec3 a = textureLod(base_only, direction, 2.0).rgb;
    vec3 b = textureLod(filtered, direction, 2.0).rgb;
    // GLSL: 放大线性差值方便定位变化，不把它当作真实环境亮度。
    frag_color = vec4(clamp(abs(a - b) * 64.0, 0.0, 1.0), 1.0);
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
    glGenTextures(1, &texture);
    resources.textures.push_back(texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    // OpenGL: 浮点内部格式保留超过 1 的辐亮度，不使用 sRGB 解码。
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB16F, width, height, 0, GL_RGB, GL_FLOAT, pixels.get());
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

/** @brief 预计算 FBO 和深度附件在六个面/五个 mip 间重用，尺寸每次显式更新。 */
struct capture_target {
    GLuint framebuffer{0U};
    GLuint depth{0U};
};

/** @brief 不拥有资源；实际对象在 gpu_resources 析构时集中释放。 */
capture_target make_capture(gpu_resources& resources) {
    capture_target result{};
    // OpenGL: FBO 持有附件引用；RBO 提供深度存储。
    glGenFramebuffers(1, &result.framebuffer);
    // OpenGL: 在当前上下文中配置或使用此阶段的资源与状态；失败由初始化检查或帧末错误检查报告。
    glGenRenderbuffers(1, &result.depth);
    resources.framebuffers.push_back(result.framebuffer);
    resources.renderbuffers.push_back(result.depth);
    // OpenGL: 在当前上下文中配置或使用此阶段的资源与状态；失败由初始化检查或帧末错误检查报告。
    glBindFramebuffer(GL_FRAMEBUFFER, result.framebuffer);
    // OpenGL: 选择随后需要重新分配存储的深度附件。
    glBindRenderbuffer(GL_RENDERBUFFER, result.depth);
    // OpenGL: 在当前上下文中配置或使用此阶段的资源与状态；失败由初始化检查或帧末错误检查报告。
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
    // OpenGL: 在当前上下文中配置或使用此阶段的资源与状态；失败由初始化检查或帧末错误检查报告。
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
        // OpenGL: 在当前上下文中配置或使用此阶段的资源与状态；失败由初始化检查或帧末错误检查报告。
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
    GLuint prefilter{0U};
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
constexpr const char* prefilter_fragment_source{R"glsl(
#version 330 core
in vec3 local_pos;
out vec4 frag_color;
uniform samplerCube environment_map;
uniform float roughness;
uniform int filtered_sampling;
const float pi = 3.141592653589793;
float distribution_ggx(vec3 n, vec3 h, float r) {
    float alpha = r * r;
    float alpha2 = alpha * alpha;
    // GLSL: r=0 在主函数单独处理。保留法向入射处的窄峰，避免两个接近 1 的量相减。
    float nh = clamp(dot(n, h), 0.0, 1.0);
    float nh2 = nh * nh;
    float denominator = (1.0 - nh2) + nh2 * alpha2;
    return alpha2 / (pi * denominator * denominator);
}
float radical_inverse_vdc(uint bits) {
    bits = (bits << 16u) | (bits >> 16u);
    bits = ((bits & 0x55555555u) << 1u) | ((bits & 0xAAAAAAAAu) >> 1u);
    bits = ((bits & 0x33333333u) << 2u) | ((bits & 0xCCCCCCCCu) >> 2u);
    bits = ((bits & 0x0F0F0F0Fu) << 4u) | ((bits & 0xF0F0F0F0u) >> 4u);
    bits = ((bits & 0x00FF00FFu) << 8u) | ((bits & 0xFF00FF00u) >> 8u);
    return float(bits) * 2.3283064365386963e-10;
}
vec2 hammersley(uint index, uint count) {
    return vec2(float(index) / float(count), radical_inverse_vdc(index));
}
// GLSL: 旧着色语言的算术替代；float 输入只在其可精确表示的整数范围内可靠。
float radical_inverse_arithmetic(float index) {
    float result = 0.0;
    float factor = 0.5;
    for (int bit = 0; bit < 32; ++bit) {
        result += mod(index, 2.0) * factor;
        index = floor(index / 2.0);
        factor *= 0.5;
    }
    return result;
}
// GLSL: 生成 GGX 半程法线 h；之后反射 v 得到入射采样方向 l。
vec3 importance_sample_ggx(vec2 xi, vec3 n, float r) {
    float alpha = r * r;
    float phi = 2.0 * pi * xi.x;
    float cos_theta = sqrt((1.0 - xi.y) / max(1.0 + (alpha * alpha - 1.0) * xi.y, 0.000001));
    float sin_theta = sqrt(max(1.0 - cos_theta * cos_theta, 0.0));
    vec3 h = vec3(cos(phi) * sin_theta, sin(phi) * sin_theta, cos_theta);
    vec3 up = abs(n.z) < 0.999 ? vec3(0.0, 0.0, 1.0) : vec3(1.0, 0.0, 0.0);
    vec3 tangent = normalize(cross(up, n));
    return normalize(tangent * h.x + cross(n, tangent) * h.y + n * h.z);
}

void main() {
    vec3 n = normalize(local_pos);
    vec3 v = n;
    if (roughness <= 0.0) {
        frag_color = vec4(textureLod(environment_map, n, 0.0).rgb, 1.0);
        return;
    }
    const uint sample_count = 1024u;
    float total_weight = 0.0;
    vec3 sum = vec3(0.0);
    float resolution = float(textureSize(environment_map, 0).x);
    float texel_solid_angle = 4.0 * pi / (6.0 * resolution * resolution);
    for (uint index = 0u; index < sample_count; ++index) {
        vec3 h = importance_sample_ggx(hammersley(index, sample_count), n, roughness);
        vec3 l = normalize(2.0 * dot(v, h) * h - v);
        float nl = max(dot(n, l), 0.0);
        if (nl > 0.0) {
            float nh = max(dot(n, h), 0.0);
            float hv = max(dot(h, v), 0.000001);
            float pdf = max(distribution_ggx(n, h, roughness) * nh / (4.0 * hv), 0.000001);
            float sample_solid_angle = 1.0 / (float(sample_count) * pdf);
            float lod = filtered_sampling != 0 ? max(0.5 * log2(sample_solid_angle / texel_solid_angle), 0.0) : 0.0;
            sum += textureLod(environment_map, l, lod).rgb * nl;
            total_weight += nl;
        }
    }
    frag_color = vec4(sum / max(total_weight, 0.000001), 1.0);
}
)glsl"};

constexpr const char* lut_fragment_source{R"glsl(
#version 330 core
in vec2 tex_coord;
out vec2 frag_brdf;
const float pi = 3.141592653589793;
float radical_inverse_vdc(uint bits) {
    bits = (bits << 16u) | (bits >> 16u);
    bits = ((bits & 0x55555555u) << 1u) | ((bits & 0xAAAAAAAAu) >> 1u);
    bits = ((bits & 0x33333333u) << 2u) | ((bits & 0xCCCCCCCCu) >> 2u);
    bits = ((bits & 0x0F0F0F0Fu) << 4u) | ((bits & 0xF0F0F0F0u) >> 4u);
    bits = ((bits & 0x00FF00FFu) << 8u) | ((bits & 0xFF00FF00u) >> 8u);
    return float(bits) * 2.3283064365386963e-10;
}
vec2 hammersley(uint index, uint count) {
    return vec2(float(index) / float(count), radical_inverse_vdc(index));
}
// GLSL: 旧着色语言的算术替代；float 输入只在其可精确表示的整数范围内可靠。
float radical_inverse_arithmetic(float index) {
    float result = 0.0;
    float factor = 0.5;
    for (int bit = 0; bit < 32; ++bit) {
        result += mod(index, 2.0) * factor;
        index = floor(index / 2.0);
        factor *= 0.5;
    }
    return result;
}
// GLSL: 生成 GGX 半程法线 h；之后反射 v 得到入射采样方向 l。
vec3 importance_sample_ggx(vec2 xi, vec3 n, float r) {
    float alpha = r * r;
    float phi = 2.0 * pi * xi.x;
    float cos_theta = sqrt((1.0 - xi.y) / max(1.0 + (alpha * alpha - 1.0) * xi.y, 0.000001));
    float sin_theta = sqrt(max(1.0 - cos_theta * cos_theta, 0.0));
    vec3 h = vec3(cos(phi) * sin_theta, sin(phi) * sin_theta, cos_theta);
    vec3 up = abs(n.z) < 0.999 ? vec3(0.0, 0.0, 1.0) : vec3(1.0, 0.0, 0.0);
    vec3 tangent = normalize(cross(up, n));
    return normalize(tangent * h.x + cross(n, tangent) * h.y + n * h.z);
}

float geometry_ibl(float nx, float r) {
    float k = r * r / 2.0;
    return nx / max(nx * (1.0 - k) + k, 0.000001);
}
vec2 integrate_brdf(float nv, float r) {
    vec3 v = vec3(sqrt(max(1.0 - nv * nv, 0.0)), 0.0, nv);
    vec3 n = vec3(0.0, 0.0, 1.0);
    vec2 coefficients = vec2(0.0);
    const uint sample_count = 1024u;
    for (uint index = 0u; index < sample_count; ++index) {
        vec3 h = importance_sample_ggx(hammersley(index, sample_count), n, r);
        vec3 l = normalize(2.0 * dot(v, h) * h - v);
        float nl = max(l.z, 0.0);
        float nh = max(h.z, 0.0);
        float vh = clamp(dot(v, h), 0.0, 1.0);
        if (nl > 0.0) {
            float g = geometry_ibl(nv, r) * geometry_ibl(nl, r);
            float g_visible = g * vh / max(nh * nv, 0.000001);
            float fc = pow(1.0 - vh, 5.0);
            coefficients += vec2((1.0 - fc) * g_visible, fc * g_visible);
        }
    }
    return coefficients / float(sample_count);
}
void main() { frag_brdf = integrate_brdf(tex_coord.x, tex_coord.y); }
)glsl"};

/** @brief 使用 N=V=R 的近似，以不同粗糙度实际渲染五个 mip。 */
GLuint bake_specular(gpu_resources& resources, const capture_target& target, const mesh& cube,
                     const shader_program& prefilter, GLuint environment, bool filtered) {
    const GLuint texture{make_float_cube(resources, 128, 5)};
    glUseProgram(prefilter.id);
    set_int(prefilter, "environment_map", 0);
    set_int(prefilter, "filtered_sampling", filtered ? 1 : 0);
    bind_texture(0, environment, GL_TEXTURE_CUBE_MAP);
    for (int mip{0}; mip < 5; ++mip) {
        set_float(prefilter, "roughness", static_cast<float>(mip) / 4.0F);
        if (!capture_cube(target, prefilter, cube, texture, 128 >> mip, mip))
            return 0U;
    }
    return texture;
}

/** @brief LUT 在像素中心计算 (N·V,r)，两个半精度通道分别存放 A/B。 */
GLuint bake_lut(gpu_resources& resources, const capture_target& target, const shader_program& lut,
                const mesh& quad) {
    GLuint texture{0U};
    glGenTextures(1, &texture);
    resources.textures.push_back(texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RG16F, 512, 512, 0, GL_RG, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindFramebuffer(GL_FRAMEBUFFER, target.framebuffer);
    glBindRenderbuffer(GL_RENDERBUFFER, target.depth);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, 512, 512);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, 0);
    if (!check_capture())
        return 0U;
    glViewport(0, 0, 512, 512);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glUseProgram(lut.id);
    draw_mesh(quad);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return texture;
}

/** @brief 一个导入子网格与一个明确材质索引关联；几何已烘焙节点变换。 */
struct material_mesh {
    mesh geometry{};
    std::size_t material{0U};
};

/** @brief 保留节点层级变换与 UV，MTL 材质名选择本仓库的五贴图材质集。 */
bool upload_model_node(gpu_resources& resources, const aiScene& scene, const aiNode& node,
                       const glm::mat4& parent, std::vector<material_mesh>& output) {
    const aiMatrix4x4& m{node.mTransformation};
    const glm::mat4 local{m.a1, m.b1, m.c1, m.d1, m.a2, m.b2, m.c2, m.d2,
                          m.a3, m.b3, m.c3, m.d3, m.a4, m.b4, m.c4, m.d4};
    const glm::mat4 transform{parent * local};
    const glm::mat3 normal_transform{glm::transpose(glm::inverse(glm::mat3{transform}))};
    for (unsigned int i{0U}; i < node.mNumMeshes; ++i) {
        const aiMesh& source{*scene.mMeshes[node.mMeshes[i]]};
        if ((source.mPrimitiveTypes & aiPrimitiveType_TRIANGLE) == 0U) {
            continue;
        }
        if (!source.HasNormals() || !source.HasTextureCoords(0)) {
            std::cerr << "PBR mesh requires normals and UVs: " << source.mName.C_Str() << '\n';
            return false;
        }
        aiString name{};
        if (scene.mMaterials[source.mMaterialIndex]->Get(AI_MATKEY_NAME, name) != AI_SUCCESS) {
            std::cerr << "Missing PBR material name for mesh: " << source.mName.C_Str() << '\n';
            return false;
        }
        const auto found{std::ranges::find(material_names, std::string_view{name.C_Str()})};
        if (found == material_names.end()) {
            std::cerr << "Unknown PBR material: " << name.C_Str() << " for mesh "
                      << source.mName.C_Str() << '\n';
            return false;
        }
        std::vector<vertex> vertices{};
        for (unsigned int f{0U}; f < source.mNumFaces; ++f) {
            const aiFace& face{source.mFaces[f]};
            if (face.mNumIndices != 3U) {
                std::cerr << "Expected triangle: " << source.mName.C_Str() << ", face " << f
                          << '\n';
                return false;
            }
            for (unsigned int c{0U}; c < 3U; ++c) {
                const unsigned int index{face.mIndices[c]};
                const auto& p{source.mVertices[index]};
                const auto& n{source.mNormals[index]};
                const auto& uv{source.mTextureCoords[0][index]};
                vertices.push_back({glm::vec3{transform * glm::vec4{p.x, p.y, p.z, 1.0F}},
                                    glm::normalize(normal_transform * glm::vec3{n.x, n.y, n.z}),
                                    {uv.x, uv.y},
                                    {},
                                    {}});
            }
        }
        output.push_back({upload_mesh(resources, vertices),
                          static_cast<std::size_t>(found - material_names.begin())});
    }
    for (unsigned int child{0U}; child < node.mNumChildren; ++child)
        if (!upload_model_node(resources, scene, *node.mChildren[child], transform, output))
            return false;
    return true;
}

/** @brief Assimp 只处理模型结构；材质语义由本例显式的名称映射定义，不伪称 OBJ 自带完整 PBR 标准。
 */
std::vector<material_mesh> load_pbr_model(gpu_resources& resources) {
    Assimp::Importer importer{};
    const auto path{asset_path("models/pbr_sculpture/sculpture.obj")};
    // Assimp: 三角化会保留点和线，按图元分组才能在检查材质和 UV 前跳过辅助几何。
    constexpr unsigned int flags{aiProcess_Triangulate | aiProcess_SortByPType |
                                 aiProcess_GenSmoothNormals};
    const aiScene* scene{importer.ReadFile(path.string(), flags)};
    if (scene == nullptr || scene->mRootNode == nullptr ||
        (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) != 0U) {
        std::cerr << "PBR model load failed: " << path << ": " << importer.GetErrorString() << '\n';
        return {};
    }
    std::vector<material_mesh> result{};
    if (!upload_model_node(resources, *scene, *scene->mRootNode, glm::mat4{1.0F}, result)) {
        std::cerr << "Failed to prepare PBR model: " << path << '\n';
        return {};
    }
    if (result.empty()) {
        std::cerr << "No triangle faces in model: " << path << '\n';
        return {};
    }
    std::cout << "PBR meshes: " << result.size() << '\n';
    return result;
}
enum class comparison {
    fine_mips,
    coarse_mips,
    seams,
    difference,
    source_filter,
    lut,
    add_specular,
    specular_only,
    fresnel,
    environments,
    materials,
    sculpture
};

struct page {
    const char* title;
    comparison subject;
};

/** @brief 逐页隔离预过滤、BRDF 系数、光照分量与环境输入。 */
constexpr std::array<page, 12> pages{{
    {"1/12  Prefilter: mip 0 | LOD 1.2", comparison::fine_mips},
    {"2/12  Prefilter: mip 2 | mip 4", comparison::coarse_mips},
    {"3/12  Seamless: off | on (mip 4)", comparison::seams},
    {"4/12  Mip 2: source LOD 0 | abs difference x64", comparison::difference},
    {"5/12  Source: LOD 0 | PDF-based LOD", comparison::source_filter},
    {"6/12  LUT: RG = A,B | 0.04 A + B", comparison::lut},
    {"7/12  Direct + diffuse IBL | Add specular IBL", comparison::add_specular},
    {"8/12  Specular IBL only | Full lighting", comparison::specular_only},
    {"9/12  LUT: F A + B | F0 A + B", comparison::fresnel},
    {"10/12  Grid: loft | studio", comparison::environments},
    {"11/12  Materials: loft | studio", comparison::materials},
    {"12/12  Sculpture: loft | studio", comparison::sculpture},
}};
std::size_t page_index{0U};

/** @brief 保持同类场景的取景一致，切换到模型或天空盒时重新构图。 */
void reset_camera() {
    const comparison subject{pages[page_index].subject};
    const float distance{subject == comparison::materials   ? 17.0F
                         : subject == comparison::sculpture ? 11.0F
                                                            : 27.0F};
    point_camera({0.0F, 0.0F, distance}, {0.0F, 0.0F, 0.0F});
    if (subject == comparison::fine_mips || subject == comparison::coarse_mips ||
        subject == comparison::seams || subject == comparison::difference)
        point_camera({0.0F, 0.0F, 0.0F}, {-1.0F, 0.0F, -1.0F});
    field_of_view = 45.0F;
    first_mouse = true;
}

/** @brief 标题由左到右列出两个视口的设置。 */
void update_title(GLFWwindow* window) {
    const std::string title{std::string{"Specular IBL  "} + pages[page_index].title +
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
        reset_camera();
        update_title(window);
    } else if (key == GLFW_KEY_R) {
        reset_camera();
    } else if (key == GLFW_KEY_ESCAPE) {
        // GLFW: 先让渲染循环退出，再按顺序释放资源与上下文。
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    }
}

/** @brief 绘制预计算结果；返回 false 时由调用者绘制材质场景。 */
bool draw_preview(comparison subject, bool left, const shader_program& sky,
                  const shader_program& difference, const shader_program& screen, const mesh& cube,
                  const mesh& quad, const glm::mat4& view, const glm::mat4& projection,
                  GLuint prefiltered, GLuint base_only, GLuint brdf) {
    switch (subject) {
        case comparison::fine_mips:
            draw_sky(sky, cube, view, projection, prefiltered, left ? 0.0F : 1.2F);
            break;
        case comparison::coarse_mips:
            draw_sky(sky, cube, view, projection, prefiltered, left ? 2.0F : 4.0F);
            break;
        case comparison::seams:
            // OpenGL: 无缝过滤是上下文状态，只在左侧采样期间关闭。
            if (left)
                glDisable(GL_TEXTURE_CUBE_MAP_SEAMLESS);
            draw_sky(sky, cube, view, projection, prefiltered, 4.0F);
            if (left)
                glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);
            break;
        case comparison::difference:
            if (left) {
                draw_sky(sky, cube, view, projection, base_only, 2.0F);
            } else {
                glUseProgram(difference.id);
                set_mat4(difference, "view", glm::mat4{glm::mat3{view}});
                set_mat4(difference, "projection", projection);
                set_int(difference, "base_only", 0);
                set_int(difference, "filtered", 1);
                bind_texture(0, base_only, GL_TEXTURE_CUBE_MAP);
                bind_texture(1, prefiltered, GL_TEXTURE_CUBE_MAP);
                draw_mesh(cube);
            }
            break;
        case comparison::lut:
            glUseProgram(screen.id);
            set_int(screen, "image", 0);
            set_int(screen, "show_response", !left);
            bind_texture(0, brdf);
            draw_mesh(quad);
            break;
        default:
            return false;
    }
    return true;
}

/** @brief 两侧共用几何与材质，只按页切换光照、查找表权重或环境。 */
void draw_scene(comparison subject, bool left, const shader_program& program,
                const shader_program& sky, const mesh& cube, const mesh& sphere,
                std::span<const material_maps> materials, std::span<const material_mesh> model,
                const glm::mat4& view, const glm::mat4& projection,
                const std::array<environment_maps, 2>& environments, GLuint base_only,
                GLuint brdf) {
    const bool dual{subject == comparison::environments || subject == comparison::materials ||
                    subject == comparison::sculpture};
    const auto& env{environments[dual && !left ? 1U : 0U]};
    const bool base_level{subject == comparison::source_filter && left};
    const bool only_specular{subject == comparison::specular_only && left};
    glUseProgram(program.id);
    setup_surface(program, view, projection);
    set_int(program, "irradiance_map", 5);
    set_int(program, "prefilter_map", 6);
    set_int(program, "brdf_lut", 8);
    bind_texture(5, env.irradiance, GL_TEXTURE_CUBE_MAP);
    bind_texture(6, base_level ? base_only : env.prefilter, GL_TEXTURE_CUBE_MAP);
    bind_texture(8, brdf);
    set_int(program, "specular_enabled", !(subject == comparison::add_specular && left));
    set_int(program, "ambient_mode", !only_specular);
    set_int(program, "direct_enabled", !only_specular);
    set_int(program, "use_roughness_fresnel", subject == comparison::fresnel && left);
    if (subject == comparison::materials) {
        set_int(program, "textured", 1);
        for (std::size_t i{0U}; i < materials.size(); ++i) {
            bind_material(materials[i]);
            draw_object(program, sphere,
                        model_matrix({(static_cast<float>(i) - 2.0F) * 2.6F, 0.0F, 0.0F},
                                     {1.0F, 1.0F, 1.0F}));
        }
    } else if (subject == comparison::sculpture) {
        set_int(program, "textured", 1);
        for (const auto& part : model) {
            bind_material(materials[part.material]);
            draw_object(program, part.geometry,
                        model_matrix({0.0F, 0.0F, 0.0F}, {1.0F, 1.0F, 1.0F}, 0.4F));
        }
    } else {
        draw_grid(program, sphere);
    }
    draw_sky(sky, cube, view, projection, env.environment, 0.0F);
}

/** @brief 五级预过滤与 BRDF 积分贴图在首帧之前生成，翻页不重复积分。 */
int run(GLFWwindow* window) {
    gpu_resources resources{};
    const mesh sphere{make_sphere(resources)};
    const mesh cube{make_cube(resources)};
    const mesh quad{make_quad(resources)};
    const shader_program program{make_shader(resources, scene_vertex_source, fragment_shader_source,
                                             {"model",           "view",
                                              "projection",      "camera_pos",
                                              "albedo",          "metallic",
                                              "roughness",       "ao",
                                              "textured",        "use_roughness_fresnel",
                                              "ambient_mode",    "direct_enabled",
                                              "albedo_map",      "normal_map",
                                              "metallic_map",    "roughness_map",
                                              "ao_map",          "light_positions[0]",
                                              "light_colors[0]", "light_positions[1]",
                                              "light_colors[1]", "light_positions[2]",
                                              "light_colors[2]", "light_positions[3]",
                                              "light_colors[3]", "irradiance_map",
                                              "prefilter_map",   "brdf_lut",
                                              "specular_enabled"})};
    const shader_program convert{make_shader(resources, capture_vertex_source,
                                             convert_fragment_source,
                                             {"projection", "view", "panorama"})};
    const shader_program convolution{make_shader(resources, capture_vertex_source,
                                                 irradiance_fragment_source,
                                                 {"projection", "view", "environment_map"})};
    const shader_program sky{make_shader(resources, sky_vertex_source, sky_fragment_source,
                                         {"projection", "view", "environment_map", "lod"})};
    const shader_program screen{make_shader(resources, screen_vertex_source, screen_fragment_source,
                                            {"image", "show_response"})};
    const shader_program difference{make_shader(resources, capture_vertex_source,
                                                difference_fragment_source,
                                                {"projection", "view", "base_only", "filtered"})};
    const shader_program prefilter{
        make_shader(resources, capture_vertex_source, prefilter_fragment_source,
                    {"projection", "view", "environment_map", "roughness", "filtered_sampling"})};
    const shader_program lut{make_shader(resources, screen_vertex_source, lut_fragment_source, {})};
    for (const GLuint id : {program.id, convert.id, convolution.id, sky.id, screen.id, prefilter.id,
                            lut.id, difference.id})
        if (id == 0U)
            return EXIT_FAILURE;
    std::array<material_maps, material_names.size()> materials{};
    for (std::size_t i{0U}; i < materials.size(); ++i) {
        materials[i] = load_material(resources, material_names[i]);
        if (std::ranges::any_of(materials[i].textures, [](GLuint id) { return id == 0U; }))
            return EXIT_FAILURE;
    }
    const auto model{load_pbr_model(resources)};
    if (model.empty())
        return EXIT_FAILURE;
    // OpenGL: 显示变换由着色器完成，预计算必须保留线性辐亮度。
    glDisable(GL_FRAMEBUFFER_SRGB);
    // OpenGL: 捕获和窗口渲染都保留深度测试。
    glEnable(GL_DEPTH_TEST);
    // OpenGL: 预过滤时允许跨面取样，接缝页再单独比较关闭的结果。
    glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);
    const capture_target target{make_capture(resources)};
    std::array<environment_maps, 2> environments{};
    constexpr std::array<const char*, 2> hdr_paths{"textures/pbr/newport_loft.hdr",
                                                   "textures/pbr/studio.hdr"};
    for (std::size_t i{0U}; i < environments.size(); ++i) {
        environments[i] = bake_diffuse(resources, target, cube, convert, convolution, hdr_paths[i]);
        if (environments[i].environment == 0U)
            return EXIT_FAILURE;
        environments[i].prefilter =
            bake_specular(resources, target, cube, prefilter, environments[i].environment, true);
        if (environments[i].prefilter == 0U)
            return EXIT_FAILURE;
    }
    const GLuint brdf{bake_lut(resources, target, lut, quad)};
    if (brdf == 0U)
        return EXIT_FAILURE;
    // 只改源图的采样层，输出尺寸、样本序列和粗糙度均保持一致。
    const GLuint base_only{
        bake_specular(resources, target, cube, prefilter, environments[0].environment, false)};
    if (base_only == 0U)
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
        // GLM/OpenGL: 先单独构造观察旋转，避免位置加减的舍入误差改变天空盒的采样方向。
        const glm::mat4 rotation{glm::lookAt(glm::vec3{0.0F}, camera_front, camera_up)};
        const glm::mat4 view{glm::translate(rotation, -camera_position)};
        const glm::mat4 projection{
            glm::perspective(glm::radians(field_of_view), 1.0F, 0.1F, 100.0F)};
        // OpenGL: 暗色背景同时覆盖视口之外的留白。
        glClearColor(0.015F, 0.02F, 0.03F, 1.0F);
        // OpenGL: glViewport 不限制清屏范围，每帧只在第一侧绘制前清除。
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        const comparison subject{pages[page_index].subject};
        for (int side{0}; side < 2; ++side) {
            glViewport(left + side * size, bottom, size, size);
            const bool left_side{side == 0};
            if (!draw_preview(subject, left_side, sky, difference, screen, cube, quad, rotation,
                              projection, environments[0].prefilter, base_only, brdf))
                draw_scene(subject, left_side, program, sky, cube, sphere, materials, model, view,
                           projection, environments, base_only, brdf);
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
    GLFWwindow* window{glfwCreateWindow(window_width, window_height, "OpenGL Lab - 04_specular_ibl",
                                        nullptr, nullptr)};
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
