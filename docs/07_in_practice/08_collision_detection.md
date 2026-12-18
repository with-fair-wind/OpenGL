# 碰撞检测

| 项目 | 信息 |
| --- | --- |
| 原文 | [Collision detection](https://learnopengl.com/In-Practice/2D-Game/Collisions/Collision-detection) |
| 作者 | Joey de Vries |
| 翻译 | [aillieo](https://github.com/aillieo) |
| 校对 | 暂未校对 |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/06%20In%20Practice/2D-Game/05%20Collisions/02%20Collision%20detection/) |
| 本仓库示例 | [`07_in_practice__08_collision_detection`](../../apps/07_in_practice/08_collision_detection/main.cpp) |

> **中文底本原注：** 本节暂未进行完全的重写，错误可能会很多。如果可能的话，请对照原文进行阅读。如果有报告本节的错误，将会延迟至重写之后进行处理。

当试图判断两个物体之间是否有碰撞发生时，我们通常不使用物体本身的顶点数据，因为这些物体常常会很复杂，这将导致碰撞检测变得很复杂。正因如此，使用**叠加**在物体上的更简单的外形（通常有较简单明确的数学定义）来进行碰撞检测成为常用的方法。我们基于这些简单的外形来检测碰撞，这样代码会变得更简单且节省了很多计算量。这些**碰撞外形**例如圆、球体、长方形和长方体等，与拥有上百个三角形的网格相比简单了很多。

虽然它们确实提供了更简单更高效的碰撞检测算法，但这些简单的碰撞外形拥有一个共同的缺点。这些外形通常无法完全贴合物体的轮廓。这样一来，当检测到碰撞时，实际的物体可能并没有真正接触。必须记住的是这些外形仅仅是真实外形的近似。

**同一个球，用不同的碰撞外形去检测，结果可能不同。** 想象把一枚硬币放进一个刚好能装下它的正方形里。把正方形的一个角推到砖块上，硬币和砖块之间还可能留着一道缝。

## AABB - AABB 碰撞

AABB代表的是**轴对齐包围盒**(Axis-aligned Bounding Box)，这里的包围盒是指与场景基础坐标轴（2D中的是x和y轴）对齐的长方形的碰撞外形。与坐标轴对齐意味着这个长方形的边线和场景中基础坐标轴平行（例如，左右边线和y轴平行）。这些包围盒总是和场景的坐标轴平行，这使得所有的计算都变得更简单。下边是我们用一个AABB包裹一个球对象：

![白色的轴对齐包围盒包住了球，也包住了四角的空白](../img/07/08/collisions_ball_aabb.png)

Breakout中几乎所有的物体都是基于长方形的物体，因此很理所应当地使用轴对齐包围盒来进行碰撞检测。这就是我们接下来要做的。

有多种方式来定义与坐标轴对齐的包围盒。其中一种定义AABB的方式是获取左上角点和右下角点的位置。我们定义的`GameObject`类已经包含了一个左上角点位置（它的`Position`向量）并且我们可以通过把左上角点的矢量加上它的尺寸（`Position` + `Size`）很容易地计算出右下角点。每个`GameObject`都能这样确定一个AABB，我们可以用它高效地检测碰撞。

那么我们如何判断碰撞呢？当两个碰撞外形进入对方的区域时就会发生碰撞，例如第一个物体的碰撞外形有一部分进入了第二个物体的碰撞外形。对于AABB来说很容易判断，因为它们是与坐标轴对齐的。对于每个轴我们要检测两个物体在该轴上的投影是否有重叠。因此我们只是简单地检查两个物体的水平投影是否重叠以及垂直投影是否重叠。如果水平投影**和**垂直投影都有重叠那么我们就检测到一次碰撞。

![从左到右，两轴投影都分离、只有竖直投影重叠、两轴投影都重叠](../img/07/08/collisions_overlap.png)

从左往右看。左图的两个长方形在两个方向上都隔着一段距离。中图的红色长方形往上挪了一点，虽然竖直方向的投影有了重叠，水平方向上还有空隙。到了右图，红色长方形再往左挪，两个方向的投影才都有了重叠。

将这一概念转化为代码也是很直白的。我们对两个轴都检测是否重叠，如果都重叠就返回碰撞：

本节的 C++ 摘录均来自[碰撞检测示例的 `main.cpp`](../../apps/07_in_practice/08_collision_detection/main.cpp)。先看左侧画面，球和砖块都用 `game_object` 的 `position` 与 `size` 确定包围盒。

```cpp
/** @brief 矩形使用闭区间，边或角恰好接触也算命中。 */
bool check_collision(const game_object& one, const game_object& two) {
    const bool collision_x{one.position.x + one.size.x >= two.position.x &&
                           two.position.x + two.size.x >= one.position.x};
    const bool collision_y{one.position.y + one.size.y >= two.position.y &&
                           two.position.y + two.size.y >= one.position.y};
    return collision_x && collision_y;
}
```

我们检查第一个物体的最右侧是否大于或等于第二个物体的最左侧**并且**第二个物体的最右侧是否大于或等于第一个物体的最左侧。垂直的轴向与此相似。如果您无法顺利地将这一过程可视化，可以尝试在纸上画边界线/长方形来自行判断。

这里用了 `>=`，所以两个闭区间只共用一个端点也算有重叠。即使两个包围盒只共用一条边，甚至只有一个角相接，这个函数也会返回 `true`。

为更好地组织碰撞的代码，我们在`game`类中加入一个额外的函数：

```cpp
    /** @brief 先检测相交，再决定砖块是否可销毁。 */
    void do_collisions();
```

我们可以使用`do_collisions`来检查球与关卡中的砖块是否发生碰撞。如果检测到碰撞，而且这块砖可以被摧毁，就将它的`destroyed`属性设为`true`，此举会停止关卡中对此砖块的渲染。

本例让两个视口共用同一个球，分别保存两份砖块。下面是 `do_collisions` 中处理左侧关卡的循环。`bounding_box` 是对球的基类部分的引用，这样就明确选用了刚才的矩形检测。

```cpp
    const game_object& bounding_box{*ball};
    for (auto& brick : boxes.bricks) {
        if (brick.destroyed)
            continue;
        if (check_collision(bounding_box, brick) && !brick.solid) {
            brick.destroyed = true;
            ++box_hits;
            title_dirty = true;
        }
    }
```

已经销毁的砖块直接跳过。坚固砖块也会接受检测，但不会被销毁。`box_hits` 记录左侧已经销毁的砖块数，窗口标题中的 `AABB` 后面显示的就是这个数。

接下来我们需要更新`game`的`update`函数：

```cpp
void game::update(float dt) {
    if (paused || outside || ball->stuck || detail != 0U)
        return;
    constexpr double step{1.0 / 120.0};
    elapsed += dt;
    while (elapsed >= step) {
        elapsed -= step;
        ball->move(static_cast<float>(step), window_width);
        do_collisions();
        if (ball->position.y >= window_height) {
            outside = true;
            title_dirty = true;
            break;
        }
    }
}
```

每走一步，先更新球的位置，再检查这个新位置是否碰到了砖块。贴板、暂停、出界或查看砖角特写时，球都不需要往前走。

此时如果我们运行代码，球会与每个砖块进行碰撞检测，如果碰到的是可破坏砖块，它就会被销毁。运行游戏，你会看到下面的效果：

[中文底本演示视频 · 用两个包围盒检测碰撞（MP4）](../img/07/08/collisions.mp4)

虽然碰撞检测确实生效，但并不是非常准确，因为球的包围盒可能在球还没有直接接触到砖块时就与它发生碰撞。我们来实现另一种碰撞检测技术。

## AABB - 圆碰撞检测

由于球是一个圆形的物体，AABB或许不是球的最佳碰撞外形。碰撞的代码中将球视为长方形框，因此常常会出现已经检测到碰撞，但球精灵还没有接触到砖块的情况。

![球右上角的包围盒已碰到砖块，而圆形的球还没有碰到](../img/07/08/collisions_ball_aabb_touch.png)

使用圆形碰撞外形而不是AABB来代表球会更合乎常理。因此我们在球对象中包含了`Radius`变量，为了定义圆形碰撞外形，我们需要的是一个表示圆心的位置矢量和一个半径。

![用圆心位置和半径描述球的碰撞外形](../img/07/08/collisions_circle.png)

这意味着我们不得不修改检测算法，因为当前的算法只适用于两个AABB的碰撞。检测圆和AABB碰撞的算法会稍稍复杂，关键点如下：我们会找到AABB中距离圆心最近的一个点，如果圆心到这一点的距离小于它的半径，那么就产生了碰撞。

难点在于获取AABB上的最近点$\bar{P}$。下图展示了对于任意的AABB和圆我们如何计算该点：

![从包围盒中心 B 指向圆心 C 的向量，以及限制后得到的最近点 P](../img/07/08/collisions_aabb_circle.png)

首先我们要获取球心$\bar{C}$与AABB中心$\bar{B}$的矢量差$\bar{D}$。接下来用AABB的半边长(half-extents)$w$和$h$来**限制(clamp)**矢量$\bar{D}$。长方形的半边长是指长方形的中心到它的边的距离。简单地说就是它的尺寸除以2。限制后得到的仍然是相对于包围盒中心的偏移量。把这个偏移量加到包围盒中心上，才得到最近点。除非圆心在AABB内部，否则这个点总是位于AABB的边界上。

> **重要：** 限制运算把一个值**限制**在给定范围内，并返回限制后的值。通常可以表示为下面的式子，其中下限 $a$ 不大于上限 $b$。
>
> $\operatorname{clamp}(v,a,b)=\max(a,\min(b,v))$
>
> 对应的标量伪代码如下，前提是 `min_value <= max_value`。
>
> ```text
> clamp(value, min_value, max_value)
>     return max(min_value, min(max_value, value))
> ```
>
> 例如，值 `42.0F` 被限制到 `3.0F` 和 `6.0F` 之间会得到 `6.0F`，而 `4.20F` 会被限制为 `4.20F`。
>
> 限制一个 2D 的矢量表示将它的 `x` 和 `y` 分量分别限制在给定的范围内。这里横向的范围是 $[-w,w]$，纵向的范围是 $[-h,h]$。

这样得到的点$\bar{P}$就是AABB中距离圆心最近的点。接下来我们需要做的就是计算一个新的差矢量$\bar{D'}$，本例用最近点$\bar{P}$减去圆心$\bar{C}$。

![比较圆心 C 到最近点 P 的距离与圆的半径](../img/07/08/collisions_aabb_circle_radius_compare.png)

既然我们已经有了矢量$\bar{D'}$，我们就可以比较它的长度和圆的半径以判断是否发生了碰撞。本例沿用原代码的严格小于。距离小于半径就算碰撞，恰好等于半径时，圆与砖块相切，这里不销毁砖块。

这一过程通过下边的代码来表示：

```cpp
/** @brief 先在以包围盒中心为原点的坐标系内限制偏移，再平移回画布。 */
glm::vec2 closest_point(glm::vec2 center, const game_object& box) {
    const glm::vec2 half_extents{box.size * 0.5F};
    const glm::vec2 aabb_center{box.position + half_extents};
    const glm::vec2 difference{center - aabb_center};
    const glm::vec2 clamped{glm::clamp(difference, -half_extents, half_extents)};
    return aabb_center + clamped;
}

/** @brief 沿用教程的严格小于，相切时不销毁砖块。 */
bool check_collision(const ball_object& ball, const game_object& box) {
    const glm::vec2 center{ball.position + glm::vec2{ball.radius}};
    const glm::vec2 closest{closest_point(center, box)};
    const glm::vec2 difference{closest - center};
    return glm::length(difference) < ball.radius;
}
```

我们创建了`check_collision`的一个重载函数用于专门处理一个`ball_object`和一个`game_object`的情况。因为我们并没有在对象中单独保存圆心、AABB的半边长和中心，因此我们必须先计算这些量。首先计算球心，然后是AABB的半边长及中心。

使用这些碰撞外形的参数，我们计算出`difference`$\bar{D}$然后得到限制后的值`clamped`，并与AABB中心相加得到`closest`$\bar{P}$。然后计算出`center`和`closest`的矢量差$\bar{D'}$并返回两个外形是否碰撞。

> **常见误解：** `clamped` 就是画布上的最近点。试着把球和砖块同时向右挪 100 个单位。两个中心的差不变，`clamped` 也不变，但最近点显然应该跟着向右移动 100 个单位。把包围盒中心加回来，`closest` 才会跟着移动。

按一次 C，看看球从砖角旁擦过时，这几个量各是多少。

![本仓库实测，矩形的角与砖块重叠，圆与砖角仍有间隙](../img/07/08/lab_corner.png)

1. 砖块的左上角在 $(360,160)$，大小为 $300\times150$。半边长为 $(150,75)$，所以中心 $\bar{B}=(510,235)$。
2. 圆心 $\bar{C}=(280,390)$，半径为 100。从包围盒中心指向圆心的矢量是 $\bar{D}=\bar{C}-\bar{B}=(-230,155)$。
3. 把 $-230$ 限制在 $[-150,150]$，把 $155$ 限制在 $[-75,75]$，得到偏移量 $(-150,75)$。加回 $\bar{B}$，最近点 $\bar{P}=(360,310)$ 就是砖块的左下角。
4. 从圆心到这个角的矢量为 $\bar{D'}=\bar{P}-\bar{C}=(80,-80)$。它的长度是 $\sqrt{80^2+80^2}\approx113.14$，比半径 100 大。左图的正方形已经碰到了砖块，右图的圆还差约 13.14 个单位。

再按一次 C，圆心向右移动 20 个单位。最近点仍在同一个角上，这次距离恰好是 $\sqrt{60^2+80^2}=100$。第三次按 C，圆心再向右移动 20 个单位，距离变成 $\sqrt{40^2+80^2}\approx89.44$，这时两种检测都返回 `true`。

> **进阶（圆心在盒内）：** **圆心在包围盒内部时，最近点就是圆心自己。** 这时两个分量本来就在允许的范围内，`clamp` 不会改变它们。加回包围盒中心后，`closest` 与 `center` 重合，距离为零。对半径大于零的球，这足以判定碰撞。不过零向量没有方向，不能直接拿它来决定球该往哪边弹。

如果之前调用`check_collision`时就把`ball_object`类型的球作为第一个参数，那么现在圆形重载会自动生效，我们无需修改这个调用。现在的结果会比之前的碰撞检测算法更准确。

在右侧画面的循环里，`*ball` 的静态类型是 `ball_object`，能直接匹配圆形重载。对照左侧循环，那里传入的 `bounding_box` 是 `const game_object&`，所以会调用矩形重载。

```cpp
    for (auto& brick : circles.bricks) {
        if (brick.destroyed)
            continue;
        if (check_collision(*ball, brick) && !brick.solid) {
            brick.destroyed = true;
            ++circle_hits;
            title_dirty = true;
        }
    }
```

[中文底本演示视频 · 用圆和包围盒检测碰撞（MP4）](../img/07/08/collisions_circle.mp4)

![本仓库实测，球出界后左边移除 18 块砖，右边移除 14 块砖](../img/07/08/lab_out.png)

按 1 复位后直接按空格，等球从底边飞出去。先看最上面一行，从左往右数到第 10 格。左图这里已经空了，右图仍有一块砖。两边的球走过完全相同的路线，差别就在于左边还把球外接正方形的四个角算了进去。

> **进阶（检测间隔）：** **只在几个离散位置检测，仍有可能漏掉两次检测之间的碰撞。** 本例把经过的时间累积起来，每隔 1/120 秒移动并检测一次。以初速度为例，一步向右约 0.83 个单位，向上约 2.92 个单位。减小步长能让采样更密，但如果球速很高或砖块很薄，仍需考虑球在整段路径上扫过的区域。

看起来生效了，但仍缺少一些东西。我们已经能更准确地检测球和砖块的碰撞，但球与砖块的碰撞并没有对球产生任何反作用。我们需要在碰撞时产生**碰撞响应**，例如当碰撞发生时，更新球的位置和/或速度。这将是下一节[《碰撞处理》](09_collision_resolution.md)的主题。

## 本仓库示例

[碰撞检测示例](../../apps/07_in_practice/08_collision_detection/main.cpp)使用同目录的 [`sprite.vs`](../../apps/07_in_practice/08_collision_detection/sprite.vs) 和 [`sprite.fs`](../../apps/07_in_practice/08_collision_detection/sprite.fs)，复用[关卡文件](../../assets/levels/)和[实战纹理](../../assets/textures/in_practice/)。按[构建指南](../build.md)安装依赖后，在仓库根目录运行以下命令。

```powershell
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug --target 07_in_practice__08_collision_detection
.\build\mingw-gcc-debug\apps\07_in_practice\08_collision_detection\07_in_practice__08_collision_detection.exe
```

| 操作 | 观察方法 |
| --- | --- |
| 1–4、空格 | 选布局并复位，按空格发射。左边把球当作矩形，右边把球当作圆。标题分别显示两边销毁的砖块数 |
| A / D、F | 左右移动挡板，贴板时按 F 改变发射方向。为便于观察擦角，初始球心比上一节向左偏了 4 个单位 |
| P | 飞行时暂停或继续。球遇到砖块或挡板仍会穿过，只在左右墙和顶边反弹 |
| C | 从运动画面依次切到[有间隙](../img/07/08/lab_corner.png)、[相切](../img/07/08/lab_tangent.png)、[重叠](../img/07/08/lab_overlap.png)，再回到原来的画面。特写期间运动停止，砖块保留，橙色表示命中，青色表示未命中。白线标出检测外形，右侧红线连接圆心与最近点 |
| R、Esc | R 恢复当前关卡的砖块、挡板和球，Esc 退出 |

```mermaid
flowchart TD
    A["GLFW 输入与计时"] --> B["固定步长移动同一个球"]
    B --> C["左侧：两个矩形的投影区间"]
    B --> D["右侧：圆心到矩形最近点的距离"]
    C --> E["标记左侧已命中的可破坏砖"]
    D --> F["标记右侧已命中的可破坏砖"]
    E --> G["两个视口分别绘制剩余砖块、挡板和球"]
    F --> G
    G --> H["交换缓冲"]
```

输入和时间由 GLFW 提供。碰撞检测在 CPU 上使用每侧 800 × 600 的逻辑坐标。应用程序决定哪些砖块参与绘制。GLAD 在上下文成为当前上下文后加载函数入口，驱动按 OpenGL 的视口设置把图形画到窗口的左右两边。改变窗口大小只会改变画面占用的像素，不会让一块原本碰不到的砖突然被击中。

## 本章整体回顾

两个轴对齐包围盒分别在水平和竖直方向上投影，两个方向都重叠才算命中。把球换成圆以后，先找出包围盒中离圆心最近的点，再比较距离与半径。检测结果决定要不要移除砖块。球该移到哪里、速度该怎么变，还要由碰撞处理来决定。

下一节：[碰撞处理](09_collision_resolution.md)。
