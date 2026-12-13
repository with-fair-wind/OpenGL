# 模板测试

| 项目 | 信息 |
| --- | --- |
| 原文 | [Stencil-testing](https://learnopengl.com/Advanced-OpenGL/Stencil-testing) |
| 作者 | Joey de Vries |
| 翻译 | Krasjet |
| 校对 | 暂未校对 |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/04%20Advanced%20OpenGL/02%20Stencil%20testing/) |
| 本仓库示例 | [`apps/04_advanced_opengl/02_stencil_testing/main.cpp`](../../apps/04_advanced_opengl/02_stencil_testing/main.cpp) |

当片段着色器处理完一个片段之后，**模板测试**（Stencil Test）就可以派上用场了。和深度测试一样，它也可能丢弃片段。按照 OpenGL 规定的逻辑顺序，模板测试在深度测试之前。一个片段先通过模板测试，接下来才有机会通过深度测试。模板测试是根据又一个缓冲来进行的，它叫做**模板缓冲**（Stencil Buffer）。我们可以在渲染的时候更新它来获得一些很有意思的效果。

在模板缓冲中，每个模板值（Stencil Value）通常是 8 位的，所以每个采样位置一共能有 256 种不同的模板值。我们可以将这些模板值设置为我们想要的值，然后根据某个位置的模板值来选择丢弃或是保留这个片段。

> **重要：** 如果使用默认帧缓冲，就需要窗口系统为你配置一个模板缓冲。GLFW 默认请求 8 位模板缓冲，但其它窗口库可能不会，所以记得要查看库的文档。这里还会检查实际分配的模板位数。

> **补充（模板与深度）**　**模板测试用整数标记筛选片段，深度测试解决前后遮挡；两者可以组合，但不会彼此替代。** 模板缓冲常与深度一起以 `GL_DEPTH24_STENCIL8` 等格式存储。典型模板位数是 8，实际窗口格式由 GLFW 请求、窗口系统选择，应用不应无条件假定所有目标都有模板附件。

下面是模板缓冲的一个简单例子。

![上游教学图：stencil_buffer.png](../img/04/02/stencil_buffer.png)

模板缓冲首先会被清除为 0，之后在模板缓冲中使用 1 填充了一个空心矩形。场景中的片段只有在对应的模板值为 1 的时候才会通过模板测试，其它的都被丢弃了。注意右图中间的那一小块，那里和矩形外面的模板值一样，都是 0。

> **补充（模板值的作用范围）**　图中的区域保存整数标记。下一次绘制可以只允许特定标记内或标记外的片段通过，例如镜面区域、门窗孔洞、门户和物体轮廓。模板是每个片段/样本的操作，不能直接理解为对整个物体的布尔开关。

模板缓冲操作允许我们在渲染片段时将模板缓冲设定为一个特定的值。通过在渲染时修改模板缓冲的内容，我们**写入**了模板缓冲。只要缓冲内容仍然有效，在后续的绘制中，我们可以**读取**这些值，来决定丢弃还是保留某个片段。使用模板缓冲的时候你可以尽情发挥，但大体的步骤如下：

- 启用模板缓冲的写入。
- 渲染物体，更新模板缓冲的内容。
- 禁用模板缓冲的写入。
- 渲染（其它）物体，这次根据模板缓冲的内容丢弃特定的片段。

所以，通过使用模板缓冲，我们可以根据场景中已绘制的其它物体的片段，来决定是否丢弃特定的片段。

```mermaid
flowchart LR
    A[参考值与比较掩码] --> B[模板比较]
    B -->|失败| C[sfail 操作]
    B -->|通过| D[深度比较]
    D -->|失败| E[dpfail 操作]
    D -->|通过| F[dppass 操作与颜色写入]
```

OpenGL 定义比较与位操作，驱动执行；GLFW 负责默认附件的创建请求，应用通过 `GL_STENCIL_TEST`、函数、操作和写掩码组织阶段。模板默认禁用。每帧用 `GL_STENCIL_BUFFER_BIT` 清除附件，默认清除值是 0。

你可以用 `GL_STENCIL_TEST` 来启用模板测试。以下摘录均来自 `02_stencil_testing/main.cpp`。

```cpp
    glEnable(GL_STENCIL_TEST);
```

注意，和颜色和深度缓冲一样，你也需要在本例每次迭代开始时清除模板缓冲。

```cpp
        // OpenGL: 清除会受写掩码和裁剪矩形影响，先恢复全窗清除的条件。
        glDisable(GL_SCISSOR_TEST);
        glStencilMask(0xFFU);
        // OpenGL: 先设置两侧共同使用的背景色。
        glClearColor(0.045F, 0.06F, 0.09F, 1.0F);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
        glEnable(GL_SCISSOR_TEST);
```

和深度测试的 `glDepthMask` 函数一样，模板缓冲也有一个类似的函数。`glStencilMask` 允许我们设置一个位掩码（Bitmask）。默认情况下所有位都为 1，不影响输出。掩码中为 0 的位保留旧值，为 1 的位才接受新值。将写掩码设置为 `0x00` 就能禁止模板写入，这和 `glDepthMask(GL_FALSE)` 的作用类似。

大部分情况下你都只会使用`0x00`或者`0xFF`作为模板掩码(Stencil Mask)，但是知道有选项可以设置自定义的位掩码总是好的。对于 8 位模板缓冲，`0xFF` 允许写入全部 8 位。清除也受写掩码影响，所以前面先恢复了写掩码。

## 模板函数

和深度测试一样，我们对模板测试应该通过还是失败，以及它应该如何影响模板缓冲，也是有一定控制的。一共有两个函数能够用来配置模板测试：`glStencilFunc`和`glStencilOp`。

`glStencilFunc(GLenum func, GLint ref, GLuint mask)`一共包含三个参数：

- `func`：设置模板测试函数(Stencil Test Function)。这个测试函数将会应用到已储存的模板值上和`glStencilFunc`函数的`ref`值上。可用的选项有：`GL_NEVER`、`GL_LESS`、`GL_LEQUAL`、`GL_GREATER`、`GL_GEQUAL`、`GL_EQUAL`、`GL_NOTEQUAL`和`GL_ALWAYS`。它们的语义和深度缓冲的函数类似。
- `ref`：设置了模板测试的参考值(Reference Value)。模板缓冲的内容将会与这个值进行比较。
- `mask`：设置一个掩码，它将会与参考值和储存的模板值在测试比较它们之前进行与(AND)运算。初始情况下所有位都为1。

`glStencilFunc(func, ref, mask)` 控制比较。先把参考值和缓冲值分别与 `mask` 做按位与，再执行比较。以 `GL_LESS` 为例，判定的是 $(ref\mathbin{\&}mask)<(stencil\mathbin{\&}mask)$，不要把两个操作数反过来。`ref` 会按模板位数约束。

| `func` | 掩码后参考值 $R$ 与存储值 $S$ 的关系 |
| --- | --- |
| `GL_NEVER` / `GL_ALWAYS` | 恒失败 / 恒通过 |
| `GL_LESS` / `GL_LEQUAL` | $R<S$ / $R\le S$ |
| `GL_GREATER` / `GL_GEQUAL` | $R>S$ / $R\ge S$ |
| `GL_EQUAL` / `GL_NOTEQUAL` | $R=S$ / $R\ne S$ |

在一开始的那个简单的模板例子中，函数被设置为：

```cpp
                write_frame_mask(x, y, size);
                // OpenGL: 模板等于 1 的位置可通过，写掩码 0 保留原值。
                glStencilFunc(GL_EQUAL, 1, 0xFFU);
                glStencilMask(0x00U);
```

在一开始的那个例子中，我们把模板函数设为 `GL_EQUAL`，参考值为 1，比较掩码为 `0xFF`。假设模板缓冲有 8 位，比较时就保留全部 8 位。存储值为 1 时，两边相等，片段通过模板测试。存储值为 0 时，两边不相等，片段就会被丢弃。通过模板测试的片段还要接受后续测试。

> **本仓库示例**　第 1 页两边都用 `glScissor` 指定矩形，先把外矩形清为 1，再把内矩形清回 0。左边绘制覆盖视口的白色几何，显示实际通过模板测试的区域。右边按同样的条件绘制地板和箱子。仅设置 `glViewport` 并不能把清除操作限制在半边窗口。

```cpp
/** @brief 用两次局部清除写出空心矩形。调用时裁剪测试已打开。 */
void write_frame_mask(int x, int y, int size) {
    // OpenGL: 先把外矩形清为 1，再把内矩形清回 0，保留一圈模板值 1。
    // OpenGL: glClear 只改写裁剪区域内允许写入的模板位。
    glClearStencil(1);
    glScissor(x + size / 10, y + size / 10, size - 2 * (size / 10), size - 2 * (size / 10));
    // OpenGL: 只清除模板，不影响颜色或深度。
    glClear(GL_STENCIL_BUFFER_BIT);
    glClearStencil(0);
    glScissor(x + size / 3, y + size / 3, size - 2 * (size / 3), size - 2 * (size / 3));
    glClear(GL_STENCIL_BUFFER_BIT);
    glScissor(x, y, size, size);
}
```

![本仓库第 1 页实测，空心矩形模板与通过测试的场景](../img/04/02/stencil_mask.png)

但是，`glStencilFunc` 仅仅描述了 OpenGL 应该对模板缓冲内容做什么样的比较。我们还没有告诉 OpenGL 应该如何更新缓冲。

`glStencilOp(GLenum sfail, GLenum dpfail, GLenum dppass)`一共包含三个选项，我们能够设定每个选项应该采取的行为：

- `sfail`：模板测试失败时采取的行为。
- `dpfail`：模板测试通过，但深度测试失败时采取的行为。
- `dppass`：模板测试和深度测试都通过时采取的行为。

没有深度附件或未启用深度测试时，模板通过后也走 `dppass` 分支。每个选项都可以选用以下的其中一种行为：

| 操作 | 作用于模板值 |
| --- | --- |
| `GL_KEEP` | 保持原值 |
| `GL_ZERO` | 写零 |
| `GL_REPLACE` | 写入 `glStencilFunc` 的参考值 |
| `GL_INCR` / `GL_DECR` | 饱和递增 / 递减，到边界保持 |
| `GL_INCR_WRAP` / `GL_DECR_WRAP` | 按位数回绕递增 / 递减 |
| `GL_INVERT` | 按位取反 |

默认情况下`glStencilOp`是设置为`(`GL_KEEP`, `GL_KEEP`, `GL_KEEP`)`的，所以不论任何测试的结果是如何，模板缓冲都会保留它的值。默认的行为不会更新模板缓冲，所以如果你想通过绘制更新模板缓冲的话，你需要至少对其中一个选项设置不同的值。操作计算出的值还要经过写掩码合并。

所以，通过使用`glStencilFunc`和`glStencilOp`，我们可以精确地指定更新模板缓冲的时机与行为了，我们也可以指定什么时候该让模板测试通过，即什么时候片段需要被丢弃。

> **常见误解：** `glStencilFunc` 的第三参数是比较掩码，`glStencilMask` 是写掩码。两者都像位掩码，却参与不同步骤，不能用一个替代另一个。

## 物体轮廓

仅仅看了前面的部分，你可能还不太理解模板测试的工作原理。所以我们将展示一个使用模板测试就能完成的有用特性，它叫做**物体轮廓**（Object Outlining）。

![上游教学图：stencil_object_outlining.png](../img/04/02/stencil_object_outlining.png)

物体轮廓所能做的事情正如它名字所描述的那样。我们将为一个或多个物体在周围创建一个很小的有色边框。当你想在策略游戏中选中一个单位进行操作，并告诉玩家选中的是哪个单位时，这个效果就非常有用了。

1. 启用模板写入。
2. 在绘制（需要添加轮廓的）物体之前，将模板函数设置为`GL_ALWAYS`，每当物体的片段通过模板与深度测试时，将模板缓冲更新为1。
3. 渲染物体。
4. 禁用模板写入以及深度测试。
5. 将每个物体放大一点点。
6. 使用一个不同的片段着色器，输出一个单独的（边框）颜色。
7. 再次绘制物体，但只在它们片段的模板值不等于1时才绘制。
8. 再次启用模板写入和深度测试。

这个过程将每个物体通过两项测试的位置的模板值设置为1，当我们想要绘制边框的时候，我们主要绘制放大版本的物体中模板测试通过的部分，也就是物体的边框的位置。我们主要使用模板缓冲丢弃了放大版本中属于原物体片段的部分。

所以我们首先来创建一个很简单的片段着色器，它会输出一个边框颜色。原例将这个着色器命名为 `shaderSingleColor`，本例由 `solid_program` 使用下面的片段着色器，通过 `object_color` 指定纯色。

```glsl
#version 330 core
uniform vec4 object_color;
out vec4 frag_color;
void main()
{
    frag_color = object_color;
}
```

我们只想给那两个箱子加上边框，所以我们让地板不参与这个过程。我们希望首先绘制地板，再绘制两个箱子（并写入模板缓冲），之后绘制放大的箱子（并丢弃覆盖了之前绘制的箱子片段的那些片段）。

我们首先启用模板测试：

```cpp
    glEnable(GL_STENCIL_TEST);
```

并设置在每一帧中模板测试通过或失败时，需要执行的操作：

```cpp
    glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
```

如果其中的一个测试失败了，我们什么都不做，我们仅仅保留当前储存在模板缓冲中的值。如果模板测试和深度测试都通过了，那么我们希望将储存的模板值设置为参考值，参考值能够通过`glStencilFunc`来设置，我们之后会设置为1。

我们将模板缓冲清除为 0。绘制地板时关闭模板写入。绘制箱子时恢复写入，将参考值设置为 1。`GL_ALWAYS` 让片段通过模板测试，`GL_REPLACE` 指定的是更新操作，只有同时通过深度测试的片段才会把对应位置的模板值更新为 1。

```cpp
                    glStencilFunc(GL_ALWAYS, 1, 0xFFU);
```

现在模板缓冲在箱子通过两项测试的地方都更新为1了，我们将要绘制放大的箱子，但这次要禁用模板缓冲的写入：

```cpp
                glStencilFunc(GL_NOTEQUAL, 1, 0xFFU);
                glStencilMask(0x00U);
                // OpenGL: 放大外壳只受模板限制，轮廓可以穿过遮挡物。
                glDisable(GL_DEPTH_TEST);
```

我们将模板函数设置为 `GL_NOTEQUAL`，它会保证我们只绘制放大的箱子上模板值不为 1 的部分，也就是之前绘制的箱子之外的部分。注意我们也禁用了深度测试，让放大的箱子，即边框，不会被地板所覆盖。

记得要在完成之后重新启用深度测试。

完整流程如下，地面与两个箱子构成场景：

1. 开启深度和模板测试，设置模板通过时可替换。
2. 恢复模板写掩码，清除颜色、深度和模板。
3. 禁止模板写入，正常画地面。地面参与遮挡，却不属于被描边的集合。
4. 用 `GL_ALWAYS`、参考值 1、可写掩码，画两个正常大小的箱子。可见箱子区域记为 1。
5. 切到 `GL_NOTEQUAL, 1` 并禁止模板写入，让放大体只出现在未标记处。
6. 本例关闭深度测试，选择可穿透其他物体的轮廓；若产品希望描边受遮挡，应保留深度测试并处理偏移和相等深度。
7. 以 1.08 倍缩放绘制两个箱子，统一输出橙色轮廓。
8. 恢复深度测试、模板比较与写掩码，保证下一帧和其他 pass 的前置条件。

场景中物体轮廓的完整绘制步骤会看起来像这样。第 2 页和第 3 页都已在绘制地板前设好 `GL_ALWAYS` 并关闭模板写入，循环中 `side` 的值 0 和 1 分别表示左侧与右侧。

```cpp
            // OpenGL: 地板参与深度测试，但不为轮廓留下标记。
            draw_cube(uniforms, {0.0F, -0.85F, 0.0F}, {6.0F, 0.1F, 6.0F},
                      {0.3F, 0.35F, 0.4F, 1.0F});
            const float offset{page_index == 2U ? 0.32F : 0.9F};
            const std::array positions{glm::vec3{offset, -0.2F, -1.0F},
                                       glm::vec3{-offset, -0.2F, 0.0F}};
            const bool outline{page_index == 2U || (page_index == 1U && side == 1)};
            const bool separate{page_index == 2U && side == 1};
            const std::size_t group_size{separate ? 1U : positions.size()};
            for (std::size_t first{0U}; first < positions.size(); first += group_size) {
                if (outline) {
                    glStencilMask(0xFFU);
                    if (separate) {
                        glClear(GL_STENCIL_BUFFER_BIT);
                    }
                    glStencilFunc(GL_ALWAYS, 1, 0xFFU);
                }
                for (std::size_t i{first}; i < first + group_size; ++i) {
                    draw_cube(uniforms, positions[i], glm::vec3{1.0F}, {0.15F, 0.65F, 0.8F, 1.0F});
                }
                if (!outline) {
                    continue;
                }

                glStencilFunc(GL_NOTEQUAL, 1, 0xFFU);
                glStencilMask(0x00U);
                // OpenGL: 放大外壳只受模板限制，轮廓可以穿过遮挡物。
                glDisable(GL_DEPTH_TEST);
                glUseProgram(solid_program);
                glUniformMatrix4fv(solid.view, 1, GL_FALSE, glm::value_ptr(view));
                glUniformMatrix4fv(solid.projection, 1, GL_FALSE, glm::value_ptr(projection));
                for (std::size_t i{first}; i < first + group_size; ++i) {
                    draw_cube(solid, positions[i], glm::vec3{1.08F}, {1.0F, 0.65F, 0.1F, 1.0F});
                }
                glUseProgram(program);
                glEnable(GL_DEPTH_TEST);
                glStencilFunc(GL_ALWAYS, 0, 0xFFU);
                glStencilMask(0xFFU);
            }
```

只要你理解了模板缓冲背后的大体思路，这个代码片段就不是那么难理解了。如果还是不能理解的话，尝试再次仔细阅读之前的部分，并尝试通过上面使用的范例，完全理解每个函数的功能。

在[深度测试](01_depth_testing.md)小节的场景中，这个轮廓算法的结果看起来会像是这样的：

![上游教学图：stencil_scene_outlined.png](../img/04/02/stencil_scene_outlined.png)

可以在[这里](https://learnopengl.com/code_viewer_gh.php?code=src/4.advanced_opengl/2.stencil_testing/stencil_testing.cpp)查看源代码，看看物体轮廓算法的完整代码。

![本仓库第 2 页实测，原场景与两个箱子的单色轮廓](../img/04/02/02_stencil_testing.png)

> **重要：** 你可以看到这两个箱子的边框重合时会合并，这通常都是我们想要的结果（想想策略游戏中，我们希望选择10个单位，合并边框通常是我们需要的结果）。如果你想让每个物体都有一个完整的边框，你需要对每个物体都清空模板缓冲，并有创意地利用深度缓冲。

> **原提示（合并轮廓与独立轮廓）：** 多选单位时，通常希望得到选中集合的合并边框。如果需要每个物体各自完整的边框，应逐物体执行“清空模板 → 写入该物体标记 → 绘制它的放大轮廓”。清空前恢复模板写掩码，且只清模板，不清场景深度。还要明确轮廓是否受其他物体遮挡：保持深度测试时，重画表面的相等深度需按既定策略处理；关闭深度测试则可能让隐藏轮廓穿透前景。逐物体清模板不会自动解决这些遮挡和绘制顺序问题。

第 3 页让两个箱子在画面中相互遮挡。左边把它们分在同一组，放大外壳时同时排除两个箱子的区域。右边按数组顺序逐个清模板、画箱子和描边。在预置视角下，注意前面箱子的右边缘。移动相机后，原来的绘制顺序未必仍然是从远到近。

![本仓库第 3 页实测，合并与逐个描边](../img/04/02/stencil_groups.png)

你看到的物体轮廓算法在需要显示选中物体的游戏（想想策略游戏）中非常常见。这样的算法能够在一个模型类中轻松实现。你可以在模型类中设置一个boolean标记，来设置需不需要绘制边框。如果你有创造力的话，你也可以使用后期处理滤镜(Filter)，像是高斯模糊(Gaussian Blur)，让边框看起来更自然。

除了物体轮廓之外，模板测试还有很多用途，比如在一个后视镜中绘制纹理，让它能够绘制到镜子形状中，或者使用一个叫做阴影体积(Shadow Volume)的模板缓冲技术渲染实时阴影。模板缓冲为我们已经很丰富的OpenGL工具箱又提供了一个很好的工具。

场景截图展示地面不被标记、箱子写模板和外圈通过三件事。放大模型会使描边宽度随距离和投影变化，它并不是固定屏幕像素宽度的轮廓；凹模型和复杂拓扑也可能出现明显差异。

> **进阶（状态恢复）：** **每个绘制阶段应明确声明自己需要的状态。** 模板比较、模板写入、深度测试和深度写入是独立状态，离开一段绘制后仍然保留。调试轮廓消失时，先检查清除是否被零写掩码屏蔽，再检查模板附件是否存在、参考值是否匹配，最后检查深度状态。资源对象的 RAII 不会自动恢复这些上下文状态。

## 上游源码与附加资源

- [上游源码或资源对照](https://learnopengl.com/code_viewer_gh.php?code=src/4.advanced_opengl/2.stencil_testing/stencil_testing.cpp)

## 本仓库示例

源码：[`main.cpp`](../../apps/04_advanced_opengl/02_stencil_testing/main.cpp)，目标：`04_advanced_opengl__02_stencil_testing`。正文标为源码的 C++/GLSL 均直接摘取此文件；标为概念说明的独立片段用于说明规范或未启用的更高版本功能。

```powershell
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug --target 04_advanced_opengl__02_stencil_testing
.\build\mingw-gcc-debug\apps\04_advanced_opengl\02_stencil_testing\04_advanced_opengl__02_stencil_testing.exe
```

依赖准备、多配置生成器与其他工具链见[构建指南](../build.md)。直接启动，按 **空格** 翻页，按 **R** 恢复本页预置视角。用 WASD 移动、鼠标转向、滚轮调整视野角，按 **Esc** 退出。两个视口共用相机，标题按从左到右的顺序标出对照条件。以下页码从 1 开始，源码中的 `page_index` 从 0 开始。

| 页 | 左侧 | 右侧 |
| --- | --- | --- |
| 1 | 空心矩形模板 | 仅绘制模板值等于 1 的区域 |
| 2 | 两个箱子 | 两个箱子加单色轮廓 |
| 3 | 重叠时合并轮廓 | 逐个清模板并描边 |

## 本章整体回顾

模板把可见片段标成整数区域，再利用比较条件筛选下一次绘制。轮廓由“正常大小写标记、放大物体避开标记”组成，模板掩码和深度状态必须按阶段设置并恢复。

图片出处见[资源记录](../img/04/README.md)，对应关系与验证边界见[覆盖清单](coverage.md)。

技术核校：[英文原文](https://learnopengl.com/Advanced-OpenGL/Stencil-testing)、[OpenGL 3.3 Core 规范](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)、[GLSL 3.30 规范](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)。

下一节：[混合](03_blending.md)。
