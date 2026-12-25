/**
 * @file main.cpp
 * @brief 使用 model/view/projection 矩阵绘制多个带纹理立方体。
 *
 * @details
 * 本示例从平面矩形进入 3D 坐标系统：模型矩阵把物体放到世界中，
 * 观察矩阵表示相机所在的位置和朝向，投影矩阵把 3D 视锥体投影到裁剪空间。
 * 由于立方体存在前后遮挡，本章也首次启用深度测试。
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
constexpr const char* window_title{"OpenGL Lab - Coordinate Systems: ten cubes [Space]"};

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

struct stbi_image_deleter {
    void operator()(stbi_uc* data) const noexcept {
        stbi_image_free(data);
    }
};

using stbi_image_ptr = std::unique_ptr<stbi_uc, stbi_image_deleter>;

void framebuffer_size_callback(GLFWwindow*, int width, int height) {
    // OpenGL: glViewport 使用帧缓冲尺寸定义从 NDC 到窗口坐标的映射。
    glViewport(0, 0, width, height);
    if (width > 0 && height > 0) {
        framebuffer_aspect = static_cast<float>(width) / static_cast<float>(height);
    }
}

void process_input(GLFWwindow* window) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    }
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
 * @brief coordinate-systems 示例入口。
 *
 * @return 正常运行返回 EXIT_SUCCESS；资源创建失败返回 EXIT_FAILURE。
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

    constexpr std::array<float, 20> plane_vertices{
        -0.5F, -0.5F, 0.0F, 0.0F, 0.0F, 0.5F,  -0.5F, 0.0F, 1.0F, 0.0F,
        0.5F,  0.5F,  0.0F, 1.0F, 1.0F, -0.5F, 0.5F,  0.0F, 0.0F, 1.0F,
    };
    constexpr std::array<unsigned int, 6> plane_indices{0U, 1U, 2U, 2U, 3U, 0U};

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

    constexpr std::size_t plane_mesh{0U};
    constexpr std::size_t cube_mesh{1U};
    std::array<GLuint, 2> vertex_array_objects{};
    std::array<GLuint, 2> vertex_buffer_objects{};
    GLuint element_buffer_object{0U};

    glGenVertexArrays(static_cast<GLsizei>(vertex_array_objects.size()),
                      vertex_array_objects.data());
    glGenBuffers(static_cast<GLsizei>(vertex_buffer_objects.size()), vertex_buffer_objects.data());

    const auto configure_vertices = [&](std::size_t mesh, const auto& data) {
        glBindVertexArray(vertex_array_objects[mesh]);
        glBindBuffer(GL_ARRAY_BUFFER, vertex_buffer_objects[mesh]);
        glBufferData(GL_ARRAY_BUFFER, sizeof(data), data.data(), GL_STATIC_DRAW);

        constexpr GLsizei vertex_stride{5 * static_cast<GLsizei>(sizeof(float))};
        constexpr auto texture_coord_offset{3 * sizeof(float)};
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, vertex_stride, nullptr);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, vertex_stride,
                              reinterpret_cast<const void*>(texture_coord_offset));
        glEnableVertexAttribArray(1);
    };

    configure_vertices(cube_mesh, vertices);
    configure_vertices(plane_mesh, plane_vertices);
    // OpenGL: 平面的索引缓冲绑定保存在当前 VAO 中。
    glGenBuffers(1, &element_buffer_object);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, element_buffer_object);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(plane_indices), plane_indices.data(),
                 GL_STATIC_DRAW);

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
        glDeleteBuffers(1, &element_buffer_object);
        glDeleteBuffers(static_cast<GLsizei>(vertex_buffer_objects.size()),
                        vertex_buffer_objects.data());
        glDeleteVertexArrays(static_cast<GLsizei>(vertex_array_objects.size()),
                             vertex_array_objects.data());
        glDeleteTextures(1, &texture);
        glDeleteProgram(shader_program);
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_FAILURE;
    }

    glUniform1i(texture_uniform, 0);

    constexpr std::array titles{
        window_title,
        "OpenGL Lab - Coordinate Systems: tilted plane [Space]",
        "OpenGL Lab - Coordinate Systems: cube, depth off [Space]",
        "OpenGL Lab - Coordinate Systems: cube, depth on [Space]",
    };
    std::size_t mode{0U};
    bool space_was_down{false};
    while (glfwWindowShouldClose(window) == GLFW_FALSE) {
        process_input(window);
        const bool space_down{glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS};
        if (!std::exchange(space_was_down, space_down) && space_down) {
            mode = (mode + 1U) % titles.size();
            // GLFW: 标题标出当前几何和立方体的深度状态。
            glfwSetWindowTitle(window, titles[mode]);
        }
        const bool show_plane{mode == 1U};
        const bool show_single_cube{mode >= 2U};
        const bool use_depth{mode == 0U || mode == 3U};
        // OpenGL: 每个案例明确设置深度测试，避免继承上一案例的状态。
        if (use_depth) {
            glEnable(GL_DEPTH_TEST);
        } else {
            glDisable(GL_DEPTH_TEST);
        }

        glClearColor(0.06F, 0.08F, 0.12F, 1.0F);
        glClear(use_depth ? GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT : GL_COLOR_BUFFER_BIT);

        const glm::mat4 view{glm::translate(glm::mat4{1.0F}, glm::vec3{0.0F, 0.0F, -3.0F})};
        const glm::mat4 projection{
            glm::perspective(glm::radians(45.0F), framebuffer_aspect, 0.1F, 100.0F)};

        glUseProgram(shader_program);
        glUniformMatrix4fv(view_uniform, 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(projection_uniform, 1, GL_FALSE, glm::value_ptr(projection));

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texture);
        glBindVertexArray(vertex_array_objects[show_plane ? plane_mesh : cube_mesh]);

        if (show_plane) {
            const glm::mat4 model{
                glm::rotate(glm::mat4{1.0F}, glm::radians(-55.0F), glm::vec3{1.0F, 0.0F, 0.0F})};
            glUniformMatrix4fv(model_uniform, 1, GL_FALSE, glm::value_ptr(model));
            // OpenGL: 从平面 VAO 的 EBO 读取六个索引。
            glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(plane_indices.size()),
                           GL_UNSIGNED_INT, nullptr);
        } else if (show_single_cube) {
            // GLFW/GLM: 秒数乘以角速度得到绕斜轴旋转的弧度数。
            const float angle{static_cast<float>(glfwGetTime()) * glm::radians(50.0F)};
            const glm::mat4 model{glm::rotate(glm::mat4{1.0F}, angle, glm::vec3{0.5F, 1.0F, 0.0F})};
            glUniformMatrix4fv(model_uniform, 1, GL_FALSE, glm::value_ptr(model));
            // OpenGL: 每个面由两个三角形组成，共读取 36 个顶点。
            glDrawArrays(GL_TRIANGLES, 0, 36);
        } else {
            for (std::size_t index{0}; index < cube_positions.size(); ++index) {
                glm::mat4 model{1.0F};
                model = glm::translate(model, cube_positions[index]);
                const float angle{20.0F * static_cast<float>(index)};
                model = glm::rotate(model,
                                    glm::radians(angle) + static_cast<float>(glfwGetTime()) * 0.25F,
                                    glm::vec3{1.0F, 0.3F, 0.5F});

                // OpenGL: 每个立方体只改变 model uniform，VAO/VBO 和纹理都可以复用。
                glUniformMatrix4fv(model_uniform, 1, GL_FALSE, glm::value_ptr(model));
                glDrawArrays(GL_TRIANGLES, 0, 36);
            }
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteBuffers(1, &element_buffer_object);
    glDeleteBuffers(static_cast<GLsizei>(vertex_buffer_objects.size()),
                    vertex_buffer_objects.data());
    glDeleteVertexArrays(static_cast<GLsizei>(vertex_array_objects.size()),
                         vertex_array_objects.data());
    glDeleteTextures(1, &texture);
    glDeleteProgram(shader_program);

    glfwDestroyWindow(window);
    glfwTerminate();

    return EXIT_SUCCESS;
}
