# 道具

| 项目 | 信息 |
| --- | --- |
| 原文 | [Powerups](https://learnopengl.com/In-Practice/2D-Game/Powerups) |
| 作者 | Joey de Vries |
| 翻译 | [包纸](https://github.com/ShirokoSama) |
| 校对 | 暂无 |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/06%20In%20Practice/2D-Game/08%20Powerups/) |
| 本仓库示例 | [`07_in_practice__12_powerups`](../../apps/07_in_practice/12_powerups/main.cpp) |

> **中文底本原注：** 本节暂未进行完全的重写，错误可能会很多。如果可能的话，请对照原文进行阅读。如果有报告本节的错误，将会延迟至重写之后进行处理。

Breakout 已经接近完成了，但我们可以至少再增加一种游戏机制让它变得更酷。加点“道具”怎么样？

> **译注：** Powerups，很多游戏中都会用这个单词指代可以提升能力的道具，本文之后也会用道具一词作为其翻译。

这个想法是，每当一个砖块被摧毁时，它都有一定几率产生一个道具块。这样的道具块会缓慢降落，而且当它与玩家挡板发生接触时，会根据道具类型产生有趣的效果。例如，某一种道具可以让玩家挡板变长，另一种道具则可以让小球穿过可破坏的砖块。我们还可以添加一些会给玩家造成负面影响的道具。

**道具被接住以后，画面上的道具块就消失了，它的效果却可能还要持续一段时间。** 想想挡板接住一块粘性道具的情形。接下来我们要让道具块停止下落，让挡板变色，还得记住什么时候该恢复原色。

我们可以将道具建模为具有一些额外属性的 `game_object`，这也是为什么我们定义一个继承自 `game_object` 的 `power_up` 类并在其中增添了一些额外的成员属性。

```cpp
/** @brief 逻辑速度和计时共用每秒 120 步的模拟时钟。 */
constexpr int steps_per_second{120};
const glm::vec2 power_size{60.0F, 20.0F};
const glm::vec2 power_velocity{0.0F, 150.0F};

enum class power_type { speed, sticky, pass_through, pad_size_increase, confuse, chaos };

/** @brief 每种道具独立抽取。seconds 为 0 表示只在拾取时改变一次状态。 */
struct power_spec {
    power_type type;
    const char* texture;
    glm::vec3 color;
    int seconds;
    int chance;
};

/** @brief 掉落物消失后，限时效果仍可用同一个对象继续计时。 */
struct power_up : game_object {
    power_type type;
    int remaining_steps;
    bool activated{false};

    power_up(const power_spec& spec, glm::vec2 start, const texture_2d& texture)
        : game_object{start, power_size, texture, spec.color},
          type{spec.type},
          remaining_steps{spec.seconds * steps_per_second} {
        velocity = power_velocity;
    }
};
```

原例中的 `PowerUp` 类仅仅是一个有一些额外状态的 `GameObject`，所以只需要把它定义在一个头文件里，你可以在[这里](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/power_up.h)找到它。

原例中，每个道具以字符串的形式定义它的类型，还保存了持续时间和表示当前是否被激活的属性。在 Breakout 中，我们将添加 4 种增益道具与 2 种负面道具：

![六种道具，从左到右为加速、粘性、穿透、加宽、迷惑和混沌](../img/07/12/powerups.png)

- **Speed**：将小球的速率提高 20%
- **Sticky**：当小球与玩家挡板接触时，小球会保持粘在挡板上的状态直到再次按下空格键，这可以让玩家在释放小球前找到更合适的位置
- **Pass-Through**：对可破坏砖块跳过反弹和重定位，使小球可以穿过并摧毁多个砖块
- **Pad-Size-Increase**：给玩家挡板增加 50 个画布单位的宽度（在原始窗口中为 50 像素）
- **Confuse**：短时间内激活 `confuse` 后期特效，迷惑玩家
- **Chaos**：短时间内激活 `chaos` 后期特效，使玩家迷失方向

你可以在下面找到道具的高质量纹理：

- **纹理**：[Speed](https://learnopengl.com/img/in-practice/breakout/textures/powerup_speed.png)、[Sticky](https://learnopengl.com/img/in-practice/breakout/textures/powerup_sticky.png)、[Pass-Through](https://learnopengl.com/img/in-practice/breakout/textures/powerup_passthrough.png)、[Pad-Size-Increase](https://learnopengl.com/img/in-practice/breakout/textures/powerup_increase.png)、[Confuse](https://learnopengl.com/img/in-practice/breakout/textures/powerup_confuse.png)、[Chaos](https://learnopengl.com/img/in-practice/breakout/textures/powerup_chaos.png)。

与关卡中的砖块纹理类似，每个道具纹理都是完全灰度的，这使得我们在将其与颜色向量相乘时可以保留原有的明暗变化。

本例在 [`assets/textures/in_practice/powerups/`](../../assets/textures/in_practice/powerups/) 中放了六张自制的灰度标签。数字对应按键，文字对应效果。`game::init` 按配置加载纹理，下面的 `spec.texture` 既是文件主名，也是查找纹理的名字。

```cpp
    for (const auto& spec : power_specs) {
        const auto path{dir_textures / "powerups" / (std::string{spec.texture} + ".png")};
        resources.load_texture(path, spec.texture);
    }
```

看一下实际使用的[精灵片段着色器](../../apps/07_in_practice/12_powerups/sprite.fs)。白色区域会染成指定的颜色，灰色区域会暗一些，透明边角仍然透明。

```glsl
#version 330 core
in vec2 tex_coord;
out vec4 frag_color;

uniform sampler2D image;
uniform vec3 sprite_color;

void main() {
    frag_color = vec4(sprite_color, 1.0) * texture(image, tex_coord);
}
```

因为我们需要跟踪游戏中正在下落和已经激活的道具的类型、持续时间、相关效果等状态，所以我们将它们存储在 `game` 类的一个容器内：

```cpp
    std::vector<power_up> power_ups;
    void spawn_power_ups(const game_object& block);
    bool activate_power_up(const power_up& item);
    void update_power_ups(float dt);
    bool is_other_power_up_active(power_type type) const;
```

我们还定义了两个管理道具的函数，`spawn_power_ups` 在给定的砖块位置尝试生成道具，`update_power_ups` 管理道具的移动、计时和清理。

这里用枚举 `power_type` 区分道具。`power_spec` 存放同类道具共用的配置。`power_up` 表示某一次掉落，继承了位置、大小、纹理、颜色和速度。道具块宽 60、高 20，画布的 $y$ 轴向下，所以速度 $(0,150)$ 表示每秒向下移动 150 个画布单位。

## SpawnPowerUps

每次砖块被摧毁时，我们希望以一定几率生成一个道具，这个功能可以在 `game` 的 `spawn_power_ups` 函数中找到：

先把六次判断用到的类型、纹理名、颜色、持续秒数和概率分母按顺序排好。

```cpp
/** @brief 配置顺序同时对应数字键 1–6 和灰度标签上的编号。 */
const std::array power_specs{
    power_spec{power_type::speed, "speed", {0.5F, 0.5F, 1.0F}, 0, 75},
    power_spec{power_type::sticky, "sticky", {1.0F, 0.5F, 1.0F}, 20, 75},
    power_spec{power_type::pass_through, "pass", {0.5F, 1.0F, 0.5F}, 10, 75},
    power_spec{power_type::pad_size_increase, "wide", {1.0F, 0.6F, 0.4F}, 0, 75},
    power_spec{power_type::confuse, "confuse", {1.0F, 0.3F, 0.3F}, 15, 15},
    power_spec{power_type::chaos, "chaos", {0.9F, 0.25F, 0.25F}, 15, 15},
};
```

```cpp
/** @brief 在闭区间 [1, chance] 等概率取整数，避免对随机数直接取模的偏差。
 * @pre chance 为正数。
 */
bool should_spawn(std::mt19937& engine, int chance) {
    std::uniform_int_distribution<int> roll{1, chance};
    return roll(engine) == 1;
}

void game::spawn_power_ups(const game_object& block) {
    for (const auto& spec : power_specs) {
        if (should_spawn(random_engine, spec.chance))
            power_ups.emplace_back(spec, block.position, resources.get_texture(spec.texture));
    }
}
```

这样的 `spawn_power_ups` 函数以一定几率（每种增益道具 $1/75$，每种负面道具 $1/15$）生成一个新的 `power_up` 对象，并设置其属性。每种道具都有特定的颜色，使它们更具有辨识度。类型也决定了持续时间的秒数。若值为 0，则在拾取时直接改变球速或挡板宽度，改动保留至本轮重置。除此之外，每个道具初始化时传入被摧毁砖块的位置与上一小节给出的对应纹理。

> **进阶（独立掉落）：** **一次摧毁砖块会做六次判断，因此一块砖可以掉落多个道具。** 想知道一块砖至少掉落一个道具的概率，先算它什么也不掉的概率。四种增益道具都没掉是 $(74/75)^4$，两种负面道具都没掉是 $(14/15)^2$。用 1 减去两者的乘积，得到约 17.4%。本例在闭区间 `[1, chance]` 上均匀取整数，取到 1 就生成。

## 激活道具

接下来我们更新游戏的 `do_collisions` 函数，使它不只检查小球与砖块和挡板的碰撞，还检查挡板与所有未被销毁的道具的碰撞。注意我们在砖块被摧毁的同时调用 `spawn_power_ups` 函数。

先看 `do_collisions` 调用的 `hit_bricks`。坚固砖只触发[上一节](11_postprocessing.md)的撞击晃动和反弹。只有原先还在、这一步刚被摧毁的砖块才会触发掉落判定。

```cpp
/** @brief 穿透只跳过普通砖的反弹和重定位。检测、销毁和掉落仍然发生。 */
void game::hit_bricks() {
    for (auto& brick : level.bricks) {
        if (brick.destroyed)
            continue;
        const auto [hit, dir, diff_vector]{check_collision(*ball, brick)};
        if (!hit)
            continue;
        if (!brick.solid) {
            brick.destroyed = true;
            spawn_power_ups(brick);
        } else {
            shake_steps = shake_duration;
        }
        if (!(ball->pass_through && !brick.solid))
            resolve_brick(*ball, brick, dir, diff_vector);
    }
}
```

小球是圆形，而挡板和道具块都可以用轴对齐的矩形来表示。还记得[碰撞检测](08_collision_detection.md)里沿两个轴分别比较区间的办法吗？这里两个轴都要相交，边缘相接也算接住了。

```cpp
/** @brief 挡板和道具都用轴对齐的外接矩形，边缘相接也算拾取。 */
bool touches(const game_object& a, const game_object& b) {
    return a.position.x <= b.position.x + b.size.x && b.position.x <= a.position.x + a.size.x &&
           a.position.y <= b.position.y + b.size.y && b.position.y <= a.position.y + a.size.y;
}
```

```cpp
void game::do_collisions() {
    if (!ball->stuck) {
        hit_bricks();
        if (bounce_on_paddle(*ball, *player)) {
            ball->stuck = ball->sticky;
            if (ball->stuck)
                ball->position = on_paddle(*player, ball->radius);
            title_dirty = true;
        }
    }

    for (auto& item : power_ups) {
        if (item.destroyed)
            continue;
        if (item.position.y >= window_height) {
            item.destroyed = true;
            continue;
        }
        if (touches(*player, item)) {
            item.activated = activate_power_up(item);
            item.destroyed = true;
            title_dirty = true;
        }
    }
}
```

对所有未被销毁的道具，我们检查它是否接触到了玩家挡板，或已经完全落出屏幕底部。无论哪种情况我们都把道具块标为已销毁，但只有与玩家挡板接触时，才尝试激活这个道具。

这里比较的是道具块**上边缘**的坐标。上边缘到达 600 时，整块道具已经在画布以外，直接跳过拾取检查。即使小球还粘在挡板上，道具也会继续下落，挡板仍然能接住它。

要激活道具，我们把它传给 `activate_power_up` 函数。若成功启用了一个需要计时的效果，就将它的 `activated` 属性设为 `true`：

```cpp
/** @brief 限时道具返回 true 以保留计时记录。本轮的一次性改动和被互斥规则拒绝的效果无需计时。 */
bool game::activate_power_up(const power_up& item) {
    switch (item.type) {
        case power_type::speed: {
            // 连续拾取时限制每步位移不超过一个半径，减轻离散检测的穿透问题。
            const float speed{glm::length(ball->velocity)};
            const float limit{ball->radius * steps_per_second};
            if (speed > 0.0F)
                ball->velocity *= std::min(1.2F, limit / speed);
            return false;
        }
        case power_type::sticky:
            ball->sticky = true;
            player->color = {1.0F, 0.5F, 1.0F};
            break;
        case power_type::pass_through:
            ball->pass_through = true;
            ball->color = {1.0F, 0.5F, 0.5F};
            break;
        case power_type::pad_size_increase: {
            const float center{player->position.x + player->size.x * 0.5F};
            player->size.x = std::min(player->size.x + 50.0F, static_cast<float>(window_width));
            player->position.x =
                std::clamp(center - player->size.x * 0.5F, 0.0F, window_width - player->size.x);
            if (ball->stuck)
                ball->position = on_paddle(*player, ball->radius);
            return false;
        }
        case power_type::confuse:
            if (effect == screen_effect::chaos)
                return false;
            effect = screen_effect::confuse;
            break;
        case power_type::chaos:
            if (effect == screen_effect::confuse)
                return false;
            effect = screen_effect::chaos;
            break;
    }
    return true;
}
```

`activate_power_up` 的目的正如其名称，它按本章教程之前所预设的那样激活一个道具的效果。我们检查道具的类型并相应地改变游戏状态。对于 **Sticky** 和 **Pass-Through** 效果，我们也相应地改变了挡板和小球的颜色，让玩家知道当前激活了哪种效果。

例如，接住 `FLIP` 以后，画面已经反色倒转。这时再接住 `EDGE`，后者会消失，但不会启动混沌计时，也不会等到反色结束后再生效。先接住 `EDGE` 时同理。

重复拾取加速和加宽道具时，前者把当前速度向量乘以 1.2，后者将挡板加宽 50。本例允许用按键反复生成道具，因此把速率上限设为每步移动一个球半径，即每秒 1,500 个画布单位，挡板最宽为 800。挡板尽量以中心为准向两边伸展，碰到边界时向画布内调整。

因为 **Sticky** 和 **Pass-Through** 效果稍微改变了一些原有的游戏逻辑，所以我们将这些效果作为属性存储在小球对象中，这样我们可以根据小球当前激活了什么效果而改变游戏逻辑。这里给 `ball_object` 增加了两个属性。为了完整起见，下面给出更新后的结构体定义：

```cpp
/** @brief 位置和尺寸沿用精灵外接矩形的约定，贴板时只跟随挡板。 */
struct ball_object : game_object {
    float radius;
    bool stuck{true};
    bool sticky{};
    bool pass_through{};

    /** @brief 用直径确定精灵的宽高，保留发射时的初速度。 */
    ball_object(glm::vec2 start, float ball_radius, glm::vec2 speed, const texture_2d& texture)
        : game_object{start, glm::vec2{2.0F * ball_radius}, texture}, radius{ball_radius} {
        velocity = speed;
    }

    /** @brief 自由运动时只处理左右墙和顶边，返回外接矩形左上角。 */
    glm::vec2 move(float dt, float width);
    /** @brief 重新贴板，同时恢复下一次发射的速度。 */
    void reset(glm::vec2 start, glm::vec2 speed) {
        position = start;
        velocity = speed;
        stuck = true;
        sticky = pass_through = false;
        color = glm::vec3{1.0F};
    }
};
```

- **BallObject**：[头文件](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/ball_object.h)，[代码](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/ball_object)

这样我们可以通过改动 `do_collisions` 函数中小球与挡板碰撞的代码便捷地实现 **Sticky** 效果。

```cpp
        if (bounce_on_paddle(*ball, *player)) {
            ball->stuck = ball->sticky;
            if (ball->stuck)
                ball->position = on_paddle(*player, ball->radius);
            title_dirty = true;
        }
```

在这里我们将小球的 `stuck` 属性设置为它自己的 `sticky` 属性。若 **Sticky** 效果被激活，那么小球则会在与挡板接触时粘在上面，玩家需要再次按下空格键来释放它。

> **常见误解：** `sticky` 表示下一次接球时能否粘住小球，`stuck` 则表示球此刻是否贴在挡板上。拾取道具时，飞行中的球不会立刻回到挡板。倒计时结束时，已经贴住的球也不会自己飞出去。我们可以移动挡板，选好位置再按空格。

在同一个 `do_collisions` 函数调用的 `hit_bricks` 中还有个为了实现 **Pass-Through** 效果的类似小改动。当小球的 `pass_through` 属性被设置为 `true` 时，我们跳过对可破坏砖块的反弹和重定位。

```cpp
        if (!(ball->pass_through && !brick.solid))
            resolve_brick(*ball, brick, dir, diff_vector);
```

前面的结构化绑定已经从碰撞结果中取出了方向 `dir` 和差向量 `diff_vector`。如果还需要反弹，`resolve_brick` 就像[碰撞处理](09_collision_resolution.md)里那样，对左、右碰撞修正水平方向，对上、下碰撞修正竖直方向。穿透时仍要检测碰撞、摧毁普通砖块并判断是否掉落道具。遇到坚固砖块时，小球仍会弹回来。

其他效果只要更改游戏的状态就能实现，如小球的速度、挡板的尺寸和传给 `post_processor` 的特效类型。

## 更新道具

现在剩下要做的就是保证道具生成后可以移动，并且让限时效果在持续时间用尽后失效，否则道具将永远保持激活状态。

在游戏的 `update_power_ups` 函数中，我们根据道具的速度移动它，并减少已激活道具的剩余时间。每当剩余步数减至 0 时，我们令其失效，并恢复相关变量的状态。

```cpp
void game::update_power_ups(float dt) {
    for (auto& item : power_ups) {
        if (!item.destroyed)
            item.position += item.velocity * dt;
        if (!item.activated)
            continue;
        --item.remaining_steps;
        if (item.remaining_steps % steps_per_second == 0)
            title_dirty = true;
        if (item.remaining_steps > 0)
            continue;

        item.activated = false;
        if (is_other_power_up_active(item.type))
            continue;
        switch (item.type) {
            case power_type::sticky:
                ball->sticky = false;
                player->color = glm::vec3{1.0F};
                break;
            case power_type::pass_through:
                ball->pass_through = false;
                ball->color = glm::vec3{1.0F};
                break;
            case power_type::confuse:
            case power_type::chaos:
                effect = screen_effect::normal;
                break;
            case power_type::speed:
            case power_type::pad_size_increase:
                break;
        }
    }

    const auto end{std::remove_if(power_ups.begin(), power_ups.end(), [](const power_up& item) {
        return item.destroyed && !item.activated;
    })};
    power_ups.erase(end, power_ups.end());
}
```

你可以看到，对于每个限时效果，我们先将 `power_up` 的 `activated` 属性设为 `false`。如果这是最后一个同类效果，就通过重置相关变量来停用它。在 `update_power_ups` 结束时，我们遍历 `power_ups` 容器，若一个道具已被销毁且不再生效，则移除它。这里先使用 `std::remove_if` 函数，通过给定的 lambda 表达式判断哪些对象应该移除。

> **重要：** `std::remove_if` 把需要保留的元素按原来的相对顺序移到前面，返回指向新逻辑末尾的迭代器。容器的大小还没有改变，尾段的元素仍然有效，但值未指定，不能把这段当作被删除元素的清单。容器的 `erase` 函数接着擦除从这个迭代器到原末尾之间的元素。参见 C++ 标准草案的 [remove](https://eel.is/c++draft/alg.remove) 与 [vector::erase](https://eel.is/c++draft/vector.modifiers)。

每个固定时间步先更新已有道具，再检查新碰撞。因而接住道具的那一步不会马上扣掉它的一步寿命。当步标记的漏接道具和无需计时的道具会在下一步清理。

举个例子，数组里依次放着已经接住的加速道具、还剩 8 秒的粘性道具、正在下落的加宽道具。加速已经改变了球速，无须继续计时。后两个对象则要保留。`remove_if` 把它们依次排到前两个位置，`erase` 再将数组的大小从 3 改成 2。因为这里会移动赋值，`game_object` 用 `std::reference_wrapper` 保存对纹理的引用，这样道具移动时也能带上正确的贴图。

可能会发生这样的情况：当一个道具在激活状态时，另一个同类道具与挡板发生了接触。在这种情况下，当前的 `power_ups` 容器中就有超过一个同类道具处于激活状态。然后，当这些道具中的一个被停用时，我们不应使其效果失效，因为另一个相同类型的道具仍处于激活状态。出于这个原因，我们使用 `is_other_power_up_active` 检查是否有同类道具处于激活状态。只有当它返回 `false` 时，我们才停用这个道具的效果。这样，给定类型的道具的持续时间就可以延长到最近一次激活的那份道具到期为止。

```cpp
/** @brief 调用前已取消当前道具的激活标记，只检查其余同类记录。 */
bool game::is_other_power_up_active(power_type type) const {
    return std::any_of(power_ups.begin(), power_ups.end(), [type](const power_up& item) {
        return item.activated && item.type == type;
    });
}
```

这个函数简单地检查是否有同类道具处于激活状态，如果有则返回 `true`。

> **进阶（叠加计时）：** **同类道具各自倒计时，最后一份到期才撤销效果。** 在第 0 秒接住第一份粘性道具，第 12 秒又接住第二份。第 20 秒第一份到期，先清掉它自己的激活标记，再检查其他记录。这时第二份还剩 12 秒，挡板继续保持粉色。到第 32 秒，第二份也到期，挡板才恢复原色。两次拾取并不会把持续时间加成 40 秒。

最后剩下的一件事便是渲染道具：

```cpp
void game::render(int width, int height) {
    // 暂停时复用前一张解析结果，单步或放入新道具后才需要重绘。
    if (!paused || scene_dirty) {
        effects->begin_render();
        renderer->draw_sprite(resources.get_texture("background"), {0.0F, 0.0F},
                              {window_width, window_height});
        level.draw(*renderer);
        player->draw(*renderer);
        for (const auto& item : power_ups) {
            if (!item.destroyed)
                item.draw(*renderer);
        }
        particles->draw(*renderer);
        ball->draw(*renderer);
        effects->end_render();
        scene_dirty = false;
    }
    effects->render(*renderer, width, height, static_cast<float>(effect_time), effect,
                    shake_steps > 0);
}
```

道具和背景、砖块、挡板、粒子、小球一起画入同一个多重采样帧缓冲。只要 `destroyed` 已经为真，就跳过这个道具块。这样接住的道具即使还在计时，也不会继续画在挡板上。

结合所有的这些功能，我们有了一个可以运作的道具系统，它不仅使游戏更有趣，还使游戏更具有挑战性。它看上去会像这样：

[原例演示视频 · 道具掉落、拾取与效果（MP4）](../img/07/12/powerups.mp4)

你可以在下面找到所有更新后的代码（当关卡重置时我们同时重置所有道具效果）：

- **Game**：[头文件](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/game_powerups.h)，[代码](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/game_powerups)

本例在失球、复位或切换布局时清空道具容器，恢复后期处理、挡板、小球和粒子。这样上一轮尚未落地的道具也不会留到下一轮。

```cpp
void game::reset_player() {
    power_ups.clear();
    effect = screen_effect::normal;
    player->size = player_size;
    player->color = glm::vec3{1.0F};
    player->position = player_start;
    player->velocity = glm::vec2{0.0F};
    ball->reset(on_paddle(*player, ball->radius), initial_ball_velocity);
    elapsed = 0.0;
    particles->reset();
    scene_dirty = true;
    shake_steps = 0;
    effect_time = 0.0;
    paused = false;
    title_dirty = true;
}
```

## 本仓库示例

[示例源码](../../apps/07_in_practice/12_powerups/main.cpp)沿用上一节的三对着色器。按[构建说明](../build.md)准备依赖后，在仓库根目录运行：

```powershell
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug --target 07_in_practice__12_powerups
.\build\mingw-gcc-debug\apps\07_in_practice\12_powerups\07_in_practice__12_powerups.exe
```

按空格发射小球，A/D 移动挡板，贴板时按 F 换向。打碎普通砖，观察有没有道具落下来。用 L 循环选择四份布局，R 复位当前布局，Esc 退出。

**想对照六种道具，可以先按 P 暂停，再按 G。** 下面是本仓库 Release 窗口的实测画面。按 N 单步，观察六个标签一起下落。再按 P 继续。

![本仓库实测，六个道具的编号、灰度标签和染色](../img/07/12/lab_gallery.png)

数字键 1–6 让指定道具从挡板正上方落下。保持挡板不动，经过 1 秒模拟时间就能接住。趁道具还在下落时移开挡板，也可以观察漏接。键盘演示只指定生成位置和种类，仍要经过下落、检测、拾取和清理。正常的砖块随机掉落一直有效。

| 按键和标签 | 接住后观察什么 | 持续时间 |
| --- | --- | --- |
| 1 FAST | 标题中的 `Speed` 从约 364 增至 437 | 本轮 |
| 2 HOLD | 挡板变粉色，下一次接球时能粘住球 | 20 秒 |
| 3 PASS | 球变红，穿过普通砖并摧毁它们 | 10 秒 |
| 4 WIDE | 标题中的 `Width` 从 100 增至 150 | 本轮 |
| 5 FLIP | 整幅画面反色倒转 | 15 秒 |
| 6 EDGE | 画面沿圆形轨迹移动，突出物体边缘 | 15 秒 |

窗口标题按效果显示剩余秒数，向上取整。同类效果同时存在时，显示剩余时间最长的那一份。P 暂停时倒计时也暂停。

1. **观察粘球。** 在第一份布局中依次接住 1、4 和 2，再按 V 竖直发射。保持挡板不动，球会沿原路返回并贴在挡板上。用 A/D 移动挡板，再按空格释放小球。
2. **观察穿透。** 按 R 复位，接住 3 后按 V。前两排蓝砖会接连被打掉。按 L 切换到第二份布局，接住 3 后直接按空格斜向发射，比较击中灰色坚固砖时的反弹。
3. **观察互斥。** 按 R 复位，先接住 5，再接住 6。标题中的 `Flip` 仍在倒计时，`Edge` 为 0。复位后先接住 6，观察另一种效果。

下面是本仓库的实测截图。左上图同时使用加速、加宽和粘性，右上图在穿透第二排普通砖时暂停。

| 粘球与加宽 | 穿透普通砖 |
| --- | --- |
| ![实测，球粘在加宽后的粉色挡板上](../img/07/12/lab_held.png) | ![实测，穿透时小球继续向上运动](../img/07/12/lab_pass.png) |
| **反色倒转** | **混沌** |
| ![实测，迷惑道具激活反色倒转](../img/07/12/lab_confuse.png) | ![实测，混沌道具激活边缘检测](../img/07/12/lab_chaos.png) |

## 本章整体回顾

```mermaid
flowchart TD
    A["摧毁普通砖"] --> B["分别判断六种道具是否掉落"]
    B --> C["生成并下落"]
    C --> D{"碰到挡板？"}
    D -->|仍在下落| C
    D -->|未接住且完全出界| E["标为已销毁"]
    D -->|接住| F["隐藏道具块，按类型尝试激活"]
    F -->|立即改动或互斥被拒绝| G["清理不再生效的记录"]
    E --> G
    F -->|限时效果| H["逐步倒计时"]
    H -->|到期| I{"还有同类效果吗？"}
    I -->|有| G
    I -->|没有| J["恢复对应状态"]
    J --> G
```

**绘制时看道具块还在不在，更新时看效果还剩多久。** GLFW 提供输入和时间，应用负责生成、碰撞、计时和状态恢复。精灵着色器为灰度纹理着色，后期处理着色器负责画面变化。OpenGL 规范定义采样、混合和绘制行为，驱动执行这些命令。

下一节：[音效](13_audio.md)。
