/**
 * @file main.cpp
 * @brief 使用 stb_image 加载图片，演示纹理采样与混合。
 *
 * @details
 * 本示例加入 Element Buffer Object（EBO）、纹理坐标、2D Texture 和 sampler2D。
 * CPU 侧解码项目内的图片并上传像素，在窗口中切换环绕、过滤及组合效果。
 * 片段着色器根据插值后的纹理坐标采样图片颜色，并输出到默认帧缓冲。
 */

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>

#include <glad/glad.h>

#include <GLFW/glfw3.h>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

namespace {

constexpr int window_width{800};
constexpr int window_height{600};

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

#if !defined(OPENGL_LAB_ASSET_ROOT)
#define OPENGL_LAB_ASSET_ROOT "."
#endif

constexpr const char* vertex_shader_source{R"glsl(
#version 330 core
layout (location = 0) in vec3 a_pos;
layout (location = 1) in vec3 a_color;
layout (location = 2) in vec2 a_tex_coord;

out vec3 vertex_color;
out vec2 tex_coord;

void main()
{
    gl_Position = vec4(a_pos, 1.0);
    vertex_color = a_color;
    tex_coord = a_tex_coord;
}
)glsl"};

constexpr const char* single_fragment_shader_source{R"glsl(
#version 330 core
in vec2 tex_coord;
out vec4 frag_color;

uniform sampler2D texture1;

void main()
{
    frag_color = texture(texture1, tex_coord);
}
)glsl"};

constexpr const char* color_fragment_shader_source{R"glsl(
#version 330 core
in vec3 vertex_color;
in vec2 tex_coord;
out vec4 frag_color;

uniform sampler2D texture1;

void main()
{
    frag_color = texture(texture1, tex_coord) * vec4(vertex_color, 1.0);
}
)glsl"};

constexpr const char* blend_fragment_shader_source{R"glsl(
#version 330 core
in vec2 tex_coord;
out vec4 frag_color;

uniform sampler2D texture1;
uniform sampler2D texture2;

void main()
{
    frag_color = mix(texture(texture1, tex_coord), texture(texture2, tex_coord), 0.2);
}
)glsl"};

/** @brief 写入纹理对象的环绕及过滤参数。 */
struct TextureSampling {
    GLint wrap{GL_REPEAT};
    GLint min_filter{GL_LINEAR_MIPMAP_LINEAR};
    GLint mag_filter{GL_LINEAR};
};

/** @brief 描述各教学案例使用的图片、采样参数和着色器。 */
struct TextureDemo {
    std::string_view name;
    std::string_view image;
    const char* fragment_source{single_fragment_shader_source};
    TextureSampling sampling{};
    float texcoord_max{1.0F};
    bool triangle{false};
    std::string_view overlay{};
    bool flip_overlay{true};
};

constexpr std::string_view container_image{"getting_started/container.jpg"};
constexpr std::string_view face_image{"getting_started/awesomeface.png"};
constexpr std::string_view checker_image{"checker.ppm"};

constexpr TextureSampling independent_filters{.min_filter = GL_NEAREST, .mag_filter = GL_LINEAR};

constexpr std::array texture_demos{
    TextureDemo{.name = "checker", .image = checker_image},
    TextureDemo{.name = "textured-triangle", .image = "getting_started/wall.jpg", .triangle = true},
    TextureDemo{.name = "wrap-repeat", .image = container_image, .texcoord_max = 2.5F},
    TextureDemo{.name = "wrap-mirrored",
                .image = container_image,
                .sampling = {.wrap = GL_MIRRORED_REPEAT},
                .texcoord_max = 2.5F},
    TextureDemo{.name = "wrap-edge",
                .image = container_image,
                .sampling = {.wrap = GL_CLAMP_TO_EDGE},
                .texcoord_max = 2.5F},
    TextureDemo{.name = "wrap-border",
                .image = container_image,
                .sampling = {.wrap = GL_CLAMP_TO_BORDER},
                .texcoord_max = 2.5F},
    TextureDemo{.name = "filter-nearest",
                .image = checker_image,
                .sampling = {.min_filter = GL_NEAREST, .mag_filter = GL_NEAREST}},
    TextureDemo{
        .name = "filter-linear", .image = checker_image, .sampling = {.min_filter = GL_LINEAR}},
    TextureDemo{
        .name = "filter-mixed-magnify", .image = checker_image, .sampling = independent_filters},
    TextureDemo{.name = "filter-mixed-minify",
                .image = checker_image,
                .sampling = independent_filters,
                .texcoord_max = 137.5F},
    TextureDemo{.name = "minify-base",
                .image = container_image,
                .sampling = {.min_filter = GL_LINEAR},
                .texcoord_max = 17.5F},
    TextureDemo{.name = "minify-mipmap", .image = container_image, .texcoord_max = 17.5F},
    TextureDemo{.name = "single", .image = container_image},
    TextureDemo{
        .name = "color", .image = container_image, .fragment_source = color_fragment_shader_source},
    TextureDemo{.name = "blend-unflipped",
                .image = container_image,
                .fragment_source = blend_fragment_shader_source,
                .overlay = face_image,
                .flip_overlay = false},
    TextureDemo{.name = "blend",
                .image = container_image,
                .fragment_source = blend_fragment_shader_source,
                .overlay = face_image},
};

/** @brief 按名称定位内部案例，错误的案例名会导致编译失败。 */
consteval const TextureDemo& demo_named(std::string_view name) {
    return *std::ranges::find(texture_demos, name, &TextureDemo::name);
}

/** @brief 一页可显示一个案例，或在左右视口中显示两个案例。 */
struct texture_view {
    const TextureDemo& left;
    const TextureDemo* right{};
    const char* title;
};

constexpr std::array coordinates_views{
    texture_view{.left = demo_named("textured-triangle"),
                 .title = "Textures | 1 Coordinates: Brick triangle | 1-5 Group, Space Next"},
    texture_view{.left = demo_named("checker"),
                 .title = "Textures | 1 Coordinates: Checker rectangle | 1-5 Group, Space Next"},
};
constexpr std::array wrapping_views{
    texture_view{demo_named("wrap-repeat"), &demo_named("wrap-mirrored"),
                 "Textures | 2 Wrapping: Repeat (L) / Mirror (R) | 1-5 Group, Space Next"},
    texture_view{demo_named("wrap-edge"), &demo_named("wrap-border"),
                 "Textures | 2 Wrapping: Edge (L) / Border (R) | 1-5 Group, Space Next"},
};
constexpr std::array filtering_views{
    texture_view{demo_named("filter-nearest"), &demo_named("filter-linear"),
                 "Textures | 3 Filtering: Nearest (L) / Linear (R) | 1-5 Group, Space Next"},
    texture_view{demo_named("filter-mixed-magnify"), &demo_named("filter-mixed-minify"),
                 "Textures | 3 Filtering: Magnify (L) / Minify (R) | 1-5 Group, Space Next"},
    texture_view{demo_named("minify-base"), &demo_named("minify-mipmap"),
                 "Textures | 3 Filtering: Base (L) / Mipmap (R) | 1-5 Group, Space Next"},
};
constexpr std::array application_views{
    texture_view{.left = demo_named("single"),
                 .title = "Textures | 4 Application: Single texture | 1-5 Group, Space Next"},
    texture_view{demo_named("single"), &demo_named("color"),
                 "Textures | 4 Application: Texture (L) / Tinted (R) | 1-5 Group, Space Next"},
};
constexpr std::array blend_views{
    texture_view{demo_named("blend-unflipped"), &demo_named("blend"),
                 "Textures | 5 Units: Unflipped (L) / Flipped (R) | 1-5 Group, Space Next"},
    texture_view{.left = demo_named("blend"),
                 .title = "Textures | 5 Units: Blended texture | 1-5 Group, Space Next"},
};

constexpr std::array<std::span<const texture_view>, 5> texture_groups{
    coordinates_views, wrapping_views, filtering_views, application_views, blend_views,
};

/** @brief 当前窗口选择的类别和该类别中的一页。 */
struct selection {
    std::size_t group{};
    std::size_t page{};
};

/**
 * @brief 用数字键选择类别，或用空格循环当前类别。
 * @pre 窗口用户指针已关联当前选择。
 */
void key_callback(GLFWwindow* window, int key, int, int action, int) {
    if (action != GLFW_PRESS) {
        return;
    }
    // GLFW: 从窗口取回选择，只在按下时更新，跳过重复按键事件。
    auto& selected{*static_cast<selection*>(glfwGetWindowUserPointer(window))};
    if (key >= GLFW_KEY_1 && key <= GLFW_KEY_5) {
        selected.group = static_cast<std::size_t>(key - GLFW_KEY_1);
        selected.page = 0U;
    } else if (key == GLFW_KEY_SPACE) {
        selected.page = (selected.page + 1U) % texture_groups[selected.group].size();
    }
}

/**
 * @brief stb_image 返回内存的释放器。
 *
 * @details
 * `stbi_load` 分配的内存必须用 `stbi_image_free` 释放。把它包进 unique_ptr
 * 可以避免在早返回或错误路径中忘记释放图片数据。
 */
struct stbi_image_deleter {
    void operator()(stbi_uc* data) const noexcept {
        stbi_image_free(data);
    }
};

using stbi_image_ptr = std::unique_ptr<stbi_uc, stbi_image_deleter>;

/**
 * @brief 处理退出输入。
 *
 * @param window 需要查询键盘状态的 GLFW 窗口。
 */
void process_input(GLFWwindow* window) {
    // GLFW: 退出使用键盘状态，案例切换使用单次按下事件。
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    }
}

/**
 * @brief 编译指定阶段的 GLSL shader。
 *
 * @param shader_type OpenGL shader 阶段枚举。
 * @param source 以 null 结尾的 GLSL 源码。
 *
 * @return 编译成功返回 shader handle；失败返回 0 并输出驱动日志。
 */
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

/**
 * @brief 链接一个包含顶点阶段和片段阶段的 Shader Program。
 *
 * @param fragment_source 当前案例使用的片段着色器源码。
 * @return 链接成功返回 Program handle；失败返回 0。
 */
GLuint create_shader_program(const char* fragment_source) {
    const GLuint vertex_shader{compile_shader(GL_VERTEX_SHADER, vertex_shader_source)};
    if (vertex_shader == 0U) {
        return 0U;
    }

    const GLuint fragment_shader{compile_shader(GL_FRAGMENT_SHADER, fragment_source)};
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

/**
 * @brief 解析本示例使用的纹理文件路径。
 *
 * @param image 相对于 assets/textures 的文件名。
 * @return 图像所在的路径字符串。
 */
std::string texture_path(std::string_view image) {
    std::filesystem::path path{OPENGL_LAB_ASSET_ROOT};
    path /= "textures";
    path /= image;
    return path.generic_string();
}

/**
 * @brief 加载图片并创建 OpenGL 2D Texture。
 *
 * @param image 相对于 assets/textures 的文件名。
 * @param sampling 要设置的纹理参数。
 * @param flip_image 是否反转加载后的行顺序。
 * @return 成功时返回纹理对象名，失败时返回 0。
 *
 * @pre GLAD 已初始化，且当前线程有有效 OpenGL 上下文。
 */
GLuint create_texture(std::string_view image, TextureSampling sampling, bool flip_image) {
    const std::string path{texture_path(image)};

    int width{0};
    int height{0};
    int channel_count{0};

    // stb_image: 本例约定 t=0 对应图片底边，混合案例可对照未翻转的笑脸。
    stbi_set_flip_vertically_on_load(flip_image ? 1 : 0);
    stbi_image_ptr image_data{
        stbi_load(path.c_str(), &width, &height, &channel_count, 0),
    };

    if (image_data == nullptr) {
        std::cerr << "Failed to load texture: " << path << '\n';
        return 0U;
    }

    if (channel_count < 1 || channel_count > 4) {
        std::cerr << "Unsupported channel count for texture: " << path << '\n';
        return 0U;
    }
    constexpr std::array<GLenum, 4> source_formats{GL_RED, GL_RG, GL_RGB, GL_RGBA};
    constexpr std::array<GLint, 4> internal_formats{GL_R8, GL_RG8, GL_RGB8, GL_RGBA8};
    const auto format_index{static_cast<std::size_t>(channel_count - 1)};

    GLuint texture{0};
    // OpenGL: 生成一个对象名，第一次绑定确定它的纹理目标。
    glGenTextures(1, &texture);
    if (texture == 0U) {
        std::cerr << "Failed to create texture: " << path << '\n';
        return 0U;
    }

    // OpenGL: 纹理对象的参数和像素数据都写入当前绑定到 GL_TEXTURE_2D 的对象。
    glBindTexture(GL_TEXTURE_2D, texture);

    // OpenGL: wrap 参数决定纹理坐标超出 0..1 时如何取样。
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, sampling.wrap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, sampling.wrap);
    if (sampling.wrap == GL_CLAMP_TO_BORDER) {
        constexpr std::array<float, 4> border_color{1.0F, 1.0F, 0.0F, 1.0F};
        // OpenGL: 当过滤需要纹理范围外的样本时，使用这组 RGBA 值。
        glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, border_color.data());
    }

    // OpenGL: filter 参数决定纹理放大/缩小时如何从相邻像素插值。
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, sampling.min_filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, sampling.mag_filter);

    GLint previous_unpack_alignment{};
    // OpenGL: 保存对齐状态，再按 stb_image 紧密排列的行读取像素数据。
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &previous_unpack_alignment);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    // OpenGL: glTexImage2D 把 CPU 内存中的像素上传到 GPU 纹理存储。
    glTexImage2D(GL_TEXTURE_2D, 0, internal_formats[format_index], width, height, 0,
                 source_formats[format_index], GL_UNSIGNED_BYTE, image_data.get());
    glPixelStorei(GL_UNPACK_ALIGNMENT, previous_unpack_alignment);

    // OpenGL: 从第 0 级生成 mip 链，缩小过滤设置决定采样是否访问这些级别。
    glGenerateMipmap(GL_TEXTURE_2D);

    // OpenGL: 调试回调已取走错误，改用它保留的状态。
#ifdef GLAD_DEBUG
    const GLenum error{api_error};
#else
    const GLenum error{glGetError()};
#endif
    // OpenGL: 上传或生成 mip 链失败时删除未完成的纹理，阻止继续绘制。
    if (error != GL_NO_ERROR) {
        std::cerr << "Failed to upload texture: " << path << " (OpenGL error " << error << ")\n";
        glDeleteTextures(1, &texture);
        return 0U;
    }

    return texture;
}

constexpr std::array<unsigned int, 6> indices{0U, 1U, 3U, 1U, 2U, 3U};

/** @brief 一个视口中的程序、纹理和顶点配置，随案例切换销毁。 */
struct texture_scene {
    GLuint shader_program{};
    std::array<GLuint, 2> textures{};
    GLuint vertex_array_object{};
    GLuint vertex_buffer_object{};
    GLuint element_buffer_object{};
    bool triangle{false};

    texture_scene() = default;
    texture_scene(const texture_scene&) = delete;
    texture_scene& operator=(const texture_scene&) = delete;
    ~texture_scene();

    bool load(const TextureDemo& demo);
    void draw() const;
};

texture_scene::~texture_scene() {
    // OpenGL: 上下文仍处于当前状态，完整场景和初始化失败的部分资源都在这里回收。
    glDeleteBuffers(1, &element_buffer_object);
    glDeleteBuffers(1, &vertex_buffer_object);
    glDeleteVertexArrays(1, &vertex_array_object);
    glDeleteTextures(static_cast<GLsizei>(textures.size()), textures.data());
    glDeleteProgram(shader_program);
}

/** @brief 装配该案例的着色器、纹理和顶点数据。 */
bool texture_scene::load(const TextureDemo& demo) {
    triangle = demo.triangle;
    const bool use_overlay{!demo.overlay.empty()};
    shader_program = create_shader_program(demo.fragment_source);
    if (shader_program == 0U) {
        return false;
    }

    // OpenGL: uniform 位置属于已链接程序，更新时该程序必须是当前程序。
    glUseProgram(shader_program);
    const GLint texture_uniform{glGetUniformLocation(shader_program, "texture1")};
    const GLint overlay_uniform{use_overlay ? glGetUniformLocation(shader_program, "texture2")
                                            : -1};
    if (texture_uniform == -1 || (use_overlay && overlay_uniform == -1)) {
        std::cerr << "Failed to find required sampler uniforms\n";
        return false;
    }

    // OpenGL: sampler2D uniform 保存的是纹理单元编号，不是 texture object handle。
    glUniform1i(texture_uniform, 0);
    if (use_overlay) {
        glUniform1i(overlay_uniform, 1);
    }

    // OpenGL: 上传先选择单元 0，避免沿用上一画面留下的活动单元。
    glActiveTexture(GL_TEXTURE0);
    textures[0] = create_texture(demo.image, demo.sampling, true);
    if (textures[0] != 0U && use_overlay) {
        textures[1] = create_texture(demo.overlay, demo.sampling, demo.flip_overlay);
    }
    if (textures[0] == 0U || (use_overlay && textures[1] == 0U)) {
        return false;
    }

    // clang-format off
    const float uv_max{demo.texcoord_max};
    const std::array<float, 32> vertices{
        // 位置坐标          // 顶点颜色        // 纹理坐标
         0.5F,  0.5F, 0.0F,   1.0F, 0.0F, 0.0F,   uv_max, uv_max,
         0.5F, -0.5F, 0.0F,   0.0F, 1.0F, 0.0F,   uv_max, 0.0F,
        -0.5F, -0.5F, 0.0F,   0.0F, 0.0F, 1.0F,    0.0F, 0.0F,
        -0.5F,  0.5F, 0.0F,   1.0F, 1.0F, 0.0F,    0.0F, uv_max,
    };

    constexpr std::array<float, 24> triangle_vertices{
        // 位置坐标          // 顶点颜色        // 纹理坐标
        -0.5F, -0.5F, 0.0F,   1.0F, 1.0F, 1.0F,   0.0F, 0.0F,
         0.5F, -0.5F, 0.0F,   1.0F, 1.0F, 1.0F,   1.0F, 0.0F,
         0.0F,  0.5F, 0.0F,   1.0F, 1.0F, 1.0F,   0.5F, 1.0F,
    };

    // clang-format on

    // OpenGL: 每个场景保存各自的顶点布局，不受另一个视口切换影响。
    glGenVertexArrays(1, &vertex_array_object);
    glGenBuffers(1, &vertex_buffer_object);
    glBindVertexArray(vertex_array_object);

    glBindBuffer(GL_ARRAY_BUFFER, vertex_buffer_object);
    const float* vertex_data{demo.triangle ? triangle_vertices.data() : vertices.data()};
    const auto coordinate_count{demo.triangle ? triangle_vertices.size() : vertices.size()};
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(coordinate_count * sizeof(float)),
                 vertex_data, GL_STATIC_DRAW);

    if (!demo.triangle) {
        glGenBuffers(1, &element_buffer_object);
        // OpenGL: EBO 保存顶点索引，让两个三角形可以复用矩形的四个顶点。
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, element_buffer_object);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                     static_cast<GLsizeiptr>(indices.size() * sizeof(unsigned int)), indices.data(),
                     GL_STATIC_DRAW);
    }

    constexpr GLsizei vertex_stride{8 * static_cast<GLsizei>(sizeof(float))};
    constexpr auto color_offset{3 * sizeof(float)};
    constexpr auto texture_coord_offset{6 * sizeof(float)};

    // OpenGL: 三个属性交错保存在 VBO 中，跨过完整的一条记录才是下一个顶点。
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, vertex_stride, nullptr);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, vertex_stride,
                          reinterpret_cast<const void*>(color_offset));
    glEnableVertexAttribArray(1);

    // OpenGL: attribute 2 提供两个纹理坐标分量，光栅化时插值后交给片段着色器。
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, vertex_stride,
                          reinterpret_cast<const void*>(texture_coord_offset));
    glEnableVertexAttribArray(2);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    return true;
}

/** @brief 在当前视口绘制该案例，重设它依赖的程序和纹理状态。 */
void texture_scene::draw() const {
    glUseProgram(shader_program);
    // OpenGL: 在当前视口绘制前恢复该案例的纹理单元绑定。
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textures[0]);
    if (textures[1] != 0U) {
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, textures[1]);
    }

    glBindVertexArray(vertex_array_object);

    if (triangle) {
        // OpenGL: 砖墙三角形直接按顺序读取三个顶点。
        glDrawArrays(GL_TRIANGLES, 0, 3);
    } else {
        // OpenGL: 索引绘制会读取当前 VAO 记录的 GL_ELEMENT_ARRAY_BUFFER。
        glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indices.size()), GL_UNSIGNED_INT,
                       nullptr);
    }
}

/** @brief 处理选择并绘制。返回前释放场景，保持清理时上下文仍有效。 */
int run(GLFWwindow* window, const selection& selected) {
    std::optional<texture_scene> left;
    std::optional<texture_scene> right;
    const texture_view* loaded_view{nullptr};

    while (glfwWindowShouldClose(window) == GLFW_FALSE) {
        process_input(window);
        const texture_view& view{texture_groups[selected.group][selected.page]};
        if (loaded_view != &view) {
            right.reset();
            if (!left.emplace().load(view.left)) {
                return EXIT_FAILURE;
            }
            if (view.right != nullptr && !right.emplace().load(*view.right)) {
                return EXIT_FAILURE;
            }
            loaded_view = &view;
            // GLFW: 标题列出当前案例，成对画面按左、右顺序标记。
            glfwSetWindowTitle(window, view.title);
        }

        int width{};
        int height{};
        // GLFW: 读取实际帧缓冲像素尺寸，窗口缩放后重新计算视口。
        glfwGetFramebufferSize(window, &width, &height);

        glClearColor(0.08F, 0.10F, 0.14F, 1.0F);
        glClear(GL_COLOR_BUFFER_BIT);

        if (right) {
            if (width >= 2 && height >= 2) {
                const int pane_width{width / 2};
                const int pane_height{height / 2};
                const int pane_y{(height - pane_height) / 2};
                // OpenGL: 用等尺寸视口绘制对照，缩放两个轴以维持画面比例。
                glViewport(0, pane_y, pane_width, pane_height);
                left->draw();
                glViewport(width - pane_width, pane_y, pane_width, pane_height);
                right->draw();
            }
        } else if (width > 0 && height > 0) {
            glViewport(0, 0, width, height);
            left->draw();
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    return EXIT_SUCCESS;
}

}  // namespace

/** @brief 初始化窗口与上下文，再运行纹理教程。 */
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

    GLFWwindow* window = glfwCreateWindow(window_width, window_height,
                                          texture_groups.front().front().title, nullptr, nullptr);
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

    selection selected{};
    // GLFW: 只借用选择的地址。窗口在 selected 离开作用域前销毁。
    glfwSetWindowUserPointer(window, &selected);
    glfwSetKeyCallback(window, key_callback);
    const int result{run(window, selected)};
    glfwDestroyWindow(window);
    glfwTerminate();
    return result;
}
