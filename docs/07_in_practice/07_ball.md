# 球

| 项目 | 信息 |
| --- | --- |
| 原文 | [Ball](https://learnopengl.com/In-Practice/2D-Game/Collisions/Ball) |
| 作者 | Joey de Vries |
| 翻译 | [aillieo](https://github.com/aillieo) |
| 校对 | 暂未校对 |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/06%20In%20Practice/2D-Game/05%20Collisions/01%20Ball/) |
| 本仓库示例 | [`07_in_practice__07_ball`](../../apps/07_in_practice/07_ball/main.cpp) |

> **中文底本原注：** 本节暂未进行完全的重写，错误可能会很多。如果可能的话，请对照原文进行阅读。如果有报告本节的错误，将会延迟至重写之后进行处理。

此时我们已经有了一个包含很多砖块和一个由玩家控制的挡板的关卡。与经典的Breakout内容相比还差一个球。游戏的目的是让球撞击所有的砖块，直到所有的可销毁砖块都被销毁，但同时也要避免让球从屏幕的下边缘落出去。

除了通用的游戏对象组件，球还需要有半径和一个布尔值，该布尔值用于指示球是被固定（**stuck**）在玩家挡板上，还是可以自由运动。当游戏开始时，球最初被固定在玩家挡板上，直到玩家按下空格键释放球。

**贴在挡板上时，球的位置由挡板决定。释放以后，球的位置由它自己的速度和经过的时间决定。** 试试先按住 A，再按一下空格。挡板继续向左走，球却会向右上方飞出去。

由于球只是一个附带了一些额外属性的`GameObject`，所以按照常规需要创建`BallObject`类作为`GameObject`的子类。

下面的 C++ 代码均摘自[本例的 `main.cpp`](../../apps/07_in_practice/07_ball/main.cpp)。这里的 `ball_object` 和 `game_object` 分别对应 `BallObject` 和 `GameObject`。沿用[上一节](06_levels.md)的纹理引用，创建球时就要给它一张有效的纹理，所以这里只保留带参数的构造函数。

```cpp
/** @brief 位置和尺寸沿用精灵外接矩形的约定，贴板时只跟随挡板。 */
struct ball_object : game_object {
    float radius;
    bool stuck{true};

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
    }
};
```

`BallObject`的构造函数先初始化基类`GameObject`，再初始化自身的成员。`BallObject`类拥有一个`Move`函数，该函数用于根据球的速度来移动球，并检查它是否碰到了场景的左侧、右侧或顶部边界，如果碰到的话就会反转垂直于该边界的速度分量：

```cpp
glm::vec2 ball_object::move(float dt, float width) {
    if (stuck)
        return position;

    position += velocity * dt;
    const float right_limit{width - size.x};
    if (position.x <= 0.0F && velocity.x < 0.0F) {
        position.x = 0.0F;
        velocity.x = -velocity.x;
    } else if (position.x >= right_limit && velocity.x > 0.0F) {
        position.x = right_limit;
        velocity.x = -velocity.x;
    }
    // 顶角可能同时碰到两条边，纵向判断必须独立。
    if (position.y <= 0.0F && velocity.y < 0.0F) {
        position.y = 0.0F;
        velocity.y = -velocity.y;
    }
    return position;
}
```

除了反转相应的速度分量之外，我们还需要把球沿着边界重新放置回来。只有在没有被固定时球才会按自己的速度移动。

例如，球斜向右上方运动，碰到右墙以后，仍然朝上运动，只是改为向左走。碰到顶边时，左右方向不变，向上变为向下。假如这一帧恰好撞到右上角，两次反转都要执行，所以检查上边界的 `if` 要单独写。

> **常见误解：** 把整个速度向量取反就能让球从墙上弹回来。这样球会沿原路返回。要让球从竖直的墙面弹开，只需改变 `velocity.x` 的符号。这里还检查了运动方向，球已经朝场内移动时，即使坐标仍在边界上，也不会再反转一次。

> **重要：** 因为球从底边落出去时玩家会结束游戏（或失去一条命），所以在底部边界没有代码来控制球反弹。我们稍后需要在代码中实现失球逻辑。

你可以在下边看到`BallObject`的代码：

- **BallObject**：[头文件](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/ball_object_collisions.h)，[代码](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/ball_object_collisions)

首先我们在游戏中添加球。与玩家挡板相似，我们创建一个球对象并且定义两个用来初始化球的常量。对于球的纹理，我们会使用在LearnOpenGL Breakout游戏中完美适用的一张图片：[球纹理](../../assets/textures/in_practice/awesomeface.png)。

```cpp
/** @brief 画布向下为正，初速度指向右上方，单位为画布单位每秒。 */
const glm::vec2 initial_ball_velocity{100.0F, -350.0F};
constexpr float ball_radius{12.5F};

/** @brief 精灵以左上角定位，球的下缘与挡板上缘相切。 */
glm::vec2 on_paddle(const game_object& paddle, float radius) {
    return paddle.position + glm::vec2{paddle.size.x * 0.5F - radius, -2.0F * radius};
}
```

`game` 把球保存在下面这个成员中，等纹理加载成功再构造它。

```cpp
    std::optional<ball_object> ball;
```

在 `game::init` 中，我们用 `face` 这个名字加载纹理。

```cpp
    resources.load_texture(dir_textures / "awesomeface.png", "face");
```

有了挡板的位置和大小，就可以把球放到挡板上方了。

```cpp
    const auto& paddle{resources.load_texture(dir_textures / "paddle.png", "paddle")};
    player.emplace(game_object{player_start, player_size, paddle});
    const auto start{on_paddle(*player, ball_radius)};
    ball.emplace(start, ball_radius, initial_ball_velocity, resources.get_texture("face"));
```

**`position` 记录的是球的外接正方形的左上角。** 球的半径是 12.5，直径就是 25。挡板的左上角在 (350, 580)，宽 100。水平方向从挡板左边向右走半个挡板宽，再向左退一个半径，得到 $350 + 100/2 - 12.5 = 387.5$。竖直方向要从挡板上边缘向上退一整个直径，得到 $580 - 25 = 555$。这样球心就在 (400, 567.5)，球的下缘刚好贴着挡板。

![本仓库实测，球贴在挡板的正上方](../img/07/07/lab_start.png)

然后我们在每帧中调用游戏代码中`update`函数里的`move`函数来更新球的位置：

```cpp
void game::update(float dt) {
    if (paused || outside)
        return;
    const auto position{ball->move(dt, window_width)};
    // 左上角越过下沿时，整个球都已离开画布，等待手动复位。
    if (position.y >= window_height) {
        outside = true;
        title_dirty = true;
    }
}
```

这里的画布仍然从左上角开始，向右、向下为正。初速度 (100, −350) 表示每秒向右走 100 个单位，向上走 350 个单位。假如一帧经过 0.01 秒，球就向右走 1 个单位，向上走 3.5 个单位。

> **进阶（越过边界的距离）：** **把球放回边界会舍去这一帧越过边界的那段距离。** 画布宽 800，球宽 25，球的左上角最远能到 `x = 775`。如果这一帧从 774 走到 777，本例把它放回 775。若要保留剩余路程，在这次只碰一面墙的情况下，可以再沿反射方向走 2 个单位，停在 773。

除此之外，由于球初始是固定在挡板上的，我们必须让玩家能够把它从挡板上释放出来。我们选择使用空格键来从挡板释放球。这意味着我们必须稍微修改`process_input`函数：

```cpp
void game::process_input(float dt) {
    if (input.reset || input.selection) {
        current = input.selection.value_or(current);
        player->position = player_start;
        ball->reset(on_paddle(*player, ball->radius), initial_ball_velocity);
        paused = outside = false;
        title_dirty = true;
        input = controls{input.left, input.right};
        return;
    }
    if (std::exchange(input.pause, false) && !ball->stuck && !outside) {
        paused = !paused;
        title_dirty = true;
    }
    const bool flip{std::exchange(input.flip, false)};
    const bool launch{std::exchange(input.launch, false)};
    if (paused || outside)
        return;

    const float direction{static_cast<float>(input.right) - static_cast<float>(input.left)};
    player->velocity.x = direction * player_speed;
    const float next_x{player->position.x + player->velocity.x * dt};
    player->position.x = std::clamp(next_x, 0.0F, window_width - player->size.x);

    if (ball->stuck) {
        ball->position = on_paddle(*player, ball->radius);
        if (flip)
            ball->velocity.x = -ball->velocity.x;
        if (launch)
            ball->stuck = false;
        if (flip || launch)
            title_dirty = true;
    }
}
```

现在如果玩家按下了空格键，球的`stuck`值会设置为`false`。我们还需要更新`process_input`函数，让球在被固定的时候跟随挡板移动。

先用 `std::clamp` 把挡板限制在场景内，再根据挡板的实际位置计算球的位置。这样即使一直按住 A，挡板在左边缘停下来时，球也会停在挡板正上方。松开 A 后按空格，`stuck` 变为 `false`，以后再移动挡板就不会把球带走了。

> **进阶（按下与按住）：** **发射只需要一次按下，移动却要知道键是否仍被按住。** [GLFW 3.4](https://www.glfw.org/docs/3.4/input_guide.html#input_key) 的按键回调会报告按下、重复和松开。本例忽略系统重复事件，记录 A、D 的按下和松开状态。空格只在按下时设置 `launch`，处理这次输入时用 `std::exchange` 取出并清除它。

最后我们需要渲染球，此时这应该很显而易见了：

```cpp
void game::render() const {
    renderer->draw_sprite(resources.get_texture("background"), {0.0F, 0.0F},
                          {window_width, window_height});
    levels[current].draw(*renderer);
    player->draw(*renderer);
    ball->draw(*renderer);
}
```

```mermaid
flowchart TD
    A["GLFW 按键和帧间隔"] --> B["更新挡板并限制横坐标"]
    B --> C{"球还贴着挡板吗？"}
    C -->|是| D["根据挡板重新计算球的位置"]
    D --> E{"按下空格了吗？"}
    E -->|是| F["解除固定"]
    F --> G["按速度移动，检查左右墙和顶边"]
    C -->|否| G
    E -->|否| H["依次绘制背景、砖块、挡板和球"]
    G --> H
    H --> I["交换缓冲"]
```

图中画的是正常运行的一帧。GLFW 负责递送按键事件、提供计时器和交换缓冲。球是否贴板、何时反弹，都由应用程序决定。GLAD 在上下文成为当前上下文后加载函数入口。绘制时，[顶点着色器](../../apps/07_in_practice/07_ball/sprite.vs)把四边形的顶点变换到裁剪空间，驱动按 OpenGL 的规则裁剪图元。即使球有一部分已经看不见了，裁剪也不会改变它的速度。

结果就是球会跟随着挡板，并且当我们按下空格键时球开始自由运动。球会在左侧、右侧和顶部边界合理地反弹，但看起来不会撞击任何的砖块，就像我们可以在下边的视频中看到的那样：

[中文底本演示视频 · 球穿过砖块（MP4）](../img/07/07/no_collisions.mp4)

在本例中，按空格发射，等球飞进砖块区域时按 P 暂停。球最后绘制，所以能在砖块前看到笑脸。再按 P 继续，球穿过砖块，砖块仍在原处。球也会穿过挡板。它的左上角到达 `y = 600` 时，整个球都已离开画布，标题显示 `Out`。按 R 就可以重新观察。

![本仓库实测，暂停在球与砖块重叠的一帧](../img/07/07/lab_bricks.png)

我们要做的就是创建一个或多个函数用于检查球对象是否撞击关卡中的任何砖块，如果撞击的是可销毁砖块就销毁它。这些所谓的碰撞检测(**collision detection**)功能将是我们下一节《碰撞检测》的重点。

## 本仓库示例

[球的示例源码](../../apps/07_in_practice/07_ball/main.cpp)使用同目录的 [`sprite.vs`](../../apps/07_in_practice/07_ball/sprite.vs) 和 [`sprite.fs`](../../apps/07_in_practice/07_ball/sprite.fs)，沿用[关卡文件](../../assets/levels/)和[实战纹理](../../assets/textures/in_practice/)。按[构建指南](../build.md)安装依赖后，在仓库根目录运行以下命令。

```powershell
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug --target 07_in_practice__07_ball
.\build\mingw-gcc-debug\apps\07_in_practice\07_ball\07_in_practice__07_ball.exe
```

| 操作 | 观察方法 |
| --- | --- |
| A / D、空格 | 按住 A 或 D 移动挡板，按空格发射。默认向右上方飞行，观察顶边反弹 |
| D、空格 | 按 R 复位，按住 D 走到最右端，松开后按空格，观察右墙反弹 |
| A、F、空格 | 按 R 复位，按住 A 走到最左端，松开后按 F 把发射方向切到左上方，再按空格，观察左墙反弹 |
| P | 飞行时暂停或继续，方便查看球与砖块重叠的一帧 |
| R、1–4 | R 在当前布局复位，数字键选择布局并复位。复位后挡板居中，球重新贴板并朝右上方待发 |
| Esc | 退出 |

## 本章整体回顾

贴板时，球的下缘与挡板上缘相切。按空格后，球根据速度和帧间隔更新位置。碰到左右墙就反转水平分量，碰到顶边就反转竖直分量。现在球能穿过砖块和挡板，接下来就要判断它们什么时候相碰。

下一节：[碰撞检测](08_collision_detection.md)。
