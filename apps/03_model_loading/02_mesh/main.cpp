/**
 * @file main.cpp
 * @brief Mesh 封装：把顶点、索引和材质纹理打包成可复用的绘制单元。
 *
 * @details
 * 前两章每个示例都手写 VAO/VBO/EBO 和 attribute 指针，代码随示例复杂度反复膨胀。
 * Mesh 把"一份几何 + 一组材质贴图"的 GPU 状态封装成一个结构体：
 * 构造时一次性上传顶点/索引并记录 attribute 布局，绘制时只需要绑定 VAO、
 * 绑定纹理、按索引数发出一次 glDrawElements。
 * 交错排列三张漫反射和两张镜面贴图，比较纹理单元与类型内编号。
 */

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <filesystem>
#include <initializer_list>
#include <iostream>
#include <memory>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include <glad/glad.h>

#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

namespace {

#ifdef GLAD_DEBUG
/** @brief 保留调试回调从错误队列读出的首个错误。 */
GLenum api_error{GL_NO_ERROR};

/** @brief 记录失败的 OpenGL 调用，供纹理初始化检查。 */
void after_gl_call(const char* name, void*, int, ...) {
    // OpenGL: 用原始入口读取错误，避免查询本身再次触发调试回调。
    for (GLenum error{glad_glGetError()}; error != GL_NO_ERROR; error = glad_glGetError()) {
        if (api_error == GL_NO_ERROR) {
            api_error = error;
        }
        std::cerr << "OpenGL call failed: " << name << ": " << error << '\n';
    }
}
#endif

/** @brief 取出本次初始化的首个错误，避免让后续贴图重复报告同一错误。 */
GLenum take_gl_error() {
#ifdef GLAD_DEBUG
    return std::exchange(api_error, GL_NO_ERROR);
#else
    // OpenGL: 没有调试回调时，由应用读取并清空错误标志。
    GLenum first{GL_NO_ERROR};
    for (GLenum error{glGetError()}; error != GL_NO_ERROR; error = glGetError()) {
        if (first == GL_NO_ERROR) {
            first = error;
        }
    }
    return first;
#endif
}

constexpr int window_width{1000};
constexpr int window_height{500};

#if !defined(OPENGL_LAB_ASSET_ROOT)
#define OPENGL_LAB_ASSET_ROOT "."
#endif

/** @brief 标题依次标明两个视口的显示内容。 */
constexpr std::array pages{
    "Mesh 1/3 | One vs Three diffuse maps | Space: next, Esc: exit",
    "Mesh 2/3 | One vs Two specular maps | Space: next, Esc: exit",
    "Mesh 3/3 | Two vs Five maps in motion | Space: next, Esc: exit",
};
std::size_t page_index{0U};

constexpr glm::vec3 view_position{-1.55F, -1.05F, 3.65F};
constexpr glm::vec3 light_position{0.78F, 0.65F, 1.42F};
constexpr const char* object_vertex_shader_source{R"glsl(
#version 330 core
layout (location = 0) in vec3 a_pos;
layout (location = 1) in vec3 a_normal;
layout (location = 2) in vec2 a_tex_coord;

out vec3 frag_pos;
out vec3 normal;
out vec2 tex_coord;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    frag_pos = vec3(model * vec4(a_pos, 1.0));
    normal = mat3(transpose(inverse(model))) * a_normal;
    tex_coord = a_tex_coord;
    gl_Position = projection * view * vec4(frag_pos, 1.0);
}
)glsl"};

constexpr const char* object_fragment_shader_source{R"glsl(
#version 330 core

struct Material {
    sampler2D texture_diffuse1;
    sampler2D texture_diffuse2;
    sampler2D texture_diffuse3;
    sampler2D texture_specular1;
    sampler2D texture_specular2;
    int diffuse_count;
    int specular_count;
    float shininess;
};

struct PointLight {
    vec3 position;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

in vec3 frag_pos;
in vec3 normal;
in vec2 tex_coord;
out vec4 frag_color;

uniform vec3 view_pos;
uniform Material material;
uniform PointLight light;

vec3 shade(PointLight lamp, vec3 base, vec3 gloss)
{
    vec3 norm = normalize(normal);
    vec3 light_dir = normalize(lamp.position - frag_pos);
    float diff = max(dot(norm, light_dir), 0.0);
    vec3 reflect_dir = reflect(-light_dir, norm);
    float spec = diff > 0.0 ? pow(max(dot(normalize(view_pos - frag_pos), reflect_dir), 0.0),
                                  material.shininess) : 0.0;
    return (lamp.ambient + lamp.diffuse * diff) * base + lamp.specular * spec * gloss;
}

void main()
{
    vec3 base = texture(material.texture_diffuse1, tex_coord).rgb;
    vec3 gloss = texture(material.texture_specular1, tex_coord).rgb;
    if (material.diffuse_count >= 2) {
        vec3 second = texture(material.texture_diffuse2, tex_coord).rgb;
        base = mix(base, second, step(1.0 / float(material.diffuse_count), tex_coord.x));
    }
    if (material.diffuse_count >= 3) {
        vec3 third = texture(material.texture_diffuse3, tex_coord).rgb;
        base = mix(base, third, step(2.0 / 3.0, tex_coord.x));
    }
    if (material.specular_count >= 2) {
        vec3 second = texture(material.texture_specular2, tex_coord).rgb;
        gloss = mix(gloss, second, step(0.5, tex_coord.y));
    }
    vec3 color = shade(light, base, gloss);
    frag_color = vec4(color, 1.0);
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

/** @brief 一条完整顶点记录，几何位置相同的角点也可能有不同的法线与 UV。 */
struct Vertex {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 tex_coords;
};

/** @brief 一个材质槽位借用纹理对象，类型决定采样器名称。 */
enum class texture_kind { diffuse, specular };
struct Texture {
    GLuint id;
    texture_kind kind;
    GLint location{-1};
};

/** @brief 网格持有几何缓冲，纹理由调用方集中释放。 */
struct Mesh {
    GLuint vertex_array_object{0U};
    GLuint vertex_buffer_object{0U};
    GLuint element_buffer_object{0U};
    GLsizei index_count{0};
    std::vector<Texture> textures;
    float shininess{32.0F};
    GLint diffuse_count{0};
    GLint specular_count{0};
};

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
        glfwSetWindowTitle(window, pages[page_index]);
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

struct stbi_image_deleter {
    void operator()(stbi_uc* data) const noexcept {
        stbi_image_free(data);
    }
};

using stbi_image_ptr = std::unique_ptr<stbi_uc, stbi_image_deleter>;

/**
 * @brief 加载图片并创建 OpenGL 2D Texture。
 *
 * @param path `资源目录` 下的图片文件名。
 *
 * @return 成功时返回 texture handle；失败时返回 0。
 *
 * @pre 当前线程已有有效 OpenGL 上下文，且 GLAD 已经加载函数指针。
 */
GLuint create_texture(const std::string& path) {
    int width{0};
    int height{0};
    int channel_count{0};

    // stb_image: 图片文件通常从左上角开始，OpenGL 入门教程中的纹理坐标通常按左下角理解。
    stbi_set_flip_vertically_on_load(1);
    stbi_image_ptr image_data{
        stbi_load(path.c_str(), &width, &height, &channel_count, STBI_rgb_alpha),
    };
    if (image_data == nullptr) {
        std::cerr << "Failed to load texture: " << path << '\n';
        return 0U;
    }

    constexpr GLenum format{GL_RGBA};
    GLuint texture{0U};
    // OpenGL: 申请名称，绑定后再配置该二维纹理。
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);

    // OpenGL: wrap 规则决定纹理坐标超出 0..1 时是重复、夹紧还是镜像。
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    // OpenGL: min filter 使用 mipmap，所以需要在上传后调用 glGenerateMipmap。
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    GLint previous_unpack_alignment{};
    // OpenGL: 保存调用方的解包设置，只对本次上传使用单字节对齐。
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &previous_unpack_alignment);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    // OpenGL: glTexImage2D 把 CPU 图片数据上传到当前绑定的 GL_TEXTURE_2D 对象。
    glTexImage2D(GL_TEXTURE_2D, 0, static_cast<GLint>(format), width, height, 0, format,
                 GL_UNSIGNED_BYTE, image_data.get());
    glPixelStorei(GL_UNPACK_ALIGNMENT, previous_unpack_alignment);
    // OpenGL: 根据第 0 级生成缩小时所需的完整图像链。
    glGenerateMipmap(GL_TEXTURE_2D);
    // OpenGL: 上传或生成失败时不允许带着残缺的纹理进入绘制。
    if (const GLenum error{take_gl_error()}; error != GL_NO_ERROR) {
        std::cerr << "Failed to upload texture: " << path << " (OpenGL error " << error << ")\n";
        // OpenGL: 放弃本次创建的纹理，调用方负责其它已成功的对象。
        glDeleteTextures(1, &texture);
        return 0U;
    }

    return texture;
}

/**
 * @brief 把顶点数组和索引数组上传到 GPU，生成一个 Mesh。
 *
 * @details
 * 之前每个示例都要手写的 VAO/VBO/EBO 样板代码集中到这一个函数里：
 * 交错上传 Vertex 结构体（连续内存，成员偏移即 attribute 偏移），
 * attribute 布局固定为 0 = 位置、1 = 法线、2 = 纹理坐标，
 * 与 02_lighting 章节的立方体布局保持一致。
 */
Mesh make_mesh(const std::vector<Vertex>& vertices, const std::vector<GLuint>& indices,
               std::vector<Texture> textures, float shininess) {
    Mesh mesh{};
    mesh.textures = std::move(textures);
    mesh.shininess = shininess;
    mesh.index_count = static_cast<GLsizei>(indices.size());

    // OpenGL: 申请记录顶点属性与索引缓冲绑定的 VAO。
    glGenVertexArrays(1, &mesh.vertex_array_object);
    // OpenGL: 为顶点和索引申请独立的缓冲对象。
    glGenBuffers(1, &mesh.vertex_buffer_object);
    glGenBuffers(1, &mesh.element_buffer_object);

    // OpenGL: 后续属性与 EBO 绑定保存在该 VAO 中。
    glBindVertexArray(mesh.vertex_array_object);

    // OpenGL: 选择顶点数据的上传目标。
    glBindBuffer(GL_ARRAY_BUFFER, mesh.vertex_buffer_object);
    // OpenGL: 将连续的顶点记录复制到 GPU，长度以字节计。
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex)),
                 vertices.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mesh.element_buffer_object);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(indices.size() * sizeof(GLuint)),
                 indices.data(), GL_STATIC_DRAW);

    // OpenGL: 标准布局允许用 offsetof 查询成员偏移；步长保留结构体实际大小，包含填充。
    static_assert(std::is_standard_layout_v<Vertex>, "Vertex must have standard layout");
    static_assert(std::is_trivially_copyable_v<Vertex>, "Vertex must be trivially copyable");
    constexpr GLsizei vertex_stride{static_cast<GLsizei>(sizeof(Vertex))};
    constexpr auto normal_offset{offsetof(Vertex, normal)};
    constexpr auto tex_coord_offset{offsetof(Vertex, tex_coords)};

    // OpenGL: 从当前 VBO 按步长提取位置属性。
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, vertex_stride, nullptr);
    // OpenGL: 启用对应属性，绘制时才会读取缓冲。
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, vertex_stride,
                          reinterpret_cast<const void*>(normal_offset));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, vertex_stride,
                          reinterpret_cast<const void*>(tex_coord_offset));
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);

    return mesh;
}

/** @brief 为材质中的每种贴图独立编号，记录此链接程序的活动采样器位置。 */
bool prepare_material(Mesh& mesh, GLuint program) {
    mesh.diffuse_count = 0;
    mesh.specular_count = 0;
    for (Texture& texture : mesh.textures) {
        const bool diffuse{texture.kind == texture_kind::diffuse};
        const GLint number{diffuse ? ++mesh.diffuse_count : ++mesh.specular_count};
        const std::string name{
            (diffuse ? "material.texture_diffuse" : "material.texture_specular") +
            std::to_string(number)};
        if (texture.id == 0U) {
            std::cerr << "Invalid texture for sampler: " << name << '\n';
            return false;
        }
        texture.location = glGetUniformLocation(program, name.c_str());
        if (texture.location == -1) {
            std::cerr << "Missing active sampler: " << name << '\n';
            return false;
        }
    }
    return mesh.diffuse_count > 0 && mesh.specular_count > 0;
}

/** @brief 用列表下标分配连续纹理单元。类型内编号从 1 开始，单元从 0 开始。 */
void draw_mesh(const Mesh& mesh, GLuint program, bool layered_color, bool layered_gloss) {
    // OpenGL: 后续 uniform 写入作用于这个已链接的程序。
    glUseProgram(program);
    for (std::size_t i{0U}; i < mesh.textures.size(); ++i) {
        const Texture& texture{mesh.textures[i]};
        // OpenGL: glActiveTexture 接收枚举，采样器 uniform 接收从零开始的单元编号。
        glActiveTexture(GL_TEXTURE0 + static_cast<GLenum>(i));
        glUniform1i(texture.location, static_cast<GLint>(i));
        glBindTexture(GL_TEXTURE_2D, texture.id);
    }
    // OpenGL: 写入材质的镜面高光指数。
    glUniform1f(glGetUniformLocation(program, "material.shininess"), mesh.shininess);
    glUniform1i(glGetUniformLocation(program, "material.diffuse_count"),
                layered_color ? mesh.diffuse_count : 1);
    glUniform1i(glGetUniformLocation(program, "material.specular_count"),
                layered_gloss ? mesh.specular_count : 1);
    glBindVertexArray(mesh.vertex_array_object);
    // OpenGL: 最后一个参数是当前 EBO 的字节偏移，空指针对应起点。
    glDrawElements(GL_TRIANGLES, mesh.index_count, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0U);
    glActiveTexture(GL_TEXTURE0);
}

/** @brief 持有当前上下文时释放几何对象，不删除借用的纹理。 */
void destroy_mesh(Mesh& mesh) {
    // OpenGL: 在上下文仍有效时释放网格缓冲。
    glDeleteBuffers(1, &mesh.element_buffer_object);
    glDeleteBuffers(1, &mesh.vertex_buffer_object);
    // OpenGL: 删除保存顶点属性和缓冲引用的 VAO。
    glDeleteVertexArrays(1, &mesh.vertex_array_object);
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
        glfwCreateWindow(window_width, window_height, pages.front(), nullptr, nullptr);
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
#ifdef GLAD_DEBUG
    // OpenGL: GLAD 调试包装层在调用后记录错误，让初始化仍能判断失败。
    glad_set_post_callback(after_gl_call);
#endif

    // OpenGL: 深度测试保留每个像素前方的表面。
    glEnable(GL_DEPTH_TEST);

    const GLuint object_program{
        create_shader_program(object_vertex_shader_source, object_fragment_shader_source)};
    const GLuint light_program{
        create_shader_program(light_vertex_shader_source, light_fragment_shader_source)};
    if (object_program == 0U || light_program == 0U ||
        !check_uniforms(object_program,
                        {"model", "view", "projection", "view_pos", "material.shininess",
                         "material.diffuse_count", "material.specular_count", "light.position",
                         "light.diffuse", "light.specular", "light.ambient"}) ||
        !check_uniforms(light_program, {"model", "view", "projection", "light_color"})) {
        glDeleteProgram(object_program);
        glDeleteProgram(light_program);
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_FAILURE;
    }

    const std::filesystem::path root{std::filesystem::path{OPENGL_LAB_ASSET_ROOT} / "textures"};
    const std::array maps{
        create_texture((root / "lighting/container2.png").generic_string()),
        create_texture((root / "lighting/container2_specular.png").generic_string()),
        create_texture((root / "advanced_lighting/brickwall.jpg").generic_string()),
        create_texture((root / "lighting/lighting_maps_specular_color.png").generic_string()),
        create_texture((root / "checker.ppm").generic_string()),
    };
    // 同一面共享顶点，跨面保留各自的法线与 UV。
    const std::vector<Vertex> box_vertices{
        {{-0.5F, -0.5F, -0.5F}, {0.0F, 0.0F, -1.0F}, {0.0F, 0.0F}},
        {{0.5F, -0.5F, -0.5F}, {0.0F, 0.0F, -1.0F}, {1.0F, 0.0F}},
        {{0.5F, 0.5F, -0.5F}, {0.0F, 0.0F, -1.0F}, {1.0F, 1.0F}},
        {{-0.5F, 0.5F, -0.5F}, {0.0F, 0.0F, -1.0F}, {0.0F, 1.0F}},
        {{-0.5F, -0.5F, 0.5F}, {0.0F, 0.0F, 1.0F}, {0.0F, 0.0F}},
        {{0.5F, -0.5F, 0.5F}, {0.0F, 0.0F, 1.0F}, {1.0F, 0.0F}},
        {{0.5F, 0.5F, 0.5F}, {0.0F, 0.0F, 1.0F}, {1.0F, 1.0F}},
        {{-0.5F, 0.5F, 0.5F}, {0.0F, 0.0F, 1.0F}, {0.0F, 1.0F}},
        {{-0.5F, 0.5F, 0.5F}, {-1.0F, 0.0F, 0.0F}, {1.0F, 0.0F}},
        {{-0.5F, 0.5F, -0.5F}, {-1.0F, 0.0F, 0.0F}, {1.0F, 1.0F}},
        {{-0.5F, -0.5F, -0.5F}, {-1.0F, 0.0F, 0.0F}, {0.0F, 1.0F}},
        {{-0.5F, -0.5F, 0.5F}, {-1.0F, 0.0F, 0.0F}, {0.0F, 0.0F}},
        {{0.5F, 0.5F, 0.5F}, {1.0F, 0.0F, 0.0F}, {1.0F, 0.0F}},
        {{0.5F, 0.5F, -0.5F}, {1.0F, 0.0F, 0.0F}, {1.0F, 1.0F}},
        {{0.5F, -0.5F, -0.5F}, {1.0F, 0.0F, 0.0F}, {0.0F, 1.0F}},
        {{0.5F, -0.5F, 0.5F}, {1.0F, 0.0F, 0.0F}, {0.0F, 0.0F}},
        {{-0.5F, -0.5F, -0.5F}, {0.0F, -1.0F, 0.0F}, {0.0F, 1.0F}},
        {{0.5F, -0.5F, -0.5F}, {0.0F, -1.0F, 0.0F}, {1.0F, 1.0F}},
        {{0.5F, -0.5F, 0.5F}, {0.0F, -1.0F, 0.0F}, {1.0F, 0.0F}},
        {{-0.5F, -0.5F, 0.5F}, {0.0F, -1.0F, 0.0F}, {0.0F, 0.0F}},
        {{-0.5F, 0.5F, -0.5F}, {0.0F, 1.0F, 0.0F}, {0.0F, 1.0F}},
        {{0.5F, 0.5F, -0.5F}, {0.0F, 1.0F, 0.0F}, {1.0F, 1.0F}},
        {{0.5F, 0.5F, 0.5F}, {0.0F, 1.0F, 0.0F}, {1.0F, 0.0F}},
        {{-0.5F, 0.5F, 0.5F}, {0.0F, 1.0F, 0.0F}, {0.0F, 0.0F}},
    };
    const std::vector<GLuint> box_indices{
        0U,  3U,  2U,  2U,  1U,  0U,  4U,  5U,  6U,  6U,  7U,  4U,  8U,  9U,  10U, 10U, 11U, 8U,
        12U, 15U, 14U, 14U, 13U, 12U, 16U, 17U, 18U, 18U, 19U, 16U, 20U, 23U, 22U, 22U, 21U, 20U};

    Mesh box_mesh{make_mesh(box_vertices, box_indices,
                            {{maps[0], texture_kind::diffuse},
                             {maps[1], texture_kind::specular},
                             {maps[2], texture_kind::diffuse},
                             {maps[3], texture_kind::specular},
                             {maps[4], texture_kind::diffuse}},
                            16.0F)};
    if (!prepare_material(box_mesh, object_program)) {
        destroy_mesh(box_mesh);
        glDeleteTextures(static_cast<GLsizei>(maps.size()), maps.data());
        glDeleteProgram(light_program);
        glDeleteProgram(object_program);
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_FAILURE;
    }
    std::cout << "Mesh: " << box_vertices.size() << " vertices, " << box_indices.size()
              << " indices, " << box_mesh.diffuse_count << " diffuse + " << box_mesh.specular_count
              << " specular\n";
    const glm::mat4 view{
        glm::lookAt(view_position, glm::vec3{0.36F, 0.25F, 0.43F}, glm::vec3{0.0F, 1.0F, 0.0F})};
    const glm::mat4 projection{glm::perspective(glm::radians(42.0F), 1.0F, 0.1F, 100.0F)};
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

        // GLFW: 只在第 3 页旋转，两侧共用本帧的角度。
        const float angle{page_index == 2U ? static_cast<float>(glfwGetTime()) * 0.5F : 0.0F};
        const glm::mat4 model{glm::rotate(glm::mat4{1.0F}, angle, glm::vec3{0.7F, 1.0F, 0.4F})};
        for (int side{0}; side < 2; ++side) {
            // OpenGL: 居中放置两个等大的正方形视口，奇数宽度时可能空出一列。
            glViewport((width - 2 * size) / 2 + side * size, (height - size) / 2, size, size);

            glUseProgram(object_program);
            // OpenGL: 一次上传一个世界空间位置向量。
            glUniform3fv(glGetUniformLocation(object_program, "view_pos"), 1,
                         glm::value_ptr(view_position));
            glUniform3fv(glGetUniformLocation(object_program, "light.position"), 1,
                         glm::value_ptr(light_position));
            // OpenGL: 用三个标量指定 RGB 分量。
            glUniform3f(glGetUniformLocation(object_program, "light.ambient"), 0.10F, 0.10F, 0.10F);
            glUniform3f(glGetUniformLocation(object_program, "light.diffuse"), 0.80F, 0.80F, 0.80F);
            glUniform3f(glGetUniformLocation(object_program, "light.specular"), 1.0F, 1.0F, 1.0F);
            // OpenGL: 按 GLM 列主序写入当前程序的变换矩阵。
            glUniformMatrix4fv(glGetUniformLocation(object_program, "view"), 1, GL_FALSE,
                               glm::value_ptr(view));
            glUniformMatrix4fv(glGetUniformLocation(object_program, "projection"), 1, GL_FALSE,
                               glm::value_ptr(projection));

            glUniformMatrix4fv(glGetUniformLocation(object_program, "model"), 1, GL_FALSE,
                               glm::value_ptr(model));
            const bool layered_color{side == 1 && page_index != 1U};
            const bool layered_gloss{side == 1 && page_index != 0U};
            draw_mesh(box_mesh, object_program, layered_color, layered_gloss);

            // 灯标记只读取位置，直接复用箱子的 VAO 和 EBO。
            glUseProgram(light_program);
            glUniform3f(glGetUniformLocation(light_program, "light_color"), 1.0F, 1.0F, 1.0F);
            glUniformMatrix4fv(glGetUniformLocation(light_program, "view"), 1, GL_FALSE,
                               glm::value_ptr(view));
            glUniformMatrix4fv(glGetUniformLocation(light_program, "projection"), 1, GL_FALSE,
                               glm::value_ptr(projection));
            const glm::mat4 light_model{
                glm::scale(glm::translate(glm::mat4{1.0F}, light_position), glm::vec3{0.12F})};
            glUniformMatrix4fv(glGetUniformLocation(light_program, "model"), 1, GL_FALSE,
                               glm::value_ptr(light_model));
            glBindVertexArray(box_mesh.vertex_array_object);
            glDrawElements(GL_TRIANGLES, box_mesh.index_count, GL_UNSIGNED_INT, nullptr);
        }
        // GLFW: 两侧完成后再交换前后缓冲，保证同帧显示。
        glfwSwapBuffers(window);
        // GLFW: 派发本帧的按键、缩放和关闭事件。
        glfwPollEvents();
    }

    destroy_mesh(box_mesh);
    glDeleteTextures(static_cast<GLsizei>(maps.size()), maps.data());
    glUseProgram(0U);
    glDeleteProgram(light_program);
    glDeleteProgram(object_program);
    glfwDestroyWindow(window);
    glfwTerminate();
    return EXIT_SUCCESS;
}
