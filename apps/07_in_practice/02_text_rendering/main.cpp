/**
 * @file main.cpp
 * @brief 第 07 章 · 文本渲染。比较图集、基线排版与逐字形混合。
 * @details 只处理本例的可打印 ASCII，FreeType 在初始化时生成 48 像素字形。
 */
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include <glad/glad.h>

#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <ft2build.h>
#include FT_FREETYPE_H

#ifndef OPENGL_LAB_ASSET_ROOT
#define OPENGL_LAB_ASSET_ROOT "."
#endif

namespace {
/** @brief 正射投影使用固定画布，调整窗口时只改变视口。 */
constexpr int window_width{800};
constexpr int window_height{600};

/** @brief xy 是画布坐标，zw 是字形在纹理上的坐标。 */
constexpr const char* vertex_shader_source{R"glsl(#version 330 core
layout (location = 0) in vec4 a_vertex;
out vec2 tex_coord;
uniform mat4 projection;

void main() {
    gl_Position = projection * vec4(a_vertex.xy, 0.0, 1.0);
    tex_coord = a_vertex.zw;
}
)glsl"};

/** @brief 非预乘输出。关闭混合后连覆盖率为零的地方也会写入文字颜色。 */
constexpr const char* fragment_shader_source{R"glsl(#version 330 core
in vec2 tex_coord;
out vec4 frag_color;
uniform sampler2D text;
uniform vec3 text_color;

void main() {
    float coverage = texture(text, tex_coord).r;
    frag_color = vec4(text_color, coverage);
}
)glsl"};

#ifdef GLAD_DEBUG
/** @brief 由应用在上传和绘制后检查错误，避免调试加载器提前读走错误。 */
void leave_errors_pending(const char*, void*, int, ...) {}
#endif

/** @brief 编译单个着色阶段，失败时打印日志并返回 0。 */
GLuint compile_shader(GLenum shader_type, const char* source) {
    // OpenGL: 创建对应阶段的着色器对象。
    const GLuint shader{glCreateShader(shader_type)};
    if (!shader) {
        std::cerr << "Cannot create shader\n";
        return 0U;
    }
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

/** @brief 链接一对着色器，调用方负责释放成功返回的句柄。 */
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
    if (!shader_program) {
        glDeleteShader(vertex_shader);
        glDeleteShader(fragment_shader);
        return 0U;
    }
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

/** @brief 初始化时就检查位置，避免把缺少的 uniform 误当作有效输入。 */
GLint location(GLuint program, const char* name) {
    // OpenGL: 位置只属于本次成功链接的程序。
    const GLint value{glGetUniformLocation(program, name)};
    if (value < 0) {
        throw std::runtime_error{std::string{"Inactive uniform: "} + name};
    }
    return value;
}

/** @brief 缓存独立纹理、像素度量和同一字形在图集内的 UV 边界。 */
struct character {
    GLuint texture{};
    glm::ivec2 size{};
    glm::ivec2 bearing{};
    FT_Pos advance{};  // 26.6 定点数，单位是 1/64 像素
    glm::vec4 uv{};    // 左、上、右、下
};
using character_map = std::map<unsigned char, character>;

/** @brief 先释放字体面，再释放它所属的库。加载中途出错也走同一路径。 */
struct font {
    FT_Library library{};
    FT_Face face{};
    font() = default;
    font(const font&) = delete;
    font& operator=(const font&) = delete;

    ~font() {
        if (face)
            FT_Done_Face(face);
        if (library)
            FT_Done_FreeType(library);
    }
};

/** @brief 纹理和缓冲在窗口销毁之前统一回收，包括初始化中途失败的情形。 */
struct renderer {
    character_map characters;
    GLuint atlas{};
    GLuint guide{};
    GLuint program{};
    GLuint vao{};
    GLuint vbo{};
    GLint color_location{-1};
    renderer() = default;
    renderer(const renderer&) = delete;
    renderer& operator=(const renderer&) = delete;

    ~renderer() {
        // OpenGL: 删除独立字形和共享图集，空格对应的零句柄会被忽略。
        for (const auto& entry : characters)
            glDeleteTextures(1, &entry.second.texture);
        glDeleteTextures(1, &atlas);
        glDeleteTextures(1, &guide);
        // OpenGL: 先释放记录属性引用的 VAO，再释放动态 VBO。
        glDeleteVertexArrays(1, &vao);
        glDeleteBuffers(1, &vbo);
        // OpenGL: 解除当前绑定，让程序对象能在当前上下文中释放。
        glUseProgram(0U);
        glDeleteProgram(program);
    }
};

/** @brief 仅在上传紧密排列的单通道位图期间改变行对齐。 */
struct unpack_scope {
    GLint previous{};
    unpack_scope() {
        // OpenGL: 保存调用前的解包状态，不能假定调用方一定使用默认值。
        glGetIntegerv(GL_UNPACK_ALIGNMENT, &previous);
        // OpenGL: 下一行从紧挨上一行的字节开始。
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    }
    ~unpack_scope() {
        glPixelStorei(GL_UNPACK_ALIGNMENT, previous);
    }
};

/** @brief 每个 texel 存一个归一化覆盖率。句柄直接写入资源所有者。 */
void upload(GLuint& texture, int width, int height, const unsigned char* pixels) {
    // OpenGL: 分配名称并绑定为二维纹理。
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    // OpenGL: 输入的单字节红色通道存入 R8，行对齐由调用方设置。
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, width, height, 0, GL_RED, GL_UNSIGNED_BYTE, pixels);
    // OpenGL: 边缘不重复，缩小时只用第 0 级。
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    // OpenGL: 上传出错时停止构建缓存，避免把不完整纹理交给绘制阶段。
    if (glGetError() != GL_NO_ERROR || !texture) {
        throw std::runtime_error{"Cannot upload glyph coverage"};
    }
}

/** @brief 把可打印 ASCII 排成 16 列，每格边缘至少留一个透明 texel。 */
constexpr int cell_size{64};
constexpr int atlas_width{16 * cell_size};
constexpr int atlas_height{6 * cell_size};

/** @brief 复制字形槽内容，下一次 FT_Load_Char 会覆盖该槽。 */
void cache_glyph(character& ch, unsigned char code, FT_GlyphSlot slot,
                 std::vector<unsigned char>& atlas) {
    const FT_Bitmap& bitmap{slot->bitmap};
    ch.bearing = {slot->bitmap_left, slot->bitmap_top};
    ch.advance = slot->advance.x;
    if (bitmap.width == 0U || bitmap.rows == 0U)
        return;  // 空格只推进笔尖
    if (!bitmap.buffer || bitmap.pixel_mode != FT_PIXEL_MODE_GRAY || bitmap.num_grays != 256U ||
        bitmap.width > cell_size - 2U || bitmap.rows > cell_size - 2U ||
        bitmap.pitch < static_cast<int>(bitmap.width)) {
        throw std::runtime_error{"Expected a top-down grayscale glyph that fits the atlas"};
    }
    const int width{static_cast<int>(bitmap.width)};
    const int height{static_cast<int>(bitmap.rows)};
    ch.size = {width, height};
    const int x{(code - 32) % 16 * cell_size + (cell_size - width) / 2};
    const int y{(code - 32) / 16 * cell_size + (cell_size - height) / 2};
    std::vector<unsigned char> pixels(static_cast<std::size_t>(width * height));
    for (int row{0}; row < height; ++row) {
        // FreeType: pitch 含行末填充，上传前把每行有效字节紧密排好。
        const auto* src{bitmap.buffer + static_cast<std::ptrdiff_t>(row) * bitmap.pitch};
        std::copy_n(src, width, pixels.data() + row * width);
        std::copy_n(src, width, atlas.data() + (y + row) * atlas_width + x);
    }
    ch.uv = {static_cast<float>(x) / atlas_width, static_cast<float>(y) / atlas_height,
             static_cast<float>(x + width) / atlas_width,
             static_cast<float>(y + height) / atlas_height};
    upload(ch.texture, width, height, pixels.data());
}

/** @brief 先试载 X，再缓存示例用到的 ASCII 字形，最后生成整张图集。 */
void load_font(renderer& gpu) {
    font ft;
    const auto path{std::filesystem::path{OPENGL_LAB_ASSET_ROOT} / "fonts/lato/Lato-Regular.ttf"};
    if (FT_Init_FreeType(&ft.library) != 0) {
        throw std::runtime_error{"Cannot initialize FreeType"};
    }
    if (FT_New_Face(ft.library, path.string().c_str(), 0, &ft.face) != 0) {
        throw std::runtime_error{"Cannot load font: " + path.string()};
    }
    if (FT_Set_Pixel_Sizes(ft.face, 0U, 48U) != 0) {
        throw std::runtime_error{"Cannot set font size"};
    }
    if (FT_Load_Char(ft.face, 'X', FT_LOAD_RENDER) != 0) {
        throw std::runtime_error{"Cannot rasterize X"};
    }
    std::cout << "X: " << ft.face->glyph->bitmap.width << " x " << ft.face->glyph->bitmap.rows
              << ", advance " << ft.face->glyph->advance.x << "/64 px\n";

    const unpack_scope unpack;
    std::vector<unsigned char> atlas(atlas_width * atlas_height, 0U);
    for (unsigned char code{0U}; code < 128U; ++code) {
        if (code < 32U || code == 127U)
            continue;
        if (FT_Get_Char_Index(ft.face, code) == 0U ||
            FT_Load_Char(ft.face, code, FT_LOAD_RENDER) != 0) {
            throw std::runtime_error{"Cannot load ASCII " + std::to_string(code)};
        }
        cache_glyph(gpu.characters[code], code, ft.face->glyph, atlas);
    }
    upload(gpu.atlas, atlas_width, atlas_height, atlas.data());
    glBindTexture(GL_TEXTURE_2D, 0U);
}

/** @brief 两个三角形，每个顶点打包位置和纹理坐标。 */
using quad = std::array<float, 6 * 4>;

/** @brief 设置正射投影和纹理单元，保留可逐字形更新的顶点存储。 */
void setup(renderer& gpu) {
    gpu.program = create_shader_program(vertex_shader_source, fragment_shader_source);
    if (!gpu.program)
        throw std::runtime_error{"Cannot build text program"};
    glUseProgram(gpu.program);
    gpu.color_location = location(gpu.program, "text_color");
    // GLM/OpenGL: 左下角为原点，画布上一个单位在初始视口中对应一个像素。
    const glm::mat4 projection{glm::ortho(0.0F, 800.0F, 0.0F, 600.0F)};
    glUniformMatrix4fv(location(gpu.program, "projection"), 1, GL_FALSE,
                       glm::value_ptr(projection));
    // OpenGL: 采样器保存纹理单元编号，实际纹理随绘制切换。
    glActiveTexture(GL_TEXTURE0);
    glUniform1i(location(gpu.program, "text"), 0);

    // OpenGL: VAO 记录属性格式和提供数据的缓冲。
    glGenVertexArrays(1, &gpu.vao);
    glBindVertexArray(gpu.vao);
    // OpenGL: 预留一个四边形的动态存储，首次绘制时再填入数据。
    glGenBuffers(1, &gpu.vbo);
    glBindBuffer(GL_ARRAY_BUFFER, gpu.vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quad), nullptr, GL_DYNAMIC_DRAW);
    // OpenGL: 位置与纹理坐标连续存放，属性 0 一次读取四个 float。
    glEnableVertexAttribArray(0U);
    glVertexAttribPointer(0U, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), nullptr);
    if (glGetError() != GL_NO_ERROR)
        throw std::runtime_error{"Cannot set up text rendering"};
    load_font(gpu);
    // OpenGL: 单色参考线共用文字着色器，只需一个完全覆盖的 texel。
    const unsigned char solid{255U};
    upload(gpu.guide, 1, 1, &solid);
}

/** @brief 纹理第一行是位图顶部，因而上边两个顶点使用较小的 v。 */
void draw_quad(float x, float y, float w, float h, glm::vec4 uv) {
    const quad vertices{
        x, y + h, uv.x, uv.y, x,     y, uv.x, uv.w, x + w, y,     uv.z, uv.w,
        x, y + h, uv.x, uv.y, x + w, y, uv.z, uv.w, x + w, y + h, uv.z, uv.y,
    };
    // OpenGL: 更新已绑定的 VBO，沿用初始化时指定的布局。
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices.data());
    // OpenGL: 两个三角形共用当前纹理和颜色。
    glDrawArrays(GL_TRIANGLES, 0, 6);
}

enum class layout_mode { baseline, bottom, atlas };

/** @brief 从笔尖 (x, y) 开始排版。底边对齐仅用于演示错误效果。
 *  @pre 当前程序、VAO、VBO 和纹理单元由 setup 绑定，输入为可打印 ASCII。
 */
void render_text(const renderer& gpu, std::string_view text, float x, float y, float scale,
                 glm::vec3 color, layout_mode mode = layout_mode::baseline) {
    // OpenGL: 颜色属于整行文本，逐字形只需改变位置和采样区域。
    glUniform3fv(gpu.color_location, 1, glm::value_ptr(color));
    if (mode == layout_mode::atlas)
        glBindTexture(GL_TEXTURE_2D, gpu.atlas);
    for (const unsigned char code : text) {
        const character& ch{gpu.characters.at(code)};
        if (ch.texture) {
            const float xpos{x + ch.bearing.x * scale};
            const float ypos{y - (ch.size.y - ch.bearing.y) * scale};
            const float w{ch.size.x * scale};
            const float h{ch.size.y * scale};
            if (mode == layout_mode::atlas) {
                draw_quad(xpos, ypos, w, h, ch.uv);
            } else {
                glBindTexture(GL_TEXTURE_2D, ch.texture);
                draw_quad(xpos, mode == layout_mode::bottom ? y : ypos, w, h,
                          {0.0F, 0.0F, 1.0F, 1.0F});
            }
        }
        // FreeType: 先换算为像素再缩放，空格同样要推进笔尖。
        x += static_cast<float>(ch.advance) / 64.0F * scale;
    }
}

struct controls {
    int page{1};
    bool blend{true};
};

/** @brief 窗口标题始终显示当前案例及适用按键。 */
void update_title(GLFWwindow* window, const controls& input) {
    constexpr std::array titles{
        "Text Rendering | 1/3 Bitmap atlas | Space: next | Esc: exit",
        "Text Rendering | 2/3 Bottom vs baseline | Space: next | Esc: exit",
        "Text Rendering | 3/3 Blend ON [B] | Space: next | Esc: exit",
        "Text Rendering | 3/3 Blend OFF [B] | Space: next | Esc: exit",
    };
    // GLFW: 当前页的按键提示随切换同步刷新。
    glfwSetWindowTitle(window, titles[input.blend ? input.page - 1 : 3]);
}

/** @brief 只处理按下沿，防止长按连续翻页。 */
void on_key(GLFWwindow* window, int key, int, int action, int) {
    if (action != GLFW_PRESS)
        return;
    // GLFW: 取回当前窗口持有的翻页状态。
    auto& input{*static_cast<controls*>(glfwGetWindowUserPointer(window))};
    if (key == GLFW_KEY_ESCAPE) {
        // GLFW: 留给主循环退出并释放图形资源。
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    } else if (key == GLFW_KEY_SPACE) {
        input.page = input.page % 3 + 1;
        input.blend = true;
    } else if (key == GLFW_KEY_B && input.page == 3) {
        input.blend = !input.blend;
    }
    update_title(window, input);
}

/** @brief 三页依次展示整图和子区域、度量值的作用、原例与关闭混合后的四边形。 */
void render(const renderer& gpu, const controls& input) {
    // OpenGL: 清除整个帧缓冲，保持调整宽高比后的留边干净。
    glClearColor(0.055F, 0.085F, 0.13F, 1.0F);
    glClear(GL_COLOR_BUFFER_BIT);
    // OpenGL: 用片段的覆盖率在文字和现有背景之间插值。
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    const glm::vec3 cyan{0.32F, 0.82F, 0.96F};
    const glm::vec3 white{0.91F, 0.95F, 1.0F};
    if (input.page == 1) {
        render_text(gpu, "01    /    BITMAP ATLAS", 48.0F, 541.0F, 0.5F, cyan, layout_mode::atlas);
        glBindTexture(GL_TEXTURE_2D, gpu.atlas);
        glUniform3fv(gpu.color_location, 1, glm::value_ptr(white));
        draw_quad(48.0F, 240.0F, 704.0F, 264.0F, {0.0F, 0.0F, 1.0F, 1.0F});
        render_text(gpu, "OpenGL", 48.0F, 74.0F, 2.5F, cyan, layout_mode::atlas);
    } else if (input.page == 2) {
        render_text(gpu, "02    /    GLYPH METRICS", 48.0F, 541.0F, 0.5F, cyan);
        render_text(gpu, "Bottom aligned", 48.0F, 414.0F, 0.65F, white);
        render_text(gpu, "Baseline aligned", 436.0F, 414.0F, 0.65F, white);
        glBindTexture(GL_TEXTURE_2D, gpu.guide);
        const glm::vec3 gray{0.33F, 0.42F, 0.55F};
        glUniform3fv(gpu.color_location, 1, glm::value_ptr(gray));
        draw_quad(48.0F, 264.0F, 316.0F, 1.0F, {0.0F, 0.0F, 1.0F, 1.0F});
        draw_quad(436.0F, 264.0F, 316.0F, 1.0F, {0.0F, 0.0F, 1.0F, 1.0F});
        render_text(gpu, "Xgpq", 48.0F, 265.0F, 2.6F, {1.0F, 0.63F, 0.36F}, layout_mode::bottom);
        render_text(gpu, "Xgpq", 436.0F, 265.0F, 2.6F, cyan);
        render_text(gpu, "y", 48.0F, 118.0F, 0.65F, white);
        render_text(gpu, "y - (height - bearingY) * scale", 436.0F, 118.0F, 0.52F, white);
    } else {
        // OpenGL: 禁用混合后，覆盖率为零的片段也直接写入 RGB。
        if (!input.blend)
            glDisable(GL_BLEND);
        render_text(gpu, "This is sample text", 25.0F, 25.0F, 1.0F, {0.5F, 0.8F, 0.2F});
        render_text(gpu, "(C) LearnOpenGL.com", 540.0F, 570.0F, 0.5F, {0.3F, 0.7F, 0.9F});
    }
}

/** @brief 使用帧缓冲像素计算居中的 4:3 视口，静态画面收到事件才重绘。 */
void run(GLFWwindow* window) {
    renderer gpu;
    setup(gpu);
    controls input;
    // GLFW: 输入状态在整个事件循环期间有效。
    glfwSetWindowUserPointer(window, &input);
    glfwSetKeyCallback(window, on_key);
    update_title(window, input);
    // GLFW: 检查系统关闭请求和 Esc 设置的标志。
    while (!glfwWindowShouldClose(window)) {
        int width{}, height{};
        // GLFW: 高 DPI 屏幕的实际像素数可能与窗口大小不同。
        glfwGetFramebufferSize(window, &width, &height);
        const int unit{std::min(width / 4, height / 3)};
        if (unit > 0) {
            // OpenGL: 保持字形宽高比，不随窗口拉伸。
            glViewport((width - unit * 4) / 2, (height - unit * 3) / 2, unit * 4, unit * 3);
            render(gpu, input);
            if (glGetError() != GL_NO_ERROR)
                throw std::runtime_error{"Text drawing failed"};
            // GLFW: 提交完整的一帧。
            glfwSwapBuffers(window);
        }
        // GLFW: 等待输入或窗口大小变化，最小化时也不会忙等。
        glfwWaitEvents();
    }
}
}  // namespace

/** @brief 先建立当前上下文，再加载函数并进入教学案例。 */
int main() {
    // GLFW: 平台初始化成功后才能请求窗口。
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW\n";
        return EXIT_FAILURE;
    }
    // GLFW: 本例只使用 OpenGL 3.3 Core 和 GLSL 330。
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    // GLFW: 创建承载正射画布的窗口及上下文。
    GLFWwindow* window{
        glfwCreateWindow(window_width, window_height, "Text Rendering", nullptr, nullptr)};
    int result{EXIT_FAILURE};
    if (window) {
        // GLFW: 入口地址与当前线程上的上下文相关。
        glfwMakeContextCurrent(window);
        // GLAD: 加载本项目生成的 3.3 函数表。
        if (gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress)) &&
            GLAD_GL_VERSION_3_3) {
#ifdef GLAD_DEBUG
            // GLAD: 关闭默认后置错误查询，由应用检查上传和绘制结果。
            glad_set_post_callback(leave_errors_pending);
#endif
            try {
                run(window);
                result = EXIT_SUCCESS;
            } catch (const std::exception& error) {
                std::cerr << error.what() << '\n';
            }
        } else {
            std::cerr << "Cannot load OpenGL 3.3\n";
        }
        // GLFW: 此时 run 的局部资源已全部释放。
        glfwDestroyWindow(window);
    } else {
        std::cerr << "Cannot create OpenGL 3.3 Core window\n";
    }
    // GLFW: 最后释放平台资源。
    glfwTerminate();
    return result;
}
