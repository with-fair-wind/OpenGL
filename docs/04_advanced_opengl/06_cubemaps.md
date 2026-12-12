# 立方体贴图

| 项目 | 信息 |
| --- | --- |
| 原文 | [Cubemaps](https://learnopengl.com/Advanced-OpenGL/Cubemaps) |
| 作者 | Joey de Vries |
| 翻译 | Krasjet |
| 校对 | 暂未校对 |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/04%20Advanced%20OpenGL/06%20Cubemaps/) |
| 本仓库示例 | [`apps/04_advanced_opengl/06_cubemaps/main.cpp`](../../apps/04_advanced_opengl/06_cubemaps/main.cpp) |

我们已经使用 2D 纹理很长时间了，但除此之外仍有更多的纹理类型等着我们探索。在本节中，我们将讨论**立方体贴图**（Cube Map）。

简单来说，立方体贴图就是一个包含了 6 幅 2D 图像的纹理，每幅图像组成了立方体的一个面。你可能会奇怪，这样一个立方体有什么用途呢？为什么要把 6 幅图像合并到一张纹理中，而不直接使用 6 个单独的纹理呢？立方体贴图有一个非常有用的特性，它可以通过一个方向向量来进行索引/采样。假设我们有一个 1x1x1 的单位立方体，方向向量的原点位于它的中心。我们用图中橘黄色的方向向量从立方体贴图上采样一个纹理值。

![上游教学图：cubemaps_sampling.png](../img/04/06/cubemaps_sampling.png)

立方体居中时，表面位置向量就是从中心出发的方向，可以直接用作天空盒采样方向。OpenGL 定义面选择与采样规则，驱动执行；stb_image 负责读取图片，应用负责六面顺序、朝向和尺寸，GLFW 不负责解释图片内容。

> **补充（方向采样）**　**立方体贴图把六幅正方形图像组成按方向采样的环境；采样输入是方向，不是某一面的二维 UV。** 方向的主分量决定选择哪个面，再投影到该面。非零方向乘一个正比例因子不会改变采样位置，零向量不提供有效方向。

```mermaid
flowchart LR
    A[六面图像及方向约定] --> B[CUBE_MAP 存储]
    C[天空盒位置方向] --> E[samplerCube]
    D[入射方向与法线] --> F[reflect / refract]
    F --> E
    B --> E
    E --> G[环境颜色]
```

## 创建立方体贴图

生成一个纹理名称，绑定 `GL_TEXTURE_CUBE_MAP`，用六次 `glTexImage2D` 分别分配六面。六个面目标枚举从正 X 连续递增，但图像的文件名“front/back”取决于资源约定，不能仅凭中文方位猜顺序。

| 面目标 | 轴向 | 本例文件 |
| --- | --- | --- |
| `GL_TEXTURE_CUBE_MAP_POSITIVE_X` | +X | right.jpg |
| `GL_TEXTURE_CUBE_MAP_NEGATIVE_X` | -X | left.jpg |
| `GL_TEXTURE_CUBE_MAP_POSITIVE_Y` | +Y | top.jpg |
| `GL_TEXTURE_CUBE_MAP_NEGATIVE_Y` | -Y | bottom.jpg |
| `GL_TEXTURE_CUBE_MAP_POSITIVE_Z` | +Z | front.jpg |
| `GL_TEXTURE_CUBE_MAP_NEGATIVE_Z` | -Z | back.jpg |

底本早期表格把 +Z/-Z 称为后/前，而资源列表又使用 front/back；本篇保留可验证的轴向和实际资源对应，避免让“前”混同相机朝向。六面必须是相同大小的正方形，并具备兼容格式；若 min filter 需要 mipmap，还必须提供相应级别。本例只用 `GL_LINEAR`，不要求 mipmap。

S、T、R 三轴的环绕均设 `GL_CLAMP_TO_EDGE`，限制面边缘的寻址；这并不意味着自动校正错误图像朝向，或让不连续的边缘内容变得连续。`samplerCube` 配合 `texture(environment_map, direction)` 取色，sampler uniform 保存纹理单元索引，仍需应用激活单元并绑定立方体纹理。

看起来很棒，但为什么要用它呢？恰巧有一些很有意思的技术，使用立方体贴图来实现的话会简单多了。其中一个技术就是创建一个**天空盒**（Skybox）。

## 天空盒

天空盒是一个包围场景的大立方体，它包含周围环境的 6 幅图像，让玩家以为自己处在一个比实际大得多的环境当中。游戏中使用天空盒的例子有群山、白云或星空。下面这张截图中展示的是《上古卷轴 3》的星空。

![上游教学图：cubemaps_morrowind.jpg](../img/04/06/cubemaps_morrowind.jpg)

你可能已经猜到了，立方体贴图能很好地满足天空盒的需求。我们有一个 6 面的立方体，每个面都需要一幅图像。在上面的图片中，几张夜空的图片就让玩家产生了位于广袤宇宙中的错觉。

资源常以十字展开图或六个独立文件提供。展开图需要先按资源的面方向和旋转约定拆分；六个文件也应逐一确认接缝。底本提供[天空盒资源网站](http://www.custommapmakers.org/skyboxes.php)与[原资源压缩包](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/data/skybox.rar)。

![上游教学图：cubemaps_skybox.png](../img/04/06/cubemaps_skybox.png)

### 加载天空盒

本仓库实际复制并解码 LearnOpenGL 示例仓库的六张 JPG，放在 `assets/textures/skybox/`，不再使用六种纯色的 1×1 纹理冒充加载步骤。完整加载函数按轴顺序上传、检查每面的失败和尺寸，并用 RAII 释放图像：

```cpp
GLuint load_cubemap(gpu_resources& resources) {
    constexpr std::array<const char*, 6> names{"right.jpg",  "left.jpg",  "top.jpg",
                                               "bottom.jpg", "front.jpg", "back.jpg"};
    GLuint cubemap{0U};
    // OpenGL: 创建供六面图像共享的纹理名称。
    glGenTextures(1, &cubemap);
    resources.textures.push_back(cubemap);
    glBindTexture(GL_TEXTURE_CUBE_MAP, cubemap);
    int side{0};
    for (std::size_t face{0U}; face < names.size(); ++face) {
        const auto path{asset_path("textures/skybox") / names[face]};
        int width{0};
        int height{0};
        int channels{0};
        const std::unique_ptr<unsigned char, stbi_image_deleter> pixels{
            stbi_load(path.string().c_str(), &width, &height, &channels, STBI_rgb_alpha)};
        if (!pixels || width != height || (face != 0U && width != side)) {
            std::cerr << "Invalid cubemap face: " << path << '\n';
            return 0U;
        }
        side = width;
        // OpenGL: 分别上传六面 level 0 图像，面目标决定轴向而非绑定六个纹理。
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + static_cast<GLenum>(face), 0, GL_RGBA8, width,
                     height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.get());
    }
    // OpenGL: 立方体纹理采用不需要 mipmap 的线性过滤与边缘延拓。
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    return cubemap;
}
```

所有面统一请求 RGBA，避免三通道行对齐与图片通道差异造成误解。天空盒照片通常不应套用普通 2D 纹理的全局垂直翻转设置；若素材方向不同，应根据六面的坐标约定修正。

### 显示天空盒

天空盒只需要立方体的位置属性，方向插值后由 `samplerCube` 采样。它使用独立程序；本例与物体复用相同位置数据，但绘制前明确绑定对应 VAO，不能沿用刚画完模型的 VAO。

```glsl
#version 330 core
in vec3 direction;
out vec4 frag_color;
uniform samplerCube environment_map;
void main()
{
    frag_color = texture(environment_map, direction);
}
```

先理解基础做法：天空盒先画，禁止深度写入，再画正常物体，使后者覆盖背景。由于环境模拟无限远，天空盒应随观察者平移而保持相对位置，却随旋转改变方向；因此用 `mat4(mat3(view))` 去除视图平移。不能同时去掉旋转，否则看向哪里都是同一幅背景。

![上游教学图：cubemaps_skybox_result.png](../img/04/06/cubemaps_skybox_result.png)

### 优化

目前我们是首先渲染天空盒，之后再渲染场景中的其它物体。这样能够工作，但如果最终只有一小部分天空盒可见，很多片段着色器的工作就白费了。

所以，我们试着最后渲染天空盒。这样，深度缓冲中就已经有了场景中其它物体的深度值。若实现能进行提前深度测试，就有机会跳过那些被挡住的天空盒片段。问题是，天空盒本身只是一个跟随摄像机移动的立方体。如果直接使用它的深度，它很可能会画到其它物体的前面。关闭深度测试也不能解决问题，天空盒反而会覆盖刚刚画好的场景。

我们需要让天空盒具有最大的窗口深度值 1.0，只要它前面有一个更近的物体，深度测试就会失败。本例顶点着色器把输出改为 `position.xyww`，这样透视除法后 $z/w=1$，天空盒就落在默认深度范围的最远端。

```glsl
#version 330 core
layout (location = 0) in vec3 a_pos;
out vec3 direction;
uniform mat4 view;
uniform mat4 projection;
void main()
{
    direction = a_pos;
    vec4 position = projection * mat4(mat3(view)) * vec4(a_pos, 1.0);
    gl_Position = position.xyww;
}
```

深度缓冲默认清除为 1，所以天空盒使用 `GL_LEQUAL`，只在未被较近物体遮挡的地方通过，并关闭深度写入。结束后恢复 `GL_LESS` 和写掩码，防止污染下一帧。原文“提前深度测试一定更快”应理解为可利用的优化机会，具体调度和收益由实现与场景决定。

```cpp
        glDepthFunc(GL_LEQUAL);
        // OpenGL: 只控制深度写入，不关闭深度比较。
        glDepthMask(GL_FALSE);
        glUseProgram(sky_program);
        glUniformMatrix4fv(sky_view, 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(sky_projection, 1, GL_FALSE, glm::value_ptr(projection));
        glUniform1i(sky_environment, 0);
        glDrawArrays(GL_TRIANGLES, 0, 36);
        glDepthMask(GL_TRUE);
        glDepthFunc(GL_LESS);
```

## 环境映射

我们现在将整个环境映射到了一个纹理对象上了，能利用这个信息的不仅仅只有天空盒。通过使用环境的立方体贴图，我们可以给物体反射和折射的属性。这样使用环境立方体贴图的技术叫做**环境映射**（Environment Mapping），其中最流行的两个是**反射**（Reflection）和**折射**（Refraction）。

> **补充（视差）**　静态立方体贴图记录的是从一个位置看到的环境。物体离这个位置越远，附近景物在反射中的位置就越容易出现偏差。

### 反射

当物体（或物体的一部分）**反射**它周围的环境时，观察者从不同的角度看过去，会看到环境中不同位置的颜色。镜子就是一个很好的例子。

反射的原理并不难。下面这张图展示了我们如何计算反射向量，并如何使用这个向量来从立方体贴图中采样。

![上游教学图：cubemaps_reflection_theory.png](../img/04/06/cubemaps_reflection_theory.png)

反射需要入射方向和表面法线，且必须处在同一空间。世界空间中，$I=normalize(P-C)$ 从相机指向表面，$N$ 为单位外法线；`reflect(I,N)` 给出 $R=I-2(N\cdot I)N$。方向若写反，会采到不对应的环境。

顶点程序输出世界位置。模型法线用 $transpose(inverse(mat3(model)))$ 变换，不能直接把非均匀缩放后的法线当作方向向量。普通立方体模式可由各面坐标构造轴向法线，导入模型模式则必须读模型的真实法线属性，不能继续猜测面轴。

因为我们已经在场景中配置好天空盒了，创建反射效果并不会很难。接下来我们只需要沿反射方向从立方体贴图采样，把取得的颜色用作箱子的片段颜色。

```glsl
#version 330 core
layout (location = 0) in vec3 a_pos;
layout (location = 1) in vec3 a_normal;
uniform bool imported_model;
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
out vec3 world_pos;
out vec3 local_pos;
out vec3 world_normal;
void main()
{
    world_pos = vec3(model * vec4(a_pos, 1.0));
    local_pos = a_pos;
    world_normal = mat3(transpose(inverse(model))) * a_normal;
    gl_Position = projection * view * vec4(world_pos, 1.0);
}
```

![上游教学图：cubemaps_reflection.png](../img/04/06/cubemaps_reflection.png)

当反射应用到一整个物体上（像是箱子）时，这个物体看起来就像是钢或者铬这样的高反射性材质。如果我们加载[模型加载](../03_model_loading/03_model.md)小节中原图所用的背包模型，就会得到一种整个背包都是用铬做成的效果。

> **本仓库示例**　模式 0 是立方体反射，模式 2 从第三章的场景 OBJ 递归导入多个网格，再用同一环境程序绘制。底本的背包图展示复杂法线下的效果，本例用仓库自带模型；模型导入、节点变换、法线矩阵、索引绘制和环境采样步骤保留。

![上游教学图：cubemaps_reflection_backpack.png](../img/04/06/cubemaps_reflection_backpack.png)

### 折射

环境映射的另一种形式是**折射**，它和反射很相似。当光线从一种介质斜着进入另一种折射率不同的介质时，传播方向会发生变化。将你的半只胳膊伸进水里，看看它在水面处仿佛弯折的样子，这就是折射的效果。

折射取决于介质折射率比 $\eta=n_1/n_2$。Snell 定律为 $n_1\sin\theta_1=n_2\sin\theta_2$；`refract(I,N,eta)` 按该比值产生方向。常用近似折射率：空气 1.00、水 1.33、冰 1.309、玻璃约 1.52、钻石约 2.42，具体值还随材料和波长变化。

![上游教学图：cubemaps_refraction_theory.png](../img/04/06/cubemaps_refraction_theory.png)

同样，我们有一个观察向量$\color{gray}{\bar{I}}$，一个法向量$\color{red}{\bar{N}}$，而这次是折射向量$\color{green}{\bar{R}}$。可以看到，观察向量的方向轻微弯曲了。弯折后的向量$\color{green}{\bar{R}}$将会用来从立方体贴图中采样。

我们使用这些折射率来计算光传播的两种材质间的比值。假设箱子是玻璃制的，沿观察方向从**空气**进入**玻璃**，这个比值就是 $1.00/1.52\approx 0.658$。

> **本仓库示例**　本例空气到玻璃取 `1.0 / 1.52`，模式 1/3 分别显示立方体/导入模型折射。片段程序在同一入射方向和法线基础上切换 reflect/refract：

```glsl
#version 330 core
in vec3 world_pos;
in vec3 local_pos;
in vec3 world_normal;
uniform bool imported_model;
out vec4 frag_color;
uniform samplerCube environment_map;
uniform vec3 camera_pos;
uniform mat4 model;
uniform bool refract_mode;
void main()
{
    vec3 axis = abs(local_pos);
    vec3 normal = axis.x > axis.y && axis.x > axis.z ? vec3(sign(local_pos.x), 0.0, 0.0) :
                  axis.y > axis.z ? vec3(0.0, sign(local_pos.y), 0.0) : vec3(0.0, 0.0, sign(local_pos.z));
    normal = normalize(mat3(transpose(inverse(model))) * normal);
    if (imported_model) normal = normalize(world_normal);
    vec3 incident = normalize(world_pos - camera_pos);
    vec3 direction = refract_mode ? refract(incident, normal, 1.0 / 1.52) : reflect(incident, normal);
    frag_color = texture(environment_map, direction);
}
```

![上游教学图：cubemaps_refraction_backpack.png](../img/04/06/cubemaps_refraction_backpack.png)

它没有追踪从玻璃另一侧出射的第二次折射，也没有厚度、吸收和物体内部光路，所以只是环境折射近似。全内反射时 GLSL 的 `refract` 返回零向量，实际材质需检测并选择反射等回退，而不是把零方向当可靠的贴图坐标。本演示固定空气到较高折射率的比值。

### 动态环境贴图

现在我们使用的都是静态图像的组合来作为天空盒，看起来很不错，但它没有在场景中包括可移动的物体。我们一直都没有注意到这一点，因为我们只使用了一个物体。如果我们有一个镜子一样的物体，周围还有多个物体，镜子中可见的只有天空盒，看起来就像它是场景中唯一一个物体一样。

通过使用帧缓冲，我们能够从物体的位置把场景渲染到立方体贴图的六个面上。之后我们就可以使用这个动态生成的立方体贴图来创建包含其它物体的反射和折射表面了。这就叫做**动态环境映射**（Dynamic Environment Mapping）。

> **补充（捕获环境）**　动态环境做法是在反射物体位置放置六个朝向 ±X/±Y/±Z 的 90° 相机，逐面把场景渲染到立方体贴图，再在最终视角采样更新后的环境。捕获时通常排除反射物体自身，确保六面使用一致朝向、投影和曝光。

一个反射探针通常增加六遍场景绘制，加上最终视角至少七遍；多个探针、阴影和反射物体之间的递归还会继续增加开销。可以降低分辨率、分帧更新或只在必要时刷新。上游本小节解释原理，没有提供完整动态捕获程序，本仓库也把它明确标为概念教学，不声称现有四个模式已经实现动态环境。

## 练习

尝试在我们之前在[模型加载](../03_model_loading/01_assimp.md)小节中创建的模型加载器中引入反射贴图。你可以在这里找到[带反射贴图的纳米装资源](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/data/nanosuit_reflection.zip)。仍有几点要注意。

- 这个模型把反射贴图存放在材质的环境光贴图字段中。加载材质的时候，使用 `aiTextureType_AMBIENT` 读取它。
- 作者直接使用镜面光纹理图像来创建反射贴图，所以反射贴图在模型的某些地方不能准确地映射。
- 如果模型加载器本身在着色器中已经占用了前三个纹理单元，你需要将天空盒绑定到第 4 个纹理单元（索引 3）上，因为我们要从同一个着色器中对天空盒采样。

如果你都做对了，它看起来应该和这张[反射贴图示意](../img/04/06/cubemaps_reflection_map.png)差不多。可对照[环境映射基础示例](https://learnopengl.com/code_viewer_gh.php?code=src/4.advanced_opengl/6.3.cubemaps_environment_mapping/cubemaps_environment_mapping.cpp)

> **补充（反射遮罩）**　使用贴图的值混合普通光照结果与环境反射。白色趋向环境反射，黑色保留原有表面，中间值插值。导入 OBJ 时，注意区分 MTL 的环境光贴图字段 `map_Ka` 和漫反射贴图字段 `map_Kd`。本仓库四个模式展示反射和折射，按材质遮罩混合留给这道练习。

> **常见误解：** 立方体贴图保存的是一组方向颜色，不是场景几何；反射方向正确不等于近处反射的空间位置和视差也正确。

> **进阶（接缝与过滤）：** **环绕方式与跨面过滤解决不同问题。** `GL_CLAMP_TO_EDGE` 避免面内越界重复；OpenGL 3.3 的 `GL_TEXTURE_CUBE_MAP_SEAMLESS` 可让合适的线性过滤跨越相邻面，但它不能修复素材之间不连续的亮度或旋转。制作资源时先保证六面的内容连续，再选择过滤策略；环境反射的粗糙度还需要预过滤等额外处理。

## 上游源码与附加资源

- [网站](http://www.custommapmakers.org/skyboxes.php)
- [上游源码或资源对照](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/data/skybox.rar)
- [上游源码或资源对照](https://learnopengl.com/code_viewer.php?code=advanced/cubemaps_skybox_data)
- [上游源码或资源对照](https://learnopengl.com/code_viewer_gh.php?code=src/4.advanced_opengl/6.1.cubemaps_skybox/cubemaps_skybox.cpp)
- [顶点数据](https://learnopengl.com/code_viewer.php?code=lighting/basic_lighting_vertex_data)
- [上游源码或资源对照](https://learnopengl.com/code_viewer_gh.php?code=src/4.advanced_opengl/6.2.cubemaps_environment_mapping/cubemaps_environment_mapping.cpp)
- [斯涅尔定律](https://en.wikipedia.org/wiki/Snell%27s_law)
- [上游源码或资源对照](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/data/nanosuit_reflection.zip)

## 本仓库示例

源码：[`main.cpp`](../../apps/04_advanced_opengl/06_cubemaps/main.cpp)，目标：`04_advanced_opengl__06_cubemaps`。正文标为源码的 C++/GLSL 均直接摘取此文件；标为概念说明的独立片段用于说明规范或未启用的更高版本功能。

```powershell
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug --target 04_advanced_opengl__06_cubemaps
.\build\mingw-gcc-debug\apps\04_advanced_opengl\06_cubemaps\04_advanced_opengl__06_cubemaps.exe
```

依赖准备、多配置生成器与其他工具链见[构建指南](../build.md)。按 Esc 退出。用 WASD 和鼠标移动视角，滚轮调整视野角。空格从模式 0 起按表中顺序循环切换。

| 模式 | 可观察内容 |
| --- | --- |
| 0 | 立方体反射 |
| 1 | 立方体折射 |
| 2 | Assimp 模型反射 |
| 3 | Assimp 模型折射 |

![本仓库模式 0 实测截图](../img/04/06/06_cubemaps.png)

## 本章整体回顾

立方体贴图以方向选择六面之一。天空盒去除视图平移以模拟远景，环境映射用同一空间中的入射方向和法线计算反射或折射；动态环境需要从物体位置重新捕获六面。

图片出处见[资源记录](../img/04/README.md)，对应关系与验证边界见[覆盖清单](coverage.md)。

技术核校：[英文原文](https://learnopengl.com/Advanced-OpenGL/Cubemaps)、[OpenGL 3.3 Core 规范](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)、[GLSL 3.30 规范](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)。[纹理与立方体贴图参考](https://registry.khronos.org/OpenGL-Refpages/gl3/html/glTexImage2D.xhtml)。

下一节：[高级数据](07_advanced_data.md)。
