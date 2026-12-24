# 变换

| 项目 | 内容 |
| --- | --- |
| 原文 | [Transformations](https://learnopengl.com/Getting-started/Transformations) |
| 作者 | JoeyDeVries |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/01%20Getting%20started/07%20Transformations/) |
| 本仓库示例 | [`apps/01_getting_started/05_transformations/`](../../apps/01_getting_started/05_transformations/) |
| 翻译 | Django, Krasjet, [BLumia](https://github.com/blumia/) |
| 校对 | 暂未校对 |

尽管我们已经知道怎样创建一个物体、给它着色、加上纹理，让它表现出更多细节，这些物体却还是静止的。我们可以每帧改动顶点并重新配置缓冲区，让物体动起来，但这样做很繁琐，也会花掉不少处理时间。我们可以用一个或多个**矩阵**（Matrix）来**变换**（Transform）物体。

> **译注：** 这里的 Matrix 还有一个双关，它也是电影《黑客帝国》的英文片名。原文借此开了个关于虚拟世界和武术的玩笑。

矩阵是一种很有用的数学工具，刚遇到它时也许有点难懂。我们要用到一些数学知识，想继续了解的读者可以看文中的阅读资料。

为了弄清楚变换，在讨论矩阵以前，我们先来看向量。这一节只讲以后需要用到的基础。如果一时觉得困难，可以先跟着例子算一遍，以后需要时再回来看。

**一句话核心：** 变换的本质是「矩阵 × 向量」——把位移、旋转、缩放全部编码进一个 4×4 矩阵，在顶点着色器里用这个矩阵左乘顶点坐标，即可让同一份顶点数据产生千变万化的位置与姿态，而无需重新上传任何顶点。

## 向量

**一句话核心：** 向量是一个有**方向**和**大小**（长度）的量，它描述的是「怎么走」而不是「在哪」——同一个向量可以平移到空间中的任何位置，其值不变。

可以先把向量想象成带有方向的一段路程。更具体地说，非零向量有**方向**（Direction）和**大小**（Magnitude，也就是长度）。你可以把向量想象成藏宝图上的指示：「向左走 10 步，向北走 3 步，然后向右走 5 步」；「左」是方向，「10 步」是向量的长度。这个指示一共包含 3 个向量。向量可以是任意维度（Dimension）的，但我们通常只使用 2 至 4 维：2 维向量表示一个平面上的方向（想象 2D 图形），3 维向量表示 3D 世界中的方向。

下面画了三个向量。为了看得直观一些，我们用二维图中的箭头 $(x,y)$ 来表示它们。也可以把它们当成 Z 分量为零的三维向量。由于向量表示的是方向，起始于何处并不会改变它的值，下图中的向量 $\color{red}{\bar{v}}$ 和 $\color{blue}{\bar{w}}$ 虽然起点不同，却是相等的：

![](../img/01/07/vectors.png)

数学家喜欢在字母上面加一横表示向量，比如说 $\bar{v}$。当用在公式中时，它们通常是这样的：

$$
\bar{v} = \begin{pmatrix} \color{red}x \\ \color{green}y \\ \color{blue}z \end{pmatrix}
$$

为了便于想象，我们通常把向量的起点放在原点 (0, 0, 0)，让它指向某个点，此时它称为**位置向量**（Position Vector）。例如位置向量 (3, 5) 的起点是 (0, 0)，指向 (3, 5)。这样，向量既可以表示方向，也可以表示位置。

和普通数字一样，我们也可以用向量进行多种运算（其中一些你可能已经看到过了）。

### 向量与标量运算

**标量**（Scalar）是一个数。把一个向量加/减/乘/除一个标量，就是对向量的每个分量分别做同样的运算。例如加法：

$$
\begin{pmatrix} \color{red}1 \\ \color{green}2 \\ \color{blue}3 \end{pmatrix} + x = \begin{pmatrix} \color{red}1 + x \\ \color{green}2 + x \\ \color{blue}3 + x \end{pmatrix}
$$

这里采用按分量运算的库约定。减法和除法不满足交换律；GLM 也支持“标量减向量”和“标量除以向量”的逐分量形式，但结果通常不同，除法还要求各除数分量非零。不要将这种库运算与线性代数中通常只定义的标量乘法混淆。

> **译注：** 线性代数通常没有定义向量与标量相加。许多数值库可按分量运算，例如 GLM 的向量加标量。熟悉 NumPy 的读者可以把它理解为[广播](https://numpy.org/doc/1.18/user/basics.broadcasting.html)。

### 向量取反

对一个向量取反（Negate）会将其方向逆转：指向东北的向量取反后指向西南。做法是在每个分量前加负号（或者说用 −1 数乘该向量）：

$$
-\bar{v} = -\begin{pmatrix} \color{red}{v_x} \\ \color{blue}{v_y} \\ \color{green}{v_z} \end{pmatrix} = \begin{pmatrix} -\color{red}{v_x} \\ -\color{blue}{v_y} \\ -\color{green}{v_z} \end{pmatrix}
$$

### 向量加减

向量的加法是**分量的**（Component-wise）相加：把两个向量的对应分量逐一相加。

$$
\bar{v} = \begin{pmatrix} \color{red}1 \\ \color{green}2 \\ \color{blue}3 \end{pmatrix}, \bar{k} = \begin{pmatrix} \color{red}4 \\ \color{green}5 \\ \color{blue}6 \end{pmatrix} \rightarrow \bar{v} + \bar{k} = \begin{pmatrix} \color{red}1 + \color{red}4 \\ \color{green}2 + \color{green}5 \\ \color{blue}3 + \color{blue}6 \end{pmatrix} = \begin{pmatrix} \color{red}5 \\ \color{green}7 \\ \color{blue}9 \end{pmatrix}
$$

向量 v = (4, 2) 和 k = (1, 2) 的加法可以直观地表示为：

![](../img/01/07/vectors_addition.png)

减法等于加上第二个向量的相反向量。两个向量相减得到的是它们指向位置的**差**，这在获取两点之间的方向时非常有用：

$$
\bar{v} = \begin{pmatrix} \color{red}1 \\ \color{green}2 \\ \color{blue}3 \end{pmatrix}, \bar{k} = \begin{pmatrix} \color{red}4 \\ \color{green}5 \\ \color{blue}6 \end{pmatrix} \rightarrow \bar{v} + -\bar{k} = \begin{pmatrix} \color{red}1 + (-\color{red}{4}) \\ \color{green}2 + (-\color{green}{5}) \\ \color{blue}3 + (-\color{blue}{6}) \end{pmatrix} = \begin{pmatrix} -\color{red}{3} \\ -\color{green}{3} \\ -\color{blue}{3} \end{pmatrix}
$$

![](../img/01/07/vectors_subtraction.png)

如果对勾股定理和三角函数不熟悉，可以先看[三角学基础](https://www.khanacademy.org/math/trigonometry/basic-trigonometry/basic_trig_ratios/v/basic-trigonometry)。

### 长度

我们使用**勾股定理**（Pythagoras Theorem）计算向量的长度。把向量的 x 与 y 分量画出来，向量会和 x、y 分量构成一个直角三角形：

![](../img/01/07/vectors_triangle.png)

已知两条直角边（x 和 y），斜边 $\color{red}{\bar{v}}$ 的长度可以直接由勾股定理算出：

$$
||\color{red}{\bar{v}}|| = \sqrt{\color{green}x^2 + \color{blue}y^2}
$$

$||\color{red}{\bar{v}}||$ 表示向量 $\color{red}{\bar{v}}$ 的长度。计算三维向量长度时，只要在平方根内再加上 $z^2$。

例如，图中的向量为 $(4,2)$，因此长度为

$$
||\color{red}{\bar{v}}|| = \sqrt{\color{green}4^2 + \color{blue}2^2} = \sqrt{\color{green}16 + \color{blue}4} = \sqrt{20} \approx 4.47
$$

有一种特殊的向量叫**单位向量**（Unit Vector），它的长度恰好是 1。用非零向量的长度去除它的每个分量，就得到单位向量 $\hat{n}$：

$$
\hat{n} = \frac{\bar{v}}{||\bar{v}||}
$$

这个过程叫做向量的**标准化**（Normalizing）。单位向量只在方向有意义、长度无关紧要的场合非常有用（改变长度不会改变方向），后面相机章节的「方向向量必须归一化」就用到了它。

### 向量相乘

两个向量相乘是个特例：普通乘法对向量没有定义，但存在两种特定的乘法——**点乘**（Dot Product）$\bar{v} \cdot \bar{k}$ 和**叉乘**（Cross Product）$\bar{v} \times \bar{k}$。

#### 点乘

两个向量的点乘等于它们长度的乘积再乘以夹角余弦：

$$
\bar{v} \cdot \bar{k} = ||\bar{v}|| \cdot ||\bar{k}|| \cdot \cos \theta
$$

如果 $\bar{v}$ 和 $\bar{k}$ 都是单位向量，公式简化为：

$$
\bar{v} \cdot \bar{k} = 1 \cdot 1 \cdot \cos \theta = \cos \theta
$$

于是点乘**只**由两个单位向量的夹角决定。夹角为 $90^\circ$ 时余弦是 0，两个向量**正交**（Orthogonal，互为直角）。平行时还要看朝向，同向的点乘结果是 1，反向的是 $-1$。想复习正弦和余弦，可以回看前面提到的[可汗学院三角学课程](https://www.khanacademy.org/math/trigonometry/basic-trigonometry/basic_trig_ratios/v/basic-trigonometry)。

对两个长度不一定为 1 的向量，先要消去长度的影响。

> **译注：** 从点乘定义式出发，只要两个向量都非零，就可以把等式两边同除以两者长度的乘积，得到下面的式子。数值计算时，取反余弦前可把舍入后的结果钳制到 $[-1,1]$。

$$
\cos \theta = \frac{\bar{v} \cdot \bar{k}}{||\bar{v}|| \cdot ||\bar{k}||}
$$

点乘的具体计算是把对应分量逐个相乘再求和：

$$
\begin{pmatrix} \color{red}{0.6} \\ -\color{green}{0.8} \\ \color{blue}0 \end{pmatrix} \cdot \begin{pmatrix} \color{red}0 \\ \color{green}1 \\ \color{blue}0 \end{pmatrix} = (\color{red}{0.6} \times \color{red}0) + (-\color{green}{0.8} \times \color{green}1) + (\color{blue}0 \times \color{blue}0) = -0.8
$$

这两个向量的长度都是 1，所以点乘的结果就是夹角的余弦。负号告诉我们这是钝角，再取反余弦得到 $\theta=\arccos(-0.8)\approx143.1^\circ$。点乘在计算光照时非常有用（下一章会频繁使用）。

#### 叉乘

本教程使用三维叉乘：结果同时垂直于两个输入向量。输入不平行且非零时，结果是一个可用于构造正交轴的非零向量；平行或任一输入为零时，结果为零，不能再将它标准化为方向：

![](../img/01/07/vectors_crossproduct.png)

叉乘公式如下（两个三维向量 A 和 B）：

$$
\begin{pmatrix} \color{red}{A_{x}} \\ \color{green}{A_{y}} \\ \color{blue}{A_{z}} \end{pmatrix} \times \begin{pmatrix} \color{red}{B_{x}} \\ \color{green}{B_{y}} \\ \color{blue}{B_{z}} \end{pmatrix} = \begin{pmatrix} \color{green}{A_{y}} \cdot \color{blue}{B_{z}} - \color{blue}{A_{z}} \cdot \color{green}{B_{y}} \\ \color{blue}{A_{z}} \cdot \color{red}{B_{x}} - \color{red}{A_{x}} \cdot \color{blue}{B_{z}} \\ \color{red}{A_{x}} \cdot \color{green}{B_{y}} - \color{green}{A_{y}} \cdot \color{red}{B_{x}} \end{pmatrix}
$$

> **局部→整体：** 你可能觉得这个公式毫无头绪，但没关系——本节的向量运算不会手算。它们的价值在于为后面的「整体」提供词汇：点乘用于判断夹角（光照、视线），叉乘用于从已知向量构造正交轴（摄像机的右轴、上轴）。本节应用侧的矩阵计算由 GLM 在 CPU 侧完成，后续光照着色器中的点乘与叉乘则在 GPU 执行，你只需要理解「叉乘能造出一个垂直向量」这个结论。

## 矩阵

**一句话核心：** 矩阵是一个矩形的数字阵列，它有自己的一套运算规则；把变换编码进矩阵后，一次矩阵乘法就能完成原本需要多次手工计算的坐标变换。

现在我们已经讨论了向量的基本运算，是时候看看矩阵了！简单来说，矩阵就是由数字、符号或表达式排成的矩形阵列，其中每一项叫做矩阵的**元素**（Element）。下面是一个 2×3 矩阵的例子：

$$
\begin{bmatrix} 1 & 2 & 3 \\ 4 & 5 & 6 \end{bmatrix}
$$

这里的行、列都从 1 开始编号。矩阵通过 (i, j) 索引，i 是行，j 是列，所以上面的矩阵叫 2×3 矩阵（3 列 2 行），也叫做矩阵的**维度**（Dimension）。这与索引 2D 图形时的 (x, y) 相反：元素 4 的索引是 (2, 1)（第二行，第一列）。如果同样从 1 开始编号，写成先列后行的图像坐标就是 (1, 2)。

### 矩阵的加减

矩阵与标量的加减定义如下（标量作用于每一个元素）：

$$
\begin{bmatrix} 1 & 2 \\ 3 & 4 \end{bmatrix} + \color{green}3 = \begin{bmatrix} 1 + \color{green}3 & 2 + \color{green}3 \\ 3 + \color{green}3 & 4 + \color{green}3 \end{bmatrix} = \begin{bmatrix} 4 & 5 \\ 6 & 7 \end{bmatrix}
$$

$$
\begin{bmatrix} 1 & 2 \\ 3 & 4 \end{bmatrix} - \color{green}3 = \begin{bmatrix} 1 - \color{green}3 & 2 - \color{green}3 \\ 3 - \color{green}3 & 4 - \color{green}3 \end{bmatrix} = \begin{bmatrix} -2 & -1 \\ 0 & 1 \end{bmatrix}
$$

> **译注：** 这里的矩阵与标量加减采用数值库的逐元素约定，GLM 支持这种写法。可以沿用前面向量一节的广播思路，想象把同一个数填到与原矩阵等大的每个位置，再逐项加减。

矩阵与矩阵的加减是**对应元素**的加减，因此只有行数和列数都相同的矩阵才能直接相加减。3×2 和 2×3 矩阵各有六个元素，但前者的第 3 行在后者中没有对应项。同理，3×3 矩阵和 4×4 矩阵也不能直接相加。例如两个 2×2 矩阵相加：

$$
\begin{bmatrix} \color{red}1 & \color{red}2 \\ \color{green}3 & \color{green}4 \end{bmatrix} + \begin{bmatrix} \color{red}5 & \color{red}6 \\ \color{green}7 & \color{green}8 \end{bmatrix} = \begin{bmatrix} \color{red}1 + \color{red}5 & \color{red}2 + \color{red}6 \\ \color{green}3 + \color{green}7 & \color{green}4 + \color{green}8 \end{bmatrix} = \begin{bmatrix} \color{red}6 & \color{red}8 \\ \color{green}{10} & \color{green}{12} \end{bmatrix}
$$

矩阵相减也逐元素计算。

$$
\begin{bmatrix} \color{red}4 & \color{red}2 \\ \color{green}1 & \color{green}6 \end{bmatrix} - \begin{bmatrix} \color{red}2 & \color{red}4 \\ \color{green}0 & \color{green}1 \end{bmatrix} = \begin{bmatrix} \color{red}4 - \color{red}2 & \color{red}2  - \color{red}4 \\ \color{green}1 - \color{green}0 & \color{green}6 - \color{green}1 \end{bmatrix} = \begin{bmatrix} \color{red}2 & -\color{red}2 \\ \color{green}1 & \color{green}5 \end{bmatrix}
$$

### 矩阵的数乘

矩阵与标量相乘同样是每个元素分别乘以该标量。可以把标量（Scalar）的作用理解为按相同的倍数**缩放**（Scale）矩阵的所有元素。

$$
\color{green}2 \cdot \begin{bmatrix} 1 & 2 \\ 3 & 4 \end{bmatrix} = \begin{bmatrix} \color{green}2 \cdot 1 & \color{green}2 \cdot 2 \\ \color{green}2 \cdot 3 & \color{green}2 \cdot 4 \end{bmatrix} = \begin{bmatrix} 2 & 4 \\ 6 & 8 \end{bmatrix}
$$

> **译注：** 可以把 Scalar 和 Scale 放在一起记。上例中每个元素都变成了原来的两倍。接下来把左边的 2 换成一个矩阵，就得换一种运算法则了。

### 矩阵相乘

到目前为止都还好，我们的例子都不复杂。不过矩阵与矩阵的乘法就不一样了。

矩阵乘法并不复杂，但的确很难让人适应，并且有两条限制：

1. 只有当**左侧矩阵的列数等于右侧矩阵的行数**时，两个矩阵才能相乘。
2. 矩阵乘法一般不满足交换律，即使 $AB$ 与 $BA$ 都有定义，结果也可能不同。

两个 2×2 矩阵相乘的例子：

$$
\begin{bmatrix} \color{red}1 & \color{red}2 \\ \color{green}3 & \color{green}4 \end{bmatrix} \cdot \begin{bmatrix} \color{blue}5 & \color{purple}6 \\ \color{blue}7 & \color{purple}8 \end{bmatrix} = \begin{bmatrix} \color{red}1 \cdot \color{blue}5 + \color{red}2 \cdot \color{blue}7 & \color{red}1 \cdot \color{purple}6 + \color{red}2 \cdot \color{purple}8 \\ \color{green}3 \cdot \color{blue}5 + \color{green}4 \cdot \color{blue}7 & \color{green}3 \cdot \color{purple}6 + \color{green}4 \cdot \color{purple}8 \end{bmatrix} = \begin{bmatrix} 19 & 22 \\ 43 & 50 \end{bmatrix}
$$

现在你可能会想，刚刚到底发生了什么？矩阵的乘法是一系列乘法和加法组合的结果，它使用到了左侧矩阵的**行**和右侧矩阵的**列**。我们可以看下面的图片。

![](../img/01/07/matrix_multiplication.png)

计算一项的结果值时，先计算左侧矩阵对应行和右侧矩阵对应列的第一个元素之积，然后是第二个、第三个、第四个等等，最后把所有的乘积相加，这就是结果了。现在我们就能解释为什么左侧矩阵的列数必须和右侧矩阵的行数相等了。如果不相等，这一步的运算就无法完成了！

结果矩阵第 $i$ 行第 $j$ 列的元素来自左矩阵的第 $i$ 行和右矩阵的第 $j$ 列。结果矩阵的维度是 $n \times m$，$n$ 等于左侧矩阵的行数，$m$ 等于右侧矩阵的列数。

如果在脑子里想象出这一乘法有些困难，别担心。不断地动手计算，如果遇到困难再回头看这页的内容。随着时间流逝，矩阵乘法对你来说会变成很自然的事。

我们用一个更大的例子来结束对矩阵相乘的讨论。结果的第一行第一列取左矩阵第一行和右矩阵第一列，计算 $4\cdot4+2\cdot2+0\cdot9=20$。试着用纸笔算出其余八项，再与下式对照。刚开始可以把正在使用的一行和一列标出来。

$$
\begin{bmatrix}4&2&0\\0&8&1\\0&1&0\end{bmatrix}\cdot\begin{bmatrix}4&2&1\\2&0&4\\9&4&2\end{bmatrix}=\begin{bmatrix}20&8&12\\25&4&34\\2&0&4\end{bmatrix}
$$

> **常见误解：** 矩阵乘法顺序无关紧要，先乘后乘都一样。
> **纠正：** 顺序至关重要。矩阵乘法不满足交换律，$M_{rotate} \cdot M_{translate}$ 与 $M_{translate} \cdot M_{rotate}$ 是两个完全不同的变换结果。后面「矩阵的组合」一节会详细说明，这也是图形学新手最常见的错误来源之一。

矩阵越大，需要手算的乘加就越多，这也是我们通常让计算机来做的原因。如果希望再练习矩阵运算，可以参看[矩阵课程](https://www.khanacademy.org/math/algebra2/algebra-matrices)。

## 矩阵与向量相乘

向量其实就是一个 **N×1** 矩阵（N 个分量、1 列）。一个 **M×N** 矩阵与 **N×1** 向量相乘是合法的（矩阵列数等于向量行数），结果是一个 **M×1** 向量。这正是变换的核心：把有趣的 2D/3D 变换放进一个矩阵，用它乘以向量即可**变换**这个向量。

但是为什么我们会关心矩阵能否乘以一个向量？很多有趣的 2D/3D 变换都可以放在一个矩阵中，用这个矩阵乘以我们的向量就能**变换**（Transform）这个向量。如果你仍然有些困惑，我们来看一些例子，你很快就能明白了。

为了把三维空间中的旋转、缩放和位移都写成矩阵乘法，我们会给三维位置补上第四个分量 $w$（见下文「位移」），相应地使用 **4×4** 的变换矩阵。

也可以对照[矩阵变换课程](https://www.khanacademy.org/math/linear-algebra/matrix_transformations)，理解矩阵怎样变换向量。

### 单位矩阵

**一句话核心：** 单位矩阵是对角线为 1、其余为 0 的 N×N 矩阵，它乘任何向量都得到原向量——它是所有变换矩阵的「起点」。

$$
\begin{bmatrix} \color{red}1 & \color{red}0 & \color{red}0 & \color{red}0 \\ \color{green}0 & \color{green}1 & \color{green}0 & \color{green}0 \\ \color{blue}0 & \color{blue}0 & \color{blue}1 & \color{blue}0 \\ \color{purple}0 & \color{purple}0 & \color{purple}0 & \color{purple}1 \end{bmatrix} \cdot \begin{bmatrix} 1 \\ 2 \\ 3 \\ 4 \end{bmatrix} = \begin{bmatrix} 1 \\ 2 \\ 3 \\ 4 \end{bmatrix}
$$

不妨算一遍。第一行与列向量相乘得到 $1\cdot1+0\cdot2+0\cdot3+0\cdot4=1$。第二行的 1 移到了第二列，留下的就是第二个分量 2。第三、四行同理，整个向量原样保留。

> **重要：** 一个「不变换」的矩阵有什么用？单位矩阵通常是生成其他变换矩阵的起点——GLM 的 `glm::translate`、`glm::rotate`、`glm::scale` 都会把一个初始矩阵与对应的变换矩阵相乘，代码里我们显式用 `glm::mat4{1.0F}` 构造单位矩阵作为这个起点。 在线性代数中，单位矩阵也常用于证明矩阵恒等式和求解线性方程组。

### 缩放

**一句话核心：** 缩放矩阵的对角线元素就是各轴的缩放因子，不均匀缩放还可能改变向量的方向。

对一个向量缩放（Scaling）就是让各分量分别乘上相应的缩放因子。在二维中可以分别指定沿 $x$、$y$ 轴的倍数，在三维中再加上 $z$ 轴的倍数。

先试试图中的红色向量 $(3,2)$。让它在水平方向缩短一半，在竖直方向伸长到两倍，得到蓝色向量 $(3\times0.5,2\times2)=(1.5,4)$。比较两个箭头，方向也变了。

![](../img/01/07/vectors_scale.png)

各轴因子不同称为**不均匀缩放**（Non-uniform Scaling），各轴因子相同则称为**均匀缩放**（Uniform Scaling）。只有各轴同乘一个正数时，任意非零向量的方向都能保持。

怎样把这一步写成矩阵乘法？回想单位矩阵，每个对角线元素都与向量的对应分量相乘。把前三个 1 都换成 3，就把三个空间分量都放大到原来的 3 倍。分别换成 $(\color{red}{S_1}, \color{green}{S_2}, \color{blue}{S_3})$，就得到了缩放矩阵：

$$
\begin{bmatrix} \color{red}{S_1} & \color{red}0 & \color{red}0 & \color{red}0 \\ \color{green}0 & \color{green}{S_2} & \color{green}0 & \color{green}0 \\ \color{blue}0 & \color{blue}0 & \color{blue}{S_3} & \color{blue}0 \\ \color{purple}0 & \color{purple}0 & \color{purple}0 & \color{purple}1 \end{bmatrix} \cdot \begin{pmatrix} x \\ y \\ z \\ 1 \end{pmatrix} = \begin{pmatrix} \color{red}{S_1} \cdot x \\ \color{green}{S_2} \cdot y \\ \color{blue}{S_3} \cdot z \\ 1 \end{pmatrix}
$$

对于平面图形，通常把 $z$ 轴缩放因子设为 1，保留原来的 $z$ 分量。矩阵最后一个对角元素也是 1，使位置的 $w$ 分量保持为 1。它的作用会在下面的位移中看到。

### 位移

**一句话核心：** 位移（Translation）矩阵把位移量放在第四列的前三行；它之所以能「移动」向量，靠的是齐次坐标 w——这也是我们坚持使用 4×4 矩阵的原因。

位移是在原始向量的基础上加上另一个向量，从而获得一个新位置。位移矩阵定义为：

$$
\begin{bmatrix} \color{red}1 & \color{red}0 & \color{red}0 & \color{red}{T_x} \\ \color{green}0 & \color{green}1 & \color{green}0 & \color{green}{T_y} \\ \color{blue}0 & \color{blue}0 & \color{blue}1 & \color{blue}{T_z} \\ \color{purple}0 & \color{purple}0 & \color{purple}0 & \color{purple}1 \end{bmatrix} \cdot \begin{pmatrix} x \\ y \\ z \\ 1 \end{pmatrix} = \begin{pmatrix} x + \color{red}{T_x} \\ y + \color{green}{T_y} \\ z + \color{blue}{T_z} \\ 1 \end{pmatrix}
$$

位移量放在矩阵的最后一列。每个分量先乘以输入的 $w$，再加到原来的位置上。取 $w=1$ 就能加上完整的位移量。仅用一个 $3\times3$ 矩阵乘以三维向量时，原点乘出来仍是原点，无法表示一般的平移。

> **重要：齐次坐标（Homogeneous Coordinates）**
>
> 空间中的点可以用四个**齐次坐标** $(x,y,z,w)$ 表示。$w\ne0$ 时，用前三个分量分别除以 $w$ 可取回三维位置。我们通常先补上 $w=1$，这样 $4\times4$ 矩阵就能把平移、旋转和缩放组合起来。下一节还会用到投影后发生变化的 $w$。
>
> 如果齐次坐标为 0，该向量是**方向向量**（Direction Vector）——w = 0 的向量不能被位移（这也正是「方向不能平移」的数学表达）。

> **进阶（齐次坐标与 w 的透视作用）：** **同一个 $w$ 分量先让我们把平移写进矩阵，经过投影后还会影响物体看起来有多大。** 变换位置时补 $w=1$，变换方向时用 $w=0$。下一节的右手透视投影把 $w_c$ 设为观察空间 Z 坐标的相反数。裁剪后的透视除法使用这个 $w_c$。大小相同、正对相机的物体，沿观察方向越远，除法后的画面宽高就越小。

有了位移矩阵，我们就可以在 3 个方向 (x, y, z) 上移动物体了，它是变换工具箱中非常有用的一员。

### 旋转

**一句话核心：** 旋转矩阵用角度和旋转轴描述转动；本节 GLM 旋转接口及 GLSL 三角函数使用**弧度制**，所以代码里常见 `glm::radians(...)` 转换。

2D/3D 中的旋转用**角**（Angle）表示，可以是角度制或弧度制：周角是 360° 或 $2\pi$ 弧度。转半圈是 180°，向右转 1/5 圈是 72°。下图中的 2D 向量 $\color{red}{\bar{v}}$ 由 $\color{green}{\bar{k}}$ 向右旋转 72° 得到：

![](../img/01/07/vectors_angle.png)

在 2D 平面中旋转相当于绕 z 轴旋转（把 2D 向量放进 3D 空间，旋转轴就是 z 轴）。在 3D 空间中旋转则需要定义一个角**和**一个**旋转轴**（Rotation Axis）——物体会沿给定的旋转轴旋转特定角度。

> **重要：** 大多数旋转函数需要弧度制，转换公式：
> - 弧度转角度：`角度 = 弧度 * (180.0f / PI)`
> - 角度转弧度：`弧度 = 角度 * (PI / 180.0f)`
>
> [圆周率](https://en.wikipedia.org/wiki/Pi)约等于 3.14159265359。GLM 的 `glm::radians(degrees)` 正是完成角度转弧度的工具。

旋转矩阵在 3D 空间中沿每个单位轴有不同的定义，旋转角度用 $\theta$ 表示。沿 x 轴旋转：

$$
\begin{bmatrix} \color{red}1 & \color{red}0 & \color{red}0 & \color{red}0 \\ \color{green}0 & \color{green}{\cos \theta} & - \color{green}{\sin \theta} & \color{green}0 \\ \color{blue}0 & \color{blue}{\sin \theta} & \color{blue}{\cos \theta} & \color{blue}0 \\ \color{purple}0 & \color{purple}0 & \color{purple}0 & \color{purple}1 \end{bmatrix} \cdot \begin{pmatrix} x \\ y \\ z \\ 1 \end{pmatrix} = \begin{pmatrix} x \\ \color{green}{\cos \theta} \cdot y - \color{green}{\sin \theta} \cdot z \\ \color{blue}{\sin \theta} \cdot y + \color{blue}{\cos \theta} \cdot z \\ 1 \end{pmatrix}
$$

沿 y 轴旋转：

$$
\begin{bmatrix} \color{red}{\cos \theta} & \color{red}0 & \color{red}{\sin \theta} & \color{red}0 \\ \color{green}0 & \color{green}1 & \color{green}0 & \color{green}0 \\ - \color{blue}{\sin \theta} & \color{blue}0 & \color{blue}{\cos \theta} & \color{blue}0 \\ \color{purple}0 & \color{purple}0 & \color{purple}0 & \color{purple}1 \end{bmatrix} \cdot \begin{pmatrix} x \\ y \\ z \\ 1 \end{pmatrix} = \begin{pmatrix} \color{red}{\cos \theta} \cdot x + \color{red}{\sin \theta} \cdot z \\ y \\ - \color{blue}{\sin \theta} \cdot x + \color{blue}{\cos \theta} \cdot z \\ 1 \end{pmatrix}
$$

沿 z 轴旋转（本仓库示例的矩形就是绕 z 轴旋转）：

$$
\begin{bmatrix} \color{red}{\cos \theta} & - \color{red}{\sin \theta} & \color{red}0 & \color{red}0 \\ \color{green}{\sin \theta} & \color{green}{\cos \theta} & \color{green}0 & \color{green}0 \\ \color{blue}0 & \color{blue}0 & \color{blue}1 & \color{blue}0 \\ \color{purple}0 & \color{purple}0 & \color{purple}0 & \color{purple}1 \end{bmatrix} \cdot \begin{pmatrix} x \\ y \\ z \\ 1 \end{pmatrix} = \begin{pmatrix} \color{red}{\cos \theta} \cdot x - \color{red}{\sin \theta} \cdot y \\ \color{green}{\sin \theta} \cdot x + \color{green}{\cos \theta} \cdot y \\ z \\ 1 \end{pmatrix}
$$

利用旋转矩阵可以把任意位置向量沿一个单位旋转轴旋转，也可以复合多个矩阵（例如先沿 x 轴旋转再沿 y 轴旋转）。如果用三个顺序旋转的欧拉角参数化姿态，在特定角度可能出现**万向节死锁**（Gimbal Lock）：两个旋转轴对齐，参数化失去一个自由度。旋转矩阵相乘本身没有这个缺陷；另一种表示姿态的方法是沿任意轴（例如先将向量 $(0.662, 0.2, 0.722)$ 标准化）一次性旋转，对应的旋转矩阵如下（$(\color{red}{R_x}, \color{green}{R_y}, \color{blue}{R_z})$ 代表任意旋转轴）：

$$
\begin{bmatrix} \cos \theta + \color{red}{R_x}^2(1 - \cos \theta) & \color{red}{R_x}\color{green}{R_y}(1 - \cos \theta) - \color{blue}{R_z} \sin \theta & \color{red}{R_x}\color{blue}{R_z}(1 - \cos \theta) + \color{green}{R_y} \sin \theta & 0 \\ \color{green}{R_y}\color{red}{R_x} (1 - \cos \theta) + \color{blue}{R_z} \sin \theta & \cos \theta + \color{green}{R_y}^2(1 - \cos \theta) & \color{green}{R_y}\color{blue}{R_z}(1 - \cos \theta) - \color{red}{R_x} \sin \theta & 0 \\ \color{blue}{R_z}\color{red}{R_x}(1 - \cos \theta) - \color{green}{R_y} \sin \theta & \color{blue}{R_z}\color{green}{R_y}(1 - \cos \theta) + \color{red}{R_x} \sin \theta & \cos \theta + \color{blue}{R_z}^2(1 - \cos \theta) & 0 \\ 0 & 0 & 0 & 1 \end{bmatrix}
$$

> **译注修订：** 底本将万向节死锁归因于旋转矩阵，并称换一种矩阵能减少它，这并不准确。问题来自欧拉角参数化的奇异性。轴角或四元数可以避免用三个欧拉角作为内部姿态状态，但再转换为欧拉角时仍可能遇到奇异位置；也不能据此断言四元数在所有任务中都更快。

可以对照[万向节死锁演示](https://www.youtube.com/watch?v=zc8b2Jo7mno)（[旧镜像](http://v.youku.com/v_show/id_XNzkyOTIyMTI=.html)）、[四元数资料](https://krasjet.github.io/quaternion/)、[奇异姿态说明](https://krasjet.github.io/quaternion/bonus_gimbal_lock.pdf)与[可视化演示](https://www.youtube.com/watch?v=d4EgbgTm0Bg)。

### 矩阵的组合

**一句话核心：** 矩阵乘法可以把多个变换合并成一个矩阵；由于乘法从右向左生效，**代码里的书写顺序与实际的变换顺序相反**。

使用矩阵进行变换的真正力量在于：根据矩阵乘法法则，我们可以把多个变换**组合**进一个矩阵。假设要把顶点 (x, y, z) 先缩放 2 倍、再位移 (1, 2, 3) 个单位：

$$
Trans \cdot Scale = \begin{bmatrix} \color{red}1 & \color{red}0 & \color{red}0 & \color{red}1 \\ \color{green}0 & \color{green}1 & \color{green}0 & \color{green}2 \\ \color{blue}0 & \color{blue}0 & \color{blue}1 & \color{blue}3 \\ \color{purple}0 & \color{purple}0 & \color{purple}0 & \color{purple}1 \end{bmatrix} \cdot \begin{bmatrix} \color{red}2 & \color{red}0 & \color{red}0 & \color{red}0 \\ \color{green}0 & \color{green}2 & \color{green}0 & \color{green}0 \\ \color{blue}0 & \color{blue}0 & \color{blue}2 & \color{blue}0 \\ \color{purple}0 & \color{purple}0 & \color{purple}0 & \color{purple}1 \end{bmatrix} = \begin{bmatrix} \color{red}2 & \color{red}0 & \color{red}0 & \color{red}1 \\ \color{green}0 & \color{green}2 & \color{green}0 & \color{green}2 \\ \color{blue}0 & \color{blue}0 & \color{blue}2 & \color{blue}3 \\ \color{purple}0 & \color{purple}0 & \color{purple}0 & \color{purple}1 \end{bmatrix}
$$

注意书写顺序：**先写位移再写缩放**。矩阵乘法不满足交换律，顺序很重要——最右边的矩阵最先与向量相乘，所以应该**从右向左读**。建议的组合顺序是：**先缩放，再旋转，最后位移**，否则变换会互相影响。例如先位移再缩放，位移量也会被同样缩放（向某方向移动 2 米，这 2 米可能被缩成 1 米）。用最终的组合矩阵左乘向量：

$$
\begin{bmatrix} \color{red}2 & \color{red}0 & \color{red}0 & \color{red}1 \\ \color{green}0 & \color{green}2 & \color{green}0 & \color{green}2 \\ \color{blue}0 & \color{blue}0 & \color{blue}2 & \color{blue}3 \\ \color{purple}0 & \color{purple}0 & \color{purple}0 & \color{purple}1 \end{bmatrix} \cdot \begin{bmatrix} x \\ y \\ z \\ 1 \end{bmatrix} = \begin{bmatrix} 2x + 1 \\ 2y + 2 \\ 2z + 3 \\ 1 \end{bmatrix}
$$

向量先被缩放 2 倍，再位移了 (1, 2, 3) 个单位。下面的全景图展示了这个「从右向左」的生效顺序，请与代码书写顺序对照：

```mermaid
flowchart LR
    V["顶点 a_pos<br/>（局部坐标）"] --> S["缩放 Scale<br/>先应用"]
    S --> R["旋转 Rotate<br/>其次应用"]
    R --> T["位移 Translate<br/>最后应用"]
    T --> O["变换后的顶点<br/>gl_Position = transform * vec4(a_pos, 1.0)"]
    style S fill:#e8f5e9
    style R fill:#fff3e0
    style T fill:#e3f2fd
```

> **常见误解：** 代码里先写 `glm::translate` 就是先位移。
> **纠正：** 对本节的列向量约定，`glm::translate(m, v)`、`glm::rotate(m, a, axis)` 和 `glm::scale(m, s)` 返回“传入矩阵 × 新变换矩阵”。从单位矩阵开始依次赋值 translate → rotate → scale，得到 $M=T R S$，顶点先缩放、再旋转、最后位移。函数不会原地改写传入的 `m`；示例的赋值语句保存了返回值。见 [GLM 1.0.1 变换实现](https://github.com/g-truc/glm/blob/1.0.1/glm/ext/matrix_transform.inl)。

> **进阶（变换顺序与父子层次）：** **子物体的世界矩阵是父物体的世界矩阵乘以子物体的局部矩阵。** 对子物体的一个顶点先应用子物体自己的变换，再应用父物体的变换。这样父物体转动时，子物体就会跟着它一起转。场景图用这套组合规则把许多物体组织成层次。

以同时自转和公转的物体为例，模型矩阵可写成 `T(中心) × R(公转) × T(半径偏移) × R(自转) × S(缩放)`。从右往左作用到顶点上，先完成自转，再把物体放到公转轨道上。下一节的十个立方体各有一个模型矩阵，试着把其中几个矩阵左乘同一个父矩阵，就能比较独立旋转和成组移动的效果。

## 实践

现在我们已经解释了变换背后的理论，是时候将这些知识利用起来了。OpenGL 3.3 核心配置不会替应用程序构造这些变换矩阵。我们可以定义自己的数学类和函数，也可以使用已经做好的数学库。幸运的是，有个易于使用、专门为 OpenGL 量身定做的数学库，那就是 GLM。

### GLM

![GLM 标志](../img/01/07/glm.png)

GLM 是 OpenGL Mathematics 的缩写，是一个只有头文件的库。可以从 [GLM 网站](https://glm.g-truc.net/0.9.8/index.html)了解原教程当时所用的版本。本仓库通过 Conan 取得 GLM 1.0.1，CMake 目标提供头文件路径。我们需要的功能主要来自以下三个头文件。以下摘自 `05_transformations/main.cpp`。
```c++
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
```

第一个头文件提供核心向量/矩阵类型，`matrix_transform.hpp` 提供 `translate`/`rotate`/`scale`/`perspective`/`lookAt` 等变换函数，`type_ptr.hpp` 提供 `glm::value_ptr` 用于取得矩阵数据的首地址，供 OpenGL 上传。

> **注意：** 矩阵默认构造的具体行为受初始化语法和构建配置影响。需要单位矩阵时写成 `glm::mat4{1.0F}`，需要零矩阵时写成 `glm::mat4{0.0F}`。[GLM 1.0.1 矩阵构造实现](https://github.com/g-truc/glm/blob/1.0.1/glm/detail/type_mat4x4.inl)

**用位移矩阵变换一个点。** 先看看能不能把点 $(1,0,0)$ 位移 $(1,1,0)$。代码把位置补成 `glm::vec4`，第四个分量取 1，然后从单位矩阵构造位移矩阵。以下摘自 `05_transformations/main.cpp` 处理 `T` 键的分支。
```c++
        const bool translation_down{glfwGetKey(window, GLFW_KEY_T) == GLFW_PRESS};
        if (!std::exchange(translation_was_down, translation_down) && translation_down) {
            const glm::vec4 position{1.0F, 0.0F, 0.0F, 1.0F};
            const glm::mat4 translation{
                glm::translate(glm::mat4{1.0F}, glm::vec3{1.0F, 1.0F, 0.0F})};
            const glm::vec4 moved{translation * position};
            std::cout << '(' << moved.x << ", " << moved.y << ", " << moved.z << ")\n";
        }
```

`glm::translate` 将传入矩阵右乘位移矩阵。这里传入单位矩阵，所以矩阵只包含位移。左乘位置得到 $(1+1,0+1,0+0)$，在窗口按 `T` 会在控制台输出 `(2, 1, 0)`。

**旋转并缩放有纹理的矩形。** 我们来做点更有意思的事，让上一节贴了纹理的矩形转起来。先把它缩小到原来的一半，再绕 Z 轴旋转 90°。它在 XY 平面中，所以选择 Z 轴。`glm::radians` 把角度转换成弧度。以下摘自同一文件的渲染循环，启动后按一次空格进入固定旋转缩放，再按一次进入下文的右下角自转案例。
```c++
        glm::mat4 transform{1.0F};
        constexpr glm::vec3 z_axis{0.0F, 0.0F, 1.0F};
        if (mode == 1U) {
            // GLM: R * S 对列向量先缩放，再绕 Z 轴旋转。
            transform = glm::rotate(transform, glm::radians(90.0F), z_axis);
            transform = glm::scale(transform, glm::vec3{0.5F, 0.5F, 0.5F});
        } else if (mode == 2U) {
            // GLFW: 时间以秒计；每秒旋转 1 弧度。
            const float angle{static_cast<float>(glfwGetTime())};
            transform = glm::translate(transform, glm::vec3{0.5F, -0.5F, 0.0F});
            transform = glm::rotate(transform, angle, z_axis);
        } else {
            transform = glm::translate(transform, glm::vec3{0.35F, -0.20F, 0.0F});
            transform = glm::rotate(transform, static_cast<float>(glfwGetTime()), z_axis);
            transform = glm::scale(transform, glm::vec3{0.75F, 0.75F, 1.0F});
        }
```

`glm::rotate`、`glm::scale` 都将传入矩阵右乘新矩阵，所以固定案例构造的是 $R S$。对列向量左乘这个组合矩阵时，先应用缩放，再应用旋转。[GLM 1.0.1 变换实现](https://github.com/g-truc/glm/blob/1.0.1/glm/ext/matrix_transform.inl)

下一个大问题是，如何把矩阵传递给着色器？我们在前面简单提到过 GLSL 里也有一个 `mat4` 类型。所以我们将修改顶点着色器，让它接收一个 `mat4` 类型的 uniform 变量，然后再用这个矩阵乘以位置向量，将结果写入 `gl_Position`。以下 GLSL 摘自同一目标的 `vertex_shader_source`。
```glsl
#version 330 core
layout (location = 0) in vec3 a_pos;
layout (location = 1) in vec2 a_tex_coord;

out vec2 tex_coord;

uniform mat4 transform;

void main()
{
    gl_Position = transform * vec4(a_pos, 1.0);
    tex_coord = a_tex_coord;
}
```

> **注意：** GLSL 还提供 `mat2` 和 `mat3`。标量乘矩阵、矩阵乘向量和矩阵相乘都可以使用，参与运算的维度须符合规则。[GLSL 3.30 §5.9](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)

应用取得已链接程序的 `transform` uniform 位置，并在绘制前激活程序、上传矩阵。以下是 `05_transformations/main.cpp` 中各模式共用的上传代码。
```c++
        glUseProgram(shader_program);
        // OpenGL: glUniformMatrix4fv 把 4x4 矩阵写入当前 program 的 transform uniform。
        glUniformMatrix4fv(transform_uniform, 1, GL_FALSE, glm::value_ptr(transform));
```

`glUniformMatrix4fv` 的四个参数依次是 uniform 位置、矩阵数量、是否把输入按行主序解释，以及指向连续元素的指针。GLM 的矩阵是列主序，`glm::value_ptr` 直接取得数据首地址，因此这里用 `GL_FALSE`，上传一个矩阵。[OpenGL 3.3 Core §2.11.4](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)

> **常见误解：** 矩形要转动，就得把旋转后的顶点重新上传。这里的顶点缓冲一直复用。应用每帧更新矩阵，顶点着色器在绘制时计算新位置。

> **职责边界：** 应用在 CPU 上用 GLM 计算矩阵，GLFW 提供窗口上下文和动画计时。OpenGL 规范定义 `glUniformMatrix4fv` 如何更新当前程序的 uniform，驱动负责实现这些接口。设置 uniform 时只是更新矩阵数据。等应用提交绘制调用，GPU 执行顶点着色器，才会用这份矩阵乘以每个输入顶点的位置。

切到固定旋转缩放时，矩形宽、高均减半，并逆时针旋转 90°。下图来自原教程，本例采用彩色测试纹理，观察时可以对照矩形的缩放和朝向。

![原教程的固定旋转和缩放结果](../img/01/07/transformations.png)

**让矩形随时间旋转并位移。** 矩形已经能缩小并转到指定角度。接下来试试让它一直旋转，顺便把它移到窗口的右下角。上面的右下角自转分支调用 `glfwGetTime`，用秒数作为角度，每秒转过 1 弧度。每帧从单位矩阵重建 $T R$，矩形顶点先绕原点旋转，再被移到 $(0.5,-0.5,0)$，中心保持在同一位置。矩形转到斜角时，边角可能超出裁剪范围。[播放原教程的旋转与位移演示](../img/01/07/transformations.mp4) · [原教程参考源码](https://learnopengl.com/code_viewer_gh.php?code=src/1.getting_started/5.1.transformations/transformations.cpp)

在固定案例里矩阵可以在初始化时生成。角度随时间变化时，需要更新矩阵数值。把多个变换合并进一个矩阵后，各个顶点使用同一份变换参数，VBO 中的原始顶点保持不动。交换平移和旋转的乘法顺序，会把平移量也转过去，于是矩形会绕原点转动。下一节用矩阵把顶点变换到不同的坐标空间。

### 拓展阅读

- Grant Sanderson 的[线性代数的本质](https://www.youtube.com/playlist?list=PLZHQObOWTQDPD3MizzM2xVFitgF8hE_ab)，也可看[中文字幕版本](http://space.bilibili.com/88461692#!/channel/detail?cid=9450)。

### 练习

1. 使用最后一个应用在箱子上的变换，尝试交换旋转矩阵和平移矩阵的乘法顺序。看看发生了什么，试着想想为什么会发生这样的事情。[参考解答](https://learnopengl.com/code_viewer.php?code=getting-started/transformations-exercise1)
2. 尝试再次调用 `glDrawElements` 画出第二个箱子，**只**使用变换将其摆放在不同的位置。让这个箱子被摆放在窗口的左上角，并且会不断地缩放，而不是旋转。`sin` 函数在这里会很有用，不过要注意，负的缩放因子会反转相应坐标轴的方向。[参考解答](https://learnopengl.com/code_viewer_gh.php?code=src/1.getting_started/5.2.transformations_exercise2/transformations_exercise2.cpp)

> **补充（变换顺序）**　这里的“箱子”是贴了纹理的矩形。右下角自转的代码用 $TR$，已经是先旋转再位移。练习要试的是 $RT$，可以观察矩形的中心是否还停留在右下角。

## 本仓库示例

示例为 `apps/01_getting_started/05_transformations/main.cpp`。按构建指南完成 Conan 依赖安装和配置后，从仓库根目录构建并运行。[构建指南](../build.md)

```powershell
cmake --build --preset mingw-gcc-debug
```

```powershell
.\build\mingw-gcc-debug\apps\01_getting_started\05_transformations\01_getting_started__05_transformations.exe
```

启动时显示缩放、旋转、位移的组合。按空格依次切换固定旋转缩放、右下角自转、默认画面。标题显示当前案例。在任意画面按 `T` 可在控制台查看齐次点的平移结果。按 Esc 退出。

## 本章整体回顾

本节完成了从「静态几何」到「动态变换」的关键一跃：

- **局部（数学工具）**：向量（方向/大小、加减、点乘/叉乘）与矩阵（缩放/位移/旋转、列主序、组合顺序）是图形学的通用语言。
- **局部（库）**：GLM 以头文件形式提供全部数学实现，`glm::mat4{1.0F}` 是每个变换矩阵的起点。
- **整体（数据流）**：CPU 每帧用 GLM 生成变换矩阵 → `glUniformMatrix4fv` 上传 → 顶点着色器用 `transform * vec4(a_pos, 1.0)` 变换每个顶点 → 光栅化显示。顶点数据本身从未改动。

这正是本章学习路径的关键一环：上一节我们学会了用纹理给物体「穿衣服」，本节让物体「动起来」；而下一节将回答一个更根本的问题——**变换发生在哪个坐标系里**。一个顶点从建模到屏幕要经过局部、世界、观察、裁剪、屏幕五个空间，这正是下一节「坐标系统」的内容。

下一节：[坐标系统](08_coordinate_systems.md)
