/**
 * @file main.cpp
 * @brief 立方体贴图独立示例。
 * @details 同一相机左右对照。空格翻页，R 复位，Esc 退出。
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

// clang-format off
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
// clang-format on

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

/** @brief 标题依次标出左、右视口与窗口操作。 */
constexpr std::array pages{
    "Cubemap 1/4 | View vs Rotation only | Space: next, R: reset, Esc: exit",
    "Cubemap 2/4 | Sky first vs Sky last | Space: next, R: reset, Esc: exit",
    "Cubemap 3/4 | Cube reflection vs Refraction | Space: next, R: reset, Esc: exit",
    "Cubemap 4/4 | Model reflection vs Refraction | Space: next, R: reset, Esc: exit",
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
    // GLFW: 持续移动按帧查询按键状态，翻页和复位由按键回调单独处理。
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
layout (location = 1) in vec3 a_normal;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
out vec3 world_pos;
out vec3 local_pos;
out vec3 world_normal;
void main()
{
    world_pos = vec3(model * vec4(a_pos, 1.0));
    local_pos = a_pos;
    world_normal = mat3(transpose(inverse(model))) * a_normal;
    gl_Position = projection * view * vec4(world_pos, 1.0);
}
)glsl"};
constexpr const char* fragment_shader_source{R"glsl(
#version 330 core
in vec3 world_pos;
in vec3 local_pos;
in vec3 world_normal;
uniform bool imported_model;
out vec4 frag_color;
uniform samplerCube environment_map;
uniform vec3 camera_pos;
uniform mat4 model;
uniform bool refract_mode;
uniform bool plain_box;
void main()
{
    if (plain_box) {
        frag_color = vec4(0.85, 0.45, 0.16, 1.0) * vec4(0.65 + local_pos.y * 0.4, 0.8, 1.0, 1.0);
        return;
    }
    vec3 axis = abs(local_pos);
    vec3 normal = axis.x > axis.y && axis.x > axis.z ? vec3(sign(local_pos.x), 0.0, 0.0) :
                  axis.y > axis.z ? vec3(0.0, sign(local_pos.y), 0.0) : vec3(0.0, 0.0, sign(local_pos.z));
    normal = normalize(mat3(transpose(inverse(model))) * normal);
    if (imported_model) normal = normalize(world_normal);
    vec3 incident = normalize(world_pos - camera_pos);
    vec3 direction = refract_mode ? refract(incident, normal, 1.0 / 1.52) : reflect(incident, normal);
    frag_color = texture(environment_map, direction);
}
)glsl"};
constexpr const char* sky_vertex_source{R"glsl(
#version 330 core
layout (location = 0) in vec3 a_pos;
out vec3 direction;
uniform mat4 view;
uniform mat4 projection;
uniform bool keep_translation;
uniform bool sky_last;
void main()
{
    direction = a_pos;
    mat4 sky_view = keep_translation ? view : mat4(mat3(view));
    vec4 position = projection * sky_view * vec4(a_pos * 32.0, 1.0);
    gl_Position = sky_last ? position.xyww : position;
}
)glsl"};
constexpr const char* sky_fragment_source{R"glsl(
#version 330 core
in vec3 direction;
out vec4 frag_color;
uniform samplerCube environment_map;
void main()
{
    frag_color = texture(environment_map, direction);
}
)glsl"};

#ifndef OPENGL_LAB_ASSET_ROOT
#define OPENGL_LAB_ASSET_ROOT "."
#endif
/** @brief stb_image 返回的 CPU 图像在上传后立即释放。 */
struct stbi_image_deleter {
    void operator()(unsigned char* pixels) const {
        stbi_image_free(pixels);
    }
};
/** @brief 纹理路径由编译期资源根定位，不依赖启动目录。 */
std::filesystem::path asset_path(const char* relative) {
    return std::filesystem::path{OPENGL_LAB_ASSET_ROOT} / relative;
}

/** @brief 一个索引网格；实际 GPU 对象由本文件的资源守卫拥有。 */
struct render_mesh {
    GLuint vao{0U};
    GLsizei count{0};
};
/** @brief 明确记录位置、法线和 UV，避免把立方体位置猜测为模型法线。 */
struct vertex {
    glm::vec3 position{};
    glm::vec3 normal{};
    glm::vec2 tex_coord{};
};
/** @brief aiMatrix4x4 按行命名，显式转换到 GLM 的列索引。 */
glm::mat4 node_matrix(const aiMatrix4x4& source) {
    glm::mat4 result{1.0F};
    for (int row{0}; row < 4; ++row) {
        for (int column{0}; column < 4; ++column) {
            result[column][row] = source[row][column];
        }
    }
    return result;
}
/** @brief 递归累积节点变换，复制顶点后不保留 aiScene 指针。 */
bool upload_node(gpu_resources& resources, const aiScene& scene, const aiNode& node,
                 const glm::mat4& parent, std::vector<render_mesh>& meshes) {
    const glm::mat4 transform{parent * node_matrix(node.mTransformation)};
    const glm::mat3 normal_matrix{glm::transpose(glm::inverse(glm::mat3{transform}))};
    for (unsigned int index{0U}; index < node.mNumMeshes; ++index) {
        const aiMesh& mesh{*scene.mMeshes[node.mMeshes[index]]};
        // Assimp: SortByPType 已按图元拆分网格。点和线不参与三角形绘制，也可能没有法线。
        if ((mesh.mPrimitiveTypes & aiPrimitiveType_TRIANGLE) == 0U) {
            continue;
        }
        if (!mesh.HasNormals()) {
            std::cerr << "Missing normals for triangle mesh: " << mesh.mName.C_Str() << '\n';
            return false;
        }
        std::vector<vertex> vertices{};
        std::vector<unsigned int> indices{};
        vertices.reserve(mesh.mNumVertices);
        for (unsigned int item{0U}; item < mesh.mNumVertices; ++item) {
            const auto& p{mesh.mVertices[item]};
            const auto& n{mesh.mNormals[item]};
            const glm::vec2 uv{mesh.HasTextureCoords(0) ? glm::vec2{mesh.mTextureCoords[0][item].x,
                                                                    mesh.mTextureCoords[0][item].y}
                                                        : glm::vec2{0.0F}};
            vertices.push_back({glm::vec3{transform * glm::vec4{p.x, p.y, p.z, 1.0F}},
                                glm::normalize(normal_matrix * glm::vec3{n.x, n.y, n.z}), uv});
        }
        for (unsigned int face{0U}; face < mesh.mNumFaces; ++face) {
            const aiFace& item{mesh.mFaces[face]};
            indices.insert(indices.end(), item.mIndices, item.mIndices + item.mNumIndices);
        }
        render_mesh uploaded{};
        GLuint vbo{0U};
        GLuint ebo{0U};
        glGenVertexArrays(1, &uploaded.vao);
        glGenBuffers(1, &vbo);
        glGenBuffers(1, &ebo);
        resources.arrays.push_back(uploaded.vao);
        resources.buffers.push_back(vbo);
        resources.buffers.push_back(ebo);
        glBindVertexArray(uploaded.vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices.size() * sizeof(vertex)),
                     vertices.data(), GL_STATIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                     static_cast<GLsizeiptr>(indices.size() * sizeof(unsigned int)), indices.data(),
                     GL_STATIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(vertex),
                              reinterpret_cast<const void*>(offsetof(vertex, position)));
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(vertex),
                              reinterpret_cast<const void*>(offsetof(vertex, normal)));
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(vertex),
                              reinterpret_cast<const void*>(offsetof(vertex, tex_coord)));
        glEnableVertexAttribArray(0);
        glEnableVertexAttribArray(1);
        glEnableVertexAttribArray(2);
        uploaded.count = static_cast<GLsizei>(indices.size());
        meshes.push_back(uploaded);
    }
    for (unsigned int child{0U}; child < node.mNumChildren; ++child) {
        if (!upload_node(resources, scene, *node.mChildren[child], transform, meshes)) {
            return false;
        }
    }
    return true;
}
/** @brief 复用第三章的 Assimp 节点遍历思路；本章几何交给各示例指定的着色程序处理。 */
std::vector<render_mesh> load_model(gpu_resources& resources, const char* relative) {
    Assimp::Importer importer{};
    const auto path{asset_path(relative)};
    // Assimp: 三角化只拆分多边形，再按图元类型分组，避免把点、线的索引拼进三角形。
    constexpr unsigned int flags{aiProcess_Triangulate | aiProcess_SortByPType |
                                 aiProcess_GenSmoothNormals | aiProcess_JoinIdenticalVertices};
    const aiScene* scene{importer.ReadFile(path.string(), flags)};
    if (scene == nullptr || scene->mRootNode == nullptr ||
        (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) != 0U) {
        std::cerr << "Model load failed: " << path << ": " << importer.GetErrorString() << '\n';
        return {};
    }
    std::vector<render_mesh> meshes{};
    if (!upload_node(resources, *scene, *scene->mRootNode, glm::mat4{1.0F}, meshes)) {
        std::cerr << "Failed to prepare triangle meshes: " << path << '\n';
        return {};
    }
    if (meshes.empty()) {
        std::cerr << "No triangle faces in model: " << path << '\n';
    }
    return meshes;
}
/** @brief 每个网格一个索引绘制，VAO 自己记录 EBO。 */
void draw_model(const std::vector<render_mesh>& meshes) {
    for (const render_mesh& mesh : meshes) {
        // OpenGL: 从 VAO 保存的 EBO 读取索引。
        glBindVertexArray(mesh.vao);
        glDrawElements(GL_TRIANGLES, mesh.count, GL_UNSIGNED_INT, nullptr);
    }
}

/** @brief 顺序是 +X/-X/+Y/-Y/+Z/-Z；六面必须同尺寸、正方形。 */
GLuint load_cubemap(gpu_resources& resources) {
    constexpr std::array<const char*, 6> names{"right.jpg",  "left.jpg",  "top.jpg",
                                               "bottom.jpg", "front.jpg", "back.jpg"};
    GLuint cubemap{0U};
    // OpenGL: 创建供六面图像共享的纹理名称。
    glGenTextures(1, &cubemap);
    resources.textures.push_back(cubemap);
    glBindTexture(GL_TEXTURE_CUBE_MAP, cubemap);
    int side{0};
    for (std::size_t face{0U}; face < names.size(); ++face) {
        const auto path{asset_path("textures/skybox") / names[face]};
        int width{0};
        int height{0};
        int channels{0};
        const std::unique_ptr<unsigned char, stbi_image_deleter> pixels{
            stbi_load(path.string().c_str(), &width, &height, &channels, STBI_rgb_alpha)};
        if (!pixels || width != height || (face != 0U && width != side)) {
            std::cerr << "Invalid cubemap face: " << path << '\n';
            return 0U;
        }
        side = width;
        // OpenGL: 分别上传六面 level 0 图像，面目标决定轴向而非绑定六个纹理。
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + static_cast<GLenum>(face), 0, GL_RGBA8, width,
                     height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.get());
    }
    // OpenGL: 立方体纹理采用不需要 mipmap 的线性过滤与边缘延拓。
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    return cubemap;
}

/** @brief 在当前有效上下文内创建资源并运行渲染循环。 */
int run(GLFWwindow* window) {
    gpu_resources resources{};

    const GLuint program{create_program(resources, vertex_shader_source, fragment_shader_source)};
    const GLuint sky_program{create_program(resources, sky_vertex_source, sky_fragment_source)};
    if (program == 0U || sky_program == 0U) {
        return EXIT_FAILURE;
    }
    const GLint model_uniform{uniform_location(program, "model")};
    const GLint view_uniform{uniform_location(program, "view")};
    const GLint projection_uniform{uniform_location(program, "projection")};
    const GLint camera_uniform{uniform_location(program, "camera_pos")};
    const GLint refract_uniform{uniform_location(program, "refract_mode")};
    const GLint environment_uniform{uniform_location(program, "environment_map")};
    const GLint sky_view{uniform_location(sky_program, "view")};
    const GLint sky_projection{uniform_location(sky_program, "projection")};
    const GLint sky_environment{uniform_location(sky_program, "environment_map")};
    const GLint translation_uniform{uniform_location(sky_program, "keep_translation")};
    const GLint last_uniform{uniform_location(sky_program, "sky_last")};
    const GLint plain_uniform{uniform_location(program, "plain_box")};
    if (translation_uniform < 0 || last_uniform < 0 || plain_uniform < 0 || model_uniform < 0 ||
        view_uniform < 0 || projection_uniform < 0 || camera_uniform < 0 || refract_uniform < 0 ||
        environment_uniform < 0 || sky_view < 0 || sky_projection < 0 || sky_environment < 0) {
        return EXIT_FAILURE;
    }
    const GLuint vao{create_vertex_array(resources, cube_vertices.data(), sizeof(cube_vertices))};
    const GLuint cubemap{load_cubemap(resources)};
    const auto imported{load_model(resources, "models/stage/stage.obj")};
    const GLint imported_uniform{uniform_location(program, "imported_model")};
    if (cubemap == 0U || imported.empty() || imported_uniform < 0) {
        return EXIT_FAILURE;
    }
    // OpenGL: 启用当前示例所需的固定功能状态。
    glEnable(GL_DEPTH_TEST);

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
        if (width < 2 || height <= 0) {
            // GLFW: 最小化时等待事件，避免零尺寸分配和忙循环。
            glfwWaitEvents();
            last_frame_time = glfwGetTime();
            continue;
        }
        // OpenGL: 两个等大的正方形视口共享投影，奇数宽度多余的一列留在边缘。
        const int size{std::min(width / 2, height)};
        const int left{(width - 2 * size) / 2};
        const int bottom{(height - size) / 2};
        // OpenGL: 设置之后清除颜色缓冲使用的值。
        glClearColor(0.045F, 0.06F, 0.09F, 1.0F);

        // OpenGL: 清除已绑定绘制帧缓冲；清除受相关写掩码限制。
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        const glm::mat4 view{
            glm::lookAt(camera_position, camera_position + camera_front, camera_up)};
        const glm::mat4 projection{
            glm::perspective(glm::radians(field_of_view), 1.0F, 0.1F, 100.0F)};
        const glm::mat4 model{glm::rotate(glm::mat4{1.0F}, 0.45F, glm::vec3{0.0F, 1.0F, 0.0F})};

        // OpenGL: 选择纹理单元；sampler uniform 中填写相应的零起始索引。
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_CUBE_MAP, cubemap);
        for (int side{0}; side < 2; ++side) {
            glViewport(left + side * size, bottom, size, size);
            const bool sky_last{page_index >= 2U || (page_index == 1U && side == 1)};
            const auto draw_sky = [&]() {
                glBindVertexArray(vao);
                // OpenGL: 最后画的天空盒深度为 1，需要允许与清除值相等。
                glDepthFunc(sky_last ? GL_LEQUAL : GL_LESS);
                // OpenGL: 保留场景深度，先画天空盒时也不遮挡后续几何。
                glDepthMask(GL_FALSE);
                // OpenGL: 选择天空盒程序后再更新它的 uniform。
                glUseProgram(sky_program);
                // OpenGL: GLM 按列存储矩阵，GL_FALSE 表示不转置。
                glUniformMatrix4fv(sky_view, 1, GL_FALSE, glm::value_ptr(view));
                glUniformMatrix4fv(sky_projection, 1, GL_FALSE, glm::value_ptr(projection));
                // OpenGL: sampler 接收纹理单元编号，布尔 uniform 也用整数设置。
                glUniform1i(sky_environment, 0);
                glUniform1i(translation_uniform,
                            page_index == 0U && side == 0 ? GL_TRUE : GL_FALSE);
                glUniform1i(last_uniform, sky_last ? GL_TRUE : GL_FALSE);
                // OpenGL: 立方体的 12 个三角形共用位置数据。
                glDrawArrays(GL_TRIANGLES, 0, 36);
                glDepthMask(GL_TRUE);
                glDepthFunc(GL_LESS);
            };
            if (!sky_last) {
                draw_sky();
            }
            glBindVertexArray(vao);
            glUseProgram(program);

            glUniformMatrix4fv(model_uniform, 1, GL_FALSE, glm::value_ptr(model));
            glUniformMatrix4fv(view_uniform, 1, GL_FALSE, glm::value_ptr(view));
            glUniformMatrix4fv(projection_uniform, 1, GL_FALSE, glm::value_ptr(projection));
            // OpenGL: 上传三分量世界空间向量。
            glUniform3fv(camera_uniform, 1, glm::value_ptr(camera_position));

            glUniform1i(environment_uniform, 0);
            glUniform1i(plain_uniform, page_index < 2U ? GL_TRUE : GL_FALSE);
            glUniform1i(refract_uniform, side == 1 ? GL_TRUE : GL_FALSE);
            const bool use_model{page_index == 3U};
            glUniform1i(imported_uniform, use_model ? GL_TRUE : GL_FALSE);
            if (use_model) {
                draw_model(imported);
            } else {
                glDrawArrays(GL_TRIANGLES, 0, 36);
            }
            if (sky_last) {
                draw_sky();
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
    // GLFW: 通过事件捕获两帧之间短暂的按下，回调过滤自动重复。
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
