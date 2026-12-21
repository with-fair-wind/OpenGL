# 后期处理

| 项目 | 信息 |
| --- | --- |
| 原文 | [Postprocessing](https://learnopengl.com/In-Practice/2D-Game/Postprocessing) |
| 作者 | Joey de Vries |
| 翻译 | [包纸](https://github.com/ShirokoSama) |
| 校对 | 暂无 |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/06%20In%20Practice/2D-Game/07%20Postprocessing/) |
| 本仓库示例 | [`07_in_practice__11_postprocessing`](../../apps/07_in_practice/11_postprocessing/main.cpp) |

> **中文底本原注：** 本节暂未进行完全的重写，错误可能会很多。如果可能的话，请对照原文进行阅读。如果有报告本节的错误，将会延迟至重写之后进行处理。

如果我们可以通过几个后期处理（Postprocessing）特效丰富 Breakout 游戏的视觉效果的话，会不会是一件很有趣的事情？利用 OpenGL 的帧缓冲，我们可以相对容易地创造出模糊的抖动效果、反转场景里的所有颜色、做一些“疯狂”的顶点运动、或是使用一些其他有趣的特效。

> **重要：** 这章教程广泛运用了之前[帧缓冲](../04_advanced_opengl/05_framebuffers.md)与[抗锯齿](../04_advanced_opengl/11_anti_aliasing.md)章节的概念。

在教程的帧缓冲章节里，我们演示了如何使用单个纹理，通过后期处理特效实现有趣的效果（反相、灰度、模糊、锐化、边缘检测）。在 Breakout 中我们将做一些类似的事情：我们会创建一个帧缓冲对象，并附带一个多重采样的渲染缓冲对象作为其颜色附件。游戏场景中的所有绘制操作都应该以这个多重采样的帧缓冲为目标，然后将其内容通过块传输（[Bit blit](https://en.wikipedia.org/wiki/Bit_blit)）解析至一个不同的帧缓冲中，该帧缓冲用一个纹理作为其颜色附件。这个纹理会包含游戏渲染后经过抗锯齿处理的图像。我们把它贴到一个覆盖整个画面的二维四边形上，在绘制这个四边形时应用零个或多个后期处理特效。

> **译注：** 这段表述的复杂流程与教程帧缓冲章节的内容相似，原文中包含大量易混淆的名词与代词，建议读者先仔细理解帧缓冲章节的内容与流程。

**先把游戏画成一张纹理，再决定怎样把这张图显示出来。** 想让整个场景晃动时，我们只要移动最后的四边形。砖块、挡板、小球和上一节的粒子就会一起晃动，碰撞检测用的坐标却一点儿也没变。

总结一下这些渲染步骤：

1. 绑定多重采样的帧缓冲
2. 和往常一样渲染游戏
3. 将多重采样的帧缓冲内容解析至一个普通的帧缓冲中（这个帧缓冲使用了一个纹理作为其颜色缓冲附件）
4. 解除绑定（绑定回默认的帧缓冲）
5. 在后期处理着色器中使用来自普通帧缓冲的颜色缓冲纹理
6. 渲染屏幕大小的四边形，把后期处理着色器的输出写入默认帧缓冲

> **进阶（多重采样解析）：** **先解析，再缩放。** 多重采样颜色附件可以为同一个像素保存多个颜色样本。解析时，OpenGL 把它们转换成一个颜色值，写入普通二维纹理。这里的读写矩形都是 800 × 600，格式都是 `GL_RGBA8`。即使窗口变宽，解析尺寸也不变，最后再用屏幕四边形把纹理显示在居中的 4:3 视口内。

我们的后期处理着色器允许使用三种特效：**shake**、**confuse** 和 **chaos**。

- **shake**：轻微晃动场景并附加一个微小的模糊效果。
- **confuse**：反转场景中的颜色并同时反转纹理坐标的两个分量。
- **chaos**：利用边缘检测卷积核创造有趣的视觉效果，并让纹理图像沿圆形轨迹平移，实现“混沌”特效。

以下是这些效果的示例：

![从左到右分别为 shake、confuse 和 chaos](../img/07/11/postprocessing_effects.png)

在二维四边形上操作的[顶点着色器](../../apps/07_in_practice/11_postprocessing/postprocessing.vs)如下所示：

```glsl
#version 330 core
layout (location = 0) in vec4 a_vertex;
out vec2 tex_coord;

uniform bool chaos;
uniform bool confuse;
uniform bool shake;
uniform float time;

void main() {
    // 精灵的原点在左上角，帧缓冲纹理的原点在左下角。
    vec2 uv = vec2(a_vertex.x, 1.0 - a_vertex.y);
    gl_Position = vec4(uv * 2.0 - 1.0, 0.0, 1.0);
    if (chaos) {
        tex_coord = uv + vec2(sin(time), cos(time)) * 0.3;
    } else if (confuse) {
        tex_coord = vec2(1.0) - uv;
    } else {
        tex_coord = uv;
    }
    if (shake) {
        gl_Position.xy += vec2(cos(time * 10.0), cos(time * 15.0)) * 0.01;
    }
}
```

根据 uniform 是否被设置为 `true`，顶点着色器可以执行不同的分支。如果 `chaos` 或 `confuse` 被设置为 `true`，顶点着色器将操纵纹理坐标来移动场景（沿着圆形轨迹平移纹理坐标或反转纹理坐标）。因为我们将纹理环绕方式设置为 `GL_REPEAT`，所以 **chaos** 特效会导致场景在四边形的各个部分重复。除此之外，如果 **shake** 被设置为 `true`，它将略微移动顶点位置。需要注意的是，`chaos` 与 `confuse` 不应同时为 `true`，而 `shake` 则可以与其他特效一起生效。

本例复用精灵的单位四边形。精灵的左上角是 $(0,0)$，对应帧缓冲纹理的左上角 $(0,1)$。因此先用 $1-y$ 得到纹理坐标，再用 $(2u-1,2v-1)$ 将两个分量从 $[0,1]$ 映射到 $[-1,1]$。这里的 `w` 是 1，没有晃动时，四个角恰好落在视口的四个角上。

打开 `confuse` 后，左上角改为读取右下角的颜色，右上角改为读取左下角的颜色，相当于把图像转了 180°。打开 `chaos` 后，每个点都加上同一个偏移量 $0.3(\sin t,\cos t)$。图像的朝向没有改变，移出画面的部分从另一边接了回来。

`shake` 改变的是四个顶点的位置。两个余弦的频率不同，水平和竖直方向的最大偏移量都是 0.01 个标准化设备坐标单位。视口的宽和高都对应 2 个这样的单位，所以在 800 × 600 的视口中，画面最多横移 4 像素、纵移 3 像素。

当任意特效被激活时，除了偏移顶点的位置和纹理坐标，我们也希望创造显著的视觉效果。我们可以在[片段着色器](../../apps/07_in_practice/11_postprocessing/postprocessing.fs)中实现这一点：

```glsl
#version 330 core
in vec2 tex_coord;
out vec4 frag_color;

uniform sampler2D scene;
uniform vec2 offsets[9];
uniform int edge_kernel[9];
uniform float blur_kernel[9];
uniform bool chaos;
uniform bool confuse;
uniform bool shake;

void main() {
    vec3 taps[9];
    if (chaos || (shake && !confuse)) {
        for (int i = 0; i < 9; ++i)
            taps[i] = texture(scene, tex_coord + offsets[i]).rgb;
    }

    vec3 color = vec3(0.0);
    if (chaos) {
        for (int i = 0; i < 9; ++i)
            color += taps[i] * float(edge_kernel[i]);
    } else if (confuse) {
        color = vec3(1.0) - texture(scene, tex_coord).rgb;
    } else if (shake) {
        for (int i = 0; i < 9; ++i)
            color += taps[i] * blur_kernel[i];
    } else {
        color = texture(scene, tex_coord).rgb;
    }
    frag_color = vec4(color, 1.0);
}
```

这个着色器几乎直接沿用了帧缓冲教程的片段着色器，并根据被激活的特效类型进行相应的后期处理。这一次，采样偏移量数组和卷积核作为 uniform 变量，由应用程序中的代码定义。好处是我们只需要设置这些内容一次，而不必在每个片段着色器执行时重新计算这些值。例如，偏移量数组和两个卷积核的配置如下所示：

```cpp
    /** @brief 九个偏移按左上到右下排列，两个卷积核都使用这个顺序。 */
    void configure_kernels() const {
        program.use();
        program.set_integer(program.location("scene"), 0);
        constexpr float offset{1.0F / 300.0F};
        // clang-format off
        constexpr std::array<GLfloat, 18> offsets{
            -offset,  offset, 0.0F,  offset, offset,  offset,
            -offset,    0.0F, 0.0F,    0.0F, offset,    0.0F,
            -offset, -offset, 0.0F, -offset, offset, -offset,
        };
        constexpr std::array<GLint, 9> edge_kernel{
            -1, -1, -1,
            -1,  8, -1,
            -1, -1, -1,
        };
        constexpr std::array<GLfloat, 9> blur_kernel{
            1.0F / 16, 2.0F / 16, 1.0F / 16,
            2.0F / 16, 4.0F / 16, 2.0F / 16,
            1.0F / 16, 2.0F / 16, 1.0F / 16,
        };
        // clang-format on
        // OpenGL: count 是数组元素个数，分别上传 9 对坐标、9 个整数和 9 个浮点数。
        glUniform2fv(program.location("offsets[0]"), 9, offsets.data());
        glUniform1iv(program.location("edge_kernel[0]"), 9, edge_kernel.data());
        glUniform1fv(program.location("blur_kernel[0]"), 9, blur_kernel.data());
    }
```

第一行从左上取到右上，第二行经过中心，第三行从左下取到右下。`glUniform2fv` 的第二个参数是 9，因为每个偏移量包含两个分量，18 个浮点数正好组成 9 个 `vec2`。边缘检测核把中心颜色乘 8，再减去周围 8 个采样值。模糊核则给中心、上下左右和四个角分别分配 $4/16$、$2/16$ 和 $1/16$ 的权重。试想一块颜色完全相同的区域，前者输出黑色，后者保留原色。

> **常见误解：** `shake` 能和另外两种特效一起生效，是否意味着它总会叠加模糊？顶点着色器单独检查 `shake`，所以画面仍会晃动。片段着色器依次检查 `chaos`、`confuse`、`shake`，只走第一个命中的分支。反色时仍然反色，检测边缘时仍然检测边缘，只有单独晃动时才应用模糊核。

> **进阶（采样间距）：** **偏移量使用归一化纹理坐标。** 原例的 $1/300$ 在 800 × 600 纹理上横向跨过约 2.67 个纹素，纵向跨过 2 个纹素。线性过滤会在相邻纹素之间插值。如果想看紧邻中心的八个纹素，就分别用 $1/800$ 和 $1/600$。这里保留原例的间距，靠近边缘时还会按 `GL_REPEAT` 取到另一侧的颜色。

由于所有管理帧缓冲器的概念已经在之前的教程中有过广泛的讨论，所以这次我不会深入其细节。下面是 `PostProcessor` 类的代码，它管理初始化、读写帧缓冲并将一个四边形渲染至屏幕。如果你理解了帧缓冲与抗锯齿章节的教程，你应该可以完全理解它的代码。

- **PostProcessor**：[头文件](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/post_processor.h)，[代码](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/post_processor)

本例的 `post_processor` 在 `init` 中为第一个帧缓冲分配多重采样渲染缓冲，为第二个帧缓冲分配单样本纹理。原例请求 8 个样本。本例先查询 `GL_MAX_SAMPLES`，再读回实际分配的样本数显示在窗口标题中。两个帧缓冲都要分别检查完整性。

```cpp
    /** @brief 在对象构造完成后分配附件，中途失败也能由析构函数回收。 */
    void init() {
        GLint maximum{};
        // OpenGL: 原例请求 8 个样本，先查询当前实现的渲染缓冲上限。
        glGetIntegerv(GL_MAX_SAMPLES, &maximum);
        if (maximum < 2)
            throw std::runtime_error{"Multisample color storage unavailable"};

        // OpenGL: GL_FRAMEBUFFER 同时设置读、写目标。二维场景不使用深度和模板。
        glGenFramebuffers(1, &ms_fbo);
        glBindFramebuffer(GL_FRAMEBUFFER, ms_fbo);
        // OpenGL: 颜色存储由渲染缓冲提供，两个附件使用相同的尺寸和格式。
        glGenRenderbuffers(1, &ms_color);
        glBindRenderbuffer(GL_RENDERBUFFER, ms_color);
        glRenderbufferStorageMultisample(GL_RENDERBUFFER, std::min(8, maximum), GL_RGBA8,
                                         window_width, window_height);
        // OpenGL: 驱动可选用更大的受支持样本数，标题显示实际值。
        glGetRenderbufferParameteriv(GL_RENDERBUFFER, GL_RENDERBUFFER_SAMPLES, &samples);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, ms_color);
        check_framebuffer("MSAA");
        glBindRenderbuffer(GL_RENDERBUFFER, 0U);

        glGenFramebuffers(1, &resolve_fbo);
        glBindFramebuffer(GL_FRAMEBUFFER, resolve_fbo);
        glGenTextures(1, &scene_texture);
        glBindTexture(GL_TEXTURE_2D, scene_texture);
        // OpenGL: 只分配第 0 级，第一次解析写入图像。循环寻址让偏移的画面从对边出现。
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, window_width, window_height, 0, GL_RGBA,
                     GL_UNSIGNED_BYTE, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        // OpenGL: 把单样本纹理的第 0 级作为解析目标。
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, scene_texture,
                               0);
        check_framebuffer("Resolve");
        glBindTexture(GL_TEXTURE_2D, 0U);
        glBindFramebuffer(GL_FRAMEBUFFER, 0U);
        configure_kernels();
    }
```

有趣的是 `BeginRender` 和 `EndRender` 函数。由于我们必须将整个游戏场景渲染至帧缓冲中，因此我们可以在场景的渲染代码之前和之后分别调用 `BeginRender` 和 `EndRender`。接着，这个类将处理幕后的帧缓冲操作。在游戏的渲染函数中使用 `PostProcessor` 类之前，先看看这两个函数在本例中的实现。

```cpp
    /** @brief 离屏画布总是 800 × 600，不沿用窗口缩放后的视口。 */
    void begin_render() const {
        glBindFramebuffer(GL_FRAMEBUFFER, ms_fbo);
        // OpenGL: 绑定帧缓冲不会自动改变视口，清屏作用于当前绘制目标。
        glViewport(0, 0, window_width, window_height);
        glClear(GL_COLOR_BUFFER_BIT);
    }

    /** @brief 同尺寸解析颜色，再回到窗口。缩放交给最后一遍绘制。 */
    void end_render() const {
        glBindFramebuffer(GL_READ_FRAMEBUFFER, ms_fbo);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, resolve_fbo);
        // OpenGL: 从多重采样附件解析到单样本纹理，GL_NEAREST 不指定取第几个样本。
        glBlitFramebuffer(0, 0, window_width, window_height, 0, 0, window_width, window_height,
                          GL_COLOR_BUFFER_BIT, GL_NEAREST);
        glBindFramebuffer(GL_FRAMEBUFFER, 0U);
    }
```

`begin_render` 把绘制目标切换到多重采样帧缓冲，`end_render` 则把它作为读目标，把附有纹理的帧缓冲作为写目标。`glBlitFramebuffer` 只传输颜色。最后绑定 0，同时将读、写目标切回默认帧缓冲。

下面看看怎样在游戏的渲染函数中使用这个类。`effects` 是 `game` 的成员，加载着色器后在 `game::init` 中初始化。

```cpp
    std::optional<post_processor> effects;
```

```cpp
    const auto& post_shader{resources.load_shader(
        dir / "postprocessing.vs", dir / "postprocessing.fs", nullptr, "postprocessing")};
    effects.emplace(post_shader);
    effects->init();
```

```cpp
void game::render(int width, int height) {
    // 暂停时只切换后期特效，复用同一张解析结果。单步或改变粒子绘制时才更新它。
    if (!paused || scene_dirty) {
        effects->begin_render();
        renderer->draw_sprite(resources.get_texture("background"), {0.0F, 0.0F},
                              {window_width, window_height});
        level.draw(*renderer);
        player->draw(*renderer);
        if (show_trail)
            particles->draw(*renderer, additive);
        ball->draw(*renderer);
        effects->end_render();
        scene_dirty = false;
    }
    effects->render(*renderer, width, height, static_cast<float>(effect_time), effect,
                    preview_shake || shake_steps > 0);
}
```

最后一次 `render` 调用将解析得到的纹理绑定到纹理单元 0，把特效开关和时间交给着色器并绘制四边形。暂停时只切换后期特效，复用同一张纹理就能准确对照前后的变化。

```cpp
    /** @brief 用窗口帧缓冲的实际像素尺寸居中放置 4:3 画面。 */
    void render(const sprite_renderer& renderer, int width, int height, float time,
                screen_effect effect, bool shake) const {
        const int unit{std::min(width / 4, height / 3)};
        glViewport((width - 4 * unit) / 2, (height - 3 * unit) / 2, 4 * unit, 3 * unit);
        // OpenGL: 清掉留边和晃动露出的区域。整幅画面已经合成，直接覆盖窗口颜色。
        glClear(GL_COLOR_BUFFER_BIT);
        glDisable(GL_BLEND);
        program.use();
        // OpenGL: 时间以秒为单位，布尔 uniform 用整数接口上传。
        glUniform1f(time_location, time);
        program.set_integer(shake_location, shake);
        program.set_integer(confuse_location, effect == screen_effect::confuse);
        program.set_integer(chaos_location, effect == screen_effect::chaos);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, scene_texture);
        renderer.draw_quad();
        // OpenGL: 下一帧的精灵与粒子还要使用混合。
        glEnable(GL_BLEND);
    }
```

在原例中，我们只需要将 `PostProcessor` 类中所需的特效属性设置为 `true`，其效果就可以立即可见。

本例用一个枚举选择普通画面、`confuse` 或 `chaos`，另用一个布尔值控制 `shake`。按 C 和 H 可以在两种互斥的特效间切换，再按一次当前的键即可关闭。按 S 可以独立预览晃动。

## Shake it

作为这些效果的演示，我们将模拟球击中坚固的混凝土块时的视觉冲击。每当小球撞上这样的砖块，只要让画面短暂晃动（shake），便能增强撞击的冲击感。

我们只想允许晃动效果持续一小段时间。我们可以通过声明一个保存剩余晃动时间的变量 `ShakeTime` 来实现这个功能。无论小球何时碰到坚固砖块，我们将这个变量重置为一个特定的持续时间：

原例把 `ShakeTime` 设为 0.05 秒，同时打开 `shake`。本例每秒模拟 120 步，0.05 秒正好是 6 步。我们用 `shake_steps` 记录还剩几步，只要它大于 0 就打开撞击晃动。

```cpp
    /** @brief 0.05 秒恰好是六个模拟步，用整数倒计时避免浮点相减残留。 */
    static constexpr int steps_per_second{120};
    static constexpr int shake_duration{steps_per_second * 50 / 1000};
    int shake_steps{};
```

```cpp
void game::do_collisions() {
    for (auto& brick : level.bricks) {
        if (brick.destroyed)
            continue;
        const auto [hit, dir, diff_vector]{check_collision(*ball, brick)};
        if (!hit)
            continue;
        if (!brick.solid) {
            brick.destroyed = true;
        } else {
            shake_steps = shake_duration;
            if (pause_on_hit) {
                paused = true;
                pause_on_hit = false;
            }
        }
        resolve_brick(*ball, brick, dir, diff_vector);
        title_dirty = true;
    }
    bounce_on_paddle(*ball, *player);
}
```

然后在游戏的 `Update` 函数中，我们逐渐减小 `ShakeTime` 的值，直到它降到 0 或更低，再停用撞击触发的 `shake` 特效。

这里的 `game::update` 每推进一个固定时间步就调用一次 `advance`。先扣掉上一步经过的时间，再处理新的碰撞。这样刚撞上坚固砖块时就能保留完整的 6 步。如果在这期间又碰到一块坚固砖，计数会重新回到 6。

```cpp
/** @brief 一次固定时间步。返回 false 表示演示已停下，丢弃剩余时间。 */
bool game::advance(float dt) {
    effect_time += dt;
    scene_dirty = true;
    if (ball->stuck)
        return true;

    // 在处理新碰撞前扣除上一步的时间，让本步新触发的晃动保留完整时长。
    if (shake_steps > 0) {
        --shake_steps;
        title_dirty = true;
    }
    ball->move(dt, window_width);
    do_collisions();
    if (ball->position.y >= window_height) {
        reset_demo();
        return false;
    }

    // 粒子按左上角定位。将 10 × 10 四边形的中心对准球心，再施加随机偏移。
    constexpr float half_particle_size{5.0F};
    const glm::vec2 offset{ball->radius - half_particle_size};
    particles->update(dt, *ball, 2U, offset);
    return true;
}
```

这样，在没有打开另外两种特效的情况下，每当我们碰到一个坚固砖块时，画面就会短暂地抖动与模糊，给玩家一些小球与坚固物体碰撞的视觉反馈。

[原例演示视频 · 击中坚固砖块时的晃动（MP4）](../img/07/11/postprocessing_shake.mp4)

你可以在[这里](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/game_postprocessing)找到更新后的 `Game` 类。

在下一节关于“道具”的教程中，我们将介绍另外两种特效的用法。

## 本仓库示例

[示例目录](../../apps/07_in_practice/11_postprocessing/)包含 [main.cpp](../../apps/07_in_practice/11_postprocessing/main.cpp) 和精灵、粒子、后期处理三对着色器。按[构建说明](../build.md)准备依赖后，在仓库根目录运行：

```powershell
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug --target 07_in_practice__11_postprocessing
.\build\mingw-gcc-debug\apps\07_in_practice\11_postprocessing\07_in_practice__11_postprocessing.exe
```

1. 按 1–4 选布局。用 A/D 移动挡板，贴板时按 F 换向，按空格发射。飞行中按 P 暂停。B 切换粒子混合方式，T 隐藏或显示拖尾。
2. 在暂停画面上，按 S 预览晃动，再按 S 关闭。接着按 C，再按 H。对照球的位置、挡板的方向和砖块的边缘。再按 H 回到原图。P 继续，N 前进一个时间步并暂停。
3. 按 2 后直接按空格，观察第一处撞击。想把这 0.05 秒看清楚，按 I 就能从第二份布局重新发射，并在撞上第一块坚固砖时自动暂停。此时标题显示 `Hit 6`。连按六次 N，观察 `Hit` 降到 0 时画面恢复清晰。`S: Off` 只表示手动预览已关闭。
4. R 复位当前布局，1–4 改选布局。两种操作都会清除预览并恢复默认的粒子显示方式。Esc 退出。

下面是本仓库 Release 窗口在同一暂停时刻的画面。先看原图和晃动，再看反色倒转和混沌。暂停时只能看到位移的一个瞬间，按 P 继续才能看到连续的运动。

| 原图 | 晃动与模糊 |
| --- | --- |
| ![本仓库实测，未开特效](../img/07/11/lab_normal.png) | ![本仓库实测，晃动与模糊](../img/07/11/lab_shake.png) |
| **反色倒转** | **混沌** |
| ![本仓库实测，反色倒转](../img/07/11/lab_confuse.png) | ![本仓库实测，边缘检测与循环偏移](../img/07/11/lab_chaos.png) |

按 I 后再看第二份布局。球撞上的是灰色的坚固砖，砖块还在。对比六步后小球的位置和整幅画面的清晰度。

| 撞击当步 | 六步后 |
| --- | --- |
| ![本仓库实测，撞击时剩余六步](../img/07/11/lab_impact.png) | ![本仓库实测，撞击晃动结束](../img/07/11/lab_expired.png) |

## 本章整体回顾

```mermaid
flowchart TD
    A["背景、砖块、挡板、粒子、小球"] --> B["多重采样帧缓冲的颜色渲染缓冲"]
    B -->|"glBlitFramebuffer 同尺寸解析"| C["单样本帧缓冲的颜色纹理"]
    C --> D["屏幕四边形：位置与纹理坐标"]
    D --> E["采样原图、模糊、反色或检测边缘"]
    E --> F["默认帧缓冲 → 交换缓冲"]
```

**碰撞决定什么时候晃动，后期处理决定这次撞击看起来是什么样子。** GLFW 提供输入、计时和窗口帧缓冲的像素尺寸。应用安排两遍绘制和中间的解析，按模拟时间驱动特效。OpenGL 规范定义帧缓冲、采样与绘制的行为，驱动在当前上下文中执行这些操作。

下一节：[道具](12_powerups.md)。
