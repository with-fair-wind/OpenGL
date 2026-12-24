# 渲染文本

| 项目 | 信息 |
| --- | --- |
| 原文 | [Render text](https://learnopengl.com/In-Practice/2D-Game/Render-text) |
| 作者 | Joey de Vries |
| 翻译 | [aillieo](https://github.com/aillieo) |
| 校对 | 暂无 |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/06%20In%20Practice/2D-Game/10%20Render%20Text/) |
| 本仓库示例 | [`07_in_practice__14_render_text`](../../apps/07_in_practice/14_render_text/main.cpp) |

> **中文底本原注：** 本节暂未进行完全的重写，错误可能会很多。如果可能的话，请对照原文进行阅读。如果有报告本节的错误，将会延迟至重写之后进行处理。

本节我们将增加生命值系统、获胜条件，并用屏幕上的文字给玩家反馈。这里会用到很多[文本渲染](02_text_rendering.md)中的知识。如果你还没读过，建议先跟着那一节从加载字体开始，一步步把一行文字画出来。

在原例中，所有的文本渲染代码都封装在一个名为 `TextRenderer` 的类中，它负责初始化 FreeType、配置渲染状态和实际绘制。可以对照下面的文件阅读。

- **TextRenderer** 的[头文件](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/text_renderer.h)和[实现](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/text_renderer)。
- **文本着色器**的[顶点阶段](https://learnopengl.com/code_viewer.php?code=in-practice/text_rendering&type=vertex)和[片段阶段](https://learnopengl.com/code_viewer.php?code=in-practice/text_rendering&type=fragment)。

文本渲染器中的函数与前面的教程几乎相同。不过，把字形画到屏幕上时，有两处细节值得仔细比较。先看字形的位置，再看两个三角形各自的顶点顺序。下文所有 C++ 摘录均取自本例的 [main.cpp](../../apps/07_in_practice/14_render_text/main.cpp)，这里是 `text_renderer::render_text`。

```cpp
    void render_text(std::string_view line, float x, float y, float scale, glm::vec3 color) const {
        program.use();
        program.set_color(color_location, color);
        glActiveTexture(GL_TEXTURE0);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        for (const unsigned char code : line) {
            const auto& ch{characters.at(code)};
            const float left{x + ch.bearing.x * scale};
            const float top{y + (characters['H'].bearing.y - ch.bearing.y) * scale};
            const float right{left + ch.size.x * scale};
            const float bottom{top + ch.size.y * scale};
            x += static_cast<float>(ch.advance) / 64.0F * scale;
            if (!ch.texture)
                continue;
            // OpenGL: 投影翻转 y，位图顶行仍对应 v = 0。
            // clang-format off
            const quad vertices{
                left,  bottom, 0.0F, 1.0F,
                right, top,    1.0F, 0.0F,
                left,  top,    0.0F, 0.0F,
                left,  bottom, 0.0F, 1.0F,
                right, bottom, 1.0F, 1.0F,
                right, top,    1.0F, 0.0F,
            };
            // clang-format on
            glBindTexture(GL_TEXTURE_2D, ch.texture);
            // OpenGL: 更新当前字形的顶点，VAO 和顶点格式保持不变。
            glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices.data());
            glDrawArrays(GL_TRIANGLES, 0, 6);
        }
        glBindVertexArray(0U);
    }
```

为什么会有这些变化？在[文本渲染](02_text_rendering.md)一节中，正射投影使 $y$ 从下向上递增。在游戏中，画布顶端的 $y$ 为零，越向下数值越大。我们仍然要把大小写字母排在同一条基线上，但现在传进来的 $y$ 指定的是一行字的参考顶边。

**先求基线，再从基线向上量到当前字形的顶边。** 回顾 FreeType 的字形度量图。要从参考顶边往下走多远才能开始画这个字形？图中的红色箭头表示这段距离。

![字形的顶部相对于参考顶边的垂直偏移](../img/07/14/glyph_offset.png)

黑色竖箭头表示从基线原点向上到参考顶边的距离。原例观察到大写的 H、T、X 常常一样高，于是选 H 的顶部作参照。记 H 的 `bitmap_top` 为 $B_H$，当前字形的为 $B_c$，缩放为 $s$。FreeType 的顶距向上为正。因此从顶边 $y$ 向下走 $B_Hs$ 到达基线，再向上走 $B_cs$ 到达位图顶端。

$$
y_{base}=y+B_Hs,\qquad y_{top}=y_{base}-B_cs=y+(B_H-B_c)s
$$

```cpp
            const float top{y + (characters['H'].bearing.y - ch.bearing.y) * scale};
```

假设 H 的顶距是 17，某个小写字母的顶距是 12，比例为 1。从 $y=5$ 开始排版，H 的顶部在 5，小写字母的顶部在 10，两者的基线都在 22。字母 g 的下伸部分会自然越过基线。水平方向由 `bitmap_left` 决定笔尖到位图左边的偏移，下一次落笔则使用 26.6 定点数的步进除以 64。即使空格没有位图，它也占据宽度。

> **常见误解：** H 的顶部并不保证是所有字形的最高点。FreeType 提供[字体上升部等度量](https://freetype.org/freetype2/docs/glyphs/glyphs-3.html)，但它们与某一字号下实际光栅化的 H 顶距含义不同。重音符号高于 H 时，偏移可以为负。这里选择 H 是为了给几行英文提示一个直观的定位点。

除了改变纵向偏移，我们还调换了部分顶点的顺序，以便正射投影之后这两个三角形仍朝向观察者。第一个三角形依次是左下、右上、左上。第二个是左下、右下、右上。纹理的第一行仍对应位图顶部，所以上方顶点取 $v=0$。可以回到[面剔除](../04_advanced_opengl/04_face_culling.md)一节复习正反面的判断。

> **进阶（绕序与采样）：** **窗口坐标里的绕序决定哪一面朝前。** 把正射投影的上下边界交换，相当于把一个坐标轴反向，三角形有向面积随之变号。若沿用原来的顶点顺序，开启背面剔除时文字可能整行消失。只交换纹理坐标能改变字形的朝向，却无法改变三角形的正反面。详见 [OpenGL 3.3 Core 第 3 章](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)。

把渲染器加入游戏时，在 `game::init` 内加载着色器、创建渲染器，把精灵使用的投影也传给它。资源管理器持有着色器，游戏对象持有渲染器。

```cpp
    const auto& text_shader{
        resources.load_shader(dir / "text.vs", dir / "text.fs", nullptr, "text")};
    text.emplace(text_shader);
    text->init(projection);
```

原例加载的是 [OCR A Extended](http://fontzone.net/font-details/ocr-a-extended)，字号设为 24 像素。你也可以试试其他字体。本例沿用[随附的 Lato](../../assets/fonts/lato/README.md)。在 `text_renderer::init` 里设置像素尺寸，依次加载可打印 ASCII，在加载下一个字符覆盖字形槽之前保存度量和位图。

```cpp
        if (FT_Set_Pixel_Sizes(ft.face, 0U, 24U) != 0) {
            throw std::runtime_error{"Cannot set font size"};
        }

        const unpack_scope unpack;
        for (unsigned char code{32U}; code < 127U; ++code) {
            if (!FT_Get_Char_Index(ft.face, code) ||
                FT_Load_Char(ft.face, code, FT_LOAD_RENDER) != 0)
                throw std::runtime_error{"Cannot load ASCII " + std::to_string(code)};
            cache_glyph(characters[code], ft.face->glyph);
        }
```

`cache_glyph` 按 `pitch` 从每行取有效像素。单通道位图不一定每行刚好占 4 的倍数字节，`unpack_scope` 暂把解包对齐改为 1，离开作用域时还原。[text.vs](../../apps/07_in_practice/14_render_text/text.vs) 用投影变换位置并传递纹理坐标，[text.fs](../../apps/07_in_practice/14_render_text/text.fs) 从红色通道读出覆盖率。

```glsl
#version 330 core
in vec2 tex_coord;
out vec4 frag_color;

uniform sampler2D glyph;
uniform vec3 text_color;

void main() {
    float coverage = texture(glyph, tex_coord).r;
    frag_color = vec4(text_color, coverage);
}
```

这样便能用同一组字形画出不同颜色的文字。场景先完成后期处理，随后恢复普通透明混合，再在同一视口内绘制文字。现在有了文本渲染器，我们就能完成余下的游戏机制了。

## 玩家生命值

当球从底部掉出去时，我们给玩家额外几次机会。让玩家开始时有 3 条命，每丢一个球减少 1 条。前两次失球可以继续，第三次失球才重置关卡。这样玩家有机会保住刚才的成果，同时也会感受到失误的代价。

先在 `game` 中保存初始值和当前生命值。

```cpp
    static constexpr unsigned initial_lives{3U};
    unsigned lives{initial_lives};
```

接下来修改更新逻辑。本例把每次固定时间步的计算放在 `game::advance` 中，`game::update` 负责决定要走几步。球的位置取包围盒左上角，所以当它的 $y$ 到达画布高度时，整颗球已经离开画面。

```cpp
    if (ball->position.y >= window_height) {
        --lives;
        if (lives == 0U) {
            reset_level();
            state = game_state::menu;
        }
        reset_player();
        return false;
    }
```

**失球时复位玩家，生命耗尽时再复位关卡。** 比如打掉一块砖后漏接，余命变为 2，砖块留下的空位还在。挡板和球回到起点，清除道具、拖尾和临时特效。返回 `false` 让外层停止处理这一帧剩余的时间。第三次失球后恢复关卡，切换到稍后要讲的菜单状态。

不要忘记在重置关卡时也重置生命值。我们从没有被修改过的布局复制砖块，同时恢复 3 条命。

```cpp
void game::reset_level() {
    // 重载已经解析好的原始砖块，不把上一次演示的销毁标记带入下一次。
    level = game_level{levels[current]};
    lives = initial_lives;
}
```

现在生命值已经可以运作了，但玩家还看不到它。在 `game::draw_overlay` 中，把数字转成字符串，接在 `Lives: ` 后面，从画布左上角的 $(5,5)$ 处开始绘制。半透明底色让白字在亮色砖块上也容易辨认。

```cpp
        renderer->draw_sprite(*panel, {0.0F, 0.0F}, {100.0F, 30.0F});
        text->render_text("Lives: " + std::to_string(lives), 5.0F, 5.0F, 1.0F, white);
```

原例的效果如下。下次失球时，留意左上角数字的变化。

![原例在画面左上角显示剩余生命值](../img/07/14/render_text_lives.png)

## 关卡选择

当游戏处在菜单状态时，玩家可以用 W 或 S 在已加载的关卡间循环选择。等背景里出现想玩的布局，按 Enter 就能开始。启动时先把状态设为菜单，这样玩家有机会在发球前选关。

```cpp
    game_state state{game_state::menu};
```

先看如何改变关卡。原例按 W 将编号加 1，再对 4 取余。按 S 时，若编号大于 0 就减 1，否则跳到 3。两种方向都能保证下标落在 0 到 3 之间。本例把后退一步写成前进 $N-1$ 步，$N$ 是关卡数，避免无符号数在零处先减一。一次按 S 就能从第 1 关跳到第 4 关。

`game::process_input` 从回调收集的输入中取出本帧的偏移量和确认动作。切换布局时，用刚选中的原始布局刷新预览。按 Enter 后进入运行状态，等玩家发球。

```cpp
    if (state == game_state::menu) {
        if (offset != 0U) {
            current = (current + offset) % levels.size();
            reset_demo();
        }
        if (confirm) {
            state = game_state::active;
            title_dirty = true;
        }
        input = controls{input.left, input.right};
        return;
    }
```

无论是在运行还是选关，都要画出背景、砖块、挡板和球。菜单中不推进物理模拟。在 `draw_overlay` 里加上当前编号，并用两行文字告诉玩家如何开始和切换关卡。

```cpp
        text->centered("LEVEL  0" + std::to_string(current + 1U) + "  /  04", 355.0F, 0.8F, mint);
        text->centered("Press ENTER to start", 393.0F, 1.3F, white);
        text->centered("W / S   Select level", 438.0F, 0.85F, gold);
```

![原例在关卡预览上叠加开始和选关说明](../img/07/14/render_text_select.png)

试想一下，如果只要 W 处于按下状态就切换一次，会发生什么？即使按得很快，这段时间也可能跨越许多帧。每一帧都会重复处理同一次按键，关卡一闪而过，很难停在想玩的那一关。

原例采用了图形界面中常见的办法。除了记录当前按下的键，再准备一个初始为假的布尔数组 `KeysProcessed[1024]`，专门记录哪些键在这次按下期间已经处理过。

1. 回调先检查键码是否在数组范围内。按下时把对应的 `Keys` 项设为真。
2. 处理 Enter、W 或 S 前，检查该键是否按下且尚未处理。确认或换关后，把对应的 `KeysProcessed` 项设为真。
3. 下一帧即使键仍然按着，也会因已经处理过而跳过。收到释放事件后，回调把两项一起清零，下一次按下就又能生效。

本例的 `on_key` 直接区分 GLFW 发来的三种动作。A/D 表示持续移动，按下和释放都要记录。单次操作只响应新的按下，忽略系统自动重复。

```cpp
    if (event == GLFW_REPEAT)
        return;
    // GLFW: 从当前窗口取回本实例的输入状态。
    auto& input{static_cast<game*>(glfwGetWindowUserPointer(window))->input};
    const bool pressed{event == GLFW_PRESS};
    if (key == GLFW_KEY_A)
        input.left = pressed;
    if (key == GLFW_KEY_D)
        input.right = pressed;
    if (!pressed)
        return;
```

对于 W/S，要把本帧内独立发生的按下次数也算进去。假设从第 1 关开始，在同一帧中先按两次 W 再按 Enter，应该确认第 3 关。同一帧中紧跟在 Enter 后面的 W/S 会被忽略。

```cpp
    // GLFW: 一帧内可能收到多次独立按下。按顺序累计选关，确认后不再改变本次选择。
    if (!input.confirm && (key == GLFW_KEY_W || key == GLFW_KEY_S)) {
        const auto count{level_files.size()};
        const auto delta{key == GLFW_KEY_W ? 1U : count - 1U};
        input.level_offset = (input.level_offset + delta) % count;
    }
    if (key == GLFW_KEY_ENTER)
        input.confirm = true;
```

`process_input` 取走这些动作，同时清空原来的值。于是无论按住 W 多久，都只前进一关。这个处理也能避免在胜利界面按一次 Enter 就穿过菜单直接开局。

```cpp
    // 先消费菜单按键，避免本帧失球或过关时已按下的 Enter 被下一状态误用。
    const bool confirm{std::exchange(input.confirm, false)};
    const auto offset{std::exchange(input.level_offset, 0U)};
```

> **进阶（事件与帧）：** **单次动作看按下事件，连续移动看持续状态。** 一次按下和松开可能都发生在两帧之间，只读最后的按键状态容易漏掉短按。反过来，靠系统重复事件驱动挡板又会受键盘重复速率影响。这里让回调记录动作，主循环按实际帧间隔计算移动距离。参见 [GLFW 3.4 按键输入](https://www.glfw.org/docs/3.4/input_guide.html#input_key)。

## 获胜

现在玩家可以选择关卡、开始游戏，也可能耗尽生命。可如果打掉最后一块普通砖之后，球还在继续飞，玩家怎么知道自己已经赢了？

**所有可破坏砖都被消除时，玩家就获胜。** 中文底本这里把目标写成了实体砖。[英文原文](https://learnopengl.com/In-Practice/2D-Game/Render-text)和判定代码都要求跳过坚固砖。回想[关卡](06_levels.md)一节，只要还能找到一块没被销毁的普通砖，就返回假。遍历结束才返回真。

```cpp
    bool is_completed() const {
        for (const auto& brick : bricks) {
            if (!brick.solid && !brick.destroyed)
                return false;
        }
        return true;
    }
```

在 `game::update` 中，只有运行状态会进入模拟。胜利时仅推进特效的时间，菜单中连特效时间也不用推进。

```cpp
    if (state == game_state::win)
        effect_time += dt;
    if (state != game_state::active)
        return;
```

在 `advance` 完成碰撞处理后检查通关条件。一旦满足，就复位关卡和玩家，打开混沌效果，切换到胜利状态。这里的顺序很重要，因为复位玩家时会清除临时特效。

```cpp
    if (level.is_completed()) {
        reset_level();
        reset_player();
        effect = screen_effect::chaos;
        state = game_state::win;
        return false;
    }
```

接着在 `draw_overlay` 的胜利分支中用绿色祝贺玩家，用黄色提示下一步操作。背景不断变化，文字仍保持清晰。按 Enter 可以回到菜单重选或重玩，按 Esc 可以退出。

```cpp
        text->centered("You won!", 365.0F, 1.6F, mint);
        text->centered("ENTER   Level select      ESC   Quit", 425.0F, 0.9F, gold);
```

最后处理确认键。离开胜利界面时关闭混沌，消费掉这次输入，再返回菜单。Esc 在 GLFW 回调中统一处理。

```cpp
    if (state == game_state::win) {
        if (confirm) {
            effect = screen_effect::normal;
            state = game_state::menu;
            title_dirty = true;
        }
        input = controls{input.left, input.right};
        return;
    }
```

赢得游戏后，原例会显示下面的画面。

![原例胜利提示和混沌背景](../img/07/14/render_text_win.png)

至此，原系列最后一个游戏机制也接上了。试着按自己的想法修改提示和布局，再把成果展示给家人和朋友。原例最终版的 Game 类可以在[头文件](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/game.h)和[实现](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/game)中查看。

## 本仓库示例

[示例目录](../../apps/07_in_practice/14_render_text/)沿用[音效](13_audio.md)的场景和 Windows 音频组件，增加 FreeType 文字。按[构建指南](../build.md)准备依赖后，在仓库根目录运行以下命令。

```powershell
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug --target 07_in_practice__14_render_text
.\build\mingw-gcc-debug\apps\07_in_practice\14_render_text\07_in_practice__14_render_text.exe
```

| 观察目标 | 操作 |
| --- | --- |
| 循环选关 | 启动后按 S 看第 4 关，再长按 W，观察编号回到 1 后是否停住。按 Enter 开始 |
| 失球与复位 | 第 1 关按 V 竖直发射，立即按住 A 移开挡板。漏接后看左上角和砖块缺口。每次重新发球前先松开 A。耗尽三条命后回到菜单 |
| 最后一砖 | 进入运行状态后按 K，切到第 1 关，只留正对发球点的一块普通砖和坚固砖。按 V，观察实际碰撞和胜利提示。按 Enter 回到菜单，再按一次开始 |
| 正常操作 | A/D 移动，贴板时 F 换向，空格发射。P 暂停或继续，N 单步，R 重开当前关。1–6 指定道具，G 展示全部。M 暂停或继续音乐，7、8、9、0 试听，Esc 退出 |

本仓库实测画面见[选关](../img/07/14/lab_menu.png)、[漏接后的生命值与缺口](../img/07/14/lab_miss.png)、[最后一砖](../img/07/14/lab_last.png)和[胜利提示](../img/07/14/lab_win.png)。[图片记录](../img/07/README.md#14-渲染文本)列出了采集方式。

K 是本仓库的演示操作，不直接设置胜利状态。选关改在菜单中完成，上一节的 L 键在这里不再使用。

## 本章整体回顾

```mermaid
flowchart TD
    A["菜单 · W/S 预览"] -->|Enter| B["运行 · 3 条命"]
    B --> C["更新球和砖块"]
    C -->|失球仍有余命| D["保留砖块进度，球回挡板"]
    D --> C
    C -->|生命耗尽| A
    C -->|清空可破坏砖| E["胜利 · 混沌背景"]
    E -->|Enter| A
    A --> F["场景后期处理"]
    C --> F
    E --> F
    F --> G["叠加当前状态的文字"]
```

GLFW 把输入交给应用。应用决定当前状态和需要显示的字符串，FreeType 提供字形度量和位图，驱动按 OpenGL 的投影、光栅化和混合规则画出每个字形。把文字放在最后一遍绘制，场景和提示就可以共用一块画布，同时各自控制显示效果。

下一节：[结语](15_final_thoughts.md)。
