/**
 * @file main.cpp
 * @brief 使用键鼠控制一个简单的第一人称 OpenGL 相机。
 *
 * @details
 * 本示例在坐标系统章节的立方体场景上加入可交互相机。W/A/S/D 控制相机位置，
 * 鼠标移动控制 yaw/pitch 欧拉角，滚轮调整透视投影的 FOV。代码仍保持单文件，
 * 方便观察“输入状态 -> 相机向量 -> view 矩阵 -> GPU uniform”的完整数据流。
 */

#include <array>
#include <cstdlib>
#include <filesystem>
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

constexpr int window_width{800};
constexpr int window_height{600};
float framebuffer_aspect{static_cast<float>(window_width) / static_cast<float>(window_height)};
constexpr const char* window_title{"OpenGL Lab - Camera: keyboard and mouse [Space]"};
constexpr float mouse_sensitivity{0.10F};
constexpr float camera_speed_units_per_second{2.50F};
constexpr glm::vec3 world_up{0.0F, 1.0F, 0.0F};

#if !defined(OPENGL_LAB_ASSET_ROOT)
#define OPENGL_LAB_ASSET_ROOT "."
#endif

constexpr const char* vertex_shader_source{R"glsl(
#version 330 core
layout (location = 0) in vec3 a_pos;
layout (location = 1) in vec2 a_tex_coord;

out vec2 tex_coord;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    gl_Position = projection * view * model * vec4(a_pos, 1.0);
    tex_coord = a_tex_coord;
}
)glsl"};

constexpr const char* fragment_shader_source{R"glsl(
#version 330 core
in vec2 tex_coord;
out vec4 frag_color;

uniform sampler2D texture1;

void main()
{
    frag_color = texture(texture1, tex_coord);
}
)glsl"};

/** @brief 封装第一人称相机的位置、视角与输入更新。 */
class Camera {
public:
    /** @brief 沿视线移动，负距离表示后退。 */
    void move_forward(float distance);

    /** @brief 沿右轴移动，负距离表示左移。 */
    void move_right(float distance);

    /** @brief 用相邻光标位置的偏移更新偏航角和俯仰角。 */
    void process_mouse_position(float x_position, float y_position);

    /** @brief 用竖直滚动量调整垂直视野角并限制其范围。 */
    void process_mouse_scroll(float y_offset);

    /** @brief 计算从世界空间到相机观察空间的矩阵。 */
    [[nodiscard]] glm::mat4 view_matrix() const;

    /** @brief 返回以度为单位的垂直视野角。 */
    [[nodiscard]] float vertical_fov() const;

private:
    void update_camera_front();

    glm::vec3 position_{0.0F, 0.0F, 3.0F};
    glm::vec3 front_{0.0F, 0.0F, -1.0F};
    float yaw_{-90.0F};
    float pitch_{0.0F};
    float field_of_view_{45.0F};

    bool first_mouse_{true};
    float last_mouse_x_{static_cast<float>(window_width) / 2.0F};
    float last_mouse_y_{static_cast<float>(window_height) / 2.0F};
};

struct stbi_image_deleter {
    void operator()(stbi_uc* data) const noexcept {
        stbi_image_free(data);
    }
};

using stbi_image_ptr = std::unique_ptr<stbi_uc, stbi_image_deleter>;

void framebuffer_size_callback(GLFWwindow*, int width, int height) {
    // OpenGL: 视口尺寸以帧缓冲像素计，定义 NDC 到窗口坐标的映射。
    glViewport(0, 0, width, height);
    if (width > 0 && height > 0) {
        framebuffer_aspect = static_cast<float>(width) / static_cast<float>(height);
    }
}

/**
 * @brief 根据当前 yaw/pitch 欧拉角更新相机朝向。
 *
 * @details
 * yaw 控制水平旋转，pitch 控制上下俯仰。最终得到的方向向量需要归一化，
 * 这样移动速度不会因为方向向量长度变化而变化。
 */
void Camera::update_camera_front() {
    const glm::vec3 front{
        glm::cos(glm::radians(yaw_)) * glm::cos(glm::radians(pitch_)),
        glm::sin(glm::radians(pitch_)),
        glm::sin(glm::radians(yaw_)) * glm::cos(glm::radians(pitch_)),
    };
    front_ = glm::normalize(front);
}

void Camera::move_forward(float distance) {
    position_ += distance * front_;
}

void Camera::move_right(float distance) {
    const glm::vec3 right{glm::normalize(glm::cross(front_, world_up))};
    position_ += distance * right;
}

/**
 * @brief 处理键盘输入并移动相机位置。
 *
 * @param window 需要查询键盘状态的 GLFW 窗口。
 * @param scene_camera 当前窗口的相机。
 * @param camera_step 本次按键产生的位移，环绕模式传入 0。
 */
void process_input(GLFWwindow* window, Camera& scene_camera, float camera_step) {
    // GLFW: Esc 请求结束当前窗口的渲染循环。
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    }

    if (camera_step == 0.0F) {
        return;
    }
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) {
        scene_camera.move_forward(camera_step);
    }
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) {
        scene_camera.move_forward(-camera_step);
    }
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) {
        scene_camera.move_right(-camera_step);
    }
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) {
        scene_camera.move_right(camera_step);
    }
}

void Camera::process_mouse_position(float x_position, float y_position) {
    if (first_mouse_) {
        last_mouse_x_ = x_position;
        last_mouse_y_ = y_position;
        first_mouse_ = false;
    }

    const float x_offset{(x_position - last_mouse_x_) * mouse_sensitivity};
    const float y_offset{(last_mouse_y_ - y_position) * mouse_sensitivity};
    last_mouse_x_ = x_position;
    last_mouse_y_ = y_position;

    yaw_ += x_offset;
    pitch_ += y_offset;

    // Camera: pitch 限制在 [-89, 89]，避免相机正上/正下时 right/up 向量退化。
    if (pitch_ > 89.0F) {
        pitch_ = 89.0F;
    }
    if (pitch_ < -89.0F) {
        pitch_ = -89.0F;
    }

    update_camera_front();
}

void Camera::process_mouse_scroll(float y_offset) {
    field_of_view_ -= y_offset;
    if (field_of_view_ < 1.0F) {
        field_of_view_ = 1.0F;
    }
    if (field_of_view_ > 45.0F) {
        field_of_view_ = 45.0F;
    }
}

glm::mat4 Camera::view_matrix() const {
    return glm::lookAt(position_, position_ + front_, world_up);
}

float Camera::vertical_fov() const {
    return field_of_view_;
}

/** @brief 计算绕原点环绕、始终观察原点的视图矩阵。 */
glm::mat4 orbit_view_matrix(double time_seconds) {
    constexpr float orbit_radius{10.0F};
    const float angle{static_cast<float>(time_seconds)};
    const glm::vec3 eye{glm::sin(angle) * orbit_radius, 0.0F, glm::cos(angle) * orbit_radius};
    return glm::lookAt(eye, glm::vec3{0.0F, 0.0F, 0.0F}, world_up);
}

/**
 * @brief GLFW 鼠标移动回调，用于更新相机 yaw/pitch。
 *
 * @pre 窗口用户指针已关联有效的 Camera 对象。
 * @param x_position 鼠标在窗口客户区内的当前 x 坐标。
 * @param y_position 鼠标在窗口客户区内的当前 y 坐标。
 */
void mouse_callback(GLFWwindow* window, double x_position, double y_position) {
    // GLFW: 用户指针保存应用提供的地址，回调取回关联的相机。
    auto* scene_camera{static_cast<Camera*>(glfwGetWindowUserPointer(window))};
    scene_camera->process_mouse_position(static_cast<float>(x_position),
                                         static_cast<float>(y_position));
}

/**
 * @brief GLFW 滚轮回调，用于调整透视投影视野角。
 *
 * @pre 窗口用户指针已关联有效的 Camera 对象。
 * @param y_offset 滚轮垂直滚动量，向上通常为正。
 */
void scroll_callback(GLFWwindow* window, double, double y_offset) {
    auto* scene_camera{static_cast<Camera*>(glfwGetWindowUserPointer(window))};
    scene_camera->process_mouse_scroll(static_cast<float>(y_offset));
}

GLuint compile_shader(GLenum shader_type, const char* source) {
    const GLuint shader{glCreateShader(shader_type)};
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

std::string texture_path() {
    std::filesystem::path path{OPENGL_LAB_ASSET_ROOT};
    path /= "textures";
    path /= "checker.ppm";
    return path.generic_string();
}

GLuint create_texture() {
    const std::string path{texture_path()};

    int width{0};
    int height{0};
    int channel_count{0};

    stbi_set_flip_vertically_on_load(1);
    stbi_image_ptr image_data{
        stbi_load(path.c_str(), &width, &height, &channel_count, 0),
    };

    if (image_data == nullptr) {
        std::cerr << "Failed to load texture: " << path << '\n';
        return 0U;
    }

    GLenum format{GL_RGB};
    if (channel_count == 1) {
        format = GL_RED;
    } else if (channel_count == 2) {
        format = GL_RG;
    } else if (channel_count == 4) {
        format = GL_RGBA;
    }

    GLuint texture{0U};
    // OpenGL: 申请名称，绑定后再配置二维纹理。
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);

    // OpenGL: 重复平铺，缩小时在相邻 mip 层之间过滤。
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    GLint previous_unpack_alignment{};
    // OpenGL: 保存调用方的解包设置，只对本次上传使用单字节对齐。
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &previous_unpack_alignment);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    // OpenGL: 上传基础层后恢复调用前的解包对齐。
    glTexImage2D(GL_TEXTURE_2D, 0, static_cast<GLint>(format), width, height, 0, format,
                 GL_UNSIGNED_BYTE, image_data.get());
    glPixelStorei(GL_UNPACK_ALIGNMENT, previous_unpack_alignment);
    // OpenGL: 缩小过滤依赖完整的 mip 链。
    glGenerateMipmap(GL_TEXTURE_2D);
    if (const GLenum error{take_gl_error()}; error != GL_NO_ERROR) {
        std::cerr << "Failed to upload texture: " << path << " (OpenGL error " << error << ")\n";
        // OpenGL: 删除未完成的纹理，让调用方走初始化失败路径。
        glDeleteTextures(1, &texture);
        return 0U;
    }

    return texture;
}

}  // namespace

/**
 * @brief camera 示例入口。
 *
 * @return 正常运行返回 EXIT_SUCCESS；初始化或资源创建失败返回 EXIT_FAILURE。
 */
int main() {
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
    Camera scene_camera{};
    // GLFW: 用户指针借用相机地址，scene_camera 在窗口销毁后才离开作用域。
    glfwSetWindowUserPointer(window, &scene_camera);
    // GLFW: 禁用光标后，鼠标回调接收虚拟光标位置，滚轮回调调整视野角。
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    if (gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress)) == 0) {
        std::cerr << "Failed to initialize GLAD\n";
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_FAILURE;
    }
#ifdef GLAD_DEBUG
    // OpenGL: GLAD 调试包装层在调用后记录错误，让初始化仍能判断失败。
    glad_set_post_callback(after_gl_call);
#endif

    // GLFW: 回调内会调用 glViewport，须等 GLAD 加载成功后注册。
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    int framebuffer_width{};
    int framebuffer_height{};
    // GLFW: 投影宽高比和视口都使用物理像素尺寸。
    glfwGetFramebufferSize(window, &framebuffer_width, &framebuffer_height);
    framebuffer_size_callback(window, framebuffer_width, framebuffer_height);
    glEnable(GL_DEPTH_TEST);

    const GLuint shader_program{create_shader_program()};
    if (shader_program == 0U) {
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_FAILURE;
    }

    const GLuint texture{create_texture()};
    if (texture == 0U) {
        glDeleteProgram(shader_program);
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_FAILURE;
    }

    constexpr std::array<float, 180> vertices{
        -0.5F, -0.5F, -0.5F, 0.0F, 0.0F, 0.5F,  -0.5F, -0.5F, 1.0F, 0.0F,
        0.5F,  0.5F,  -0.5F, 1.0F, 1.0F, 0.5F,  0.5F,  -0.5F, 1.0F, 1.0F,
        -0.5F, 0.5F,  -0.5F, 0.0F, 1.0F, -0.5F, -0.5F, -0.5F, 0.0F, 0.0F,

        -0.5F, -0.5F, 0.5F,  0.0F, 0.0F, 0.5F,  -0.5F, 0.5F,  1.0F, 0.0F,
        0.5F,  0.5F,  0.5F,  1.0F, 1.0F, 0.5F,  0.5F,  0.5F,  1.0F, 1.0F,
        -0.5F, 0.5F,  0.5F,  0.0F, 1.0F, -0.5F, -0.5F, 0.5F,  0.0F, 0.0F,

        -0.5F, 0.5F,  0.5F,  1.0F, 0.0F, -0.5F, 0.5F,  -0.5F, 1.0F, 1.0F,
        -0.5F, -0.5F, -0.5F, 0.0F, 1.0F, -0.5F, -0.5F, -0.5F, 0.0F, 1.0F,
        -0.5F, -0.5F, 0.5F,  0.0F, 0.0F, -0.5F, 0.5F,  0.5F,  1.0F, 0.0F,

        0.5F,  0.5F,  0.5F,  1.0F, 0.0F, 0.5F,  0.5F,  -0.5F, 1.0F, 1.0F,
        0.5F,  -0.5F, -0.5F, 0.0F, 1.0F, 0.5F,  -0.5F, -0.5F, 0.0F, 1.0F,
        0.5F,  -0.5F, 0.5F,  0.0F, 0.0F, 0.5F,  0.5F,  0.5F,  1.0F, 0.0F,

        -0.5F, -0.5F, -0.5F, 0.0F, 1.0F, 0.5F,  -0.5F, -0.5F, 1.0F, 1.0F,
        0.5F,  -0.5F, 0.5F,  1.0F, 0.0F, 0.5F,  -0.5F, 0.5F,  1.0F, 0.0F,
        -0.5F, -0.5F, 0.5F,  0.0F, 0.0F, -0.5F, -0.5F, -0.5F, 0.0F, 1.0F,

        -0.5F, 0.5F,  -0.5F, 0.0F, 1.0F, 0.5F,  0.5F,  -0.5F, 1.0F, 1.0F,
        0.5F,  0.5F,  0.5F,  1.0F, 0.0F, 0.5F,  0.5F,  0.5F,  1.0F, 0.0F,
        -0.5F, 0.5F,  0.5F,  0.0F, 0.0F, -0.5F, 0.5F,  -0.5F, 0.0F, 1.0F,
    };

    constexpr std::array<glm::vec3, 10> cube_positions{
        glm::vec3{0.0F, 0.0F, 0.0F},    glm::vec3{2.0F, 5.0F, -15.0F},
        glm::vec3{-1.5F, -2.2F, -2.5F}, glm::vec3{-3.8F, -2.0F, -12.3F},
        glm::vec3{2.4F, -0.4F, -3.5F},  glm::vec3{-1.7F, 3.0F, -7.5F},
        glm::vec3{1.3F, -2.0F, -2.5F},  glm::vec3{1.5F, 2.0F, -2.5F},
        glm::vec3{1.5F, 0.2F, -1.5F},   glm::vec3{-1.3F, 1.0F, -1.5F},
    };

    GLuint vertex_array_object{0};
    GLuint vertex_buffer_object{0};

    glGenVertexArrays(1, &vertex_array_object);
    glGenBuffers(1, &vertex_buffer_object);

    glBindVertexArray(vertex_array_object);
    glBindBuffer(GL_ARRAY_BUFFER, vertex_buffer_object);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices.size() * sizeof(float)),
                 vertices.data(), GL_STATIC_DRAW);

    constexpr GLsizei vertex_stride{5 * static_cast<GLsizei>(sizeof(float))};
    constexpr auto texture_coord_offset{3 * sizeof(float)};

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, vertex_stride, nullptr);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, vertex_stride,
                          reinterpret_cast<const void*>(texture_coord_offset));
    glEnableVertexAttribArray(1);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    glUseProgram(shader_program);

    const GLint texture_uniform{glGetUniformLocation(shader_program, "texture1")};
    const GLint model_uniform{glGetUniformLocation(shader_program, "model")};
    const GLint view_uniform{glGetUniformLocation(shader_program, "view")};
    const GLint projection_uniform{glGetUniformLocation(shader_program, "projection")};
    if (texture_uniform == -1 || model_uniform == -1 || view_uniform == -1 ||
        projection_uniform == -1) {
        std::cerr << "Failed to find required shader uniforms\n";
        glDeleteBuffers(1, &vertex_buffer_object);
        glDeleteVertexArrays(1, &vertex_array_object);
        glDeleteTextures(1, &texture);
        glDeleteProgram(shader_program);
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_FAILURE;
    }

    glUniform1i(texture_uniform, 0);

    constexpr std::array titles{
        window_title,
        "OpenGL Lab - Camera: orbit [Space]",
        "OpenGL Lab - Camera: keyboard, distance per frame [Space]",
        "OpenGL Lab - Camera: keyboard, speed per second [Space]",
    };
    std::size_t mode{0U};
    bool space_was_down{false};

    // GLFW: 计时的起点设在资源准备完成后，首帧不会把加载时间算成移动时间。
    double last_frame_time{glfwGetTime()};
    while (glfwWindowShouldClose(window) == GLFW_FALSE) {
        const double current_frame_time{glfwGetTime()};
        const float delta_time{static_cast<float>(current_frame_time - last_frame_time)};
        last_frame_time = current_frame_time;

        const bool space_down{glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS};
        if (!std::exchange(space_was_down, space_down) && space_down) {
            mode = (mode + 1U) % titles.size();
            // Camera: 从同一机位比较各案例，也重置首次鼠标位置的基准。
            scene_camera = Camera{};
            const bool use_mouse{mode == 0U};
            glfwSetCursorPosCallback(window, use_mouse ? mouse_callback : nullptr);
            glfwSetScrollCallback(window, use_mouse ? scroll_callback : nullptr);
            glfwSetInputMode(window, GLFW_CURSOR,
                             use_mouse ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
            // GLFW: 标题标出当前的观察或移动方式。
            glfwSetWindowTitle(window, titles[mode]);
        }
        const bool orbit{mode == 1U};
        const bool fixed_step{mode == 2U};
        float camera_step{camera_speed_units_per_second * delta_time};
        if (fixed_step) {
            camera_step = 0.05F;
        }
        process_input(window, scene_camera, orbit ? 0.0F : camera_step);

        glClearColor(0.05F, 0.07F, 0.11F, 1.0F);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        const glm::mat4 view{orbit ? orbit_view_matrix(current_frame_time)
                                   : scene_camera.view_matrix()};
        const glm::mat4 projection{glm::perspective(glm::radians(scene_camera.vertical_fov()),
                                                    framebuffer_aspect, 0.1F, 100.0F)};

        glUseProgram(shader_program);
        glUniformMatrix4fv(view_uniform, 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(projection_uniform, 1, GL_FALSE, glm::value_ptr(projection));

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texture);
        glBindVertexArray(vertex_array_object);

        for (std::size_t index{0}; index < cube_positions.size(); ++index) {
            glm::mat4 model{1.0F};
            model = glm::translate(model, cube_positions[index]);
            const float angle{20.0F * static_cast<float>(index)};
            model = glm::rotate(model, glm::radians(angle), glm::vec3{1.0F, 0.3F, 0.5F});

            glUniformMatrix4fv(model_uniform, 1, GL_FALSE, glm::value_ptr(model));
            glDrawArrays(GL_TRIANGLES, 0, 36);
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteBuffers(1, &vertex_buffer_object);
    glDeleteVertexArrays(1, &vertex_array_object);
    glDeleteTextures(1, &texture);
    glDeleteProgram(shader_program);

    glfwDestroyWindow(window);
    glfwTerminate();

    return EXIT_SUCCESS;
}
