# 关卡

| 项目 | 信息 |
| --- | --- |
| 原文 | [Levels](https://learnopengl.com/In-Practice/2D-Game/Levels) |
| 作者 | Joey de Vries |
| 翻译 | [包纸](https://github.com/ShirokoSama) |
| 校对 | 暂无 |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/06%20In%20Practice/2D-Game/04%20Levels/) |
| 本仓库示例 | [`07_in_practice__06_levels`](../../apps/07_in_practice/06_levels/main.cpp) |

> **中文底本原注：** 本节暂未进行完全的重写，错误可能会很多。如果可能的话，请对照原文进行阅读。如果有报告本节的错误，将会延迟至重写之后进行处理。

Breakout不会只是一个单一的绿色笑脸，而是一些由许多彩色砖块组成的完整关卡。我们希望这些关卡有以下特性：它们足够灵活以便于支持任意数量的行或列、可以拥有不可摧毁的坚固砖块、支持多种类型的砖块且这些信息被存储在外部文件中。

在本教程中，我们将简要介绍用于管理大量砖块的游戏关卡对象的代码，首先我们需要定义什么是一个砖块。

我们创建一个被称为游戏对象的组件作为一个游戏内物体的基本表示。这样的游戏对象持有一些状态数据，如其位置、大小与速度。它还持有颜色、旋转、是否坚硬(不可被摧毁)、是否被摧毁的属性，除此之外，它还存储了一个对纹理对象的引用作为其精灵(Sprite)。

游戏中的每个物体都可以被表示为`GameObject`或这个类的派生类，你可以在下面找到`GameObject`的代码：

- **GameObject**：[头文件](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/game_object.h)，[代码](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/game_object)

**一块砖和一块挡板都可以用一个游戏对象表示。** 本节的 C++ 代码均摘自[关卡示例的 `main.cpp`](../../apps/07_in_practice/06_levels/main.cpp)。这里的 `game_object` 对应 `GameObject`。许多砖共用同一张纹理，所以只要保留引用就够了。资源管理器要比引用纹理的对象活得更久。

```cpp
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
```

Breakout中的关卡基本由砖块组成，因此我们可以用一个砖块的集合表示一个关卡。因为砖块需要和游戏对象几乎相同的状态，所以我们将关卡中的每个砖块表示为`GameObject`。`GameLevel`类（本例的`game_level`）的布局如下所示：

```cpp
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
```

由于关卡数据从外部文本中加载，所以我们需要提出某种关卡的数据结构，以下是关卡数据在文本文件中可能的表示形式的一个例子：

```text
1 1 1 1 1 1
2 2 0 0 2 2
3 3 4 4 3 3
```

在这里一个关卡被存储在一个矩阵结构中，每个数字代表一种类型的砖块，并以空格分隔。在关卡代码中我们可以假定每个数字代表什么：

- 数字0：无砖块，表示关卡中空的区域
- 数字1：一个坚硬的砖块，不可被摧毁
- 大于1的数字：一个可被摧毁的砖块，不同的数字区分砖块的颜色

上面的示例关卡在被`GameLevel`处理后，看起来会像这样：

![原图中第一行全是坚固砖，第二行中间留出两个空位](../img/07/06/levels-example.png)

按 5 打开[这份矩阵](../../assets/levels/example.lvl)。第二行的两个 0 虽然不生成游戏对象，却仍占两格。要是先把 0 删掉，右边两块蓝砖就会紧挨着左边两块。

`game_level`类使用两个函数从文件中生成一个关卡。它首先将所有数字在`load`函数中加载到二维容器(vector)里，然后在`init`函数中处理这些数字，以创建所有的游戏对象。

```cpp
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
```

一行对应矩阵的一行。`std::from_chars` 会指出数字解析在哪里停下。假如读到 `2a`，只得到开头的 `2` 还不能算成功，必须检查是否读到了这一项的末尾。空文件、空行和长短不一的行也会使加载失败，这样后面才能安全地用第一行的列数计算格宽。

**通过行宽检查的矩阵也可能只读了一半。** 假设第一行是 `2 2`，第二行是 `3 3`，紧跟着一个 Ctrl+Z 字节和 ` 4`。在 Windows 上，如果[文本模式](04_setting_up.md#资源管理)把 Ctrl+Z 当成文件结尾，程序就会得到两行两列的矩阵，漏掉末尾的内容。用二进制模式读入后，第二行的第二项包含非数字字节，`load` 会报告第 2 行第 2 列。这里的列按矩阵项计数。

按 C 清除普通砖，再按 R 重读关卡。如果读取失败，程序会保留原先的砖块状态，标题显示 `Reload failed`。修好文件后再按 R，才会用新矩阵重建关卡。

被加载后的`tiles`数据被传递到`game_level`的`init`函数：

```cpp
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
```

`init`函数遍历每个被加载的数字，跳过空位，将一个相应的`game_object`添加到关卡的容器中。每个砖块的尺寸（`unit_width`和`unit_height`）分别根据列数和行数自动计算，以便让整个网格恰好铺满关卡区域。

本例把 800 × 600 画布的上半部分留给砖块。上面的矩阵有 6 列、3 行，每格宽 $800/6$，高 $300/3=100$。第二行右边的第一块蓝砖位于第 5 列（列索引从 0 起算，`x = 4`），左上角就在 $(4 \times 800/6, 100)$，也就是大约 (533.33, 100)。

> **常见误解：** 把商存到 `float` 里就能保留小数。假如高度和行数都是整数，按 [C++ 除法规则](https://eel.is/c++draft/expr.mul)，`300 / 8` 先得到 37，8 行只铺到 296。这里在除法前就使用浮点数，每行高 37.5，8 行才刚好铺到 300。

在这里我们用两个新的纹理加载游戏对象，分别为[block](https://learnopengl.com/img/in-practice/breakout/textures/block.png)纹理与[solid block](https://learnopengl.com/img/in-practice/breakout/textures/block_solid.png)纹理。

![原图中的普通砖块纹理与坚固砖块纹理](../img/07/06/block-textures.png)

这里有一个很好的小窍门，即这些纹理是灰度的。其效果是，我们可以在游戏代码中，通过将灰度值与定义好的颜色矢量相乘来巧妙地操纵它们的颜色，就如同我们在`SpriteRenderer`中所做的那样。这样一来，自定义的颜色/外观就不会显得怪异或不平衡。

例如，[片段着色器](../../apps/07_in_practice/06_levels/sprite.fs)把纹理样本和 `vec4(sprite_color, 1.0)` 逐分量相乘。用编号 2 的蓝色乘上 (0.5, 0.5, 0.5)，就得到 (0.1, 0.3, 0.5)，砖面上的明暗变化还在。3、4、5 分别选绿色、黄色和橙色。其余大于 5 的编号使用白色乘数，保留纹理原色。

`GameLevel`类还包含一些其他的功能，比如渲染所有未被破坏的砖块，或验证是否所有的可破坏砖块均被摧毁。你可以在下面找到`GameLevel`类的源码：

- **GameLevel**：[头文件](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/game_level.h)，[代码](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/game_level)

本例的 `draw` 和 `is_completed` 分别回答两个问题。眼下有哪些砖要画？还有没有需要打掉的砖？

```cpp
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
```

按 5，再按 X，第二行最左边的蓝砖消失。按 C，所有可破坏砖都消失，第一行仍留在画面里，标题已经显示 `Complete`。这里用按键模拟销毁，球与砖的碰撞留到后面讲。

![本仓库实测，矩阵中仅剩六块坚固砖](../img/07/06/lab_complete.png)

因为支持任意数量的行和列，这个游戏关卡类给我们带来了很大的灵活性，用户可以通过修改关卡文件轻松创建自己的关卡。

> **进阶（重读关卡）：** **先把新关卡建好，再换掉旧关卡。** 假如先清空旧砖块，读到最后一行才发现少了一列，玩家就丢掉了原有进度。这里先用 `tiles` 保存通过检查的行，再把砖块放入 `next`。直到所有砖都已建好，才用 `swap` 交换两个容器。按 R 读到错误的矩阵时，原来的缺口和坚固砖都还在。

## 在游戏中

我们希望在Breakout游戏中支持多个关卡，因此我们将在`Game`类中添加一个持有`GameLevel`变量的容器。同时我们还将存储当前游戏关卡的索引。

下面是 `game` 的两个成员。`levels` 存储各关卡，`current` 用来选出其中一个。

```cpp
    std::array<game_level, level_files.size()> levels;
    std::size_t current{0U};
```

中文示例把索引设成了 1，这会选中第二关。[英文原文](https://learnopengl.com/In-Practice/2D-Game/Levels)从 0 开始。本例初始显示第一关，按数字键 1 也会回到索引 0。

这个教程的Breakout版本共有4个游戏关卡：

- [Standard](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/levels/one)
- [A few small gaps](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/levels/two)
- [Space invader](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/levels/three)
- [Bounce galore](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/levels/four)

依次按 1、2、3、4 可以查看本例的[常规布局](../../assets/levels/one.lvl)、[小缺口](../../assets/levels/two.lvl)、[飞船图案](../../assets/levels/three.lvl)和[反弹通道](../../assets/levels/four.lvl)。上面四个链接指向原教程的数据，也可以从[英文教程的关卡目录](https://github.com/JoeyDeVries/LearnOpenGL/tree/master/resources/levels)查看。本例另绘了这四份布局。第 5 页单独放前面的三行六列示例。

```cpp
/** @brief 数字键对应四份关卡，最后一页单独演示正文开头的矩阵。 */
constexpr std::array level_files{"one.lvl", "two.lvl", "three.lvl", "four.lvl", "example.lvl"};
```

然后`game`类的`init`函数初始化每个纹理和关卡：

```cpp
void game::load_level(std::size_t index) {
    const auto path{std::filesystem::path{OPENGL_LAB_ASSET_ROOT} / "levels" / level_files[index]};
    levels[index].load(path, window_width, window_height * 0.5F, resources);
}
```

```cpp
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
```

`load_level` 把整个画布宽度和一半高度交给 `load`。即使四份文件的行列数不同，关卡所占的区域也一样大。笑脸纹理 `face` 和上一节相同，先把它加载进来，这一节画砖块还用不到它。

现在剩下要做的就是通过调用当前关卡的`Draw`函数来渲染我们完成的关卡，在这个函数中把给定的精灵渲染器传给每个尚未被摧毁的`GameObject`的`Draw`函数。除了关卡之外，我们还会用一张[背景图片](https://learnopengl.com/img/in-practice/breakout/textures/background.jpg)（由 Tenha 提供）来渲染这个场景：

在第 1 页按一次 P，隐藏挡板。此时 `game::render` 先绘制铺满画布的背景，再绘制当前关卡。第 5 页省去背景，空位就露出了清屏时的黑色。

```cpp
    if (!example()) {
        renderer->draw_sprite(resources.get_texture("background"), {0.0F, 0.0F},
                              {window_width, window_height});
    }
    levels[current].draw(*renderer);
```

结果便是下面这个渲染出来的关卡，它使我们的游戏开始生动起来：

![原图中的关卡，背景从砖块之间的空位透出来](../img/07/06/levels.png)

**从关卡文件到窗口**

```mermaid
flowchart TD
    A["外部 .lvl 文件"] --> B["load 逐行读取矩阵"]
    B --> C["init 跳过 0，计算位置、尺寸、纹理和颜色"]
    C --> D["当前关卡中未销毁的砖块"]
    E["GLFW 按键和时间"] --> F["更新挡板位置"]
    D --> G["按背景、砖块、挡板的顺序提交精灵"]
    F --> G
    G --> H["顶点变换、纹理采样、着色与混合"]
    H --> I["GLFW 交换缓冲"]
```

应用程序决定砖块的含义和绘制顺序。GLFW 递送输入并提供计时器，GLAD 在上下文成为当前上下文后加载函数入口。驱动按照 OpenGL 规则执行绘制。这里关闭深度测试，先绘制背景，再绘制砖块，背景就不会盖住砖块。

## 玩家挡板

此时我们在场景底部引入一个由玩家控制的挡板，挡板只允许水平移动，并且在它接触任意场景边缘时停止。对于玩家挡板，我们将使用[以下](https://learnopengl.com/img/in-practice/breakout/textures/paddle.png)纹理：

![原教程的玩家挡板纹理](../img/07/06/paddle.png)

一个挡板对象拥有位置、大小、渲染纹理等属性，所以我们理所当然地将其定义为一个`GameObject`。

```cpp
/** @brief 挡板尺寸以画布单位表示，速率为每秒移动的画布单位数。 */
const glm::vec2 player_size{100.0F, 20.0F};
constexpr float player_speed{500.0F};
const glm::vec2 player_start{(window_width - player_size.x) * 0.5F, window_height - player_size.y};
```

在 `game::init` 中接着加载挡板纹理并用它创建挡板。

```cpp
    const auto& paddle{resources.load_texture(dir_textures / "paddle.png", "paddle")};
    player.emplace(game_object{player_start, player_size, paddle});
```

这里我们定义了几个常量来初始化挡板的大小与速率。在调用`game`的`init`函数之前我们就计算好挡板的初始位置，使其中心与场景的水平中心对齐。

挡板宽 100、高 20。它的左上角横坐标是 $(800-100)/2=350$，纵坐标是 $600-20=580$。从这个位置往下画 20 个单位，底边就正好贴在画布下沿。

除此之外我们还需要在`game`的`render`函数中添加：

```cpp
    if (!example() && mode != paddle_mode::hidden)
        player->draw(*renderer);
```

如果你现在按 1，再按两次 P 切到固定挡板，你不仅会看到关卡画面，还会有一个位于场景底部边缘的挡板。到目前为止，它除了停在原处以外什么也不会做，因此我们需要进入游戏的`process_input`函数，使得当玩家按下A或D时，挡板可以水平移动。

再按一次 P 切回可移动状态。按键回调在 A、D 按下时记为 `true`，松开时记为 `false`。按住键不放时，每帧都可以根据这两个状态更新位置。下面是 `game::process_input` 中负责移动的部分。

```cpp
    if (example() || mode != paddle_mode::moving)
        return;
    const float direction{static_cast<float>(input.right) - static_cast<float>(input.left)};
    player->velocity.x = direction * player_speed;
    const float next_x{player->position.x + player->velocity.x * dt};
    player->position.x = std::clamp(next_x, 0.0F, window_width - player->size.x);
```

在这里，我们根据用户按下的键，向左或向右移动挡板（注意我们将速率与帧间隔 `dt` 相乘）。当挡板的x值小于0，它将移动出游戏场景的最左侧，所以我们把移动后的x值限制在不小于0的范围内。对于右侧边缘我们做相同的处理，但我们必须比较场景的右侧边缘与挡板的右侧边缘，所以x的上限是场景宽度减去挡板宽度。

为什么在移动后再限制位置？假设挡板离左边只剩 2 个单位，这一帧要向左移 5 个单位。只在移动前检查 `x >= 0`，挡板就会停在 −3。`std::clamp` 把新的位置限制在 [0, 700] 内，挡板恰好停在 0。向右移动时也是一样。

> **进阶（持续移动）：** **用按键状态决定方向，用经过的时间决定位移。** [GLFW 的按键重复事件](https://www.glfw.org/docs/3.4/input_guide.html#input_key)受系统设置影响。这里不靠重复事件移动。按住 D，若一帧经过 0.01 秒，挡板向右移动 5 个单位。同时按住 A、D，两个方向抵消。为免窗口拖动等长停顿造成突然跳跃，本例每帧最多计入 0.1 秒。

现在启动游戏，玩家就可以控制挡板在整个场景底部自由移动了。

![原图中位于关卡下方的玩家挡板](../img/07/06/levels-player.png)

你可以在下面找到更新后的`Game`类代码：

- **Game**：[头文件](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/game_levels.h)，[代码](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/game_levels)

## 本仓库示例

[关卡示例](../../apps/07_in_practice/06_levels/main.cpp)使用同目录下的 [`sprite.vs`](../../apps/07_in_practice/06_levels/sprite.vs) 和 [`sprite.fs`](../../apps/07_in_practice/06_levels/sprite.fs)，从 [`assets/levels/`](../../assets/levels/) 加载矩阵。背景、普通砖、坚固砖和挡板使用[本仓库自制纹理](../img/07/README.md#06-关卡)。按[构建指南](../build.md)安装依赖后，在仓库根目录运行以下命令。

```powershell
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug --target 07_in_practice__06_levels
.\build\mingw-gcc-debug\apps\07_in_practice\06_levels\07_in_practice__06_levels.exe
```

![本仓库实测，第 1 页的夜空背景、砖块和可移动挡板](../img/07/06/lab_player.png)

| 按键 | 操作和观察 |
| --- | --- |
| 1–4、5、空格 | 选择四份布局、[矩阵示例](../img/07/06/lab_example.png)或循环到下一页。切页保留各关卡的砖块状态，返回前四页时挡板居中且可移动 |
| P、A / D | 前四页按 P 在可移动、隐藏、固定居中之间循环。可移动时按住 A 向左、D 向右 |
| X、C | 按行从左到右移除一块或全部剩余的可破坏砖。观察标题由 `Active` 变为 `Complete` |
| R | 重新读取当前文件，成功时重建砖块并将挡板居中。失败时标题显示 `Reload failed`，终端输出原因，修好文件再按 R |
| Esc | 退出 |

## 本章整体回顾

关卡文件里的行列决定格子的位置，数字决定这个格子要不要放砖、用哪张纹理和哪种颜色。渲染时可以跳过已销毁的砖，判断是否完成时还要跳过坚固砖。挡板也能用同一个精灵渲染器绘制，只需在绘制前根据输入和帧间隔更新位置。

下一节：[球](07_ball.md)。
