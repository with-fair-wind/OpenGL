# 摄像机

| 项目 | 内容 |
| --- | --- |
| 原文 | [Camera](https://learnopengl.com/Getting-started/Camera) |
| 作者 | JoeyDeVries |
| 来源 | [LearnOpenGL-CN](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/01%20Getting%20started/09%20Camera.md) |
| 本仓库示例 | [`apps/01_getting_started/07_camera/`](../../apps/01_getting_started/07_camera/) |
| 翻译 | [Django](http://bullteacher.com/), Krasjet, Geequlim, [BLumia](https://github.com/blumia/) |
| 校对 | 暂未校对 |

上一节我们讨论了观察矩阵，并把场景沿 Z 轴负方向平移了 3 个单位。OpenGL 3.3 核心配置没有摄像机对象，应用用观察矩阵把世界中的坐标变换到观察空间。改变这个矩阵，看上去就像我们在场景中移动。

**一句话核心：** 摄像机不是 OpenGL 实体，而是三个向量（位置、朝向、上方向）加一个 `lookAt` 函数：只要每帧根据输入更新这些向量、重新生成 view 矩阵，就得到了一个可自由移动的第一人称摄像机。

> **职责边界：** 应用维护相机状态，GLFW 提供键盘查询、光标与滚轮事件，GLM 在 CPU 上构造观察和投影矩阵。OpenGL 规范定义 uniform 的更新与使用，驱动和 GPU 执行绘制，顶点着色器把这些矩阵应用到顶点上。

本节我们会在 3D 场景中配置一个 FPS 风格的摄像机，支持键盘移动、鼠标转视角、滚轮缩放，最终完成一个可交互的漫游体验。

## 摄像机/观察空间

当我们讨论摄像机/观察空间（Camera/View Space）时，是在讨论「以摄像机的视角作为场景原点」时所有顶点的坐标：观察矩阵把世界坐标变换为相对于摄像机位置与方向的观察坐标。要定义一个摄像机，需要它在世界空间中的**位置**、**观察方向**、一个指向它**右侧**的向量，以及一个指向它**上方**的向量——这实际上创建了一个以摄像机位置为原点、三个单位轴互相垂直的坐标系：

![](../img/01/09/camera_axes.png)

### 1. 摄像机位置

**一句话核心：** 摄像机位置就是世界空间中一个指向相机位置的向量。

本仓库用一个相机对象记录位置与朝向。位置从 `(0, 0, 3)` 开始，初始视线沿 Z 轴负方向。以下是 `07_camera/main.cpp` 中的两个相机数据成员。

```c++
    glm::vec3 position_{0.0F, 0.0F, 3.0F};
    glm::vec3 front_{0.0F, 0.0F, -1.0F};
```

> **重要：** 在本节的坐标约定下，从原点沿 Z 轴正方向移动 3 个单位，就把相机放到 `(0, 0, 3)`。让它朝 Z 轴负方向看，视线就会指向原点。

### 2. 摄像机方向

下一个向量描述相机看向的方向。这里的 `front_` 初始沿 Z 轴负方向，随着输入转动。从相机位置沿这个方向走一步，`position_ + front_` 就是可以传给 `glm::lookAt` 的目标点。

### 3. 右轴

**一句话核心：** 若 `front_` 指向视线前方，右轴是 `normalize(cross(front_, world_up))`，观察上轴是 `cross(right, front_)`。底本用后向轴 $D=-\mathrm{front}$，写成 $R=\operatorname{normalize}(\mathrm{world\_up}\times D)$、$U=D\times R$。使用哪种记号，叉乘顺序就要与之对应。

- **右向量**（Right Vector，相机空间 X 轴正方向）同时垂直于前向和世界上方向。本例的 `Camera::move_right` 用 `glm::cross(front_, world_up)` 计算右向。将两个参数换位会把结果变成左向。

### 4. 上轴

观察上轴是右轴与前向的叉乘结果，垂直于这两个向量。传给 `glm::lookAt` 的 `world_up` 固定为 $(0,1,0)$，作为构造正交基的参考。抬头或低头时，由相机基构造出来的观察上轴会随之倾斜。

修订依据见英文对方向、右轴和上轴的推导。观察矩阵第三行使用后向轴 $D$，即本例前向向量 `front_` 的相反方向。[LearnOpenGL Camera](https://learnopengl.com/Getting-started/Camera)

这里通过由前向和世界上方向构造的正交基表达观察空间，可结合[格拉姆—施密特正交化](http://en.wikipedia.org/wiki/Gram%E2%80%93Schmidt_process)理解。相机对象在需要横移时计算右向，生成观察矩阵时则由 `glm::lookAt` 构造观察基。

## Look At

**一句话核心：** LookAt 矩阵 = 「旋转部分（三个正交轴）」 × 「平移部分（−摄像机位置）」——它把世界平移/旋转到以摄像机为原点的坐标系；GLM 的 `glm::lookAt` 一行即可完成。

使用矩阵的好处之一是：如果用 3 个互相垂直的轴定义了一个坐标空间，就可以用这 3 个轴外加一个平移向量创建矩阵，用它乘以任何向量即可变换到那个坐标空间。这正是 LookAt 矩阵：

$$
LookAt = \begin{bmatrix} \color{red}{R_x} & \color{red}{R_y} & \color{red}{R_z} & 0 \\ \color{green}{U_x} & \color{green}{U_y} & \color{green}{U_z} & 0 \\ \color{blue}{D_x} & \color{blue}{D_y} & \color{blue}{D_z} & 0 \\ 0 & 0 & 0 & 1 \end{bmatrix} \cdot \begin{bmatrix} 1 & 0 & 0 & -\color{purple}{P_x} \\ 0 & 1 & 0 & -\color{purple}{P_y} \\ 0 & 0 & 1 & -\color{purple}{P_z} \\ 0 & 0 & 0 & 1 \end{bmatrix}
$$

其中 $\color{red}R$ 是右向量、$\color{green}U$ 是正交化后的观察上向量、$\color{blue}D$ 是指向观察者后方的轴（`-front_`）、$\color{purple}P$ 是摄像机位置。位置取反是因为我们最终要把世界平移到与我们自身移动的**相反方向**。把这个矩阵作为观察矩阵，就能把所有世界坐标变换到观察空间。

GLM 已经提供了 `glm::lookAt(eye, target, up)`。三个参数分别是观察者位置、要看的**点**和一个上方向参考。只看世界原点时，可以把观察位置放在 $(0,0,3)$，用原点作目标和 $(0,1,0)$ 作上方向；此时得到的观察矩阵与上一节的 Z 轴负向平移相同。`front_` 表示方向，从当前位置沿这个方向走一步才得到目标点 `position_ + front_`。[GLM 1.0.1 的 lookAt 实现](https://github.com/g-truc/glm/blob/1.0.1/glm/ext/matrix_transform.inl)

**绕场景观察。** 让摄像机绕 XZ 平面中的圆转动。取半径 10，把时间作为角度，由正弦和余弦算出相机的 X、Z 坐标，Y 保持 0。每帧重新计算位置，但始终指向原点，所以观察方向也随位置改变。启动 `--orbit` 后，渲染循环每帧用当前时间调用下面的函数。代码摘自 `07_camera/main.cpp`。
```c++
glm::mat4 orbit_view_matrix(double time_seconds) {
    constexpr float orbit_radius{10.0F};
    const float angle{static_cast<float>(time_seconds)};
    const glm::vec3 eye{glm::sin(angle) * orbit_radius, 0.0F, glm::cos(angle) * orbit_radius};
    return glm::lookAt(eye, glm::vec3{0.0F, 0.0F, 0.0F}, world_up);
}
```

时间为 0 时，相机在 $(0,0,10)$；经过四分之一圈时位于 $(10,0,0)$，仍然看向同一个点。运行 `--orbit`，观察立方体随视角改变的画面。环绕模式根据时间更新位置，按 Esc 退出。[播放原教程的环绕演示](../img/01/09/camera_circle.mp4) · [环绕参考源码](https://learnopengl.com/code_viewer_gh.php?code=src/1.getting_started/7.1.camera_circle/camera_circle.cpp)

## 自由移动

让摄像机绕着场景转很有趣，但自己控制摄像机更有趣。先运行 `--keyboard-fixed`，将方向保持为初始的 `front_`，每帧检测按键。按 W/S 就在原位置上加减前向，按 A/D 就减加右向。下面是 `07_camera/main.cpp` 的键盘处理，`camera_step` 是本次移动的距离。
```c++
void process_input(GLFWwindow* window, Camera& scene_camera, float camera_step) {
    // GLFW: Esc 请求结束当前窗口的渲染循环。
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    }

    if (camera_step == 0.0F) {
        return;
    }
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) {
        scene_camera.move_forward(camera_step);
    }
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) {
        scene_camera.move_forward(-camera_step);
    }
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) {
        scene_camera.move_right(-camera_step);
    }
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) {
        scene_camera.move_right(camera_step);
    }
}
```

收到按键后，相机沿对应方向走一段有符号的距离。下面两个方法摘自同一程序。

```c++
void Camera::move_forward(float distance) {
    position_ += distance * front_;
}

void Camera::move_right(float distance) {
    const glm::vec3 right{glm::normalize(glm::cross(front_, world_up))};
    position_ += distance * right;
}
```

> **重要：** 右方向要归一化。向上俯仰后，前向与世界上向量的夹角会变化，叉乘结果的长度也会变化。归一化后，同样的步幅就能产生同样的横向位移。

### 移动速度

固定步幅模式每帧移动 0.05 个单位。若每秒绘制的帧数翻倍，同样时间内会处理两倍次数的按键，摄像机也就走出两倍距离。使用 `--keyboard` 对照同一组按键。把速度设为 2.50 个单位每秒，再乘相邻两帧的时间差，得到当前帧应移动的距离。以下摘自 `07_camera/main.cpp` 的渲染循环，从资源准备完成后开始计时。
```c++
    // GLFW: 计时的起点设在资源准备完成后，首帧不会把加载时间算成移动时间。
    double last_frame_time{glfwGetTime()};
    while (glfwWindowShouldClose(window) == GLFW_FALSE) {
        const double current_frame_time{glfwGetTime()};
        const float delta_time{static_cast<float>(current_frame_time - last_frame_time)};
        last_frame_time = current_frame_time;

        float camera_step{camera_speed_units_per_second * delta_time};
        if (fixed_step) {
            camera_step = 0.05F;
        }
        process_input(window, scene_camera, orbit ? 0.0F : camera_step);
```

> **常见误解：** `glfwGetTime()` 读到的是每帧耗时。它返回以秒计的 GLFW 时间，默认起点是 GLFW 初始化，应用也可以重设它。应将本次读取值减去上次读取值，才得到相邻两次更新之间的时间。[GLFW 时间接口](https://www.glfw.org/docs/3.4/input_guide.html#time)

持续按住一个方向时，时间差乘以速度再累加，得到的距离与流逝时间成正比。按键采样仍发生在每帧，短按和界面响应会受帧率影响。[播放原教程的移动演示](../img/01/09/camera_smooth.mp4) · [键盘与时间差参考源码](https://learnopengl.com/code_viewer_gh.php?code=src/1.getting_started/7.2.camera_keyboard_dt/camera_keyboard_dt.cpp)

> **进阶（移动距离与时间步长）：** **摄像机用实时经过的秒数计算距离，物理模拟可以另用固定的逻辑步长。** 固定逻辑步长用累加器收集流逝时间，每攒够一个步长便运行一次逻辑，必要时一帧执行多步。这里的 `--keyboard-fixed` 则是每个渲染帧走固定距离，用来观察帧率差异。

## 视角移动

只用键盘移动没什么意思——不能转向，移动很受限制。是时候加入鼠标了。

**一句话核心：** 鼠标水平移动改变**偏航角**（yaw），竖直移动改变**俯仰角**（pitch）；把两个角度换算成方向向量，就实现了「转头」。

### 欧拉角

**欧拉角**（Euler Angle）是可以表示 3D 空间中任何旋转的 3 个值：**俯仰角**（Pitch）、**偏航角**（Yaw）和**滚转角**（Roll）：

![](../img/01/09/camera_pitch_yaw_roll.png)

俯仰角描述我们如何往上/往下看，偏航角描述往左/往右看的程度，滚转角描述「翻滚」摄像机（通常在太空飞船摄像机中使用）。对本仓库的 FPS 摄像机，我们只关心俯仰角和偏航角。

给定俯仰角 $\theta$ 和偏航角 $\phi$，把它们转换为 3D 方向向量需要一点三角学。首先，把斜边长度定义为 1，令该锐角为 $\alpha$，则邻边长度为 $\cos\alpha$、对边长度为 $\sin\alpha$。两者使用同一个角，不能把坐标分量当成不同的角：

![](../img/01/09/camera_triangle.png)

由此，俯仰角决定 y 分量（向上看多少）和 x/z 方向的长度（从三角形可知 x、z 分量都含 $\cos(pitch)$）：

![](../img/01/09/camera_pitch.png)

偏航角则决定 x、z 分量如何在水平面分配：

![](../img/01/09/camera_yaw.png)

综合两者得到方向向量：

$$
direction.x = \cos(pitch) \cdot \cos(yaw), \quad direction.y = \sin(pitch), \quad direction.z = \cos(pitch) \cdot \sin(yaw)
$$

本仓库示例在 `Camera::update_camera_front` 中按这个公式计算方向。初始偏航角为 −90°，俯仰角为 0°，算出的方向沿 Z 轴负方向，与初始的 `front_` 一致。

```c++
void Camera::update_camera_front() {
    const glm::vec3 front{
        glm::cos(glm::radians(yaw_)) * glm::cos(glm::radians(pitch_)),
        glm::sin(glm::radians(pitch_)),
        glm::sin(glm::radians(yaw_)) * glm::cos(glm::radians(pitch_)),
    };
    front_ = glm::normalize(front);
}
```

> **职责边界：** 应用在 CPU 上用 `glm::radians` 把角度换算成弧度，再用 `glm::normalize` 得到单位方向。这个方向用于构造观察矩阵，顶点着色器使用应用上传的最终矩阵。

### 鼠标输入

**一句话核心：** GLFW 分发光标事件，回调把位置交给相机。相机计算偏移，更新偏航和俯仰，限制俯仰角，再重算方向。

首先告诉 GLFW 禁用光标。`GLFW_CURSOR_DISABLED` 隐藏系统光标，同时继续报告虚拟光标位置，便于持续转动视角。默认入口把相机对象的地址关联到窗口，再注册光标与滚轮回调。两个键盘对照入口使用同一个类型处理按键。以下摘自 `07_camera/main.cpp`。
```c++
    Camera scene_camera{};
    if (use_mouse) {
        // GLFW: 用户指针借用相机地址，scene_camera 在窗口销毁后才离开作用域。
        glfwSetWindowUserPointer(window, &scene_camera);
        // GLFW: 禁用光标后，鼠标回调接收虚拟光标位置，滚轮回调调整视野角。
        glfwSetCursorPosCallback(window, mouse_callback);
        glfwSetScrollCallback(window, scroll_callback);
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    }
```

鼠标移动时，GLFW 会调用 `mouse_callback`。回调取回与窗口关联的相机并转发坐标，之后由 `Camera::process_mouse_position` 更新相机。

```c++
void Camera::process_mouse_position(float x_position, float y_position) {
    if (first_mouse_) {
        last_mouse_x_ = x_position;
        last_mouse_y_ = y_position;
        first_mouse_ = false;
    }

    const float x_offset{(x_position - last_mouse_x_) * mouse_sensitivity};
    const float y_offset{(last_mouse_y_ - y_position) * mouse_sensitivity};
    last_mouse_x_ = x_position;
    last_mouse_y_ = y_position;

    yaw_ += x_offset;
    pitch_ += y_offset;

    // Camera: pitch 限制在 [-89, 89]，避免相机正上/正下时 right/up 向量退化。
    if (pitch_ > 89.0F) {
        pitch_ = 89.0F;
    }
    if (pitch_ < -89.0F) {
        pitch_ = -89.0F;
    }

    update_camera_front();
}
```

关键细节：

1. **首次进入窗口的跳变**：第一次收到的虚拟光标位置可能离预设值很远，从这两个值求差会造成视角跳变。`first_mouse_` 标志解决这个问题：第一次回调只记录初始位置、不更新角度。
2. **y 轴方向相反**：`last_mouse_y_ - y_position`——GLFW 的窗口光标坐标 y 向下增大，而相机 pitch 向上为正，所以要取反。
3. **灵敏度**：`mouse_sensitivity` 是常量 0.10F（定义于文件顶部），把光标坐标偏移量缩放到合适的角度增量。
4. **pitch 钳制在 [−89°, 89°]**：在 ±90° 时前向与参考上向量平行，构造右轴的叉乘结果为零。钳制让两者始终留有夹角。偏航角可以越过一整圈，读者可以继续水平转动。

### 缩放

**一句话核心：** 滚轮改变 fov，fov 改变透视投影矩阵——fov 变小 = 视野收窄 = 放大。

视野（Field of View，FOV）定义相机能看到的角度范围。视野缩小时，同一个物体在画面中显得更大。滚轮回调把竖直滚动量交给相机来处理。

```c++
void Camera::process_mouse_scroll(float y_offset) {
    field_of_view_ -= y_offset;
    if (field_of_view_ < 1.0F) {
        field_of_view_ = 1.0F;
    }
    if (field_of_view_ > 45.0F) {
        field_of_view_ = 45.0F;
    }
}
```

`y_offset` 表示竖直滚动量。相机用它更新私有成员 `field_of_view_`，并把结果限制在 1° 到 45°。渲染循环读取 `vertical_fov()`，将角度转成弧度后构造投影矩阵。

```c++
        const glm::mat4 projection{glm::perspective(glm::radians(scene_camera.vertical_fov()),
                                                    framebuffer_aspect, 0.1F, 100.0F)};
```

至此，一个完整的交互摄像机系统就位了。下图把键鼠输入、相机状态和矩阵上传连起来。[播放原教程的交互演示](../img/01/09/camera_mouse.mp4) · [交互参考源码](https://learnopengl.com/code_viewer_gh.php?code=src/1.getting_started/7.3.camera_mouse_zoom/camera_mouse_zoom.cpp)

```mermaid
flowchart LR
    K["键盘 WASD<br/>process_input 每帧查询"] -->|"沿 front/right 移动"| P["Camera::position_"]
    M["鼠标移动<br/>mouse_callback（事件驱动）"] -->|"偏移量 × 灵敏度"| Y["yaw / pitch（钳制 pitch）"]
    Y -->|"update_camera_front"| F["Camera::front_（单位向量）"]
    P --> V["Camera::view_matrix()<br/>glm::lookAt(position_, position_ + front_, world_up)"]
    F --> V
    V -->|"view 矩阵"| U["glUniformMatrix4fv → GPU"]
    W["滚轮<br/>scroll_callback"] -->|"钳制 1° ~ 45°"| O["Camera::vertical_fov()"]
    O --> J["glm::perspective → projection 矩阵"]
    J -->|"projection 矩阵"| U
    U --> S["顶点着色器<br/>gl_Position = projection * view * model * vec4(a_pos, 1.0)"]
```

> **局部→整体：** 三个输入源（键盘、鼠标、滚轮）分别驱动三个状态（位置、角度、fov），三个状态分别决定 view 矩阵的两要素（位置 + 朝向）和 projection 矩阵的 fov——最终全部汇入顶点着色器的那一行乘法。输入与渲染之间唯一的桥梁就是每帧重新生成矩阵并上传，这正是整个章节一直在练习的「数据流」模式。

## 摄像机类

接下来的教程会继续用摄像机从不同角度观察场景。可以把前面处理位置、方向、视野角的逻辑封装进一个 `Camera`，让渲染循环通过它取得矩阵。本仓库的默认入口使用这个类，类型定义和调用都在 `07_camera/main.cpp` 中。

**封装状态。** 位置、前向、角度和首次鼠标采样都由相机对象保存。应用通过公开方法移动相机、转发鼠标输入，或读取观察矩阵和视野角。以下是示例中完整的类定义。

```c++
class Camera {
public:
    /** @brief 沿视线移动，负距离表示后退。 */
    void move_forward(float distance);

    /** @brief 沿右轴移动，负距离表示左移。 */
    void move_right(float distance);

    /** @brief 用相邻光标位置的偏移更新偏航角和俯仰角。 */
    void process_mouse_position(float x_position, float y_position);

    /** @brief 用竖直滚动量调整垂直视野角并限制其范围。 */
    void process_mouse_scroll(float y_offset);

    /** @brief 计算从世界空间到相机观察空间的矩阵。 */
    [[nodiscard]] glm::mat4 view_matrix() const;

    /** @brief 返回以度为单位的垂直视野角。 */
    [[nodiscard]] float vertical_fov() const;

private:
    void update_camera_front();

    glm::vec3 position_{0.0F, 0.0F, 3.0F};
    glm::vec3 front_{0.0F, 0.0F, -1.0F};
    float yaw_{-90.0F};
    float pitch_{0.0F};
    float field_of_view_{45.0F};

    bool first_mouse_{true};
    float last_mouse_x_{static_cast<float>(window_width) / 2.0F};
    float last_mouse_y_{static_cast<float>(window_height) / 2.0F};
};
```

**连接窗口和相机。** `main` 构造的 `scene_camera` 在窗口销毁以前一直有效。默认入口用 `glfwSetWindowUserPointer` 保存对象地址，两个 GLFW 回调再用 `glfwGetWindowUserPointer` 取回地址。GLFW 只保存调用方传入的值，应用负责对象的生命周期。上文的注册代码先关联相机，再启用回调。[GLFW 窗口用户指针](https://www.glfw.org/docs/3.4/window_guide.html#window_userptr)

```c++
void mouse_callback(GLFWwindow* window, double x_position, double y_position) {
    // GLFW: 用户指针保存应用提供的地址，回调取回关联的相机。
    auto* scene_camera{static_cast<Camera*>(glfwGetWindowUserPointer(window))};
    scene_camera->process_mouse_position(static_cast<float>(x_position),
                                         static_cast<float>(y_position));
}

/**
 * @brief GLFW 滚轮回调，用于调整透视投影视野角。
 *
 * @pre 窗口用户指针已关联有效的 Camera 对象。
 * @param y_offset 滚轮垂直滚动量，向上通常为正。
 */
void scroll_callback(GLFWwindow* window, double, double y_offset) {
    auto* scene_camera{static_cast<Camera*>(glfwGetWindowUserPointer(window))};
    scene_camera->process_mouse_scroll(static_cast<float>(y_offset));
}
```

**在绘制时使用相机。** 键盘由 `process_input` 查询，位移通过 `move_forward` 和 `move_right` 交给相机。调用 `view_matrix()` 时，相机用当前位置、前向和世界上方向生成观察矩阵。`vertical_fov()` 则给应用构造透视投影所需的视野角。

```c++
glm::mat4 Camera::view_matrix() const {
    return glm::lookAt(position_, position_ + front_, world_up);
}

float Camera::vertical_fov() const {
    return field_of_view_;
}
```

每帧先更新输入，再将观察矩阵和投影矩阵上传到着色器。默认和两个键盘入口都从相机对象读取观察矩阵，环绕入口用计时计算固定轨迹。

```c++
        const glm::mat4 view{orbit ? orbit_view_matrix(current_frame_time)
                                   : scene_camera.view_matrix()};
        const glm::mat4 projection{glm::perspective(glm::radians(scene_camera.vertical_fov()),
                                                    framebuffer_aspect, 0.1F, 100.0F)};

        glUseProgram(shader_program);
        glUniformMatrix4fv(view_uniform, 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(projection_uniform, 1, GL_FALSE, glm::value_ptr(projection));
```

运行默认入口，用 WASD 移动、鼠标转头、滚轮调整视野，观察同一个相机对象如何把三路输入变成渲染矩阵。

> **注意：** 本例使用固定的世界上方向 $(0,1,0)$，俯仰角限制在 ±89°，适合第一人称浏览。飞行相机若需要滚转，得保存相机自身的姿态并相应更新上方向。以欧拉角表示完整姿态时需考虑[万向节死锁](http://en.wikipedia.org/wiki/Gimbal_lock)。单位四元数是可选的姿态表示。

> **进阶（欧拉角与万向锁）：** **三轴欧拉角在某些姿态下会失去一个旋转自由度。** 以偏航、俯仰、滚转为例，当俯仰达到 ±90° 时，偏航和滚转的旋转轴可能重合。本例只控制偏航和俯仰，钳制俯仰是为了让前向与世界上方向保持夹角。需要完整姿态时，可以用单位四元数保存旋转并做球面插值。实现时仍要明确旋转轴和组合顺序，转换回欧拉角也仍可能遇到奇异位置。

可进一步对照原教程单独头文件中的类及其调用方式。[Camera 类参考实现](https://learnopengl.com/code_viewer_gh.php?code=includes/learnopengl/camera.h) · [使用 Camera 类的示例](https://learnopengl.com/code_viewer_gh.php?code=src/1.getting_started/7.4.camera_class/camera_class.cpp) · [四元数摄像机译注](https://github.com/cybercser/OpenGL_3_3_Tutorial_Translation/blob/master/Tutorial%2017%20Rotations.md)

### 练习

1. 把第一人称相机改成只能在 XZ 平面上移动。将前向投影到水平面并归一化后再用于移动，同时保持摄像机高度固定。让鼠标仍能抬头和低头观察。[参考解答](https://learnopengl.com/code_viewer.php?code=getting-started/camera-exercise1)
2. 手动实现 `lookAt`。根据相机位置、目标和上方向构造右轴、观察上轴和后向轴，再与位置平移矩阵相乘，替换 `glm::lookAt` 后对照画面。[参考解答](https://learnopengl.com/code_viewer.php?code=getting-started/camera-exercise2)

## 本仓库示例

示例为 `apps/01_getting_started/07_camera/main.cpp`。按构建指南完成依赖安装与配置后，从仓库根目录构建并运行。[构建指南](../build.md)

```powershell
cmake --build --preset mingw-gcc-debug
```

```powershell
.\build\mingw-gcc-debug\apps\01_getting_started\07_camera\01_getting_started__07_camera.exe --orbit
.\build\mingw-gcc-debug\apps\01_getting_started\07_camera\01_getting_started__07_camera.exe --keyboard-fixed
.\build\mingw-gcc-debug\apps\01_getting_started\07_camera\01_getting_started__07_camera.exe --keyboard
.\build\mingw-gcc-debug\apps\01_getting_started\07_camera\01_getting_started__07_camera.exe
```

| 启动方式 | 可观察行为 |
| --- | --- |
| `--orbit` | 围绕原点自动环绕，始终看向场景中心 |
| `--keyboard-fixed` | WASD 按每帧固定步幅移动，观察方向固定 |
| `--keyboard` | WASD 按经过的时间移动，观察方向固定 |
| 默认（摄像机类） | WASD 移动、鼠标转视角、滚轮在 1° 至 45° 间改变视野角 |

各模式按 Esc 退出。窗口初始尺寸为 800×600，实际投影宽高比来自帧缓冲。本例复用同一份立方体几何和纹理，为每个立方体传入各自的模型矩阵。

## 本章整体回顾

本节完成了 Getting Started 章节的最后一块拼图——交互：

- **局部（三个向量）**：相机对象中的位置 `position_`、前向 `front_` 和外部的世界上方向 `world_up`，共同决定观察矩阵。
- **局部（两个角度）**：相机收到光标偏移后更新偏航角和俯仰角，限制俯仰范围，再用 `Camera::update_camera_front` 换算出单位方向。
- **局部（一个速度）**：delta_time 让移动速度与帧率解耦。
- **整体（数据流）**：键盘和 GLFW 回调更新相机对象。渲染循环读取观察矩阵与视野角，构造投影矩阵，再把两者上传给顶点着色器。

下一节将回顾整个 Getting Started 章节的学习路径，并给出完整的术语表，帮你把零散的知识点串成体系。

下一节：[复习](10_review.md)
