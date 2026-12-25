# 镜面反射 IBL

| 项目 | 信息 |
| --- | --- |
| 原文 | [IBL/Specular-IBL](https://learnopengl.com/PBR/IBL/Specular-IBL) |
| 作者 | Joey de Vries |
| 翻译 | [flyingSnow](https://github.com/flyingSnow-hu) |
| 校对 | 上游未署名 |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/07%20PBR/03%20IBL/02%20Specular%20IBL/) |
| 本仓库示例 | [`06_pbr__04_specular_ibl`](../../apps/06_pbr/04_specular_ibl/main.cpp) |

**镜面 IBL 用按粗糙度预过滤的 HDR 环境与二维 BRDF LUT，近似替代运行时的大量环境采样。** 应用选择分割求和近似和参数约定，OpenGL/驱动负责逐面逐 mip 渲染及纹理查找，GLFW 管理交互与窗口。启动时为两个环境分别预计算贴图，另为第一个环境保留一份只读源图第 0 级的预过滤结果。两种环境共用一张 BRDF 查找表。

```mermaid
flowchart LR
    A[HDR 环境] --> B[GGX 重要性采样]
    B --> C[五层预过滤 cubemap]
    D[Hammersley 与几何项] --> E[BRDF LUT A B]
    C --> F[沿 R 按粗糙度采样]
    E --> G[F0乘A加B]
    F --> H[镜面 IBL]
    G --> H
    H --> I[加漫反射 IBL 与直接光]
```

> **常见误解：** 分割求和是两份预计算结果的乘积近似，不是把两个任意积分严格相乘；重要性采样本身也不意味着估计有偏。

在[上一节教程](03_diffuse_irradiance.md)中，我们预计算了辐照度图作为光照的间接漫反射部分，以将 PBR 与基于图像的照明相结合。在本教程中，我们将重点关注反射方程的镜面部分：

$$
L_o(p,\omega_o) = \int\limits_{\Omega}
        (k_d\frac{c}{\pi} + \frac{DFG}{4(\omega_o \cdot n)(\omega_i \cdot n)})
        L_i(p,\omega_i) n \cdot \omega_i  d\omega_i
$$

你会注意到 Cook-Torrance 镜面部分（菲涅尔项 $F$ 已包含在内）在整个积分上不是常数，不仅受入射光方向影响，**还**受视角影响。如果试图计算所有入射光方向和所有可能的观察方向的积分，二者组合数会极其庞大，实时计算太昂贵。Epic Games 提出了一个解决方案，他们预计算镜面部分的卷积，为实时计算作了一些妥协，这种方案被称为**分割求和近似法**（split sum approximation）。

分割求和近似将方程的镜面部分分割成两个独立的部分，我们可以分别预计算，再将两部分在 PBR 着色器中相乘，得到 IBL 的间接镜面反射部分。分割求和近似法类似于我们之前求辐照度图预卷积的方法，需要 HDR 环境贴图作为其卷积输入。为了理解，我们回顾一下反射方程，但这次只关注镜面反射部分（在[上一节教程](03_diffuse_irradiance.md)中已经单独处理了漫反射部分）：

$$
L_{o,s}(p,\omega_o) =
        \int\limits_{\Omega} \frac{DFG}{4(\omega_o \cdot n)(\omega_i \cdot n)}
            L_i(p,\omega_i) n \cdot \omega_i  d\omega_i
            =
        \int\limits_{\Omega} f_s(p, \omega_i, \omega_o) L_i(p,\omega_i) n \cdot \omega_i  d\omega_i
$$

出于与辐照度卷积相同的性能考虑，我们不打算在每个片段上实时求解积分的镜面反射部分。因此，我们最好预计算这个积分，得到一张镜面 IBL 贴图，就像用片段的法线采样辐照度图那样方便。但是，有一个地方有点棘手：我们能够预计算辐照度图，是因为对给定的法线，入射光只需按方向 $\omega_i$ 积分，并且可以将恒定的漫反射率移出积分，但这一次，积分不仅仅取决于 $\omega_i$，从 BRDF 可以看出：

$$
f_s(p, \omega_i, \omega_o) = \frac{DFG}{4(\omega_o \cdot n)(\omega_i \cdot n)}
$$

这次积分还依赖观察方向 $\omega_o$，我们无法用两个方向向量采样一张普通的立方体贴图。如前一个教程中所述，假设环境足够远，就可以忽略位置 $p$ 的变化。即便如此，要为所有可能的法线、观察方向和粗糙度的组合预计算该积分，存储开销仍然很大。

Epic Games 的分割求和近似法将预计算分成两个单独的部分求解，再将两部分组合起来。第一部分是按反射方向 $R$ 和粗糙度 $r$ 预过滤的环境辐亮度，第二部分是单位白色环境下镜面 BRDF 的积分（含余弦权重）。第一部分是加权平均，不能直接把整个半球的入射辐亮度相加。两者相乘得到近似结果：

$$
L_{o,s}(p,v) \approx L_{prefilter}(R,r)\left[F_0 A(n\cdot v,r)+B(n\cdot v,r)\right]
$$

卷积的第一部分被称为**预滤波环境贴图**，它类似于辐照度图，是预先计算的环境卷积贴图，但这次考虑了粗糙度。因为随着粗糙度的增加，参与环境贴图卷积的采样向量会更分散，导致反射更模糊，所以对于卷积的每个粗糙度级别，我们将按顺序把模糊后的结果存储在预滤波贴图的 mipmap 中。例如，预过滤的环境贴图在其 5 个 mipmap 级别中存储 5 个不同粗糙度值的预卷积结果，如下图所示：

![](../img/06/04/ibl_prefilter_map.png)

我们使用 Cook-Torrance BRDF 的法线分布函数（NDF）生成采样向量，粗糙度决定这些向量的分散程度。由于我们在卷积环境贴图时事先不知道观察方向，因此 Epic Games 作了进一步近似。把立方体贴图当前要写入的方向当作法线 $N$，假设观察方向 $V=N$，这样理想镜面反射方向 $R$ 也等于 $N$。翻译成代码如下：

源码摘录：[`apps/06_pbr/04_specular_ibl/main.cpp`](../../apps/06_pbr/04_specular_ibl/main.cpp)。

```glsl
    vec3 n = normalize(local_pos);
    vec3 v = n;
```

这样，预过滤的环境卷积就不需要关心视角方向了。这意味着当从如下图的角度观察表面的镜面反射时，我们无法准确地表现掠角下拉长的镜面波瓣（图片来自文章《Moving Frostbite to PBR》）。然而，通常这是一个可以接受的折衷：

![](../img/06/04/ibl_grazing_angles.png)

等式的第二部分对应镜面反射积分的 BRDF 部分。如果我们假设每个方向的入射辐亮度都是单位白色（即 $L_i(p,\omega_i)=1$），就可以在给定粗糙度以及观察方向与法线夹角的余弦 $n\cdot\omega_o$ 的情况下，预计算 BRDF 的响应。Epic Games 将每个粗糙度和观察角的组合的响应结果存储在一张 2D 查找纹理（LUT）上，称为**BRDF 积分贴图**。它存储的是菲涅尔公式中 $F_0$ 的系数 $A$（R 通道）和偏置 $B$（G 通道），为我们提供了分割求和近似的第二个部分：

![](../img/06/04/ibl_brdf_lut.png)

> **补充：** 这里容易把光线方向和观察方向弄反。生成一个纹素时，我们固定观察方向 $V$，对许多不同的入射方向 $L$ 积分。因此保留下来供我们查表的是 $N\cdot V$，而 $N\cdot L$ 在积分时就已经用过了。

生成查找纹理的时候，我们以 BRDF 的输入 $n\cdot\omega_o$（范围在 0.0 和 1.0 之间）作为横坐标，以粗糙度作为纵坐标。有了此 BRDF 积分贴图和预过滤的环境贴图，我们就可以将两者结合起来，以近似求得镜面反射积分的结果：

源码摘录：[`apps/06_pbr/04_specular_ibl/main.cpp`](../../apps/06_pbr/04_specular_ibl/main.cpp)。

```glsl
    vec3 reflected = reflect(-v, n);
    vec3 prefiltered = textureLod(prefilter_map, reflected, r * 4.0).rgb;
    vec2 coefficients = texture(brdf_lut, vec2(max(dot(n, v), 0.0), r)).rg;
    // GLSL: 查找表按 F0*A+B 推导。第 9 页左侧另试用粗糙度修正的 F 代替 F0。
    vec3 scale = use_roughness_fresnel != 0 ? f_ambient : f0;
    vec3 indirect_specular = prefiltered * (scale * coefficients.x + coefficients.y);
```

至此，你应该对 Epic Games 的分割求和近似法的原理，以及它如何近似求解反射方程的间接镜面反射部分有了一些基本印象。让我们现在尝试一下自己构建预卷积部分。

## 预滤波HDR环境贴图

预滤波环境贴图的方法与我们对辐照度图求卷积的方法非常相似。对于卷积的每个粗糙度级别，我们将按顺序把模糊后的结果存储在预滤波贴图的 mipmap 中。

首先，我们需要创建一个新的立方体贴图来存储预滤波环境贴图。可以先为六个面分配基础级，再调用 `glGenerateMipmap` 建立 mipmap 链，稍后把各级覆盖为卷积结果。本例直接用 `glTexImage2D` 为五级的六个面分配存储，并把 `GL_TEXTURE_MAX_LEVEL` 设为 4。普通缩小生成的 mipmap 无法替代下面要做的 GGX 预过滤。

源码摘录：[`apps/06_pbr/04_specular_ibl/main.cpp`](../../apps/06_pbr/04_specular_ibl/main.cpp)。

```cpp
GLuint make_float_cube(gpu_resources& resources, int size, int levels) {
    GLuint texture{0U};
    glGenTextures(1, &texture);
    resources.textures.push_back(texture);
    glBindTexture(GL_TEXTURE_CUBE_MAP, texture);
    for (int level{0}; level < levels; ++level) {
        for (GLuint face{0U}; face < 6U; ++face) {
            glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, level, GL_RGB16F,
                         std::max(size >> level, 1), std::max(size >> level, 1), 0, GL_RGB,
                         GL_FLOAT, nullptr);
        }
    }
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAX_LEVEL, levels - 1);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER,
                    levels > 1 ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    return texture;
}
```

注意，因为我们计划采样 `prefilter_map` 的 mipmap，所以需要确保将其缩小过滤器设置为 `GL_LINEAR_MIPMAP_LINEAR` 以启用三线性过滤。它存储的是预滤波的镜面反射，基础 mip 级别的分辨率是每面 128×128，对于大多数反射来说可能已经足够了，但如果场景里有大量光滑材料（想想汽车上的反射），可能需要提高分辨率。

在上一节教程中，我们使用球面坐标，以固定的方位角和极角步长在半球 $\Omega$ 上生成采样向量，对环境贴图进行卷积。还记得为什么要乘上 $\sin\theta$ 吗？相同的角度步长所覆盖的立体角并不相同。虽然这种方法非常适用于辐照度，但对于镜面反射，许多样本的贡献可能很小。镜面反射依赖于表面的粗糙度。表面越光滑，对结果贡献较大的方向通常越集中在理想反射方向 $R$ 附近。

![](../img/06/04/ibl_specular_lobe.png)

给定入射方向时，镜面反射强度随出射方向变化所形成的形状称为**镜面波瓣**。随着粗糙度的增加，镜面波瓣的宽度通常增加；随着入射光方向不同，形状会发生变化。因此，镜面波瓣的形状高度依赖于材质。

在微表面模型里，给定入射光方向和观察方向，恰好能把光反射到观察者眼中的微平面，其法线就是这两个方向的半程向量 $H$。反过来，给定观察方向，我们可以先选取微平面的法线，再找出相应的入射光方向。考虑到大部分贡献通常集中在镜面波瓣内，采样时以类似的方式选取采样向量是有意义的，这个过程称为**重要性采样**。

### 蒙特卡洛积分和重要性采样

为了充分理解重要性采样，我们首先要了解一种数学结构，称为**蒙特卡洛积分**。蒙特卡洛积分主要是统计和概率理论的组合。蒙特卡洛可以帮助我们离散地解决人口统计问题，而不必考虑**所有**人。

例如，假设您想要计算一个国家所有公民的平均身高。为了得到结果，你可以测量**每个**公民并对他们的身高求平均，这样会得到你需要的**确切**答案。但是，由于大多数国家人海茫茫，这个方法不现实：需要花费太多精力和时间。

另一种方法是选择一个小得多的**完全随机**的人口子集，测量他们的身高并对结果求平均。可能只测量 100 人，就能得到一个相对接近真实平均身高的答案，当然，也有可能这次碰巧抽中了许多高个子。**大数定律**告诉我们，在独立同分布且期望有限的条件下，随着样本数 $N$ 的增加，样本平均值会趋近于总体平均值。

蒙特卡洛积分建立在大数定律的基础上，并采用相同的方法来求解积分。不为所有可能的（理论上是无限的）样本值 $x$ 求解积分，而是简单地按照概率密度 $p$ 随机选取 $N$ 个样本，对每个样本的函数值除以相应的密度，再求平均。随着 $N$ 的增加，我们的结果会越来越接近积分的精确结果：

$$
\int_a^b f(x)\,dx \approx \widehat I_N = \frac{1}{N}\sum_{i=0}^{N-1}\frac{f(x_i)}{p(x_i)},\qquad x_i\sim p
$$

为了求解这个积分，我们在 $a$ 到 $b$ 上采样 $N$ 个随机样本，将加权后的值加在一起并除以样本总数来取平均。$p(x)$ 代表**概率密度函数**（probability density function，PDF）。连续分布中，一个区间内的概率等于密度在该区间上的积分。例如，人口身高的 PDF 看起来应该像这样：

![](../img/06/04/ibl_pdf.png)

从该图中我们可以看出，如果我们对人口随机采样，那么挑选到身高在 1.70 米附近的人可能性更高，而身高在 1.50 米附近的可能性较低。这里比较的是两个同样宽的身高区间。

当涉及蒙特卡洛积分时，某些区域可能比其他区域具有更高的采样概率。这就是为什么在上面的估计式中，我们要把采样值除以相应的概率密度。假如某个区域被选中的机会多了一倍，相应地，每次采样的权重就要减半。只要有贡献的区域都有机会被采到，并且按实际密度正确加权，这个估计就是**无偏**的，意思是它的期望等于要计算的积分。

但是，某些蒙特卡洛估计是**有偏**的，即它们的期望偏离了真正的积分值。用一点偏差换取更小的波动，有时是可以接受的折衷，尤其是在计算机图形学中，只要结果在视觉上可以接受。偏差和**收敛速度**是两回事。下文的重要性采样虽然让样本偏向特定方向，但只要按上述方法加权，这种偏向本身并不会引入统计偏差。

蒙特卡洛积分在计算机图形学中非常普遍，因为它是一种以高效的离散方式对连续的积分求近似而且非常直观的方法：对任何面积/体积进行采样——例如半球 $\Omega$ ——在该面积/体积内生成数量 $N$ 的随机采样，权衡每个样本对最终结果的贡献并求和。

蒙特卡洛积分是一个庞大的数学主题，在此不再赘述，但有一点需要提到：生成随机样本的方法也多种多样。除了使用伪随机数，我们也可以利用一种名为**低差异序列**的构造，让样本点分布得更均匀。下图对比了两种分布。右图的点可以按固定规则生成：

![](../img/06/04/ibl_low_discrepancy_sequence.png)

当使用低差异序列生成蒙特卡洛样本向量时，该过程称为**拟蒙特卡洛积分**。拟蒙特卡洛方法在许多情况下具有更快的**收敛速度**，这使得它对于性能繁重的应用很有用。

鉴于我们新获得的有关蒙特卡洛（Monte Carlo）和拟蒙特卡洛（Quasi-Monte Carlo）积分的知识，我们可以使用一个有趣的属性来争取更快的收敛速度，这就是**重要性采样**。我们在前文已经提到过它，但是在镜面反射的情况下，反射的能量通常集中在镜面波瓣中，波瓣的大小取决于表面的粗糙度。既然波瓣以外的许多样本对镜面积分的贡献很小，将更多的样本集中在镜面波瓣内生成就很有意义。不过，GGX 分布有长尾，不能把其余方向的贡献一概当作零。

本质上来说，这就是重要性采样的核心。让采样密度尽量贴近被积函数的形状，重要的地方多采一些。通过将低差异点集与重要性采样相结合，为了达到足够的近似程度，我们往往只需要较少的样本。这套组合方法甚至可以允许图形应用程序实时估计镜面积分，虽然比读取预计算结果还是要慢得多。

> **进阶（密度变换）：** **采样半程向量 $H$ 和采样入射方向 $L$ 用的是不同的概率密度。** 对反射关系 $L=2(V\cdot H)H-V$，入射方向的密度为 $p_L=D(H)(N\cdot H)/(4\lvert V\cdot H\rvert)$。我们用它估计一个样本代表的立体角，再与源图纹素的平均立体角 $4\pi/(6R^2)$ 比较，选择过滤级别。这里的 $R$ 是每面的边长，实际各纹素覆盖的立体角并不完全相等。

### 低差异序列

在本教程中，我们将使用重要性采样来预计算间接反射方程的镜面反射部分，并使用拟蒙特卡洛方法生成低差异点集。我们将使用的序列被称为 **Hammersley 序列**，[Holger Dammertz](http://holger.dammertz.org/stuff/notes_HammersleyOnHemisphere.html) 曾仔细描述过它。Hammersley 序列是基于 **van der Corput 序列**，该序列是把十进制数字的二进制表示镜像翻转到小数点右边而得。（译注：原文为 Van Der Corpus 疑似笔误，下文各处同）

例如，5 的二进制表示为 `101`，翻转到小数点右边就是二进制的 `0.101`，也就是 $1/2+1/8=5/8$。借助一些位运算，我们可以在着色器程序中非常高效地生成 van der Corput 序列，用它来获得 Hammersley 点集：

源码摘录：[`apps/06_pbr/04_specular_ibl/main.cpp`](../../apps/06_pbr/04_specular_ibl/main.cpp)。

```glsl
float radical_inverse_vdc(uint bits) {
    bits = (bits << 16u) | (bits >> 16u);
    bits = ((bits & 0x55555555u) << 1u) | ((bits & 0xAAAAAAAAu) >> 1u);
    bits = ((bits & 0x33333333u) << 2u) | ((bits & 0xCCCCCCCCu) >> 2u);
    bits = ((bits & 0x0F0F0F0Fu) << 4u) | ((bits & 0xF0F0F0F0u) >> 4u);
    bits = ((bits & 0x00FF00FFu) << 8u) | ((bits & 0xFF00FF00u) >> 8u);
    return float(bits) * 2.3283064365386963e-10;
}
vec2 hammersley(uint index, uint count) {
    return vec2(float(index) / float(count), radical_inverse_vdc(index));
}
```

GLSL 的 `hammersley` 函数可以获取大小为 `count` 的样本集中的第 `index` 个低差异点，索引从 0 开始。

> **重要：无需位运算的 Hammersley 序列**
>
> 如果你使用的着色语言不支持这些位运算符（例如 WebGL 1 和 OpenGL ES 2.0 使用的 GLSL ES 1.00），就需要一个不依赖位运算符的 van der Corput 序列实现。

源码摘录：[`apps/06_pbr/04_specular_ibl/main.cpp`](../../apps/06_pbr/04_specular_ibl/main.cpp)。

```glsl
float radical_inverse_arithmetic(float index) {
    float result = 0.0;
    float factor = 0.5;
    for (int bit = 0; bit < 32; ++bit) {
        result += mod(index, 2.0) * factor;
        index = floor(index / 2.0);
        factor *= 0.5;
    }
    return result;
}
```

每一步用 `mod` 取出最低位，用 `floor` 去掉这一位，把取出的位依次乘以 $1/2$、$1/4$、$1/8$ …… 再相加。将结果和 $i/N$ 配成一对即可。

请注意，为了适应旧版着色语言对循环的限制，算术版固定循环 32 次，即使高位已经全为零也会继续计算。这样通常会多做一些工作，而且浮点数能精确表示的整数范围还取决于具体精度。本仓库的 GLSL 3.30 着色器实际使用位运算版本。

### GGX 重要性采样

有别于在积分半球 $\Omega$ 上均匀地产生采样向量，我们的采样会根据粗糙度，偏向对镜面反射贡献大的方向。采样过程将与我们之前看到的过程相似。开始一个大循环，取出一个低差异点，用它在切线空间中生成半程向量，再变换到世界空间，求出要采样的入射方向并对场景的辐亮度采样。下面是循环中生成方向的几行代码：

源码摘录：[`apps/06_pbr/04_specular_ibl/main.cpp`](../../apps/06_pbr/04_specular_ibl/main.cpp)。

```glsl
        vec3 h = importance_sample_ggx(hammersley(index, sample_count), n, roughness);
        vec3 l = normalize(2.0 * dot(v, h) * h - v);
        float nl = max(dot(n, l), 0.0);
```

此外，要构建采样向量，我们需要一些方法定向和偏移采样向量，以使其朝向特定粗糙度的镜面波瓣方向。我们可以如理论教程中所述使用 NDF，并将 GGX NDF 结合到 Epic Games 所述的球形采样向量的处理中：

源码摘录：[`apps/06_pbr/04_specular_ibl/main.cpp`](../../apps/06_pbr/04_specular_ibl/main.cpp)。

```glsl
vec3 importance_sample_ggx(vec2 xi, vec3 n, float r) {
    float alpha = r * r;
    float phi = 2.0 * pi * xi.x;
    float cos_theta = sqrt((1.0 - xi.y) / max(1.0 + (alpha * alpha - 1.0) * xi.y, 0.000001));
    float sin_theta = sqrt(max(1.0 - cos_theta * cos_theta, 0.0));
    vec3 h = vec3(cos(phi) * sin_theta, sin(phi) * sin_theta, cos_theta);
    vec3 up = abs(n.z) < 0.999 ? vec3(0.0, 0.0, 1.0) : vec3(1.0, 0.0, 0.0);
    vec3 tangent = normalize(cross(up, n));
    return normalize(tangent * h.x + cross(n, tangent) * h.y + n * h.z);
}
```

基于特定的粗糙度输入和低差异点 `xi`，我们获得了一个微表面法线 $H$。粗糙度越小，生成的 $H$ 就越集中在宏观法线 $N$ 附近。注意，根据迪士尼对 PBR 的研究，Epic Games 使用了平方粗糙度作为 GGX 参数 $\alpha=r^2$。

使用低差异 Hammersley 序列和上述定义的样本生成方法，我们可以最终完成预滤波器卷积着色器：

源码摘录：[`apps/06_pbr/04_specular_ibl/main.cpp`](../../apps/06_pbr/04_specular_ibl/main.cpp)。

```glsl
#version 330 core
in vec3 local_pos;
out vec4 frag_color;
uniform samplerCube environment_map;
uniform float roughness;
uniform int filtered_sampling;
const float pi = 3.141592653589793;
float distribution_ggx(vec3 n, vec3 h, float r) {
    float alpha = r * r;
    float alpha2 = alpha * alpha;
    // GLSL: r=0 在主函数单独处理。保留法向入射处的窄峰，避免两个接近 1 的量相减。
    float nh = clamp(dot(n, h), 0.0, 1.0);
    float nh2 = nh * nh;
    float denominator = (1.0 - nh2) + nh2 * alpha2;
    return alpha2 / (pi * denominator * denominator);
}
float radical_inverse_vdc(uint bits) {
    bits = (bits << 16u) | (bits >> 16u);
    bits = ((bits & 0x55555555u) << 1u) | ((bits & 0xAAAAAAAAu) >> 1u);
    bits = ((bits & 0x33333333u) << 2u) | ((bits & 0xCCCCCCCCu) >> 2u);
    bits = ((bits & 0x0F0F0F0Fu) << 4u) | ((bits & 0xF0F0F0F0u) >> 4u);
    bits = ((bits & 0x00FF00FFu) << 8u) | ((bits & 0xFF00FF00u) >> 8u);
    return float(bits) * 2.3283064365386963e-10;
}
vec2 hammersley(uint index, uint count) {
    return vec2(float(index) / float(count), radical_inverse_vdc(index));
}
// GLSL: 旧着色语言的算术替代；float 输入只在其可精确表示的整数范围内可靠。
float radical_inverse_arithmetic(float index) {
    float result = 0.0;
    float factor = 0.5;
    for (int bit = 0; bit < 32; ++bit) {
        result += mod(index, 2.0) * factor;
        index = floor(index / 2.0);
        factor *= 0.5;
    }
    return result;
}
// GLSL: 生成 GGX 半程法线 h；之后反射 v 得到入射采样方向 l。
vec3 importance_sample_ggx(vec2 xi, vec3 n, float r) {
    float alpha = r * r;
    float phi = 2.0 * pi * xi.x;
    float cos_theta = sqrt((1.0 - xi.y) / max(1.0 + (alpha * alpha - 1.0) * xi.y, 0.000001));
    float sin_theta = sqrt(max(1.0 - cos_theta * cos_theta, 0.0));
    vec3 h = vec3(cos(phi) * sin_theta, sin(phi) * sin_theta, cos_theta);
    vec3 up = abs(n.z) < 0.999 ? vec3(0.0, 0.0, 1.0) : vec3(1.0, 0.0, 0.0);
    vec3 tangent = normalize(cross(up, n));
    return normalize(tangent * h.x + cross(n, tangent) * h.y + n * h.z);
}

void main() {
    vec3 n = normalize(local_pos);
    vec3 v = n;
    if (roughness <= 0.0) {
        frag_color = vec4(textureLod(environment_map, n, 0.0).rgb, 1.0);
        return;
    }
    const uint sample_count = 1024u;
    float total_weight = 0.0;
    vec3 sum = vec3(0.0);
    float resolution = float(textureSize(environment_map, 0).x);
    float texel_solid_angle = 4.0 * pi / (6.0 * resolution * resolution);
    for (uint index = 0u; index < sample_count; ++index) {
        vec3 h = importance_sample_ggx(hammersley(index, sample_count), n, roughness);
        vec3 l = normalize(2.0 * dot(v, h) * h - v);
        float nl = max(dot(n, l), 0.0);
        if (nl > 0.0) {
            float nh = max(dot(n, h), 0.0);
            float hv = max(dot(h, v), 0.000001);
            float pdf = max(distribution_ggx(n, h, roughness) * nh / (4.0 * hv), 0.000001);
            float sample_solid_angle = 1.0 / (float(sample_count) * pdf);
            float lod = filtered_sampling != 0 ? max(0.5 * log2(sample_solid_angle / texel_solid_angle), 0.0) : 0.0;
            sum += textureLod(environment_map, l, lod).rgb * nl;
            total_weight += nl;
        }
    }
    frag_color = vec4(sum / max(total_weight, 0.000001), 1.0);
}
```

输入的粗糙度随着预过滤的立方体贴图的 mipmap 级别变化（从 0.0 到 1.0）。我们根据粗糙度预过滤环境贴图，把加权累加的结果存在 `sum` 里，再用 `sum` 除以采样权重总和 `total_weight`。其中 `nl` 较小的采样权重也较小。粗糙度为零时直接沿理想反射方向读取原图，避开 GGX 分布退化的情况。

### 捕获预过滤 mipmap 级别

剩下要做的就是让 OpenGL 在多个 mipmap 级别上以不同的粗糙度值预过滤环境贴图。有了最开始的辐照度教程作为基础，实际上很简单：

源码摘录：[`apps/06_pbr/04_specular_ibl/main.cpp`](../../apps/06_pbr/04_specular_ibl/main.cpp)。

```cpp
GLuint bake_specular(gpu_resources& resources, const capture_target& target, const mesh& cube,
                     const shader_program& prefilter, GLuint environment, bool filtered) {
    const GLuint texture{make_float_cube(resources, 128, 5)};
    glUseProgram(prefilter.id);
    set_int(prefilter, "environment_map", 0);
    set_int(prefilter, "filtered_sampling", filtered ? 1 : 0);
    bind_texture(0, environment, GL_TEXTURE_CUBE_MAP);
    for (int mip{0}; mip < 5; ++mip) {
        set_float(prefilter, "roughness", static_cast<float>(mip) / 4.0F);
        if (!capture_cube(target, prefilter, cube, texture, 128 >> mip, mip))
            return 0U;
    }
    return texture;
}
```

这个过程类似于辐照度贴图卷积，但是这次我们先把要预过滤的粗糙度传给着色器，再由 `capture_cube` 调整深度附件和视口。mip 级别每增加一级，边长缩小为一半。此外，我们在 `glFramebufferTexture2D` 的最后一个参数中指定要渲染的目标 mip 级别，依次画完六个面：

```cpp
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, size, size);
    glViewport(0, 0, size, size);
    for (GLuint face{0U}; face < views.size(); ++face) {
        set_mat4(program, "view", views[face]);
        // OpenGL: 把对应面的指定 mip 设为颜色输出；采样输入必须是另一张纹理。
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                               GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, texture, level);
        if (!check_capture())
            return false;
        // OpenGL: 在当前上下文中配置或使用此阶段的资源与状态；失败由初始化检查或帧末错误检查报告。
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        draw_mesh(cube);
    }
```

这样我们会得到一张经过适当预过滤的环境贴图，访问该贴图时指定的 mip 等级越高，获得的反射就越模糊。现在让我们在天空盒着色器中显示这张预过滤的环境立方体贴图，用 `textureLod` 显式指定采样级别：

源码摘录：[`apps/06_pbr/04_specular_ibl/main.cpp`](../../apps/06_pbr/04_specular_ibl/main.cpp)。

```glsl
    vec3 color = textureLod(environment_map, normalize(local_pos), lod).rgb;
```

我们得到的结果看起来确实像原始环境的模糊版本：

![](../img/06/04/ibl_prefilter_map_sample.png)

如果 HDR 环境贴图的预过滤看起来差不多没问题，尝试一下不同的 mipmap 级别，观察预过滤贴图随着 mip 级别增加，反射逐渐从锐利变模糊的过程。

本仓库第 1 页左侧显示第 0 级，右侧用 LOD 1.2 在第 1、2 级之间插值。按空格到第 2 页，比较第 2、4 级。留意窗框的轮廓和明暗交界处。

下面是 `draw_preview` 中这两页传给天空盒的采样级别。第 1 页和第 2 页分别执行其中一条调用。

```cpp
            draw_sky(sky, cube, view, projection, prefiltered, left ? 0.0F : 1.2F);
```

```cpp
            draw_sky(sky, cube, view, projection, prefiltered, left ? 2.0F : 4.0F);
```

![本仓库第 1 页实测，第 0 级与 LOD 1.2](../img/06/04/local_default.png)

![本仓库第 2 页实测，第 2 级与第 4 级](../img/06/04/local_mips.png)

在前四页按 W 前进，天空盒里的远景会停在原处。转动相机或滚动滚轮，看到的方向或范围才会改变。天空盒按方向采样，所以 `run` 先在原点构造观察旋转，传给 `draw_preview`。绘制场景中的物体还需要考虑观察位置，因而再乘上相机位移的逆变换。这样也避免了先把方向加到相机位置上、随后再相减造成的浮点舍入误差。

```cpp
        // GLM/OpenGL: 先单独构造观察旋转，避免位置加减的舍入误差改变天空盒的采样方向。
        const glm::mat4 rotation{glm::lookAt(glm::vec3{0.0F}, camera_front, camera_up)};
        const glm::mat4 view{glm::translate(rotation, -camera_position)};
```

## 预过滤卷积的伪像

当前的预过滤贴图可以在大多数情况下正常工作，不过你迟早会遇到几个与预过滤卷积直接相关的渲染问题。我将在这里列出最常见的一些问题，以及如何修复它们。

### 高粗糙度的立方体贴图接缝

在粗糙表面上，我们会采样编号较大、分辨率较低的 mip 级别。在对立方体贴图进行采样时，默认情况下，OpenGL 不会在立方体面**之间**进行线性插值。由于这几级的分辨率较低，并且预过滤贴图代表了与更大的采样波瓣卷积，因此缺乏**立方体的面和面之间的滤波**的问题就更明显：

![](../img/06/04/ibl_prefilter_seams.png)

幸运的是，OpenGL 可以启用 `GL_TEXTURE_CUBE_MAP_SEAMLESS`，以为我们提供在立方体贴图的面之间进行正确过滤的选项：

源码摘录：[`apps/06_pbr/04_specular_ibl/main.cpp`](../../apps/06_pbr/04_specular_ibl/main.cpp)。

```cpp
    glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);
```

本仓库第 3 页固定在第 4 级，两边都朝向立方体的面交界处。左侧临时关闭无缝过滤，画完立即恢复，右侧就可以跨面过滤了。这里的变化很细微，可以盯着每个视口正中的竖线比较。

```cpp
            // OpenGL: 无缝过滤是上下文状态，只在左侧采样期间关闭。
            if (left)
                glDisable(GL_TEXTURE_CUBE_MAP_SEAMLESS);
            draw_sky(sky, cube, view, projection, prefiltered, 4.0F);
            if (left)
                glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);
```

![本仓库第 3 页实测，左侧关闭、右侧开启无缝过滤](../img/06/04/local_seams.png)

### 预过滤卷积的亮点

由于镜面反射中光强度的变化大，高频细节多，所以对镜面反射进行卷积需要大量采样，才能正确反映 HDR 环境反射的混乱变化。我们已经进行了大量的采样，但是在某些环境下，在某些较粗糙的 mip 级别上可能仍然不够，导致明亮区域周围出现点状图案：

![](../img/06/04/ibl_prefilter_dots.png)

一种解决方案是进一步增加样本数量，但在某些情况下还是不够。另一种方案如 [Chetan Jags](https://chetanjags.wordpress.com/2015/08/26/image-based-lighting/) 所述，我们可以在预过滤卷积时，不直接采样环境贴图，而是基于积分的 PDF 和粗糙度采样环境贴图的 mipmap ，以减少伪像：

源码摘录：[`apps/06_pbr/04_specular_ibl/main.cpp`](../../apps/06_pbr/04_specular_ibl/main.cpp)。

```glsl
            float nh = max(dot(n, h), 0.0);
            float hv = max(dot(h, v), 0.000001);
            float pdf = max(distribution_ggx(n, h, roughness) * nh / (4.0 * hv), 0.000001);
            float sample_solid_angle = 1.0 / (float(sample_count) * pdf);
            float lod = filtered_sampling != 0 ? max(0.5 * log2(sample_solid_angle / texel_solid_angle), 0.0) : 0.0;
            sum += textureLod(environment_map, l, lod).rgb * nl;
```

这里的 `lod` 选择的是**源环境贴图**的级别。一个样本覆盖的立体角越大，就越应该读低分辨率的源图。面积比每增大 4 倍，边长比就增大 2 倍，这就是代码中 $0.5\log_2$ 的由来。既然要采样 mipmap，不要忘记在环境贴图上开启三线性过滤：

源码摘录：[`apps/06_pbr/04_specular_ibl/main.cpp`](../../apps/06_pbr/04_specular_ibl/main.cpp)。

```cpp
GLuint make_float_cube(gpu_resources& resources, int size, int levels) {
    GLuint texture{0U};
    glGenTextures(1, &texture);
    resources.textures.push_back(texture);
    glBindTexture(GL_TEXTURE_CUBE_MAP, texture);
    for (int level{0}; level < levels; ++level) {
        for (GLuint face{0U}; face < 6U; ++face) {
            glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, level, GL_RGB16F,
                         std::max(size >> level, 1), std::max(size >> level, 1), 0, GL_RGB,
                         GL_FLOAT, nullptr);
        }
    }
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAX_LEVEL, levels - 1);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER,
                    levels > 1 ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    return texture;
}
```

设置立方体贴图的基本纹理后，让 OpenGL 生成 mipmap：

源码摘录：[`apps/06_pbr/04_specular_ibl/main.cpp`](../../apps/06_pbr/04_specular_ibl/main.cpp)。

```cpp
    glBindTexture(GL_TEXTURE_CUBE_MAP, result.environment);
    // OpenGL: 这是源环境的普通缩小 mip；输出预过滤图则必须逐层做 GGX 卷积。
    glGenerateMipmap(GL_TEXTURE_CUBE_MAP);
```

这个方法可以减少预过滤贴图中较粗糙表面上的亮点，实际效果也取决于环境中的高亮区域和样本数量。

本仓库第 4 页固定查看**输出**第 2 级。左图在卷积时只读源图第 0 级，右图把它和按 PDF 选择源图 LOD 的结果逐通道相减，取绝对值再放大 64 倍。亮处表示两种采样方法差别较大，不能据此判断哪边更接近真实值。

```glsl
void main() {
    vec3 direction = normalize(local_pos);
    vec3 a = textureLod(base_only, direction, 2.0).rgb;
    vec3 b = textureLod(filtered, direction, 2.0).rgb;
    // GLSL: 放大线性差值方便定位变化，不把它当作真实环境亮度。
    frag_color = vec4(clamp(abs(a - b) * 64.0, 0.0, 1.0), 1.0);
}
```

![本仓库第 4 页实测，只读源图第 0 级与放大 64 倍的绝对差值](../img/06/04/local_difference.png)

第 5 页把这两张预过滤贴图分别用在同一组球上。左右都按材质粗糙度选择输出级别，只改变生成这些级别时读取源图的方式。在这张环境图上，两边的高光看起来很接近。

![本仓库第 5 页实测，左侧只读源图第 0 级，右侧按 PDF 选级](../img/06/04/local_filter.png)

## 预计算 BRDF

预过滤的环境贴图已经可以设置并运行，我们可以集中精力于求和近似的第二部分：BRDF。让我们再次简要回顾一下镜面部分的分割求和近似法：

$$
L_{o,s}(p,v) \approx L_{prefilter}(R,r)\left[F_0 A(n\cdot v,r)+B(n\cdot v,r)\right]
$$

我们已经在预过滤贴图的各个粗糙度级别上预计算了分割求和近似的左半部分。右半部分要求我们在 $n \cdot \omega_o$ 、表面粗糙度、菲涅尔系数 $F_0$ 上计算 BRDF 方程的卷积。这等同于在纯白的环境光或者辐亮度恒定为 $L_i=1$ 的设置下，对镜面 BRDF 求积分。对 3 个变量做卷积有点复杂，不过我们可以把 $F_0$ 移出镜面 BRDF 方程。为方便推导，先在 $F$ 非零时乘以 $F/F$。若某个通道的 $F$ 为零，直接把不含菲涅尔项的部分写成 $g=DG/[4(N\cdot V)(N\cdot L)]$ 即可，实际代码无需除以 $F$：

$$
\int\limits_{\Omega} f_s(p, \omega_i, \omega_o) n \cdot \omega_i d\omega_i = \int\limits_{\Omega} f_s(p, \omega_i, \omega_o) \frac{F(\omega_o, h)}{F(\omega_o, h)} n \cdot \omega_i d\omega_i
$$

$F$ 为菲涅尔项。将分母中的 $F$ 移到 BRDF 下面可以得到如下等式：

$$
\int\limits_{\Omega} \frac{f_s(p, \omega_i, \omega_o)}{F(\omega_o, h)} F(\omega_o, h)  n \cdot \omega_i d\omega_i
$$

用 Fresnel-Schlick 近似公式替换右边的 $F$ 可以得到：

$$
\int\limits_{\Omega} \frac{f_s(p, \omega_i, \omega_o)}{F(\omega_o, h)} (F_0 + (1 - F_0){(1 - \omega_o \cdot h)}^5)  n \cdot \omega_i d\omega_i
$$

让我们用 $q$ 替换 ${(1 - \omega_o \cdot h)}^5$ 以便更轻松地求解 $F_0$：

$$
\int\limits_{\Omega} \frac{f_s(p, \omega_i, \omega_o)}{F(\omega_o, h)} (F_0 + (1 - F_0)q)  n \cdot \omega_i d\omega_i
$$

$$
\int\limits_{\Omega} \frac{f_s(p, \omega_i, \omega_o)}{F(\omega_o, h)} (F_0 + q - F_0 q)  n \cdot \omega_i d\omega_i
$$

$$
\int\limits_{\Omega} \frac{f_s(p, \omega_i, \omega_o)}{F(\omega_o, h)} (F_0 (1 - q) + q)  n \cdot \omega_i d\omega_i
$$

然后我们把括号中的两项分拆到两个积分里：

$$
\int\limits_{\Omega} \frac{f_s(p, \omega_i, \omega_o)}{F(\omega_o, h)} (F_0 (1 - q))  n \cdot \omega_i d\omega_i
              +
    \int\limits_{\Omega} \frac{f_s(p, \omega_i, \omega_o)}{F(\omega_o, h)} (q)  n \cdot \omega_i d\omega_i
$$

这样，$F_0$ 在整个积分上是恒定的，我们可以从积分中提取出 $F_0$。接下来，我们将 $q$ 替换回其原始形式，并把 $f_s/F$ 记为 $g$，从而得到最终分割求和的 BRDF 方程：

$$
F_0 \int\limits_{\Omega} g(p, \omega_i, \omega_o)(1 - {(1 - \omega_o \cdot h)}^5)  n \cdot \omega_i d\omega_i
              +
    \int\limits_{\Omega} g(p, \omega_i, \omega_o) {(1 - \omega_o \cdot h)}^5  n \cdot \omega_i d\omega_i
$$

把第一个积分记作 $A$，第二个积分记作 $B$，结果正是 $F_0 A + B$。这里两个积分里的 $g$ 都不含菲涅尔项，因此更换材质的 $F_0$ 时不需要重新积分。

和之前卷积环境贴图类似，我们可以对 BRDF 方程求卷积，其输入是 $n$ 和 $\omega_o$ 夹角的余弦，以及粗糙度，并将卷积的结果存储在纹理中。我们将卷积后的结果存储在 2D 查找纹理（LUT）中，这张纹理被称为 **BRDF 积分贴图**，稍后会将其用于 PBR 光照着色器中，以获得间接镜面反射的最终卷积结果。

BRDF 卷积着色器在 2D 平面上执行计算，直接使用其 2D 纹理坐标作为卷积输入（`nv` 和 `r`）。代码与预滤波器的卷积代码大体相似，不同之处在于，它现在根据 BRDF 的几何函数和 Fresnel-Schlick 近似来处理采样向量：

源码摘录：[`apps/06_pbr/04_specular_ibl/main.cpp`](../../apps/06_pbr/04_specular_ibl/main.cpp)。

```glsl
vec2 integrate_brdf(float nv, float r) {
    vec3 v = vec3(sqrt(max(1.0 - nv * nv, 0.0)), 0.0, nv);
    vec3 n = vec3(0.0, 0.0, 1.0);
    vec2 coefficients = vec2(0.0);
    const uint sample_count = 1024u;
    for (uint index = 0u; index < sample_count; ++index) {
        vec3 h = importance_sample_ggx(hammersley(index, sample_count), n, r);
        vec3 l = normalize(2.0 * dot(v, h) * h - v);
        float nl = max(l.z, 0.0);
        float nh = max(h.z, 0.0);
        float vh = clamp(dot(v, h), 0.0, 1.0);
        if (nl > 0.0) {
            float g = geometry_ibl(nv, r) * geometry_ibl(nl, r);
            float g_visible = g * vh / max(nh * nv, 0.000001);
            float fc = pow(1.0 - vh, 5.0);
            coefficients += vec2((1.0 - fc) * g_visible, fc * g_visible);
        }
    }
    return coefficients / float(sample_count);
}
void main() { frag_brdf = integrate_brdf(tex_coord.x, tex_coord.y); }
```

如你所见，BRDF 卷积部分是从数学到代码的直接转换。我们将 $\cos\theta=N\cdot V$ 和粗糙度作为输入，以重要性采样产生采样向量，结合几何项和菲涅尔近似，分别累加每个样本对系数 $A$ 和偏置 $B$ 的贡献，最后取平均值。

> **进阶（采样权重）：** **分母是生成的样本总数，落到表面下方的方向贡献为零。** 对于上半球内的方向，把 $g$ 乘以余弦 $N\cdot L$，再除以入射方向的概率密度，$D$ 和 $N\cdot L$ 都会约掉，剩下 $G(V\cdot H)/[(N\cdot H)(N\cdot V)]$，这就是 `g_visible`。如果只除以通过判断的样本数，就会把被跳过的零贡献漏算，使结果偏亮。

你可能回想起[理论](01_theory.md)教程中的一个细节：与 IBL 一起使用时，BRDF 的几何项略有不同，因为 $k$ 变量的含义稍有不同：

$$
k_{direct} = \frac{(r + 1)^2}{8}
$$

$$
k_{IBL} = \frac{r^2}{2}
$$

由于 BRDF 卷积是镜面 IBL 积分的一部分，因此我们要在 Schlick-GGX 几何函数中使用 $k_{IBL}$：

源码摘录：[`apps/06_pbr/04_specular_ibl/main.cpp`](../../apps/06_pbr/04_specular_ibl/main.cpp)。

```glsl
float geometry_ibl(float nx, float r) {
    float k = r * r / 2.0;
    return nx / max(nx * (1.0 - k) + k, 0.000001);
}
```

这里要留意粗糙度的约定。我们传入的是材质粗糙度 $r$，在 GGX 法线分布函数和重要性采样中使用 $\alpha=r^2$。这里的几何函数直接从 $r$ 算出 $k_{\mathrm{IBL}}=r^2/2$，如果先传入 $\alpha$ 再平方一次，就会变成 $r^4/2$，得到的查找表也会随之改变。

最后，为了存储 BRDF 卷积结果，我们需要生成一张 512 × 512 分辨率的 2D 纹理。

源码摘录：[`apps/06_pbr/04_specular_ibl/main.cpp`](../../apps/06_pbr/04_specular_ibl/main.cpp)。

```cpp
    GLuint texture{0U};
    glGenTextures(1, &texture);
    resources.textures.push_back(texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RG16F, 512, 512, 0, GL_RG, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindFramebuffer(GL_FRAMEBUFFER, target.framebuffer);
```

请注意，我们使用的是 Epic Games 推荐的每通道 16 位浮点格式 `GL_RG16F`。将环绕模式设置为 `GL_CLAMP_TO_EDGE` 以防止边缘采样的伪像。
然后，我们复用同一个帧缓冲区对象，在覆盖整个视口的四边形上运行此着色器（译注：NDC 即 Normalized Device Coordinates，标准化设备坐标。四边形的横纵坐标从 −1 到 1，传入片段着色器的纹理坐标从 0 到 1）：

源码摘录：[`apps/06_pbr/04_specular_ibl/main.cpp`](../../apps/06_pbr/04_specular_ibl/main.cpp)。

```cpp
    glBindFramebuffer(GL_FRAMEBUFFER, target.framebuffer);
    glBindRenderbuffer(GL_RENDERBUFFER, target.depth);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, 512, 512);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, 0);
    if (!check_capture())
        return 0U;
    glViewport(0, 0, 512, 512);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glUseProgram(lut.id);
    draw_mesh(quad);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return texture;
```

分割求和近似中的 BRDF 积分部分应该得到以下结果：

![](../img/06/04/ibl_brdf_lut.png)

本仓库第 6 页左侧直接显示查找表。沿横轴从掠射走向正视，沿纵轴从光滑走向粗糙。看最下边一行，左端绿色较多，右端几乎全红。取非金属常用的 $F_0=0.04$，右侧就能直接看到单位白色环境下的镜面响应。两边都直接输出数值，不经过场景的色调映射和伽马校正。

```glsl
void main() {
    vec2 ab = texture(image, tex_coord).rg;
    // GLSL: 左侧显示 A/B 两通道，右侧显示 F0=0.04 时的白环境响应，均直接输出数值。
    vec3 result = show_response != 0 ? vec3(0.04 * ab.x + ab.y) : vec3(ab, 0.0);
    frag_color = vec4(result, 1.0);
}
```

![本仓库第 6 页实测，左侧红绿通道分别显示 A、B，右侧显示 0.04 A + B](../img/06/04/local_lut.png)

预过滤的环境贴图和 BRDF 的 2D LUT 都已经齐备，我们可以根据分割求和近似法重建间接镜面部分积分了。最后合并的结果将被用作间接镜面反射或环境镜面反射。

## 完成 IBL 反射

为了使反射方程的间接镜面反射部分正确运行，我们需要将分割求和近似法的两个部分缝合在一起。第一步是将预计算的光照数据声明到 PBR 着色器的最上面：

源码摘录：[`apps/06_pbr/04_specular_ibl/main.cpp`](../../apps/06_pbr/04_specular_ibl/main.cpp)。

```glsl
uniform samplerCube irradiance_map;
uniform samplerCube prefilter_map;
uniform sampler2D brdf_lut;
```

本仓库在 `draw_scene` 中给这三个采样器指定纹理单元，随后绑定当前环境的辐照度图、预过滤贴图和共用的 BRDF 积分贴图。第 5 页左侧用 `base_only` 作对照。

```cpp
    set_int(program, "irradiance_map", 5);
    set_int(program, "prefilter_map", 6);
    set_int(program, "brdf_lut", 8);
    bind_texture(5, env.irradiance, GL_TEXTURE_CUBE_MAP);
    bind_texture(6, base_level ? base_only : env.prefilter, GL_TEXTURE_CUBE_MAP);
    bind_texture(8, brdf);
```

首先，使用反射向量采样预过滤的环境贴图，获取表面的间接镜面反射。请注意，我们会根据表面粗糙度在合适的 mip 级别采样，以使更粗糙的表面产生更模糊的镜面反射。

源码摘录：[`apps/06_pbr/04_specular_ibl/main.cpp`](../../apps/06_pbr/04_specular_ibl/main.cpp)。

```glsl
    vec3 reflected = reflect(-v, n);
    vec3 prefiltered = textureLod(prefilter_map, reflected, r * 4.0).rgb;
```

在预过滤步骤中，我们仅将环境贴图卷积到 5 个 mip 级别（0 到 4），所以这里用 `r * 4.0` 把粗糙度映射到这五级，以确保不会采样没有数据的级别。比如 $r=0.375$ 得到的 LOD 为 1.5，刚好在第 1、2 级中间。然后我们用已知的材质粗糙度和视线与法线夹角的余弦作为输入，采样 BRDF LUT。

源码摘录：[`apps/06_pbr/04_specular_ibl/main.cpp`](../../apps/06_pbr/04_specular_ibl/main.cpp)。

```glsl
    vec2 coefficients = texture(brdf_lut, vec2(max(dot(n, v), 0.0), r)).rg;
    // GLSL: 查找表按 F0*A+B 推导。第 9 页左侧另试用粗糙度修正的 F 代替 F0。
    vec3 scale = use_roughness_fresnel != 0 ? f_ambient : f0;
    vec3 indirect_specular = prefiltered * (scale * coefficients.x + coefficients.y);
```

这样我们就从 BRDF LUT 中获得了 $F_0$ 的系数和偏置。把 $F_0 A+B$ 与 IBL 反射方程左边的预过滤部分相乘，以重建整个近似积分，存入 `indirect_specular`。

> **补充：** [英文教程](https://learnopengl.com/PBR/IBL/Specular-IBL)在最后组合时，用带粗糙度修正的间接光菲涅尔项 $F$ 代替 $F_0$。这是在上述推导之外又做的一次经验调整。本仓库第 9 页左侧保留这个做法，右侧和其他页面使用推导得到的 $F_0 A+B$。两侧漫反射的能量分配都使用 `f_ambient`。

于是我们得到了反射方程的间接镜面反射部分。现在，将其与[上一节教程](03_diffuse_irradiance.md)中的反射方程的漫反射部分结合起来，我们可以获得完整的 PBR IBL 结果：

源码摘录：[`apps/06_pbr/04_specular_ibl/main.cpp`](../../apps/06_pbr/04_specular_ibl/main.cpp)。

```glsl
    vec3 f_ambient = fresnel_schlick_roughness(max(dot(n, v), 0.0), f0, r);
    vec3 kd_ambient = (1.0 - f_ambient) * (1.0 - metal);
    vec3 diffuse = texture(irradiance_map, n).rgb * base_color;
    vec3 ambient = ambient_mode != 0 ? kd_ambient * diffuse * occlusion : vec3(0.0);
    vec3 reflected = reflect(-v, n);
    vec3 prefiltered = textureLod(prefilter_map, reflected, r * 4.0).rgb;
    vec2 coefficients = texture(brdf_lut, vec2(max(dot(n, v), 0.0), r)).rg;
    // GLSL: 查找表按 F0*A+B 推导。第 9 页左侧另试用粗糙度修正的 F 代替 F0。
    vec3 scale = use_roughness_fresnel != 0 ? f_ambient : f0;
    vec3 indirect_specular = prefiltered * (scale * coefficients.x + coefficients.y);
    if (specular_enabled != 0) ambient += indirect_specular * occlusion;

    vec3 color = ambient + outgoing;
    color = color / (color + vec3(1.0));
    frag_color = vec4(pow(max(color, vec3(0.0)), vec3(1.0 / 2.2)), 1.0);
```

请注意，`indirect_specular` 没有再乘以 `kS`，因为查找表和它的组合式已经计入了菲涅尔项。`irradiance_map` 存储的仍是上一节预先除以 $\pi$ 的辐照度。
现在，在一系列粗糙度和金属度各异的球上运行此代码，我们终于可以在最终的 PBR 渲染器中看到其真实颜色：

![](../img/06/04/ibl_specular_result.png)

本仓库的 7×7 球阵列从左到右粗糙度从 0.05 增加到 1，从下到上金属度从 0 增加到 1。第 7 页左侧保留四个点光源和漫反射 IBL，右侧加上镜面 IBL。看看上面几行金属球，除了直接光的高光，它们现在也能映出周围的环境了。

![本仓库第 7 页实测，直接光与漫反射 IBL，再加镜面 IBL](../img/06/04/local_add_specular.png)

第 8 页左侧只显示球上的间接镜面反射。对照右侧完整光照，可以分辨出哪些亮斑来自点光源，哪些来自环境。

![本仓库第 8 页实测，仅镜面 IBL 与完整光照](../img/06/04/local_specular_only.png)

第 9 页只改变镜面项与查找表的组合方式。比较两边下方较光滑的非金属球，尤其是轮廓附近。那里 $N\cdot V$ 较小，左侧使用的 $F$ 比 $F_0$ 大，边缘也更亮。

![本仓库第 9 页实测，以 F 代替 F₀ 与直接使用 F₀](../img/06/04/local_fresnel.png)

我们甚至可以再疯狂一点，使用一些带酷炫纹理的 [PBR 材质](http://freepbr.com/)：

![](../img/06/04/ibl_specular_result_textured.png)

本仓库第 11 页从左到右依次摆放锈铁、金、草、塑料和墙面。每次绘制前都要换上对应的反照率、法线、金属度、粗糙度和环境光遮蔽贴图。反照率贴图的 RGB 用 sRGB 格式解码，其余贴图存的是线性数据。五种贴图都生成 mipmap，在缩小时使用三线性过滤。

```cpp
        set_int(program, "textured", 1);
        for (std::size_t i{0U}; i < materials.size(); ++i) {
            bind_material(materials[i]);
            draw_object(program, sphere,
                        model_matrix({(static_cast<float>(i) - 2.0F) * 2.6F, 0.0F, 0.0F},
                                     {1.0F, 1.0F, 1.0F}));
        }
```

![本仓库第 11 页实测，五种贴图材质在阁楼和摄影棚中的外观](../img/06/04/local_materials.png)

或加载 Andrew Maximov 的[这款出色的免费 PBR 3D 模型](http://artisaverb.info/PBT.html)：

![](../img/06/04/ibl_specular_result_model.png)

本仓库第 12 页用 Assimp 载入自制的六部件雕塑。每个部件选取对应的材质贴图，再绘制自己的网格。请留意模型的金属表面和底座。

```cpp
        set_int(program, "textured", 1);
        for (const auto& part : model) {
            bind_material(materials[part.material]);
            draw_object(program, part.geometry,
                        model_matrix({0.0F, 0.0F, 0.0F}, {1.0F, 1.0F, 1.0F}, 0.4F));
        }
```

![本仓库第 12 页实测，同一雕塑在两个环境中的外观](../img/06/04/local_model.png)

我敢肯定我们都同意现在的光照看起来更具说服力。更妙的是，换一张环境贴图，我们也不必重新调节材质参数。下面，您将看到几张不同的预计算 HDR 贴图，它们完全改变了光照效果，但是不需要调整灯光参数！

![](../img/06/04/ibl_specular_result_different_environments.png)

本例与[漫反射辐照度](03_diffuse_irradiance.md#hdr-和-stb_imageh)一样，先检查每张全景图的 Radiance HDR 签名，再解码浮点像素。任一文件无法识别或解码时，程序会报告路径并停止初始化。

本仓库第 10 页使用相同的参数球阵列、相机和四个点光源。左边是阁楼，右边是摄影棚。两边分别换上相应的天空盒、辐照度图和预过滤贴图，共用同一张 BRDF 积分贴图。第 11、12 页也沿用这两个环境。

![本仓库第 10 页实测，相同参数球阵列，左侧阁楼、右侧摄影棚](../img/06/04/local_environments.png)

好吧，这是一场长长的 PBR 冒险。有很多步骤可能会出错，所以如果遇到问题卡住，请仔细研究[球形场景](https://learnopengl.com/code_viewer_gh.php?code=src/6.pbr/2.2.1.ibl_specular/ibl_specular.cpp)或[带纹理的场景代码](https://learnopengl.com/code_viewer_gh.php?code=src/6.pbr/2.2.2.ibl_specular_textured/ibl_specular_textured.cpp)示例——也包括所有着色器，或者检查之后在评论中提问。

**雕塑有六个部件，为什么只加载五套材质？** 看看[雕塑 OBJ](../../assets/models/pbr_sculpture/sculpture.obj) 的 `usemtl` 和[材质文件](../../assets/models/pbr_sculpture/sculpture.mtl) 的 `newmtl`。底座用 `wall`，躯干用 `rusted_iron`，左右臂分别用 `plastic` 和 `grass`，头和天线都用 `gold`。第 11 页材质球的顺序和第 12 页查找材质时用的名字都来自同一张表。

```cpp
constexpr std::array<std::string_view, 5> material_names{"rusted_iron", "gold", "grass", "plastic",
                                                         "wall"};
```

`run` 按表中顺序加载贴图。`upload_model_node` 沿 Assimp 节点树累积变换，从网格的 `mMaterialIndex` 找到场景材质，再按名称查表，把下标存入部件。这样即使调换 MTL 中材质声明的顺序，金色也仍然落在头和天线上。下面是 `draw_scene` 第 12 页绘制每个部件的循环。

```cpp
        for (const auto& part : model) {
            bind_material(materials[part.material]);
            draw_object(program, part.geometry,
                        model_matrix({0.0F, 0.0F, 0.0F}, {1.0F, 1.0F, 1.0F}, 0.4F));
        }
```

[Assimp 的三角化与图元分类](https://github.com/assimp/assimp/blob/v5.4.3/include/assimp/postprocess.h) 分两步处理。三角化后点和线仍可能存在，`aiProcess_SortByPType` 将其与三角形分开。程序跳过辅助点线，只对三角形网格检查法线、UV 和材质名。没有可绘制的三角形、缺少必要属性或找不到对应材质时，程序报告原因和模型路径，停止初始化。

> **进阶（预计算复用）：** **BRDF LUT 与环境无关，预过滤 cubemap 与环境有关。** 修改 HDR 环境应重建对应环境卷积，修改 BRDF 或粗糙度约定则还可能需要重建 LUT。生产缓存的键应包含源文件与算法版本、尺寸、样本量、材质参数约定；仅复用同名文件不能保证有效。本例在启动时计算两套环境、只算一次 LUT，便于观察完整流程，离线缓存和局部探针仍留给后续。

### 下一步是？

希望在本教程结束时，你会对 PBR 的相关内容有一个清晰的了解，甚至可以构造并运行一个实际的 PBR 渲染器。在这几节教程中，我们已经在应用程序开始阶段，渲染循环之前，预计算了所有 PBR 相关的基于图像的光照数据。出于教学目的，这很好，但对于实际应用来说却不太方便。首先，只要环境贴图、算法和参数不变，预计算实际上只需要执行一次。其次，当使用多个环境贴图时，如果每次程序启动时都全部重新计算，等待的时间就更长了。

因此，通常只需要一次将环境贴图预计算为辐照度贴图和预过滤贴图，然后将其存储在磁盘上（注意，BRDF 积分贴图不依赖于环境贴图，因此只需要计算或加载一次）。这意味着您需要提出一种自定义图像格式来存储 HDR 立方体贴图，包括其 mip 级别。或者将图像存储为某种可用格式——例如支持存储 mip 级别的 .dds——并按其格式加载。

此外，我们也在教程中描述了**整个**过程，包括生成预计算的 IBL 图像，以帮助我们进一步了解 PBR 管线。此外还可以通过 [cmftStudio](https://github.com/dariomanesku/cmftStudio) 或 [IBLBaker](https://github.com/derkreature/IBLBaker) 等一些出色的工具为您生成这些预计算贴图，也很好用。

有一点内容我们跳过了，即如何将预计算的立方体贴图作为**反射探针**：立方体贴图插值和视差校正。这是一个在场景中放置多个反射探针的过程，这些探针在特定位置拍摄场景的立方体贴图快照，然后我们可以将其卷积，作为相应部分场景的 IBL 数据。根据着色点的位置对附近的探针插值，并根据局部场景的近似几何校正反射方向，我们就可以实现局部的、细节丰富的 IBL。这样一来，例如从明亮的室外移动到较暗的室内时，IBL 就能随之更新。这里依然假设环境在无限远处，没有实现局部探针和视差校正。现在，我建议阅读下面 Chetan Jags 的文章来作为入门。

## 进阶阅读

 * [Real Shading in Unreal Engine 4](http://blog.selfshadow.com/publications/s2013-shading-course/karis/s2013_pbs_epic_notes_v2.pdf)：讲解了 Epic Games 的分割求和近似法。IBL PBR 部分的代码就脱胎于此文。
 * [Physically Based Shading and Image Based Lighting](http://www.trentreed.net/blog/physically-based-shading-and-image-based-lighting/)：Trent Reed 的精彩博客文章，介绍了如何将镜面反射 IBL 实时集成到 PBR 管道中。
 * [Image Based Lighting](https://chetanjags.wordpress.com/2015/08/26/image-based-lighting/)：Chetan Jags 对基于镜面反射的 IBL 及其一些注意事项（包括光照探针插值）进行了广泛的讲解。
 * [Moving Frostbite to PBR](https://seblagarde.files.wordpress.com/2015/07/course_notes_moving_frostbite_to_pbr_v32.pdf)：Sébastien Lagarde 和 Charles de Rousiers 撰写的，对于如何将 PBR 集成到 AAA 游戏引擎进行了详尽而深入的概述。
 * [Physically Based Rendering – Part Three](https://jmonkeyengine.github.io/wiki/jme3/advanced/pbr_part3.html)：JMonkeyEngine 团队对 IBL 和 PBR 进行了较高层次的概述。
 * [Implementation Notes: Runtime Environment Map Filtering for Image Based Lighting](https://placeholderart.wordpress.com/2015/07/28/implementation-notes-runtime-environment-map-filtering-for-image-based-lighting/)：Padraic Hennessy 撰写的大量有关预过滤 HDR 环境贴图并显著优化采样过程的文章。

## 本仓库示例

源码：[`apps/06_pbr/04_specular_ibl/main.cpp`](../../apps/06_pbr/04_specular_ibl/main.cpp)，目标 `06_pbr__04_specular_ibl`。直接启动，空格翻页，第 12 页之后回到第 1 页。翻页时相机会复位，按 R 可在当前页复位。Esc 退出。

两个视口共用相机。移动鼠标转向，滚轮调整视野，WASD 移动。前四页的环境贴图只随视线转动，不随相机平移。第 6 页的查找表固定在屏幕上。

| 页 | 左侧 | 右侧 |
| --- | --- | --- |
| 1 | 预过滤第 0 级 | LOD 1.2 |
| 2 | 第 2 级 | 第 4 级 |
| 3 | 第 4 级关闭无缝过滤 | 开启无缝过滤 |
| 4 | 卷积只读源图第 0 级，查看输出第 2 级 | 与按 PDF 选级的绝对差值 ×64 |
| 5 | 卷积只读源图第 0 级的球阵列 | 按 PDF 选级的球阵列 |
| 6 | BRDF 查找表的 A、B | 单位白色环境下的 0.04 A + B |
| 7 | 直接光和漫反射 IBL | 加上镜面 IBL |
| 8 | 仅镜面 IBL | 完整光照 |
| 9 | F A + B | F₀ A + B |
| 10 | 阁楼中的参数球阵列 | 摄影棚中的同一阵列 |
| 11 | 阁楼中的五种材质 | 摄影棚中的相同材质 |
| 12 | 阁楼中的六部件雕塑 | 摄影棚中的同一雕塑 |

```powershell
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug --target 06_pbr__04_specular_ibl
.\build\mingw-gcc-debug\apps\06_pbr\04_specular_ibl\06_pbr__04_specular_ibl.exe
```

依赖尚未安装时先按[构建指南](../build.md)执行 Conan；资源路径基于编译期资源根。IBL 目标在首帧前会预计算环境贴图，启动时可能需要等待。

## 本章整体回顾

GGX/Hammersley 预过滤、源环境 mip 过滤、BRDF A/B LUT 和运行时组合共同完成镜面 IBL。材质、模型和第二环境都使用相同参数约定；局部反射探针与离线缓存属于保留讨论的后续方向。

图片、资源和逐项验证边界见[覆盖清单](coverage.md)、[图片记录](../img/06/README.md)及[运行资源来源](../../assets/chapter06_resources.md)。

技术核校：[英文原文](https://learnopengl.com/PBR/IBL/Specular-IBL)、[OpenGL 3.3 Core 规范](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)、[GLSL 3.30 规范](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)、[PBRT 微表面理论](https://pbr-book.org/4ed/Reflection_Models/Roughness_Using_Microfacet_Theory)、[PBRT 积分与重要性采样](https://pbr-book.org/4ed/Monte_Carlo_Integration/Improving_Efficiency)。

下一节：[第 07 章实战 · 调试](../07_in_practice/01_debugging.md)
