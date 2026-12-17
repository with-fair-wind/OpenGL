/**
 * @file main.cpp
 * @brief 逐步叠加六盏灯，比较四组光照与背景配色。
 * @details 按空格切换对照页，左右视口保持几何、视角和时间一致。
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
#include <utility>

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

constexpr int point_light_count{4};
constexpr std::array<glm::vec3, point_light_count> point_light_positions{
    glm::vec3{0.7F, 0.2F, 2.0F},
    glm::vec3{2.3F, -3.3F, -4.0F},
    glm::vec3{-4.0F, 2.0F, -12.0F},
    glm::vec3{0.0F, 0.0F, -3.0F},
};

/** @brief 一组光照参数同时决定清屏色、定向光、四盏点光源与手电筒。 */
struct settings {
    glm::vec3 background;
    glm::vec3 sunlight;
    std::array<glm::vec3, point_light_count> points;
    glm::vec3 flashlight;
    bool show_points{true};
};
constexpr glm::vec3 white{1.0F};
constexpr glm::vec3 dark{0.0F};
constexpr glm::vec3 sky{0.03F, 0.04F, 0.07F};
constexpr std::array neutral{white, white, white, white};
constexpr settings sun_only{sky, white, {}, dark, false};
constexpr settings with_points{sky, white, neutral, dark};
constexpr settings all_lights{sky, white, neutral, white};
constexpr settings desert{
    {0.75F, 0.52F, 0.30F},
    {1.55F, 1.05F, 0.55F},
    {{{1.0F, 0.50F, 0.08F}, {1.0F, 0.25F, 0.0F}, {1.0F, 0.75F, 0.20F}, {1.0F, 0.35F, 0.05F}}},
    {0.85F, 0.62F, 0.32F}};
constexpr settings factory{
    {0.10F, 0.14F, 0.21F},
    {0.35F, 0.50F, 0.82F},
    {{{0.20F, 0.50F, 1.0F}, {0.90F, 0.18F, 0.05F}, {0.10F, 0.35F, 1.0F}, {0.15F, 0.45F, 0.9F}}},
    {0.45F, 0.65F, 1.0F}};
constexpr settings horror{
    {0.015F, 0.008F, 0.025F},
    {0.08F, 0.06F, 0.14F},
    {{{0.85F, 0.03F, 0.02F}, {0.15F, 0.02F, 0.01F}, {0.2F, 0.02F, 0.01F}, {0.5F, 0.01F, 0.01F}}},
    {0.52F, 0.32F, 0.16F}};
constexpr settings lab{{0.85F, 0.92F, 0.94F}, {1.6F, 1.8F, 1.9F}, neutral, {0.32F, 0.65F, 0.58F}};
struct comparison {
    const char* title;
    settings left;
    settings right;
};
constexpr std::array pages{
    comparison{"Lights 1/4 | Sun vs Sun + 4 points | Space: next, WASD/Arrows, R: reset, Esc: exit",
               sun_only, with_points},
    comparison{"Lights 2/4 | Five vs Six lights | Space: next, WASD/Arrows, R: reset, Esc: exit",
               with_points, all_lights},
    comparison{"Lights 3/4 | Desert vs Factory | Space: next, WASD/Arrows, R: reset, Esc: exit",
               desert, factory},
    comparison{"Lights 4/4 | Horror vs Laboratory | Space: next, WASD/Arrows, R: reset, Esc: exit",
               horror, lab},
};

std::size_t page_index{0U};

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
#define POINT_LIGHT_COUNT 4

struct Material {
    sampler2D diffuse;
    sampler2D specular;
    float shininess;
};

struct DirLight {
    vec3 direction;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

struct PointLight {
    vec3 position;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float constant;
    float linear;
    float quadratic;
};

struct SpotLight {
    vec3 position;
    vec3 direction;
    float cut_off;
    float outer_cut_off;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float constant;
    float linear;
    float quadratic;
};

in vec3 frag_pos;
in vec3 normal;
in vec2 tex_coord;
out vec4 frag_color;

uniform vec3 view_pos;
uniform Material material;
uniform DirLight dir_light;
uniform PointLight point_lights[POINT_LIGHT_COUNT];
uniform SpotLight spot_light;

vec3 calc_dir_light(DirLight light, vec3 norm, vec3 view_dir)
{
    vec3 light_dir = normalize(-light.direction);
    float diff = max(dot(norm, light_dir), 0.0);
    vec3 reflect_dir = reflect(-light_dir, norm);
    float spec = diff > 0.0 ? pow(max(dot(view_dir, reflect_dir), 0.0), material.shininess) : 0.0;
    vec3 diffuse_sample = vec3(texture(material.diffuse, tex_coord));
    vec3 specular_sample = vec3(texture(material.specular, tex_coord));
    vec3 ambient = light.ambient * diffuse_sample;
    vec3 diffuse = light.diffuse * diff * diffuse_sample;
    vec3 specular = light.specular * spec * specular_sample;
    return ambient + diffuse + specular;
}

vec3 calc_point_light(PointLight light, vec3 norm, vec3 frag_position, vec3 view_dir)
{
    vec3 light_dir = normalize(light.position - frag_position);
    float diff = max(dot(norm, light_dir), 0.0);
    vec3 reflect_dir = reflect(-light_dir, norm);
    float spec = diff > 0.0 ? pow(max(dot(view_dir, reflect_dir), 0.0), material.shininess) : 0.0;

    float distance = length(light.position - frag_position);
    float attenuation =
        1.0 / (light.constant + light.linear * distance + light.quadratic * distance * distance);

    vec3 diffuse_sample = vec3(texture(material.diffuse, tex_coord));
    vec3 specular_sample = vec3(texture(material.specular, tex_coord));
    vec3 ambient = light.ambient * diffuse_sample;
    vec3 diffuse = light.diffuse * diff * diffuse_sample;
    vec3 specular = light.specular * spec * specular_sample;
    return (ambient + diffuse + specular) * attenuation;
}

vec3 calc_spot_light(SpotLight light, vec3 norm, vec3 frag_position, vec3 view_dir)
{
    vec3 light_dir = normalize(light.position - frag_position);
    float diff = max(dot(norm, light_dir), 0.0);
    vec3 reflect_dir = reflect(-light_dir, norm);
    float spec = diff > 0.0 ? pow(max(dot(view_dir, reflect_dir), 0.0), material.shininess) : 0.0;

    float distance = length(light.position - frag_position);
    float attenuation =
        1.0 / (light.constant + light.linear * distance + light.quadratic * distance * distance);

    float theta = dot(light_dir, normalize(-light.direction));
    float epsilon = light.cut_off - light.outer_cut_off;
    float intensity = clamp((theta - light.outer_cut_off) / epsilon, 0.0, 1.0);

    vec3 diffuse_sample = vec3(texture(material.diffuse, tex_coord));
    vec3 specular_sample = vec3(texture(material.specular, tex_coord));
    vec3 ambient = light.ambient * diffuse_sample;
    vec3 diffuse = light.diffuse * diff * diffuse_sample;
    vec3 specular = light.specular * spec * specular_sample;
    diffuse *= intensity;
    specular *= intensity;
    return (ambient + diffuse + specular) * attenuation;
}

void main()
{
    vec3 norm = normalize(normal);
    vec3 view_dir = normalize(view_pos - frag_pos);

    vec3 result = calc_dir_light(dir_light, norm, view_dir);
    for (int i = 0; i < POINT_LIGHT_COUNT; ++i) {
        result += calc_point_light(point_lights[i], norm, frag_pos, view_dir);
    }
    result += calc_spot_light(spot_light, norm, frag_pos, view_dir);

    frag_color = vec4(result, 1.0);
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

/**
 * @brief stb_image 返回像素内存的释放器。
 *
 * @details
 * `stbi_load` 分配的图片数据不属于 OpenGL，它只在 CPU 侧临时存在。
 * 上传到 GPU 纹理后即可释放，用 unique_ptr 托管可以让错误路径也不泄漏。
 */
struct stbi_image_deleter {
    void operator()(stbi_uc* data) const noexcept {
        stbi_image_free(data);
    }
};

using stbi_image_ptr = std::unique_ptr<stbi_uc, stbi_image_deleter>;

/** @brief 两侧共用同一个观察点，手电筒与视线同步。 */
struct camera {
    glm::vec3 position{0.0F, 0.0F, 4.0F};
    float yaw{0.0F};
    float pitch{0.0F};
};
camera observer{};

/** @brief 按秒积分移动和转向，限制俯仰角以保持右向量有定义。 */
glm::vec3 process_input(GLFWwindow* window, float dt) {
    // GLFW: 连续移动轮询按键状态，按下和松开不依赖系统重复频率。
    const auto held{
        [window](int key) { return glfwGetKey(window, key) == GLFW_PRESS ? 1.0F : 0.0F; }};
    observer.yaw += dt * (held(GLFW_KEY_RIGHT) - held(GLFW_KEY_LEFT));
    observer.pitch =
        std::clamp(observer.pitch + dt * (held(GLFW_KEY_UP) - held(GLFW_KEY_DOWN)), -1.5F, 1.5F);
    const float horizontal{std::cos(observer.pitch)};
    const glm::vec3 front{horizontal * std::sin(observer.yaw), std::sin(observer.pitch),
                          -horizontal * std::cos(observer.yaw)};
    const glm::vec3 right{glm::normalize(glm::cross(front, glm::vec3{0.0F, 1.0F, 0.0F}))};
    const glm::vec3 motion{front * (held(GLFW_KEY_W) - held(GLFW_KEY_S)) +
                           right * (held(GLFW_KEY_D) - held(GLFW_KEY_A))};
    if (glm::length(motion) > 0.0F) {
        observer.position += glm::normalize(motion) * (3.0F * dt);
    }
    return front;
}

/** @brief 每次按下空格只翻一页，不处理长按产生的重复事件。 */
void key_callback(GLFWwindow* window, int key, int, int action, int) {
    if (action != GLFW_PRESS) {
        return;
    }
    if (key == GLFW_KEY_ESCAPE) {
        // GLFW: 请求关闭，留给主循环释放图形资源。
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    } else if (key == GLFW_KEY_R) {
        observer = camera{};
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

/**
 * @brief 生成纹理资源路径。
 *
 * @param file_name `assets/textures` 下的文件名。
 *
 * @return 可传给 stb_image 的路径字符串。
 */
std::string texture_path(const char* file_name) {
    std::filesystem::path path{OPENGL_LAB_ASSET_ROOT};
    path /= "textures";
    path /= file_name;
    return path.generic_string();
}

/**
 * @brief 加载图片并创建 OpenGL 2D Texture。
 *
 * @param file_name `assets/textures` 下的图片文件名。
 *
 * @return 成功时返回 texture handle；失败时返回 0。
 *
 * @pre 当前线程已有有效 OpenGL 上下文，且 GLAD 已经加载函数指针。
 */
GLuint create_texture(const char* file_name) {
    const std::string path{texture_path(file_name)};

    int width{0};
    int height{0};
    int channel_count{0};

    // stb_image: 图片文件通常从左上角开始，OpenGL 入门教程中的纹理坐标通常按左下角理解。
    stbi_set_flip_vertically_on_load(1);
    stbi_image_ptr image_data{
        stbi_load(path.c_str(), &width, &height, &channel_count, 0),
    };
    if (image_data == nullptr) {
        std::cerr << "Failed to load texture: " << path << '\n';
        return 0U;
    }

    GLenum format{GL_RGB};
    if (channel_count == 2) {
        format = GL_RG;
    } else if (channel_count == 1) {
        format = GL_RED;
    } else if (channel_count == 4) {
        format = GL_RGBA;
    }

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

/** @brief 结构体数组的成员分别查询位置，不假设它们连续。 */
bool check_point_lights(GLuint program) {
    for (std::size_t i{0U}; i < point_light_positions.size(); ++i) {
        const std::string base{"point_lights[" + std::to_string(i) + "]."};
        for (const char* field :
             {"position", "ambient", "diffuse", "specular", "constant", "linear", "quadratic"}) {
            if (!check_uniforms(program, {(base + field).c_str()}))
                return false;
        }
    }
    return true;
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
        !check_uniforms(object_program, {"model",
                                         "view",
                                         "projection",
                                         "material.diffuse",
                                         "material.specular",
                                         "material.shininess",
                                         "view_pos",
                                         "dir_light.direction",
                                         "dir_light.ambient",
                                         "dir_light.diffuse",
                                         "dir_light.specular",
                                         "spot_light.position",
                                         "spot_light.direction",
                                         "spot_light.cut_off",
                                         "spot_light.outer_cut_off",
                                         "spot_light.ambient",
                                         "spot_light.diffuse",
                                         "spot_light.specular",
                                         "spot_light.constant",
                                         "spot_light.linear",
                                         "spot_light.quadratic"}) ||
        !check_point_lights(object_program) ||
        !check_uniforms(light_program, {"model", "view", "projection", "light_color"})) {
        glDeleteProgram(object_program);
        glDeleteProgram(light_program);
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_FAILURE;
    }

    const GLuint diffuse_map{create_texture("lighting/container2.png")};
    const GLuint specular_map{create_texture("lighting/container2_specular.png")};
    if (diffuse_map == 0U || specular_map == 0U) {
        glDeleteTextures(1, &specular_map);
        glDeleteTextures(1, &diffuse_map);
        glDeleteProgram(object_program);
        glDeleteProgram(light_program);
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_FAILURE;
    }

    constexpr std::array<float, 288> vertices{
        // 位置坐标             // 法线方向           // 纹理坐标
        -0.5F, -0.5F, -0.5F, 0.0F,  0.0F,  -1.0F, 0.0F,  0.0F,  0.5F,  -0.5F, -0.5F, 0.0F,
        0.0F,  -1.0F, 1.0F,  0.0F,  0.5F,  0.5F,  -0.5F, 0.0F,  0.0F,  -1.0F, 1.0F,  1.0F,
        0.5F,  0.5F,  -0.5F, 0.0F,  0.0F,  -1.0F, 1.0F,  1.0F,  -0.5F, 0.5F,  -0.5F, 0.0F,
        0.0F,  -1.0F, 0.0F,  1.0F,  -0.5F, -0.5F, -0.5F, 0.0F,  0.0F,  -1.0F, 0.0F,  0.0F,

        -0.5F, -0.5F, 0.5F,  0.0F,  0.0F,  1.0F,  0.0F,  0.0F,  0.5F,  -0.5F, 0.5F,  0.0F,
        0.0F,  1.0F,  1.0F,  0.0F,  0.5F,  0.5F,  0.5F,  0.0F,  0.0F,  1.0F,  1.0F,  1.0F,
        0.5F,  0.5F,  0.5F,  0.0F,  0.0F,  1.0F,  1.0F,  1.0F,  -0.5F, 0.5F,  0.5F,  0.0F,
        0.0F,  1.0F,  0.0F,  1.0F,  -0.5F, -0.5F, 0.5F,  0.0F,  0.0F,  1.0F,  0.0F,  0.0F,

        -0.5F, 0.5F,  0.5F,  -1.0F, 0.0F,  0.0F,  1.0F,  0.0F,  -0.5F, 0.5F,  -0.5F, -1.0F,
        0.0F,  0.0F,  1.0F,  1.0F,  -0.5F, -0.5F, -0.5F, -1.0F, 0.0F,  0.0F,  0.0F,  1.0F,
        -0.5F, -0.5F, -0.5F, -1.0F, 0.0F,  0.0F,  0.0F,  1.0F,  -0.5F, -0.5F, 0.5F,  -1.0F,
        0.0F,  0.0F,  0.0F,  0.0F,  -0.5F, 0.5F,  0.5F,  -1.0F, 0.0F,  0.0F,  1.0F,  0.0F,

        0.5F,  0.5F,  0.5F,  1.0F,  0.0F,  0.0F,  1.0F,  0.0F,  0.5F,  0.5F,  -0.5F, 1.0F,
        0.0F,  0.0F,  1.0F,  1.0F,  0.5F,  -0.5F, -0.5F, 1.0F,  0.0F,  0.0F,  0.0F,  1.0F,
        0.5F,  -0.5F, -0.5F, 1.0F,  0.0F,  0.0F,  0.0F,  1.0F,  0.5F,  -0.5F, 0.5F,  1.0F,
        0.0F,  0.0F,  0.0F,  0.0F,  0.5F,  0.5F,  0.5F,  1.0F,  0.0F,  0.0F,  1.0F,  0.0F,

        -0.5F, -0.5F, -0.5F, 0.0F,  -1.0F, 0.0F,  0.0F,  1.0F,  0.5F,  -0.5F, -0.5F, 0.0F,
        -1.0F, 0.0F,  1.0F,  1.0F,  0.5F,  -0.5F, 0.5F,  0.0F,  -1.0F, 0.0F,  1.0F,  0.0F,
        0.5F,  -0.5F, 0.5F,  0.0F,  -1.0F, 0.0F,  1.0F,  0.0F,  -0.5F, -0.5F, 0.5F,  0.0F,
        -1.0F, 0.0F,  0.0F,  0.0F,  -0.5F, -0.5F, -0.5F, 0.0F,  -1.0F, 0.0F,  0.0F,  1.0F,

        -0.5F, 0.5F,  -0.5F, 0.0F,  1.0F,  0.0F,  0.0F,  1.0F,  0.5F,  0.5F,  -0.5F, 0.0F,
        1.0F,  0.0F,  1.0F,  1.0F,  0.5F,  0.5F,  0.5F,  0.0F,  1.0F,  0.0F,  1.0F,  0.0F,
        0.5F,  0.5F,  0.5F,  0.0F,  1.0F,  0.0F,  1.0F,  0.0F,  -0.5F, 0.5F,  0.5F,  0.0F,
        1.0F,  0.0F,  0.0F,  0.0F,  -0.5F, 0.5F,  -0.5F, 0.0F,  1.0F,  0.0F,  0.0F,  1.0F,
    };

    const std::array<glm::vec3, 10> cube_positions{
        glm::vec3{0.0F, 0.0F, 0.0F},    glm::vec3{2.0F, 5.0F, -15.0F},
        glm::vec3{-1.5F, -2.2F, -2.5F}, glm::vec3{-3.8F, -2.0F, -12.3F},
        glm::vec3{2.4F, -0.4F, -3.5F},  glm::vec3{-1.7F, 3.0F, -7.5F},
        glm::vec3{1.3F, -2.0F, -2.5F},  glm::vec3{1.5F, 2.0F, -2.5F},
        glm::vec3{1.5F, 0.2F, -1.5F},   glm::vec3{-1.3F, 1.0F, -1.5F},
    };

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

    constexpr GLsizei stride{8 * static_cast<GLsizei>(sizeof(float))};
    constexpr auto normal_offset{3 * sizeof(float)};
    constexpr auto texture_offset{6 * sizeof(float)};

    // OpenGL: 选择记录顶点数据布局的 VAO。
    glBindVertexArray(cube_vao);
    // OpenGL: VAO 记录 attribute 格式；这里每个顶点由位置、法线、纹理坐标组成。
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, nullptr);
    // OpenGL: 启用对应索引，绘制时从缓冲中读取。
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride,
                          reinterpret_cast<const void*>(normal_offset));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride,
                          reinterpret_cast<const void*>(texture_offset));
    glEnableVertexAttribArray(2);

    glBindVertexArray(light_vao);
    // OpenGL: 灯光小立方体只需要位置 attribute，但可以复用同一个 VBO。
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, nullptr);
    glEnableVertexAttribArray(0);
    // GLM/OpenGL: 左右视口始终为正方形，投影的宽高比固定为 1。
    const glm::mat4 projection{glm::perspective(glm::radians(52.0F), 1.0F, 0.1F, 100.0F)};
    // GLFW: 使用单调计时器计算每帧经过的秒数。
    double previous{glfwGetTime()};
    // OpenGL: 指定接收采样器设置的程序。
    glUseProgram(object_program);
    // OpenGL/GLSL: sampler2D 保存纹理单元编号，0/1 对应下面激活的 GL_TEXTURE0/GL_TEXTURE1。
    glUniform1i(glGetUniformLocation(object_program, "material.diffuse"), 0);
    glUniform1i(glGetUniformLocation(object_program, "material.specular"), 1);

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

        const double now{glfwGetTime()};
        const float dt{static_cast<float>(std::min(now - previous, 0.1))};
        previous = now;
        const glm::vec3 spot_direction{process_input(window, dt)};
        const glm::vec3 view_position{observer.position};
        const glm::mat4 view{glm::lookAt(view_position, view_position + spot_direction,
                                         glm::vec3{0.0F, 1.0F, 0.0F})};
        for (int side{0}; side < 2; ++side) {
            // OpenGL: 居中放置两个等大的正方形视口，奇数宽度时可能空出一列。
            glViewport((width - 2 * size) / 2 + side * size, (height - size) / 2, size, size);
            const settings& parameters{side == 0 ? page.left : page.right};

            // OpenGL: glClear 不受视口限制，只在当前半边的裁剪框内更新清屏色。
            glEnable(GL_SCISSOR_TEST);
            glScissor((width - 2 * size) / 2 + side * size, (height - size) / 2, size, size);
            const glm::vec3& background{parameters.background};
            glClearColor(background.r, background.g, background.b, 1.0F);
            glClear(GL_COLOR_BUFFER_BIT);
            // OpenGL: 恢复整帧清屏范围，避免下一帧留下旧的深度。
            glDisable(GL_SCISSOR_TEST);

            glUseProgram(object_program);
            // OpenGL: 激活相应单元，再绑定这个视口使用的纹理。
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, diffuse_map);
            glActiveTexture(GL_TEXTURE1);
            glBindTexture(GL_TEXTURE_2D, specular_map);
            // OpenGL: 反光度指数控制高光集中程度。
            glUniform1f(glGetUniformLocation(object_program, "material.shininess"), 32.0F);
            // OpenGL: 将观察点的三个世界坐标分量传给片段着色器。
            glUniform3fv(glGetUniformLocation(object_program, "view_pos"), 1,
                         glm::value_ptr(view_position));
            // OpenGL/GLSL: 方向光没有位置，direction 表示所有片段看到的入射方向一致。
            // OpenGL: 三个标量指定定向光的传播方向。
            glUniform3f(glGetUniformLocation(object_program, "dir_light.direction"), -0.2F, -1.0F,
                        -0.3F);
            glUniform3fv(glGetUniformLocation(object_program, "dir_light.ambient"), 1,
                         glm::value_ptr(parameters.sunlight * 0.05F));
            glUniform3fv(glGetUniformLocation(object_program, "dir_light.diffuse"), 1,
                         glm::value_ptr(parameters.sunlight * 0.4F));
            glUniform3fv(glGetUniformLocation(object_program, "dir_light.specular"), 1,
                         glm::value_ptr(parameters.sunlight * 0.5F));

            for (std::size_t index{0U}; index < point_light_positions.size(); ++index) {
                const std::string base{"point_lights[" + std::to_string(index) + "]."};
                glUniform3fv(glGetUniformLocation(object_program, (base + "position").c_str()), 1,
                             glm::value_ptr(point_light_positions[index]));
                glUniform3fv(glGetUniformLocation(object_program, (base + "ambient").c_str()), 1,
                             glm::value_ptr(parameters.points[index] * 0.05F));
                glUniform3fv(glGetUniformLocation(object_program, (base + "diffuse").c_str()), 1,
                             glm::value_ptr(parameters.points[index] * 0.8F));
                glUniform3fv(glGetUniformLocation(object_program, (base + "specular").c_str()), 1,
                             glm::value_ptr(parameters.points[index]));
                glUniform1f(glGetUniformLocation(object_program, (base + "constant").c_str()),
                            1.0F);
                glUniform1f(glGetUniformLocation(object_program, (base + "linear").c_str()), 0.09F);
                glUniform1f(glGetUniformLocation(object_program, (base + "quadratic").c_str()),
                            0.032F);
            }

            // OpenGL/GLSL: 聚光灯用 cut_off/outer_cut_off 两个余弦值做柔和边缘。
            glUniform3fv(glGetUniformLocation(object_program, "spot_light.position"), 1,
                         glm::value_ptr(view_position));
            glUniform3fv(glGetUniformLocation(object_program, "spot_light.direction"), 1,
                         glm::value_ptr(spot_direction));
            glUniform1f(glGetUniformLocation(object_program, "spot_light.cut_off"),
                        std::cos(glm::radians(12.5F)));
            glUniform1f(glGetUniformLocation(object_program, "spot_light.outer_cut_off"),
                        std::cos(glm::radians(17.5F)));
            glUniform3f(glGetUniformLocation(object_program, "spot_light.ambient"), 0.0F, 0.0F,
                        0.0F);
            glUniform3fv(glGetUniformLocation(object_program, "spot_light.diffuse"), 1,
                         glm::value_ptr(parameters.flashlight));
            glUniform3fv(glGetUniformLocation(object_program, "spot_light.specular"), 1,
                         glm::value_ptr(parameters.flashlight));
            glUniform1f(glGetUniformLocation(object_program, "spot_light.constant"), 1.0F);
            glUniform1f(glGetUniformLocation(object_program, "spot_light.linear"), 0.09F);
            glUniform1f(glGetUniformLocation(object_program, "spot_light.quadratic"), 0.032F);

            // GLM/OpenGL: 按列主序传递观察矩阵和投影矩阵，无需转置。
            glUniformMatrix4fv(glGetUniformLocation(object_program, "view"), 1, GL_FALSE,
                               glm::value_ptr(view));
            glUniformMatrix4fv(glGetUniformLocation(object_program, "projection"), 1, GL_FALSE,
                               glm::value_ptr(projection));

            glBindVertexArray(cube_vao);
            for (std::size_t index{0U}; index < cube_positions.size(); ++index) {
                glm::mat4 model{1.0F};
                model = glm::translate(model, cube_positions[index]);
                model = glm::rotate(model, glm::radians(20.0F * static_cast<float>(index + 1U)),
                                    glm::vec3{1.0F, 0.3F, 0.5F});
                glUniformMatrix4fv(glGetUniformLocation(object_program, "model"), 1, GL_FALSE,
                                   glm::value_ptr(model));
                // OpenGL: 每个箱子复用同一组 36 个顶点。
                glDrawArrays(GL_TRIANGLES, 0, 36);
            }

            if (parameters.show_points) {
                glUseProgram(light_program);

                glUniformMatrix4fv(glGetUniformLocation(light_program, "view"), 1, GL_FALSE,
                                   glm::value_ptr(view));
                glUniformMatrix4fv(glGetUniformLocation(light_program, "projection"), 1, GL_FALSE,
                                   glm::value_ptr(projection));
                glBindVertexArray(light_vao);

                for (std::size_t index{0U}; index < point_light_positions.size(); ++index) {
                    const glm::vec3& position{point_light_positions[index]};
                    glUniform3fv(glGetUniformLocation(light_program, "light_color"), 1,
                                 glm::value_ptr(parameters.points[index]));
                    glm::mat4 light_model{1.0F};
                    light_model = glm::translate(light_model, position);
                    light_model = glm::scale(light_model, glm::vec3{0.12F});
                    glUniformMatrix4fv(glGetUniformLocation(light_program, "model"), 1, GL_FALSE,
                                       glm::value_ptr(light_model));
                    glDrawArrays(GL_TRIANGLES, 0, 36);
                }
            }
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
    glDeleteTextures(1, &specular_map);
    glDeleteTextures(1, &diffuse_map);
    glUseProgram(0U);
    glDeleteProgram(light_program);
    glDeleteProgram(object_program);
    glfwDestroyWindow(window);
    glfwTerminate();
    return EXIT_SUCCESS;
}
