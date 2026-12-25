/**
 * @file main.cpp
 * @brief 第 07 章 · 关卡。将文本矩阵转换为砖块并控制挡板。
 * @details 四份独立布局和一份 3×6 示例共用精灵渲染器，重读失败保留原关卡。
 */
#include <algorithm>
#include <array>
#include <charconv>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include <glad/glad.h>

#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#ifndef OPENGL_LAB_ASSET_ROOT
#define OPENGL_LAB_ASSET_ROOT "."
#endif
#ifndef OPENGL_LAB_SHADER_DIR
#define OPENGL_LAB_SHADER_DIR "."
#endif

namespace {
/** @brief 游戏逻辑坐标取初始窗口尺寸，像素视口随帧缓冲调整。 */
constexpr int window_width{800};
constexpr int window_height{600};

#ifdef GLAD_DEBUG
/** @brief 保留错误供资源上传和主循环检查。 */
void leave_errors_pending(const char*, void*, int, ...) {}
#endif

/** @brief 保留 GLSL 行边界，以便编译日志中的行号能定位到源文件。 */
std::string read_source(const std::filesystem::path& path) {
    // Windows: 用二进制模式读取，避免 Ctrl+Z 被当成文件结尾。
    std::ifstream input{path, std::ios::binary};
    if (!input.is_open()) {
        throw std::runtime_error{"Cannot open shader: " + path.string()};
    }
    std::string source;
    std::string line;
    std::size_t line_number{};
    while (std::getline(input, line)) {
        ++line_number;
        // OpenGL: glShaderSource 使用零结尾字符串，内嵌 NUL 会截断后面的源码。
        if (line.contains('\0') || line.contains('\x1A')) {
            throw std::runtime_error{path.string() + ": invalid shader byte at line " +
                                     std::to_string(line_number)};
        }
        if (line.ends_with('\r'))
            line.pop_back();
        source += line;
        source += '\n';
    }
    if (input.bad() || !input.eof() || source.empty()) {
        throw std::runtime_error{"Empty or unreadable shader: " + path.string()};
    }
    return source;
}

/** @brief 管理链接后的程序。输入是已读入内存的着色器源码。 */
class shader {
public:
    shader(const std::string& vertex, const std::string& fragment, const char* geometry) {
        // OpenGL: 先创建程序，任一阶段编译失败时连同已附加的阶段一并释放。
        program = glCreateProgram();
        if (!program)
            throw std::runtime_error{"Cannot create program"};
        try {
            attach(GL_VERTEX_SHADER, vertex.c_str());
            attach(GL_FRAGMENT_SHADER, fragment.c_str());
            if (geometry)
                attach(GL_GEOMETRY_SHADER, geometry);
            // OpenGL: 链接时检查各阶段之间的接口。
            glLinkProgram(program);
            GLint linked{};
            // OpenGL: 链接失败需要单独查询状态和日志。
            glGetProgramiv(program, GL_LINK_STATUS, &linked);
            if (linked != GL_TRUE) {
                std::array<char, 2048> log{};
                // OpenGL: 提供链接器的诊断信息。
                glGetProgramInfoLog(program, static_cast<GLsizei>(log.size()), nullptr, log.data());
                throw std::runtime_error{std::string{"Link failed: "} + log.data()};
            }
        } catch (...) {
            // OpenGL: 构造失败时不会调用本对象的析构函数。
            glDeleteProgram(program);
            throw;
        }
    }

    shader(const shader&) = delete;
    shader& operator=(const shader&) = delete;
    ~shader() {
        glDeleteProgram(program);
    }

    /** @brief 后续的 glUniform 和绘制使用该程序。 */
    void use() const {
        // OpenGL: 选择当前上下文的活动程序。
        glUseProgram(program);
    }

    /** @brief 链接成功后取得活动 uniform 位置，避免静默忽略错误的名称。 */
    GLint location(const char* name) const {
        // OpenGL: 位置只对这个程序的本次链接结果有效。
        const GLint value{glGetUniformLocation(program, name)};
        if (value == -1)
            throw std::runtime_error{std::string{"Inactive uniform: "} + name};
        return value;
    }

    /** @brief 设置采样器使用的纹理单元。调用前需要 use()。 */
    void set_integer(GLint position, int value) const {
        // OpenGL: 采样器保存单元编号，而非纹理对象名称。
        glUniform1i(position, value);
    }

    /** @brief 将 GLM 的列主序矩阵上传给当前程序。 */
    void set_matrix(GLint position, const glm::mat4& matrix) const {
        // GLM/OpenGL: GL_FALSE 表示不转置，矩阵在本次调用中被复制。
        glUniformMatrix4fv(position, 1, GL_FALSE, glm::value_ptr(matrix));
    }

    /** @brief 改变 RGB 乘数，透明度仍由纹理决定。 */
    void set_color(GLint position, const glm::vec3& color) const {
        // GLM/OpenGL: 上传一组连续的 RGB 分量。
        glUniform3fv(position, 1, glm::value_ptr(color));
    }

private:
    GLuint program{};

    void attach(GLenum stage, const char* source) const {
        // OpenGL: 每个着色阶段有独立的编译结果。
        const GLuint object{glCreateShader(stage)};
        if (!object)
            throw std::runtime_error{"Cannot create shader"};
        // OpenGL: 从以零结尾的字符串复制源码并请求编译。
        glShaderSource(object, 1, &source, nullptr);
        glCompileShader(object);
        GLint compiled{};
        // OpenGL: 编译状态与程序链接状态分开检查。
        glGetShaderiv(object, GL_COMPILE_STATUS, &compiled);
        if (compiled != GL_TRUE) {
            std::array<char, 2048> log{};
            // OpenGL: 先取出编译日志，再释放失败的阶段对象。
            glGetShaderInfoLog(object, static_cast<GLsizei>(log.size()), nullptr, log.data());
            glDeleteShader(object);
            throw std::runtime_error{"Compile failed at stage " + std::to_string(stage) + ": " +
                                     log.data()};
        }
        // OpenGL: 附加后标记删除，程序仍持有这个阶段直至解除附加。
        glAttachShader(program, object);
        glDeleteShader(object);
    }
};

/** @brief 独占二维纹理。传入的 RGBA 数据只需在构造期间有效。 */
class texture_2d {
public:
    texture_2d(int width, int height, const unsigned char* pixels) {
        // OpenGL: 创建纹理并将后续操作指向它。
        glGenTextures(1, &id);
        bind();
        // OpenGL: 每像素四字节，与本例的默认解包对齐一致。
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE,
                     pixels);
        // OpenGL: 只使用第 0 级，在图像边缘停止重复。
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        // OpenGL: 上传失败时回收名称，阻止资源进入缓存。
        if (glGetError() != GL_NO_ERROR || !id) {
            glDeleteTextures(1, &id);
            throw std::runtime_error{"Texture upload failed"};
        }
    }

    texture_2d(const texture_2d&) = delete;
    texture_2d& operator=(const texture_2d&) = delete;
    ~texture_2d() {
        glDeleteTextures(1, &id);
    }

    /** @brief 将二维纹理绑定到当前活动纹理单元。 */
    void bind() const {
        // OpenGL: 纹理目标与采样器类型要匹配。
        glBindTexture(GL_TEXTURE_2D, id);
    }

private:
    GLuint id{};
};

struct stbi_image_deleter {
    void operator()(stbi_uc* pixels) const {
        // stb_image: 上传完成或异常退出时归还解码缓冲。
        stbi_image_free(pixels);
    }
};

/** @brief 按名字缓存资源。生命周期限定在本次游戏及其当前上下文中。 */
class resource_manager {
public:
    /** @brief 首次请求时读文件、编译和链接。传入空指针可省略几何阶段。 */
    const shader& load_shader(const std::filesystem::path& vertex,
                              const std::filesystem::path& fragment,
                              const std::filesystem::path* geometry, const std::string& name) {
        if (const auto it{shaders.find(name)}; it != shaders.end())
            return it->second;
        const auto vs{read_source(vertex)};
        const auto fs{read_source(fragment)};
        const std::string gs{geometry ? read_source(*geometry) : ""};
        try {
            return shaders.try_emplace(name, vs, fs, geometry ? gs.c_str() : nullptr).first->second;
        } catch (const std::exception& error) {
            std::cerr << "Shader " << name << ": " << vertex << ", " << fragment;
            if (geometry)
                std::cerr << ", " << *geometry;
            std::cerr << '\n';
            throw;
        }
    }

    /** @brief 只读取已有程序，避免拼错名字时默认插入空对象。 */
    const shader& get_shader(const std::string& name) const {
        return shaders.at(name);
    }

    /** @brief 解码到统一的 RGBA 布局，同名纹理只上传一次。 */
    const texture_2d& load_texture(const std::filesystem::path& path, const std::string& name) {
        if (const auto it{textures.find(name)}; it != textures.end())
            return it->second;
        int width{}, height{};
        // stb_image: 统一输出四通道，保留精灵的透明边缘。
        const std::unique_ptr<stbi_uc, stbi_image_deleter> pixels{
            stbi_load(path.string().c_str(), &width, &height, nullptr, STBI_rgb_alpha)};
        if (!pixels)
            throw std::runtime_error{"Cannot decode texture: " + path.string()};
        try {
            return textures.try_emplace(name, width, height, pixels.get()).first->second;
        } catch (const std::exception& error) {
            throw std::runtime_error{path.string() + ": " + error.what()};
        }
    }

    /** @brief 取回已上传的纹理。 */
    const texture_2d& get_texture(const std::string& name) const {
        return textures.at(name);
    }

private:
    std::map<std::string, shader> shaders;
    std::map<std::string, texture_2d> textures;
};

/** @brief 精灵共享一套单位四边形和程序，每次绘制单独设置模型矩阵和颜色。 */
class sprite_renderer {
public:
    /** @brief 缓存 uniform 位置。资源管理器中的程序必须比渲染器活得久。 */
    explicit sprite_renderer(const shader& program);
    sprite_renderer(const sprite_renderer&) = delete;
    sprite_renderer& operator=(const sprite_renderer&) = delete;
    ~sprite_renderer();

    /**
     * @brief position 是旋转前的左上角。角度以度为单位，正角在画布上顺时针旋转。
     * @param pivot 相对于未旋转四边形的比例坐标，默认在中心。
     */
    void draw_sprite(const texture_2d& texture, glm::vec2 position, glm::vec2 size = {10.0F, 10.0F},
                     float degrees = 0.0F, glm::vec3 color = glm::vec3{1.0F},
                     glm::vec2 pivot = {0.5F, 0.5F}) const;

private:
    void init_render_data();

    const shader& program;
    const GLint model_location;
    const GLint color_location;
    GLuint quad_vao{};
    GLuint vbo{};
};

sprite_renderer::sprite_renderer(const shader& program)
    : program{program},
      model_location{program.location("model")},
      color_location{program.location("sprite_color")} {
    init_render_data();
}

sprite_renderer::~sprite_renderer() {
    // OpenGL: 先删除记录属性的 VAO，再释放它引用的顶点缓冲。
    glDeleteVertexArrays(1, &quad_vao);
    glDeleteBuffers(1, &vbo);
}

void sprite_renderer::init_render_data() {
    // OpenGL: 位置 xy 与纹理坐标 uv 共用属性 0，图片第一行对应左上方。
    // clang-format off
    constexpr std::array<float, 24> vertices{
        // x     y     u     v
        0.0F, 1.0F, 0.0F, 1.0F,
        1.0F, 0.0F, 1.0F, 0.0F,
        0.0F, 0.0F, 0.0F, 0.0F,

        0.0F, 1.0F, 0.0F, 1.0F,
        1.0F, 1.0F, 1.0F, 1.0F,
        1.0F, 0.0F, 1.0F, 0.0F,
    };
    // clang-format on

    // OpenGL: 创建本渲染器唯一的顶点数组和缓冲。
    glGenVertexArrays(1, &quad_vao);
    glGenBuffers(1, &vbo);
    // OpenGL: 单位四边形只上传一次，位置、大小和旋转由模型矩阵决定。
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices.data(), GL_STATIC_DRAW);
    // OpenGL: 在这个 VAO 中启用属性 0，记录它的格式和当前 VBO。
    glBindVertexArray(quad_vao);
    glEnableVertexAttribArray(0U);
    glVertexAttribPointer(0U, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), nullptr);
    glBindBuffer(GL_ARRAY_BUFFER, 0U);
    glBindVertexArray(0U);
    if (glGetError() != GL_NO_ERROR || !quad_vao || !vbo) {
        // OpenGL: 构造尚未完成，失败时需要就地清理。
        glDeleteVertexArrays(1, &quad_vao);
        glDeleteBuffers(1, &vbo);
        throw std::runtime_error{"Cannot initialize sprite vertex data"};
    }
}

void sprite_renderer::draw_sprite(const texture_2d& texture, glm::vec2 position, glm::vec2 size,
                                  float degrees, glm::vec3 color, glm::vec2 pivot) const {
    program.use();
    // GLM/OpenGL: 对列向量而言，最右侧的矩阵先作用。先缩放，再围绕指定点旋转，最后定位。
    const glm::vec2 origin{pivot * size};
    glm::mat4 model{1.0F};
    model = glm::translate(model, glm::vec3{position, 0.0F});
    model = glm::translate(model, glm::vec3{origin, 0.0F});
    model = glm::rotate(model, glm::radians(degrees), glm::vec3{0.0F, 0.0F, 1.0F});
    model = glm::translate(model, glm::vec3{-origin, 0.0F});
    model = glm::scale(model, glm::vec3{size, 1.0F});
    program.set_matrix(model_location, model);
    program.set_color(color_location, color);

    // OpenGL: image 采样器在初始化时已指向纹理单元 0。
    glActiveTexture(GL_TEXTURE0);
    texture.bind();
    glBindVertexArray(quad_vao);
    // OpenGL: 复用同样的六个顶点绘制两个三角形。
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0U);
}

/** @brief 砖块与挡板共用的位置、运动状态和绘制参数。纹理由资源管理器持有。 */
struct game_object {
    glm::vec2 position;
    glm::vec2 size;
    const texture_2d& sprite;
    glm::vec3 color{1.0F};
    bool solid{};
    bool destroyed{};
    glm::vec2 velocity{0.0F};
    float rotation{};

    /** @brief 沿用上一节的左上角定位及中心旋转。 */
    void draw(const sprite_renderer& renderer) const {
        renderer.draw_sprite(sprite, position, size, rotation, color);
    }
};

/** @brief 一行文本对应一行格子，包括没有砖块的空位。 */
using tile_grid = std::vector<std::vector<unsigned int>>;

/** @brief 只保留非空格子的对象。每个关卡独立记录砖块的销毁状态。 */
class game_level {
public:
    /** @brief 读取外部矩阵，成功后才替换旧关卡。 */
    void load(const std::filesystem::path& file, float width, float height,
              const resource_manager& resources);
    /** @brief 跳过已销毁的砖块。 */
    void draw(const sprite_renderer& renderer) const;
    /** @brief 只要还存在一块未销毁的可破坏砖，关卡就没有完成。 */
    bool is_completed() const;
    /** @brief 在碰撞章节之前，手动模拟击中一块或全部可破坏砖。 */
    void destroy(bool all);

private:
    void init(const tile_grid& tiles, float width, float height, const resource_manager& resources);
    std::vector<game_object> bricks;
};

void game_level::load(const std::filesystem::path& file, float width, float height,
                      const resource_manager& resources) {
    // Windows: 让解析器检查 Ctrl+Z，避免把文件前半段误当成完整关卡。
    std::ifstream input{file, std::ios::binary};
    if (!input)
        throw std::runtime_error{"Cannot open level: " + file.string()};
    tile_grid tiles;
    std::string line;
    while (std::getline(input, line)) {
        std::istringstream stream{line};
        std::vector<unsigned int> row;
        std::string token;
        while (stream >> token) {
            unsigned int code{};
            const auto* end{token.data() + token.size()};
            const auto result{std::from_chars(token.data(), end, code)};
            if (result.ec != std::errc{} || result.ptr != end) {
                throw std::runtime_error{file.string() + ": invalid tile at row " +
                                         std::to_string(tiles.size() + 1U) + ", column " +
                                         std::to_string(row.size() + 1U)};
            }
            row.push_back(code);
        }
        if (row.empty() || (!tiles.empty() && row.size() != tiles.front().size())) {
            throw std::runtime_error{file.string() + ": empty or uneven row " +
                                     std::to_string(tiles.size() + 1U)};
        }
        tiles.push_back(std::move(row));
    }
    if (input.bad() || !input.eof() || tiles.empty()) {
        throw std::runtime_error{"Empty or unreadable level: " + file.string()};
    }
    init(tiles, width, height, resources);
}

void game_level::init(const tile_grid& tiles, float width, float height,
                      const resource_manager& resources) {
    const float unit_width{width / static_cast<float>(tiles.front().size())};
    const float unit_height{height / static_cast<float>(tiles.size())};
    const glm::vec2 size{unit_width, unit_height};
    const auto& solid{resources.get_texture("block_solid")};
    const auto& block{resources.get_texture("block")};
    std::vector<game_object> next;
    for (std::size_t y{0U}; y < tiles.size(); ++y) {
        for (std::size_t x{0U}; x < tiles[y].size(); ++x) {
            const auto code{tiles[y][x]};
            if (code == 0U)
                continue;
            const glm::vec2 position{unit_width * static_cast<float>(x),
                                     unit_height * static_cast<float>(y)};
            if (code == 1U) {
                next.push_back({position, size, solid, {0.8F, 0.8F, 0.7F}, true});
                continue;
            }
            glm::vec3 color{1.0F};
            if (code == 2U)
                color = {0.2F, 0.6F, 1.0F};
            else if (code == 3U)
                color = {0.0F, 0.7F, 0.0F};
            else if (code == 4U)
                color = {0.8F, 0.8F, 0.4F};
            else if (code == 5U)
                color = {1.0F, 0.5F, 0.0F};
            next.push_back({position, size, block, color});
        }
    }
    bricks.swap(next);
}

void game_level::draw(const sprite_renderer& renderer) const {
    for (const auto& brick : bricks) {
        if (!brick.destroyed)
            brick.draw(renderer);
    }
}

bool game_level::is_completed() const {
    return std::none_of(bricks.begin(), bricks.end(),
                        [](const game_object& brick) { return !brick.solid && !brick.destroyed; });
}

void game_level::destroy(bool all) {
    for (auto& brick : bricks) {
        if (brick.solid || brick.destroyed)
            continue;
        brick.destroyed = true;
        if (!all)
            break;
    }
}

/** @brief 数字键对应四份关卡，最后一页单独演示正文开头的矩阵。 */
constexpr std::array level_files{"one.lvl", "two.lvl", "three.lvl", "four.lvl", "example.lvl"};
/** @brief 挡板尺寸以画布单位表示，速率为每秒移动的画布单位数。 */
const glm::vec2 player_size{100.0F, 20.0F};
constexpr float player_speed{500.0F};
const glm::vec2 player_start{(window_width - player_size.x) * 0.5F, window_height - player_size.y};

enum class paddle_mode { moving, hidden, fixed };

/** @brief 按键回调只记录动作，文件读取和 OpenGL 调用留在主循环。 */
struct controls {
    bool left{};
    bool right{};
    bool reload{};
    bool remove_one{};
    bool remove_all{};
    bool toggle_paddle{};
    std::optional<std::size_t> selection;
};

/** @brief 组织五个单幅场景，独立保存每个关卡的进度。 */
class game {
public:
    /** @brief 先加载程序和纹理，再建立引用它们的关卡与挡板。 */
    void init();
    /** @brief 用秒为单位的帧间隔计算水平位移。 */
    void process_input(float dt);
    /** @brief 按背景、砖块、挡板的顺序绘制。 */
    void render() const;
    /** @brief 只在关卡或演示状态发生变化时更新标题。 */
    void update_title(GLFWwindow* window);
    ~game() {
        glUseProgram(0U);
    }

    /** @brief 返回从零开始的关卡索引。 */
    std::size_t page_index() const {
        return current;
    }
    controls input;

private:
    void load_level(std::size_t index);
    bool example() const {
        return current == level_files.size() - 1U;
    }

    resource_manager resources;
    std::optional<sprite_renderer> renderer;
    std::array<game_level, level_files.size()> levels;
    std::size_t current{0U};
    std::optional<game_object> player;
    paddle_mode mode{paddle_mode::moving};
    bool reload_failed{};
    bool title_dirty{true};
};

void game::load_level(std::size_t index) {
    const auto path{std::filesystem::path{OPENGL_LAB_ASSET_ROOT} / "levels" / level_files[index]};
    levels[index].load(path, window_width, window_height * 0.5F, resources);
}

void game::init() {
    const std::filesystem::path dir{OPENGL_LAB_SHADER_DIR};
    const auto& program{
        resources.load_shader(dir / "sprite.vs", dir / "sprite.fs", nullptr, "sprite")};
    program.use();
    program.set_integer(program.location("image"), 0);
    program.set_matrix(program.location("projection"),
                       glm::ortho(0.0F, 800.0F, 600.0F, 0.0F, -1.0F, 1.0F));
    renderer.emplace(program);

    const auto dir_textures{std::filesystem::path{OPENGL_LAB_ASSET_ROOT} / "textures/in_practice"};
    resources.load_texture(dir_textures / "background.png", "background");
    resources.load_texture(dir_textures / "awesomeface.png", "face");
    resources.load_texture(dir_textures / "block.png", "block");
    resources.load_texture(dir_textures / "block_solid.png", "block_solid");
    for (std::size_t i{0U}; i < levels.size(); ++i)
        load_level(i);

    const auto& paddle{resources.load_texture(dir_textures / "paddle.png", "paddle")};
    player.emplace(game_object{player_start, player_size, paddle});
}

void game::render() const {
    if (!example()) {
        renderer->draw_sprite(resources.get_texture("background"), {0.0F, 0.0F},
                              {window_width, window_height});
    }
    levels[current].draw(*renderer);
    if (!example() && mode != paddle_mode::hidden)
        player->draw(*renderer);
}

void game::process_input(float dt) {
    if (input.selection) {
        current = *input.selection;
        input.selection.reset();
        mode = paddle_mode::moving;
        player->position = player_start;
        reload_failed = false;
        title_dirty = true;
    }
    if (std::exchange(input.reload, false)) {
        try {
            load_level(current);
            player->position = player_start;
            reload_failed = false;
        } catch (const std::runtime_error& error) {
            std::cerr << "Reload failed: " << error.what() << '\n';
            reload_failed = true;
        }
        title_dirty = true;
    }
    if (std::exchange(input.toggle_paddle, false) && !example()) {
        if (mode == paddle_mode::moving)
            mode = paddle_mode::hidden;
        else if (mode == paddle_mode::hidden)
            mode = paddle_mode::fixed;
        else
            mode = paddle_mode::moving;
        player->position = player_start;
        title_dirty = true;
    }
    if (input.remove_one || input.remove_all) {
        levels[current].destroy(input.remove_all);
        input.remove_one = input.remove_all = false;
        title_dirty = true;
    }

    if (example() || mode != paddle_mode::moving)
        return;
    const float direction{static_cast<float>(input.right) - static_cast<float>(input.left)};
    player->velocity.x = direction * player_speed;
    const float next_x{player->position.x + player->velocity.x * dt};
    player->position.x = std::clamp(next_x, 0.0F, window_width - player->size.x);
}

void game::update_title(GLFWwindow* window) {
    if (!title_dirty)
        return;
    const char* paddle{example()                     ? "3x6"
                       : mode == paddle_mode::hidden ? "P: hidden"
                       : mode == paddle_mode::fixed  ? "P: fixed"
                                                     : "P: A/D"};
    const char* status{reload_failed                    ? "Reload failed"
                       : levels[current].is_completed() ? "Complete"
                                                        : "Active"};
    std::array<char, 160> title{};
    std::snprintf(
        title.data(), title.size(),
        "Levels | %zu/%zu %s | %s | %s | 1-5 / Space: next | X/C: remove | R: reload | Esc",
        current + 1U, levels.size(), level_files[current], status, paddle);
    // GLFW: 标题用于显示当前文件、完成状态与操作，不占用画布。
    glfwSetWindowTitle(window, title.data());
    title_dirty = false;
}

/** @brief 连续移动跟踪按下和松开，单次操作忽略系统重复事件。 */
void on_key(GLFWwindow* window, int key, int, int event, int) {
    if (event == GLFW_REPEAT)
        return;
    // GLFW: 回调只使用窗口所属游戏实例的输入状态。
    auto& scene{*static_cast<game*>(glfwGetWindowUserPointer(window))};
    auto& input{scene.input};
    const bool pressed{event == GLFW_PRESS};
    if (key == GLFW_KEY_A)
        input.left = pressed;
    if (key == GLFW_KEY_D)
        input.right = pressed;
    if (!pressed)
        return;
    if (key == GLFW_KEY_ESCAPE) {
        // GLFW: 待主循环释放图形资源后再销毁窗口。
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    }
    if (key >= GLFW_KEY_1 && key <= GLFW_KEY_5)
        input.selection = static_cast<std::size_t>(key - GLFW_KEY_1);
    if (key == GLFW_KEY_SPACE)
        input.selection = (input.selection.value_or(scene.page_index()) + 1U) % level_files.size();
    if (key == GLFW_KEY_P)
        input.toggle_paddle = true;
    if (key == GLFW_KEY_R)
        input.reload = true;
    if (key == GLFW_KEY_X)
        input.remove_one = true;
    if (key == GLFW_KEY_C)
        input.remove_all = true;
}

/** @brief 以像素为单位居中放置 4:3 视口，窗口缩放不改变游戏坐标。 */
void resize_viewport(GLFWwindow*, int width, int height) {
    const int unit{std::min(width / 4, height / 3)};
    // OpenGL: 留边也会由整帧清屏覆盖。
    glViewport((width - 4 * unit) / 2, (height - 3 * unit) / 2, 4 * unit, 3 * unit);
}

/** @brief 按帧处理输入和绘制，画布尺寸始终为 800 × 600。 */
void run(GLFWwindow* window) {
    game scene;
    // GLFW: 回调使用当前窗口的状态，首次绘制前取得实际像素尺寸。
    glfwSetWindowUserPointer(window, &scene);
    glfwSetKeyCallback(window, on_key);
    glfwSetFramebufferSizeCallback(window, resize_viewport);
    int width{}, height{};
    glfwGetFramebufferSize(window, &width, &height);
    resize_viewport(window, width, height);

    // OpenGL: y 轴翻转后两个三角形在窗口坐标中为逆时针，保留背面剔除。
    glEnable(GL_CULL_FACE);
    // OpenGL: 纹理的 RGB 未预乘 alpha。先画背景，再叠放透明精灵。
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    // OpenGL: 同层图形由绘制顺序决定覆盖关系。
    glDisable(GL_DEPTH_TEST);
    scene.init();

    // OpenGL: 矩阵示例以黑色衬托空位，其他关卡再绘制背景。
    glClearColor(0.0F, 0.0F, 0.0F, 1.0F);
    // GLFW: 请求随显示器刷新交换缓冲，移动距离由实际帧间隔决定。
    glfwSwapInterval(1);
    // GLFW: 计时器以秒为单位，资源加载时间不计入第一帧。
    double previous{glfwGetTime()};
    // GLFW: 退出键与窗口关闭按钮共用退出标记。
    while (!glfwWindowShouldClose(window)) {
        // GLFW: 分发按键和尺寸变化，在当前帧使用最新状态。
        glfwPollEvents();
        glfwGetFramebufferSize(window, &width, &height);
        if (width == 0 || height == 0) {
            // GLFW: 最小化时等待恢复或关闭，跳过暂停期间的位移。
            if (!glfwWindowShouldClose(window))
                glfwWaitEvents();
            previous = glfwGetTime();
            continue;
        }
        const double now{glfwGetTime()};
        const float dt{static_cast<float>(std::clamp(now - previous, 0.0, 0.1))};
        previous = now;
        scene.process_input(dt);
        scene.update_title(window);
        // OpenGL: 清除整个颜色缓冲，包括视口外的留边。
        glClear(GL_COLOR_BUFFER_BIT);
        scene.render();
        if (glGetError() != GL_NO_ERROR)
            throw std::runtime_error{"Level rendering failed"};
        // GLFW: 呈现绘制完成的一帧。
        glfwSwapBuffers(window);
    }
    glfwSetKeyCallback(window, nullptr);
    glfwSetWindowUserPointer(window, nullptr);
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
    // GLFW: 创建游戏窗口和 OpenGL 上下文。
    GLFWwindow* window{glfwCreateWindow(window_width, window_height, "Levels", nullptr, nullptr)};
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
