# 碰撞处理

| 项目 | 信息 |
| --- | --- |
| 原文 | [Collision resolution](https://learnopengl.com/In-Practice/2D-Game/Collisions/Collision-resolution) |
| 作者 | Joey de Vries |
| 翻译 | [aillieo](https://github.com/aillieo) |
| 校对 | 暂未校对 |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/06%20In%20Practice/2D-Game/05%20Collisions/03%20Collision%20resolution/) |
| 本仓库示例 | [`07_in_practice__09_collision_resolution`](../../apps/07_in_practice/09_collision_resolution/main.cpp) |

> **中文底本原注：** 本节暂未进行完全的重写，错误可能会很多。如果可能的话，请对照原文进行阅读。如果有报告本节的错误，将会延迟至重写之后进行处理。

[上个教程](08_collision_detection.md)的最后，我们得到了一种有效的碰撞检测方案。但是球对检测到的碰撞没有反应，它仅仅是径直穿过所有的砖块。我们希望球会从撞击到的砖块**反弹**。此教程将讨论如何使用AABB-圆碰撞方案实现这项称为**碰撞处理**(Collision Resolution)的功能。

当碰撞发生时，我们希望做两件事。首先重新定位球，让它不再与另一个物体重叠。其次是改变球的速度方向，使它看起来像是从物体上弹了回来。

**碰撞检测告诉我们球碰到了什么，碰撞处理决定把球移到哪里、接下来往哪个方向走。** 只改变速度，球可能还陷在砖块里。只把球移出来，下一步它又会朝砖块里面走。

### 碰撞重定位

为了把球对象定位到碰撞的AABB的外部，我们必须明确球侵入包围盒的距离。为此我们要回顾上一节教程中的示意图：

![圆心 C、砖块上的最近点 P 和球侵入砖块的部分](../img/07/09/collisions_aabb_circle_resolution.png)

此时球稍稍进入了AABB，所以检测到了碰撞。我们现在希望将球移出AABB，使它仅仅碰触到AABB。为了确定需要将球从AABB中移出多少距离，我们需要找出图中的侵入量 $R$。矢量 $\bar{V}$ 是最近点 $\bar{P}$ 和球心 $\bar{C}$ 的差矢量，即 $\bar{V}=\bar{P}-\bar{C}$。图中球心在包围盒外，球的半径为 $r$，用半径减去这段距离就得到了侵入量。

$$
R=r-\lVert\bar{V}\rVert
$$

有了 $R$ 之后，沿着从最近点指向球心的方向将球的位置偏移 $R$，就将球直接放置在与AABB紧邻的位置。此时球已经被重定位到合适的位置。

图中砖块在球的右边。假如球的半径是 12.5，球心离砖块左侧只有 10 个单位，就应当向左移 2.5 个单位。注意这里相减的是两个长度。要得到位移矢量，还得确定方向。

### 碰撞方向

下一步我们需要确定碰撞之后如何更新球的速度。对于Breakout我们使用以下规则来改变球的速度：

1. 如果球撞击AABB的右侧或左侧，它的水平速度（`x`）将会反转。
2. 如果球撞击AABB的上侧或下侧，它的垂直速度（`y`）将会反转。

但是如何判断球撞击AABB的方向呢？解决这一问题有很多种方法，其中之一是对于每个砖块使用4个AABB而不是1个AABB，并把它们放置到砖块的每个边上。使用这种方法我们可以确定被碰撞的是哪个AABB和哪个边。但是有一种使用点积（dot product）的更简单的方法。

您或许还记得[变换](../01_getting_started/07_transformations.md)教程中两个单位矢量的点积等于它们夹角的余弦。如果我们定义指向北、南、西和东的四个矢量，然后计算它们和给定矢量的夹角会怎么样？把这四个单位方向矢量分别与归一化后的给定矢量做点积，结果最大的那个方向就是与给定矢量最接近的方向。点积能取得的最大值为`1.0F`，代表`0`度角。

这一过程如下代码所示：

下面的 C++ 代码均摘自[碰撞处理示例的 `main.cpp`](../../apps/07_in_practice/09_collision_resolution/main.cpp)。本例把 `target` 定义为球要移出的方向。画布的原点在左上角，向右为正 x，向下为正 y。

```cpp
/** @brief 找出与非零向量夹角最小的坐标轴方向。相等时保留先遇到的方向。 */
direction vector_direction(glm::vec2 target) {
    const std::array compass{glm::vec2{0.0F, -1.0F}, glm::vec2{1.0F, 0.0F}, glm::vec2{0.0F, 1.0F},
                             glm::vec2{-1.0F, 0.0F}};
    const glm::vec2 unit{glm::normalize(target)};
    float best_dot{-1.0F};
    direction best{direction::up};
    for (std::size_t i{0U}; i < compass.size(); ++i) {
        const float score{glm::dot(unit, compass[i])};
        if (score > best_dot) {
            best_dot = score;
            best = static_cast<direction>(i);
        }
    }
    return best;
}
```

此函数比较了`target`矢量和`compass`数组中各方向矢量。`compass`数组中与`target`角度最接近的矢量，就是返回给函数调用者的方向。这里的`direction`是一个枚举类型，在本例中与`game`类定义在同一个文件中：

```cpp
/** @brief 方向指球应离开砖块的方向。画布原点在左上角。 */
enum class direction { up, right, down, left };
```

> **常见误解：** 图中的 $\bar{V}$ 可以直接用作移出方向。它从球心指向最近点。图里的 $\bar{V}$ 指向右边，而球要向左移，所以这里传给 `vector_direction` 的是 $-\bar{V}$。如果传入的向量是 $(-3,-4)$，归一化后就是 $(-0.6,-0.8)$，与上、右、下、左四个方向的点积依次为 0.8、−0.6、−0.8、0.6，选出的方向是上。

既然我们已经知道了如何获得$R$以及如何判断球撞击AABB的方向，我们开始编写碰撞处理的代码。

### AABB - 圆碰撞检测

为了计算碰撞处理所需的数值，我们要从碰撞检测函数中获取更多的信息。除了 `true` 或 `false`，还要知道移出方向及差矢量 $\bar{V}$。因此我们要返回一个包含这些信息的**元组**（tuple）。你可以在头文件 `<tuple>` 中找到 `std::tuple`。

为了更好地组织代码，我们把碰撞相关的数据用类型别名`collision`表示：

```cpp
/** @brief 依次记录是否命中、移出方向、从圆心指向最近点的向量。 */
using collision = std::tuple<bool, direction, glm::vec2>;
```

这里的 `using` 与原例的 `typedef` 都是给类型取别名。后面可以直接用结构化绑定把元组中的三个值分别取出来。

接下来我们还需要修改`check_collision`函数的代码，使其返回值除了`true`或`false`以外，还包含方向和差矢量：

```cpp
/** @brief 先在以包围盒中心为原点的坐标系内限制偏移，再平移回画布。 */
glm::vec2 closest_point(glm::vec2 center, const game_object& box) {
    const glm::vec2 half_extents{box.size * 0.5F};
    const glm::vec2 aabb_center{box.position + half_extents};
    const glm::vec2 difference{center - aabb_center};
    const glm::vec2 clamped{glm::clamp(difference, -half_extents, half_extents)};
    return aabb_center + clamped;
}
```

```cpp
/** @brief 圆心在盒内或边界上时，改用最近的面，避免归一化零向量。 */
direction nearest_face(glm::vec2 center, const game_object& box) {
    const glm::vec2 offset{center - box.position};
    const std::array distances{offset.y, box.size.x - offset.x, box.size.y - offset.y, offset.x};
    const auto nearest{std::min_element(distances.begin(), distances.end())};
    return static_cast<direction>(nearest - distances.begin());
}

collision check_collision(const ball_object& ball, const game_object& box) {
    const glm::vec2 center{ball.position + glm::vec2{ball.radius}};
    const glm::vec2 difference{closest_point(center, box) - center};
    const float distance{glm::length(difference)};
    if (distance > ball.radius)
        return {false, direction::up, glm::vec2{0.0F}};
    const direction dir{distance == 0.0F ? nearest_face(center, box)
                                         : vector_direction(-difference)};
    return {true, dir, difference};
}
```

上一节比较两种检测效果时，圆与砖块相切不算命中。这一节按照碰撞处理案例的约定，只有距离大于半径时才返回 `false`。恰好相切时还要看运动方向。如果球已经在离开砖块，就不应再把它弹回去。未命中时返回的 `up` 只是占位值。

> **进阶（圆心落在盒内）：** **当最近点就是圆心时，零向量无法给出移出方向。** 这时不能直接归一化。试着把球心放在砖块左侧边缘往里 3 个单位的地方。如果左边最近，要先走完这 3 个单位才能让球心到达边缘，再走一个半径才能把整个球移出来。本例选择离圆心最近的面，距离并列时按上、右、下、左的顺序选取。

`game`类的`do_collisions`函数现在不仅检测是否出现了碰撞，而且在碰撞发生时会有适当的动作。此函数现在会计算碰撞侵入的程度（如本教程一开始的示意图中所示）并且基于碰撞方向在球的位置矢量上加上或减去相应的偏移量。

```cpp
void game::do_collisions() {
    for (auto& brick : level.bricks) {
        if (brick.destroyed)
            continue;
        const auto [hit, dir, diff_vector]{check_collision(*ball, brick)};
        if (!hit)
            continue;
        if (!brick.solid)
            brick.destroyed = true;
        resolve_brick(*ball, brick, dir, diff_vector);
        ++brick_hits;
        title_dirty = true;
    }
    if (mode == lesson::full && bounce_on_paddle(*ball, *player, paddle_rule::separate)) {
        ++paddle_hits;
        title_dirty = true;
    }
}
```

```cpp
/** @brief 沿选定轴消除重叠。只有球还在向该面运动时才反转速度。 */
void resolve_brick(ball_object& ball, const game_object& box, direction dir,
                   glm::vec2 diff_vector) {
    const bool horizontal{dir == direction::left || dir == direction::right};
    const int axis{horizontal ? 0 : 1};
    const float sign{dir == direction::left || dir == direction::up ? -1.0F : 1.0F};
    float penetration{ball.radius - std::abs(diff_vector[axis])};
    if (diff_vector == glm::vec2{0.0F}) {
        const float face{box.position[axis] + (sign > 0.0F ? box.size[axis] : 0.0F)};
        const float center{ball.position[axis] + ball.radius};
        penetration += std::abs(center - face);
    }
    ball.position[axis] += sign * penetration;
    if (sign * ball.velocity[axis] < 0.0F)
        ball.velocity[axis] = -ball.velocity[axis];
}
```

不要被函数的复杂度给吓到，因为它仅仅是我们目前为止的概念的直接转化。首先我们会检测碰撞，如果发生了碰撞且砖块可以被摧毁，那么就销毁砖块。然后我们从元组中获取到了碰撞的方向`dir`以及表示$\bar{V}$的差矢量`diff_vector`，最终完成碰撞处理。

我们首先检查碰撞方向是水平还是垂直，并据此反转仍然朝向砖块的速度分量。如果是水平方向，我们从`diff_vector`的x分量计算沿该轴的侵入量并根据碰撞方向用球的位置矢量加上或减去它。垂直方向的碰撞也是如此，但是我们要操作各矢量的y分量。

球心在盒外时，水平方向用 $r-|V_x|$，竖直方向用 $r-|V_y|$。对应到代码，`axis` 为 0 时选 x，为 1 时选 y。向左或向上移时 `sign` 是 −1，向右或向下移时是 1。只有 `sign * ball.velocity[axis] < 0` 时，球才在沿这个轴向砖块靠近。

> **进阶（砖角）：** **沿坐标轴推出球和沿最近点到球心的方向推出球，距离可能不同。** 设半径为 10，最近点相对圆心的偏移为 (6, 6)。沿两点连线只需移出约 1.51 个单位，而按本节的规则选一条轴，就会移出 4 个单位。这样做便于沿用水平或竖直反弹的规则，在角上可能多推一段距离。

现在按 B 切到只处理砖块的模式，再按空格发射，应该会向你展示一套奏效的碰撞方案，但可能会很难真正看到它的效果，因为一旦球碰撞到了一个砖块就会弹向底部并从画布中消失。我们可以通过处理玩家挡板的碰撞来修复这一问题。

![本仓库实测，球击中最下面一排蓝砖后向下反弹](../img/07/09/lab_brick.png)

等标题显示 `Out`，可以按 R 恢复砖块和球，再按空格重试。按 B 回到完整模式。

## 玩家 - 球碰撞

球和玩家挡板之间的碰撞与我们之前讨论的碰撞稍有不同，因为这里应当基于撞击挡板的点相对挡板中心的水平偏移来改变球的水平速度。在入射速度相同的情况下，撞击点离挡板中心越远，反弹时水平速度分量的绝对值就越大，直到达到边缘的上限。

先看下面函数中直接反转竖直速度的做法（`reverse`）。`separate` 是接下来解决粘板问题时用的做法。

```cpp
/** @brief 比较直接翻转和只从挡板顶部弹出这两种做法。 */
enum class paddle_rule { reverse, separate };

bool bounce_on_paddle(ball_object& ball, const game_object& paddle, paddle_rule rule) {
    if (ball.stuck || !std::get<0>(check_collision(ball, paddle)))
        return false;
    if (rule == paddle_rule::separate &&
        (ball.velocity.y <= 0.0F ||
         ball.position.y + ball.radius > paddle.position.y + paddle.size.y))
        return false;

    const float half_width{paddle.size.x * 0.5F};
    const float center_board{paddle.position.x + half_width};
    const float distance{ball.position.x + ball.radius - center_board};
    const float percentage{std::clamp(distance / half_width, -1.0F, 1.0F)};
    constexpr float strength{2.0F};
    const glm::vec2 old_velocity{ball.velocity};
    glm::vec2 candidate{initial_ball_velocity.x * percentage * strength, -old_velocity.y};
    if (rule == paddle_rule::separate) {
        candidate.y = -std::abs(old_velocity.y);
        ball.position.y = paddle.position.y - ball.size.y;
    }
    if (glm::length(candidate) > 0.0F)
        ball.velocity = glm::normalize(candidate) * glm::length(old_velocity);
    return true;
}
```

在我们完成了球和各砖块的碰撞检测之后，我们来检测球和玩家挡板是否发生碰撞。如果有碰撞（并且球不是被固定在挡板上）我们要计算球心相对挡板中心的水平偏移占挡板半宽的比例。之后球的水平速度会依据它撞击挡板的点到挡板中心的距离来更新。除了更新水平速度之外还需要让球沿y轴向上运动。

挡板宽 100，半宽是 50。球心在挡板中心左边 25 个单位时，`percentage` 为 −0.5。初始水平速度是 100，`strength` 为 2，新的候选水平分量就是 −100。在中心正上方时这个分量为 0，球会竖直向上弹。在挡板右边缘时这个分量为 200。

注意旧的速度被存储为`old_velocity`。之所以要存储旧的速度是因为我们改变了水平速度分量，而在归一化前保持了y分量的绝对值。这意味着候选速度矢量的长度会随撞击位置而变化。同样的入射速度下，撞击挡板边缘时得到的候选速度矢量比撞击中心时更长。为此，我们将新的速度矢量归一化，然后乘以旧速度矢量的长度。这样一来，球反弹前后的速率就保持一致，无论它撞击到挡板的哪个地方。

例如入射速度为 (100, 350)，速率约为 364。撞在正中间，候选速度为 (0, −350)，归一化后得到 (0, −1)。乘以原来的速率，才得到最终速度 (0, −364)（近似值）。

![本仓库实测，挡板接住了从蓝砖反弹回来的球](../img/07/09/lab_caught.png)

### 粘板

当运行直接翻转y分量的代码时，球和玩家挡板的碰撞处理仍旧有一个大问题。以下的视频清楚地展示了将会出现的现象：

[中文底本演示视频 · 粘板问题（MP4）](../img/07/09/collisions_sticky_paddle.mp4)

这种问题称为**粘板问题**(Sticky Paddle Issue)，出现的原因是玩家挡板以较高的速度移向球，导致球的中心进入玩家挡板。由于我们没有考虑球的中心在AABB内部的情况，游戏会持续试图对所有的碰撞做出响应，如果球最终脱离，可能已经对`y`向速度翻转了多次，以至于无法确定球在脱离后是向上还是向下运动。

我们可以引入一个小的特殊处理来修复这种行为。在这个例子中，我们把接球时的碰撞都当作发生在挡板顶部。这里向上是负`y`方向，所以对下落的球，我们让它的`y`速度取负的绝对值，并把球移到挡板上方。

```cpp
        candidate.y = -std::abs(old_velocity.y);
        ball.position.y = paddle.position.y - ball.size.y;
```

中英文说明中的“正的 y 速度”与示例代码的负号相反。这里沿用左上角为原点的坐标系。完整模式只接住正在下落且球心没有越过挡板底边的球。移出后，即使下一次检测仍恰好相切，向上运动的球也不会再触发一次挡板反弹。

如果你足够仔细，仍然可以注意到这一处理带来的影响。比如球碰到挡板侧面时也会被移到上方。对于本例，这是一种可以接受的折衷处理。

按 C 进入对照。为了不用反复移动挡板去碰运气，左右两边都从球心已经进入挡板的同一时刻开始。按 N 前进一步，左边的球还在挡板里，右边的球已经贴到挡板上沿。再按一次 N，左边又翻转了一次速度，而右边的球继续向上运动。

按空格运行到第 60 步，标题中的 `flip` 和 `fix` 分别显示两边的响应次数。这里左边响应 60 次，右边只响应 1 次。按 C 回到完整模式。

![本仓库实测，左边反复翻转仍陷在挡板中，右边已向上弹出](../img/07/09/lab_sticky.png)

### 底部边界

接下来还要加上失球时的失败条件，失败会重置关卡和玩家。在`game`类的`update`调用的`advance`函数中，我们要检查球是否已完全越过底部边界，如果是就重置游戏。

下面是每个固定时间步中移动球、处理碰撞和检查底边的部分。`bricks` 保留前面的中间案例，完整模式则执行两个复位函数。

```cpp
    ball->move(dt, window_width);
    do_collisions();
    if (ball->position.y >= window_height) {
        if (mode == lesson::bricks) {
            outside = true;
            title_dirty = true;
        } else {
            reset_level();
            reset_player();
        }
        return false;
    }
```

球的 `position.y` 是外接正方形上边缘的纵坐标。球的直径为 25，画布高 600。球向下运动到 `y = 575` 时，下缘刚刚接触底边，仍能看到整个球。到 `y = 600` 时，上缘才到达底边，整个球已经离开了画布。

```cpp
void game::reset_level() {
    // 重载已经解析好的原始砖块，不把上一次演示的销毁标记带入下一次。
    level = game_level{levels[current]};
    brick_hits = paddle_hits = 0U;
}

void game::reset_player() {
    player->position = player_start;
    player->velocity = glm::vec2{0.0F};
    ball->reset(on_paddle(*player, ball->radius), initial_ball_velocity);
    elapsed = 0.0;
    paused = outside = false;
    title_dirty = true;
}
```

`reset_level`从已加载的关卡副本恢复砖块，`reset_player`将挡板和球的各变量重置为初始值。现在游戏看起来应该是这样的：

[中文底本演示视频 · 砖块反弹、挡板接球和失球复位（MP4）](../img/07/09/collisions_complete.mp4)

就是这样了，我们已经实现了砖块反弹、挡板接球和失球复位。这里你可以找到原例中`Game`类的[头文件](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/game_collisions.h)和[实现](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/game_collisions)。

## 一些注意事项

在视频游戏的发展过程中，碰撞检测是一个困难的话题，甚至可能是最大的挑战。许多现代游戏把碰撞检测和处理交给物理引擎。我们在Breakout游戏中使用的碰撞方案是一个非常简单的方案，专门用于这类游戏。

需要强调的是这类碰撞检测和处理方式是不完美的。它只在每个时间步取样时检测物体所在的位置。这意味着如果一个物体拥有一个很大的速度以致于在一个时间步内穿过了另一个物体，它将看起来像是从来没有与另一个物体碰撞过。因此时间步过大或速度过高时，这一碰撞检测方案就可能漏检。

我们使用的碰撞方案仍然会出现这几个问题：

- 如果球运动得足够快，它可能在一个时间步内完整地穿过一个物体，而不会检测到碰撞。
- 如果球在一个时间步内同时撞击了一个以上的物体，简单地对每次碰撞都反转速度，可能让同一分量翻转两次，结果又恢复原值。
- 撞击到砖块的角时，可能在错误的方向反转速度。这是因为球在一个时间步内移动的距离会影响 `vector_direction` 最终选中水平还是竖直方向。

> **进阶（时间步与碰撞时刻）：** **缩短时间步能降低漏检概率，仍不能保证找出两次采样之间的接触。** 本例每次按 1/120 秒推进。若球在一步内从薄墙的一侧跑到另一侧，起点和终点都可能在墙外。连续碰撞检测会考虑这段运动，尝试求出最早的接触时刻，再处理剩下的时间。

但是，本教程的目的在于教会读者们图形学和游戏开发的基础知识。因此，这里的碰撞方案可以服务于此目的。它更容易理解且在正常的场景中可以较好地运作。需要记住的是存在有更好的（更复杂）碰撞方案。例如，判断两个凸多边形是否相交，可以使用**分离轴定理**(Separating Axis Theorem)。

分离轴定理告诉我们，如果存在一条轴，使得两个凸多边形在这条轴上的投影分离，那么它们就没有相交。只在某个时刻做这样的判断，并不能自动解决高速物体穿透的问题。

值得庆幸的是，有大量实用并且常常很高效的物理引擎可供您在游戏中使用。如果您希望在这一系统中做更深入的探索或需要更高级的物理系统又不理解其中的数学机理，[Box2D](https://box2d.org/)是一个可以在您的应用程序中使用的2D物理库。它提供碰撞检测和物理模拟，仍然需要设置[模拟时间步](https://box2d.org/documentation/md_simulation.html)。

## 本仓库示例

[碰撞处理示例](../../apps/07_in_practice/09_collision_resolution/main.cpp)读取本目录的 [`sprite.vs`](../../apps/07_in_practice/09_collision_resolution/sprite.vs) 和 [`sprite.fs`](../../apps/07_in_practice/09_collision_resolution/sprite.fs)，沿用[关卡文件](../../assets/levels/)与[实战纹理](../../assets/textures/in_practice/)。按[构建指南](../build.md)安装依赖后，在仓库根目录运行以下命令。

```powershell
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug --target 07_in_practice__09_collision_resolution
.\build\mingw-gcc-debug\apps\07_in_practice\09_collision_resolution\07_in_practice__09_collision_resolution.exe
```

| 操作 | 观察方法 |
| --- | --- |
| 1–4、空格 | 数字键选择布局并回到完整模式。按 1 后直接按空格，保持挡板不动，观察球撞砖、落空、关卡恢复和重新贴板 |
| A / D、F | A、D 左右移动挡板，贴板时 F 改变发射方向。在第一关向右上方发射后，把挡板中心移到约 `x = 545` 接球。试着稍向左或向右移动，观察反弹方向 |
| B | 切换只处理砖块和完整模式，并复位。只处理砖块时球会穿过挡板，出界后停在 `Out` |
| C | 切到粘板对照，再按 C 返回并复位。对照从嵌入状态开始，空格运行至第 60 步，再按空格重播 |
| P、N | 飞行或对照时按 P 暂停或继续。按 N 前进一个固定时间步并暂停 |
| R、Esc | R 复位当前演示，Esc 退出 |

```mermaid
flowchart TD
    A["读取输入，更新挡板"] --> B{"球还贴在挡板上吗？"}
    B -->|是| C["跟随挡板，等待发射"]
    B -->|否| D["按固定时间步移动，处理左右墙和顶边"]
    D --> E["检测砖块，移出并反弹，标记可破坏砖"]
    E --> F["检测挡板，按水平偏移调整方向并恢复速率"]
    F --> G{"整个球已经越过底边吗？"}
    G -->|是| H["恢复关卡、挡板和球"]
    G -->|否| I["绘制当前状态"]
    H --> I
    C --> I
```

图中是完整模式的处理顺序。GLFW 递送输入并提供计时器，应用程序在 CPU 上更新碰撞和运动状态。一帧可以推进多个固定时间步。GLAD 在上下文成为当前上下文后加载入口，驱动按 OpenGL 规则绘制精灵。窗口缩放改变的是视口，检测仍然使用 800 × 600 的画布坐标。

## 本章整体回顾

球与砖块相交时，先找出球要离开的方向，再把它移到砖块外，反转朝砖块运动的速度分量。挡板多了一项任务，玩家可以用触球位置控制出射方向。球从底部完全离开画布后，恢复关卡并重新贴板，下一次发射又从相同的条件开始。

下一节：[粒子](10_particles.md)。
