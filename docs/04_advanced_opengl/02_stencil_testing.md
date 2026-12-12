# 模板测试

| 项目 | 信息 |
| --- | --- |
| 原文 | [Stencil-testing](https://learnopengl.com/Advanced-OpenGL/Stencil-testing) |
| 作者 | Joey de Vries |
| 翻译 | Krasjet |
| 校对 | 暂未校对 |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/04%20Advanced%20OpenGL/02%20Stencil%20testing/) |
| 本仓库示例 | [`apps/04_advanced_opengl/02_stencil_testing/main.cpp`](../../apps/04_advanced_opengl/02_stencil_testing/main.cpp) |

当片段着色器处理完一个片段之后，**模板测试**（Stencil Test）就可以派上用场了。和深度测试一样，它也可能丢弃片段。按照 OpenGL 规定的逻辑顺序，模板测试在深度测试之前。一个片段先通过模板测试，接下来才有机会通过深度测试。

> **补充（模板与深度）**　**模板测试用整数标记筛选片段，深度测试解决前后遮挡；两者可以组合，但不会彼此替代。** 模板缓冲常与深度一起以 `GL_DEPTH24_STENCIL8` 等格式存储。典型模板位数是 8，实际窗口格式由 GLFW 请求、窗口系统选择，应用不应无条件假定所有目标都有模板附件。

下面是模板缓冲的一个简单例子。

![上游教学图：stencil_buffer.png](../img/04/02/stencil_buffer.png)

模板缓冲首先会被清除为 0，之后在模板缓冲中使用 1 填充了一个空心矩形。场景中的片段只有在对应的模板值为 1 的时候才会通过模板测试，其它的都被丢弃了。注意右图中间的那一小块，那里和矩形外面的模板值一样，都是 0。

> **补充（模板值的作用范围）**　图中的区域保存整数标记。下一次绘制可以只允许特定标记内或标记外的片段通过，例如镜面区域、门窗孔洞、门户和物体轮廓。模板是每个片段/样本的操作，不能直接理解为对整个物体的布尔开关。

```mermaid
flowchart LR
    A[参考值与比较掩码] --> B[模板比较]
    B -->|失败| C[sfail 操作]
    B -->|通过| D[深度比较]
    D -->|失败| E[dpfail 操作]
    D -->|通过| F[dppass 操作与颜色写入]
```

OpenGL 定义比较与位操作，驱动执行；GLFW 负责默认附件的创建请求，应用通过 `GL_STENCIL_TEST`、函数、操作和写掩码组织阶段。模板默认禁用。每帧用 `GL_STENCIL_BUFFER_BIT` 清除附件，默认清除值是 0。

模板**写掩码**由 `glStencilMask` 控制：`0xFFU` 允许写低 8 位，`0x00U` 保留原值。写掩码为零不表示“写入零”。它也影响清除，所以本例在每次清除之前恢复全部写位：

```cpp
        glStencilMask(0xFFU);
        // OpenGL: 清除已绑定绘制帧缓冲；清除受相关写掩码限制。
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
```

## 模板函数

`glStencilFunc(func, ref, mask)` 控制比较。先把参考值和缓冲值分别与 `mask` 做按位与，再执行比较。以 `GL_LESS` 为例，判定的是 $(ref\mathbin{\&}mask)<(stencil\mathbin{\&}mask)$，不要把两个操作数反过来。`ref` 会按模板位数约束。

| `func` | 掩码后参考值 $R$ 与存储值 $S$ 的关系 |
| --- | --- |
| `GL_NEVER` / `GL_ALWAYS` | 恒失败 / 恒通过 |
| `GL_LESS` / `GL_LEQUAL` | $R<S$ / $R\le S$ |
| `GL_GREATER` / `GL_GEQUAL` | $R>S$ / $R\ge S$ |
| `GL_EQUAL` / `GL_NOTEQUAL` | $R=S$ / $R\ne S$ |

在一开始的那个例子中，我们把模板函数设为 `GL_EQUAL`，参考值为 1，比较掩码为 `0xFF`。假设模板缓冲有 8 位，比较时就保留全部 8 位。存储值为 1 时，两边相等，片段通过模板测试。存储值为 0 时，两边不相等，片段就会被丢弃。通过模板测试的片段还要接受后续测试。

但是，`glStencilFunc` 仅仅描述了 OpenGL 应该对模板缓冲内容做什么样的比较。我们还没有告诉 OpenGL 应该如何更新缓冲。

比较不会自动决定如何修改模板。`glStencilOp(sfail, dpfail, dppass)` 才决定模板失败、模板通过但深度失败、两者均通过时的更新操作。没有深度附件或未启用深度测试时，模板通过后走通过对应的分支。

| 操作 | 作用于模板值 |
| --- | --- |
| `GL_KEEP` | 保持原值 |
| `GL_ZERO` | 写零 |
| `GL_REPLACE` | 写入 `glStencilFunc` 的参考值 |
| `GL_INCR` / `GL_DECR` | 饱和递增 / 递减，到边界保持 |
| `GL_INCR_WRAP` / `GL_DECR_WRAP` | 按位数回绕递增 / 递减 |
| `GL_INVERT` | 按位取反 |

操作计算出的值还要经过写掩码合并。默认三个分支都是 `GL_KEEP`，因此只启用测试不会留下任何新标记。轮廓案例用 `GL_KEEP, GL_KEEP, GL_REPLACE`：隐藏在已有几何后方的箱子片段不会标记，只有通过深度测试的箱子片段写 1。底本中“所有片段都替换”应加上这些前置条件。

> **常见误解：** `glStencilFunc` 的第三参数是比较掩码，`glStencilMask` 是写掩码。两者都像位掩码，却参与不同步骤，不能用一个替代另一个。

## 物体轮廓

仅仅看了前面的部分，你可能还不太理解模板测试的工作原理。所以我们将展示一个使用模板测试就能完成的有用特性，它叫做**物体轮廓**（Object Outlining）。

![上游教学图：stencil_object_outlining.png](../img/04/02/stencil_object_outlining.png)

物体轮廓所能做的事情正如它名字所描述的那样。我们将为一个或多个物体在周围创建一个很小的有色边框。当你想在策略游戏中选中一个单位进行操作，并告诉玩家选中的是哪个单位时，这个效果就非常有用了。

轮廓的思路是先记住物体覆盖的区域，再绘制稍大的同一几何，只让原区域外的片段通过。放大体覆盖中心的部分被模板剔除，边缘露出的部分构成外描边。它是一次额外几何绘制，并不是分析图像边缘。

完整流程如下，地面与两个箱子构成场景：

1. 开启深度和模板测试，设置模板通过时可替换。
2. 恢复模板写掩码，清除颜色、深度和模板。
3. 禁止模板写入，正常画地面。地面参与遮挡，却不属于被描边的集合。
4. 用 `GL_ALWAYS`、参考值 1、可写掩码，画两个正常大小的箱子。可见箱子区域记为 1。
5. 切到 `GL_NOTEQUAL, 1` 并禁止模板写入，让放大体只出现在未标记处。
6. 本例关闭深度测试，选择可穿透其他物体的轮廓；若产品希望描边受遮挡，应保留深度测试并处理偏移和相等深度。
7. 以 1.08 倍缩放绘制两个箱子，统一输出橙色轮廓。
8. 恢复深度测试、模板比较与写掩码，保证下一帧和其他 pass 的前置条件。

下面摘取模板阶段的源码。两个正常大小物体全部画完，才一起画放大轮廓，避免后画物体的轮廓覆盖先前集合的内部：

```cpp
        glStencilFunc(GL_ALWAYS, 1, 0xFFU);
        glStencilMask(0xFFU);
        draw_cube(uniforms, {-0.9F, -0.2F, 0.0F}, {1.0F, 1.0F, 1.0F}, {0.15F, 0.65F, 0.8F, 1.0F});
        draw_cube(uniforms, {0.9F, -0.2F, -1.0F}, {1.0F, 1.0F, 1.0F}, {0.15F, 0.65F, 0.8F, 1.0F});
        glStencilFunc(GL_NOTEQUAL, 1, 0xFFU);
        glStencilMask(0x00U);
        // OpenGL: 本例选择可穿透遮挡的轮廓；保留深度测试可让轮廓参与场景遮挡。
        // OpenGL: 关闭指定状态；多阶段绘制结束后恢复下一阶段的前置条件。
        glDisable(GL_DEPTH_TEST);
        draw_cube(uniforms, {-0.9F, -0.2F, 0.0F}, {1.08F, 1.08F, 1.08F}, {1.0F, 0.65F, 0.1F, 1.0F});
        draw_cube(uniforms, {0.9F, -0.2F, -1.0F}, {1.08F, 1.08F, 1.08F}, {1.0F, 0.65F, 0.1F, 1.0F});
        glEnable(GL_DEPTH_TEST);
        glStencilFunc(GL_ALWAYS, 0, 0xFFU);
```

上游用另一套纯色片段程序输出边框；本仓库通过同一程序的颜色 uniform 切换颜色，模板比较、两遍几何和缩放操作保持对应。两个箱子的标记形成并集，所以它们交叠时内部公共区域不会各自再被画出一条完整轮廓。

![上游教学图：stencil_scene_outlined.png](../img/04/02/stencil_scene_outlined.png)

> **原提示（合并轮廓与独立轮廓）：** 多选单位时，通常希望得到选中集合的合并边框。如果需要每个物体各自完整的边框，应逐物体执行“清空模板 → 写入该物体标记 → 绘制它的放大轮廓”。清空前恢复模板写掩码，且只清模板，不清场景深度。还要明确轮廓是否受其他物体遮挡：保持深度测试时，重画表面的相等深度需按既定策略处理；关闭深度测试则可能让隐藏轮廓穿透前景。逐物体清模板不会自动解决这些遮挡和绘制顺序问题。本例模式 0 展示合并轮廓，这段保留上游独立轮廓的实现思路。

可在模型状态中保存是否选中的布尔值，仅为选中物体绘制轮廓；也可以把轮廓遮罩交给后处理，以高斯模糊柔化边缘。模板还可限制后视镜内的绘制区域，或用于阴影体积。这些是上游给出的应用方向，当前程序没有实现柔化轮廓和阴影体积。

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

依赖准备、多配置生成器与其他工具链见[构建指南](../build.md)。按 Esc 退出。用 WASD、鼠标与滚轮观察固定的模板轮廓场景。

| 模式 | 可观察内容 |
| --- | --- |
| 0 | 双物体模板轮廓 |

![本仓库模式 0 实测截图](../img/04/02/02_stencil_testing.png)

## 本章整体回顾

模板把可见片段标成整数区域，再利用比较条件筛选下一次绘制。轮廓由“正常大小写标记、放大物体避开标记”组成，模板掩码和深度状态必须按阶段设置并恢复。

图片出处见[资源记录](../img/04/README.md)，对应关系与验证边界见[覆盖清单](coverage.md)。

技术核校：[英文原文](https://learnopengl.com/Advanced-OpenGL/Stencil-testing)、[OpenGL 3.3 Core 规范](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)、[GLSL 3.30 规范](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)。

下一节：[混合](03_blending.md)。
