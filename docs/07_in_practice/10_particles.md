# 粒子

| 项目 | 信息 |
| --- | --- |
| 原文 | [Particles](https://learnopengl.com/In-Practice/2D-Game/Particles) |
| 作者 | Joey de Vries |
| 翻译 | [ZMANT](https://github.com/Itanq) |
| 校对 | 暂无 |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/06%20In%20Practice/2D-Game/06%20Particles/) |
| 本仓库示例 | [`07_in_practice__10_particles`](../../apps/07_in_practice/10_particles/main.cpp) |

> **中文底本原注：** 本节暂未进行完全的重写，错误可能会很多。如果可能的话，请对照原文进行阅读。如果有报告本节的错误，将会延迟至重写之后进行处理。

从渲染的角度看，这里的一个**粒子**就是一个总是面向摄像机的小四边形，通常贴着一张大部分区域都透明的纹理。一个粒子本身就是一个[精灵](05_rendering_sprites.md)（Sprite），前面我们早就使用过了，但是当你把成千上万个这些粒子放在一起的时候，就可以创造出令人疯狂的效果。

这些粒子通常由一个叫做**粒子发射器**或**粒子生成器**的对象来管理。它持续不断地产生新的粒子，旧的粒子则随着时间逐渐消亡。如果这个粒子发射器产生带着类似烟雾纹理的粒子，让它们随着与发射器距离的增加而变暗，再给它们加上发光的效果，那么就会产生出灼热的火焰的效果：

![许多粒子叠加在一起形成的火焰](../img/07/10/particles_example.jpg)

一个粒子通常有一个生命值变量，从它产生开始就一直在缓慢地减少。一旦它的生命值降到某个阈值（通常是 0）或更低，我们就会杀掉这个粒子，这样下一个粒子产生时就可以让它来替换那个被杀掉的粒子。一个粒子发射器控制它产生的所有粒子并且根据它们的属性来改变它们的行为。一个粒子通常有下面的属性：

```cpp
/** @brief life 以秒计。透明度可以先降到零，槽位在寿命耗尽后回收。 */
struct particle {
    glm::vec2 position{0.0F};
    glm::vec2 velocity{0.0F};
    glm::vec4 color{1.0F};
    float life{0.0F};
};
```

看上面那个火焰的例子，那个粒子发射器可能在靠近发射器的地方产生每一个粒子，并且给它一个向上的速度。如果约定向上为正，每个粒子就都是朝着 $y$ 轴正方向移动。那似乎有 3 个不同的区域，可能是发射器给了某些区域内的粒子更快的速度。我们也可以看到，$y$ 坐标越大的粒子，它们的黄色或者说亮度就越低。一旦某个粒子到达某个高度的时候，它的生命值就会耗尽然后被杀掉，绝不可能直冲云霄。

本例沿用[上一节](09_collision_resolution.md)左上角为原点的画布，$y$ 轴向下。如果在这块画布上模拟上升的火焰，粒子的 $y$ 坐标应当逐渐减小。

你可以想象到用这样一个系统，我们就可以创造一些有趣的效果，比如火焰、青烟、雾、魔法效果、炮火残渣等等。在 Breakout 游戏里，我们将会创建一个跟随小球的简单粒子生成器来制作一些有趣的效果，结果看起来就像这样：

[中文底本演示视频 · 跟随小球的粒子拖尾（MP4）](../img/07/10/particles.mp4)

上面那个粒子生成器在这个球的位置产生许多粒子，根据球移动的速度给了粒子相应的速度，并且根据它们的生命值来改变它们对画面亮度的贡献。

**小球继续往前走，先前发射的粒子还在原来的位置附近慢慢消失，于是我们就看见了一条尾巴。** 球碰到砖块突然转向时，看看弯折处的粒子。新发射的粒子跟着新的球路排开，旧粒子仍按发射时记录的速度运动。

为了渲染这些粒子，我们将会用到另一对着色器。先来看[顶点着色器](../../apps/07_in_practice/10_particles/particle.vs)：

```glsl
#version 330 core
layout (location = 0) in vec4 a_vertex;
out vec2 tex_coord;
out vec4 particle_color;

uniform mat4 projection;
uniform vec2 offset;
uniform vec4 color;

void main() {
    const float scale = 10.0;
    tex_coord = a_vertex.zw;
    particle_color = color;
    gl_Position = projection * vec4(a_vertex.xy * scale + offset, 0.0, 1.0);
}
```

以及[片段着色器](../../apps/07_in_practice/10_particles/particle.fs)：

```glsl
#version 330 core
in vec2 tex_coord;
in vec4 particle_color;
out vec4 frag_color;

uniform sampler2D sprite;

void main() {
    frag_color = texture(sprite, tex_coord) * particle_color;
}
```

我们获取每个顶点的位置和纹理坐标，并且设置两个 uniform 变量 `offset` 和 `color` 来改变每个粒子的输出状态。注意到，在顶点着色器里，我们把粒子的单位四边形放大了 10 倍。你也可以把这个缩放量设置成 uniform 变量，从而单独控制每个粒子的大小。

例如，右下角的 `a_vertex.xy` 是 $(1,1)$，乘以 10 后变成 $(10,10)$。如果 `offset` 是 $(100,200)$，这个角就落在画布的 $(110,210)$。最后，`projection` 把画布坐标变换到裁剪空间。片段着色器把采样得到的 RGBA 和 `particle_color` 逐分量相乘，纹理边缘的透明度与粒子自身的淡出就能同时起作用。

首先，我们需要一个粒子数组，然后用 `particle` 结构体的默认构造函数初始化其中的每个粒子。`life` 的初值为 0，所以一开始这 500 个位置都是空闲的。

```cpp
    static constexpr std::size_t nr_particles{500U};
    std::array<particle, nr_particles> particles{};
    std::size_t last_used{0U};
```

然后在每一帧里面，我们都会给一些新的粒子赋初值，并且更新每个还活着的粒子的属性。

原例每帧产生两个粒子。本仓库把这两轮循环放进 `particle_generator::update`，让它们跟着球的每个固定时间步执行一次。下面的 `dt` 就是这一步经过的秒数，`nr_new_particles` 由调用者传入。

```cpp
    /** @brief 先发射，再推进所有存活的粒子。dt 是一个固定模拟步的秒数。 */
    void update(float dt, const game_object& object, std::size_t nr_new_particles,
                glm::vec2 offset) {
        for (std::size_t i{0U}; i < nr_new_particles; ++i) {
            const auto index{first_unused_particle()};
            respawn_particle(particles[index], object, offset);
        }

        for (auto& p : particles) {
            if (p.life <= 0.0F)
                continue;
            p.life -= dt;
            if (p.life > 0.0F) {
                p.position -= p.velocity * dt;
                p.color.a = std::max(0.0F, p.color.a - dt * 2.5F);
            }
        }
    }
```

第一个循环看起来可能有点吓人。因为这些粒子会随着时间消亡，我们就想在每个时间步里产生 `nr_new_particles` 个新粒子。但是一开始我们就知道了总的粒子数量是 `nr_particles`，所以我们不能简单地往粒子数组里面添加新的粒子。否则的话我们很快就会得到一个装满成千上万个粒子的数组，考虑到这个粒子数组里面其实只有一小部分粒子是存活的，这样就太浪费内存了。

我们要做的就是找到第一个消亡的粒子，然后用一个新产生的粒子来更新它。函数 `first_unused_particle` 就是试图找到第一个消亡的粒子并且返回它的索引值给调用者。

```cpp
    /** @brief 从上次命中的位置开始找，绕回开头后仍无空位才覆盖第一个粒子。 */
    std::size_t first_unused_particle() {
        for (std::size_t i{last_used}; i < particles.size(); ++i) {
            if (particles[i].life <= 0.0F) {
                last_used = i;
                return i;
            }
        }
        for (std::size_t i{0U}; i < last_used; ++i) {
            if (particles[i].life <= 0.0F) {
                last_used = i;
                return i;
            }
        }
        last_used = 0U;
        return last_used;
    }
```

这个函数存储了它找到的上一个消亡的粒子的索引值。由于下一个消亡的粒子很可能就在上一次找到的位置右边，所以我们首先从这个索引位置开始查找。如果一直到数组末尾都没有找到消亡的粒子，我们就从头线性查找到上次的位置之前。如果没有粒子消亡就返回索引值 `0`，结果就是第一个粒子被覆盖。

需要注意的是，如果是最后一种情况，可能是粒子的寿命太长了，或者你没有保留足够的粒子。你可以在每次更新时产生更少的粒子，或者为粒子数组留出更多的位置。

> **进阶（粒子池容量）：** **先看每秒发射多少个粒子，再看每个粒子能活多久。** 本例每秒模拟 120 步，每步发射 2 个粒子，寿命为 1 秒，稳定时约有 240 个槽位在使用。即便粒子提前变得完全透明，它也要等到寿命耗尽才让出槽位。若把寿命改为 3 秒，约需 720 个槽位，原来的 500 个就不够了。

之后，一旦在粒子数组中找到第一个消亡的粒子，我们就通过调用 `respawn_particle` 函数更新它的值。函数接受一个 `particle` 对象、一个 `game_object` 对象和一个 `offset` 向量：

```cpp
    /** @brief 两个方向分别采样，让发射点分布在球心附近的一小片区域内。 */
    void respawn_particle(particle& p, const game_object& object, glm::vec2 offset) {
        std::uniform_real_distribution<float> jitter{-5.0F, 5.0F};
        std::uniform_real_distribution<float> brightness{0.5F, 1.5F};
        const float gray{brightness(random_engine)};
        p.position =
            object.position + offset + glm::vec2{jitter(random_engine), jitter(random_engine)};
        p.color = glm::vec4{gray, gray, gray, 1.0F};
        p.life = 1.0F;
        p.velocity = object.velocity * 0.1F;
    }
```

这个函数将粒子的生命值重置为 `1.0F`，通过颜色向量随机给它一个从 0.5 起、不到 1.5 的亮度值，并且根据游戏中物体的位置和速度，给粒子分配一个在物体附近略有随机偏移的位置和一个初速度。

原例把同一个随机数加到两个坐标上，相对球心的偏移都落在同一条对角线上。这里分别取两个随机数，让粒子散布在球心周围。`velocity` 保存球的速度向量的十分之一。再回头看看更新位置的减号，球向右上方飞时，刚发射的粒子会往左下方慢慢飘。

更新函数里的第二个循环遍历所有粒子，从每个还活着的粒子的生命值里减去一个时间差。这样每个粒子的剩余寿命就以秒为单位。然后再检查这个粒子是否还活着，若是，就更新它的位置和颜色属性。这里我们逐渐减小粒子颜色的 `alpha` 值，让它看起来随着时间缓慢地消亡。

> **常见误解：** 寿命是 1 秒，我们就能看到这个粒子整整 1 秒吗？这里 `alpha` 从 1 开始，每秒减少 2.5，约 $1/2.5=0.4$ 秒就减到 0 了。我们把它限制在非负范围，跳过完全透明的粒子，等到 `life` 也耗尽再复用。

最后剩下的就是实际渲染这些粒子了：

```cpp
    /** @brief 只在粒子这一遍切换目标因子，球仍用普通的透明混合。 */
    void draw(const sprite_renderer& renderer, bool additive) const {
        // OpenGL: 加法混合保留已有的目标颜色，普通混合按源透明度衰减它。
        glBlendFunc(GL_SRC_ALPHA, additive ? GL_ONE : GL_ONE_MINUS_SRC_ALPHA);
        program.use();
        glActiveTexture(GL_TEXTURE0);
        texture.bind();
        for (const auto& p : particles) {
            if (p.life <= 0.0F || p.color.a <= 0.0F)
                continue;
            // GLM/OpenGL: 当前程序的位移和 RGBA 乘数分别作用于位置与采样结果。
            glUniform2fv(offset_location, 1, glm::value_ptr(p.position));
            glUniform4fv(color_location, 1, glm::value_ptr(p.color));
            renderer.draw_quad();
        }
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }
```

`draw_quad` 让粒子与普通精灵共用同一个 VAO。两个程序都从属性 0 读取打包好的位置和纹理坐标。

```cpp
void sprite_renderer::draw_quad() const {
    glBindVertexArray(quad_vao);
    // OpenGL: 复用同样的六个顶点绘制两个三角形。
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0U);
}
```

在这里，我们先绑定所有粒子共用的纹理，再为每个可见粒子一一设置 `offset` 和 `color` 两个 uniform 变量，然后渲染粒子的二维四边形。有趣的是我们在这看到了两次对 `glBlendFunc` 的调用。当要渲染这些粒子的时候，我们使用 `GL_ONE` 替换绘制精灵时设置的目标因子 `GL_ONE_MINUS_SRC_ALPHA`。这样，这些粒子叠加在一起的时候就会产生柔和的发光效果。这个教程前面的火焰也可能使用了这样的混合方式，粒子最密集的中心就会产生更加灼热的效果。

这里的普通混合是程序自己设置的。按照 [OpenGL 3.3 Core 规范](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)，混合初始关闭，源因子和目标因子的初值分别为 `GL_ONE` 和 `GL_ZERO`。本例在初始化时启用混合，沿用初始的加法方程 `GL_FUNC_ADD`，关闭深度测试。

```cpp
    // OpenGL: 纹理的 RGB 未预乘 alpha。先画背景，再叠放透明精灵。
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    // OpenGL: 同层图形由绘制顺序决定覆盖关系。
    glDisable(GL_DEPTH_TEST);
```

把片段着色器输出的 RGB 记作 $C_s$，它的 alpha 分量记作 $\alpha_s$，已经画好的颜色记作 $C_d$。先不计舍入和范围限制，比较两次绘制时的 RGB 计算：

- 普通混合用 $C_s\alpha_s+C_d(1-\alpha_s)$。新颜色只占一部分，背景对结果的贡献也会相应地减小。
- 加法混合用 $C_s\alpha_s+C_d$。新颜色的贡献不变，背景的贡献全部保留。画完粒子，第二次调用 `glBlendFunc` 把目标因子改回来，接下来小球才能按普通精灵的方式盖住拖尾。

> **进阶（叠加的亮度）：** **目标因子决定了原有的颜色能留下多少。** 假定背景某个通道是 0.2，两个粒子在这个通道的值都是 0.8，源 alpha 都是 0.5。普通混合得到 0.5，再得到 0.65。加法混合则先得到 0.6，再得到 1.0。继续叠加时，归一化定点颜色缓冲存不下超过 1 的结果，亮处会逐渐连成一片。

因为我们(就像这个系列教程的其他部分一样)喜欢让事情变得有条理，所以我们就创建了另一个类 `particle_generator`（原例的 `ParticleGenerator`）来封装我们刚刚谈到的所有功能。你可以在下面的链接里找到原例的源码：

- [header](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/particle_generator.h)，[code](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/particle_generator)

然后在游戏代码里，我们创建这样一个粒子发射器，原例用[这个](../img/07/10/particle.png)纹理初始化。

中文底本链接的纹理中心透明、外缘呈深蓝色。要在深色背景上看清粒子，我们给示例准备了一张[白色光点纹理](../../assets/textures/in_practice/glow.png)，中心不透明，越靠近边缘越透明。`game` 保存一个粒子生成器，等程序和纹理加载成功后再构造它。

```cpp
    std::optional<particle_generator> particles;
```

在 `game::init` 里，精灵和粒子使用同一套正交投影。两个着色器程序各自保存自己的 uniform，所以切换程序后，要给粒子程序也设置投影矩阵和采样器。

```cpp
    const auto projection{glm::ortho(0.0F, 800.0F, 600.0F, 0.0F, -1.0F, 1.0F)};
    program.set_matrix(program.location("projection"), projection);
    renderer.emplace(program);

    const auto dir_textures{std::filesystem::path{OPENGL_LAB_ASSET_ROOT} / "textures/in_practice"};
    const auto& particle_shader{
        resources.load_shader(dir / "particle.vs", dir / "particle.fs", nullptr, "particle")};
    particle_shader.use();
    particle_shader.set_integer(particle_shader.location("sprite"), 0);
    particle_shader.set_matrix(particle_shader.location("projection"), projection);
    const auto& glow{resources.load_texture(dir_textures / "glow.png", "glow")};
    particles.emplace(particle_shader, glow);
```

`emplace` 直接构造生成器，其中的数组一次准备好 500 个粒子。生成器只引用资源管理器保存的着色器程序和纹理。

然后我们在 `game` 类里为粒子生成器添加一条更新语句。`update` 每推进一个固定时间步就调用一次 `advance`，让粒子在球移动并处理完碰撞后更新：

```cpp
/** @brief 一次固定时间步。返回 false 表示演示已停下，丢弃剩余时间。 */
bool game::advance(float dt) {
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

每个粒子都将使用球的位置和速度。每个时间步产生两个粒子，并且它们的发射点都偏向球的中心。

球的位置指向左上角。原例沿两个轴各偏移半径的一半，让粒子靠近球心。这里从左上角沿两个轴各走一个半径到达球心，再各退回粒子边长的一半，得到粒子左上角的基准位置。半径是 12.5，边长是 10，所以随机偏移之前，两个方向都要加上 $12.5-5=7.5$。

最后是渲染粒子：

```cpp
void game::render() const {
    renderer->draw_sprite(resources.get_texture("background"), {0.0F, 0.0F},
                          {window_width, window_height});
    level.draw(*renderer);
    player->draw(*renderer);
    if (show_trail)
        particles->draw(*renderer, additive);
    ball->draw(*renderer);
}
```

注意到，我们是在渲染球体之前、渲染其他物体之后渲染粒子的，这样，粒子就会在所有其他物体面前，但在球体后面。你可以在[这里](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/game_particles)找到原例更新后的 `Game` 类源码。

如果你现在编译并运行你的程序，你可能会看到在球体之后有一条小尾巴。就像这个教程开始时展示的那样，这给了游戏更加现代化的面貌。这个系统还可以很容易地扩展，用来制作更高级的效果。就用这个粒子生成器自由地去实验吧，看看你是否可以创建出你自己的特效。

> **进阶（发射速率）：** **把发射次数和模拟时间挂钩，刷新率改变时拖尾才不会忽浓忽淡。** 如果每渲染一帧就发射两个粒子，30 帧和 144 帧下每秒会分别产生 60 个和 288 个。这里把帧间隔累积起来，每凑够 1/120 秒就让球和粒子一起走一步。一帧可以走多步，也可以暂时不走。暂停时只重画，按 N 才再走一步。

## 本仓库示例

[主程序](../../apps/07_in_practice/10_particles/main.cpp)从示例目录加载 [particle.vs](../../apps/07_in_practice/10_particles/particle.vs)、[particle.fs](../../apps/07_in_practice/10_particles/particle.fs) 和精灵的 [sprite.vs](../../apps/07_in_practice/10_particles/sprite.vs)、[sprite.fs](../../apps/07_in_practice/10_particles/sprite.fs)。按[构建说明](../build.md)准备依赖后，在仓库根目录运行：

```powershell
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug --target 07_in_practice__10_particles
.\build\mingw-gcc-debug\apps\07_in_practice\10_particles\07_in_practice__10_particles.exe
```

1. 按 1–4 选择布局，A/D 移动挡板，贴板时按 F 改变方向。按空格发射，球开始飞行时才发射粒子。
2. 趁球还没撞到第一排砖，按 P 暂停。按 B 在加法混合和普通混合之间切换。观察紧挨着球的那一小段，那里同时叠着许多新粒子。
3. 按 T 隐藏或显示拖尾。隐藏时粒子仍随球更新。按 N 前进一个时间步并暂停，按 P 继续。R 复位当前布局，失球时也会清空旧粒子。混合方式和显示开关保持不变。Esc 退出。

下面是本仓库 Release 窗口在同一暂停时刻的两张截图。先看加法混合，再看普通混合。注意小球和背景的位置没有变。

![本仓库实测，加法混合保留已有亮度](../img/07/10/lab_add.png)

![本仓库实测，普通混合下粒子重叠处更暗](../img/07/10/lab_alpha.png)

## 本章整体回顾

```mermaid
flowchart TD
    A["GLFW 计时与按键"] --> B["移动球并处理碰撞"]
    B --> C["从池中找空位，在球心附近发射"]
    C --> D["扣除寿命，移动并淡出"]
    D --> E["绘制背景、砖块、挡板"]
    E --> F["设置混合因子，绘制可见粒子"]
    F --> G["恢复普通混合，绘制小球"]
    G --> H["交换缓冲，显示这一帧"]
```

**应用决定在哪里发射、粒子活多久、什么时候回收。** GLFW 提供窗口、上下文、输入和以秒计的时间，GLAD 在上下文成为当前上下文后加载入口。OpenGL 规范定义绘制和混合的行为，驱动负责实现这些操作。更新粒子数组只改变 CPU 上的数据，绘制时才通过 uniform 把每个粒子的位置和颜色交给着色器。

下一节：[后期处理](11_postprocessing.md)。
