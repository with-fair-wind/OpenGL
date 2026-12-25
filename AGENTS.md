# Repository Guidelines

## 项目概述

OpenGL Lab 是面向 Windows 的 [LearnOpenGL](https://learnopengl.com/) 学习仓库，采用 C++23、CMake ≥ 3.28、Conan 2 和 OpenGL 3.3 Core。示例独立构建，直接启动，在窗口内切换案例。

第 01–07 章现有 60 篇教程、53 个主示例。入门章另有 1 个文件着色器教学目标和 3 个练习目标，共 57 个可执行目标。第 02–06 章共 162 页左右对照，加上第 07 章《调试》和《文本渲染》各 1 页、《渲染精灵》2 页、《碰撞检测》7 页、《碰撞处理》1 页，合计 174 页。入门章分组案例、单幅画面和角落预览不计入页数。各章数量和清单入口见 [README 的进度表](README.md#当前进度与教程入口)。

第 1–46 批已提交。[第 47 批全仓回归](README.md#第-47-批全仓回归与交付审查)基于 `bb745d3`，在两个新构建目录分别验证 57 个正式窗口，逐章复查见第 40–46 批。

第 39 批在独立目录完成 MinGW GCC Debug 和 Release 构建，两套配置各验证 57 个正式窗口。第 40 批复查入门章的 10 篇教程和 11 个目标，详见[入门章验收](docs/01_getting_started/coverage.md#第-40-批入门章验收)。第 41 批复查[光照章](docs/02_lighting/coverage.md#第-41-批光照章验收)的 7 篇教程和 22 页对照。第 42 批复查[模型加载章](docs/03_model_loading/coverage.md#第-42-批模型加载章验收)的 3 个示例、7 页画面和材质回退。第 43 批复查[高级 OpenGL 章](docs/04_advanced_opengl/coverage.md#第-43-批高级-opengl-章验收)的 11 个示例、48 页画面和三处模型导入。第 44 批复查[高级光照章](docs/05_advanced_lighting/coverage.md#第-44-批高级光照章验收)的 10 个示例、63 页画面和模型 UV、材质诊断。第 45 批复查[PBR 章](docs/06_pbr/coverage.md#第-45-批-pbr-章验收)的 3 个示例、22 页画面、近景法线和雕塑材质映射。第 46 批复查[实战章](docs/07_in_practice/coverage.md#第-46-批实战章验收)的 13 个示例、12 页对照、调试输出和文件读取。第 19 批盘点六章，第 20 批复审教程与源码，第 21 批验证 MinGW GCC Debug。第 22 批补测 Release，窗口交互使用正式目标，画面用临时副本在交换缓冲前读回。七章均有按固定中文底本建立的逐节映射。整章内容与实现仍待分别验收，已提交的批次、已有的构建产物和历史截图都不能单独证明整章通过。详见[验证范围](README.md#验证范围)和各章覆盖清单。

## 架构与数据流

- **无共享库或公共头文件**　每个主示例目录都有 `main.cpp` 和 `CMakeLists.txt`。文件着色器和三个练习由 `03_shaders/CMakeLists.txt` 另建目标。GLFW/GLAD 初始化、着色器编译与链接、纹理 RAII 等辅助代码按教学需要放在各文件的匿名命名空间内。新增示例沿用这一组织方式，除非用户明确要求，否则不要抽取到 `src/`。
- **典型渲染循环**　处理输入 → 清屏 → 选择着色器程序 → 设置 uniform 与纹理 → 绑定 VAO → `glDrawArrays` 或 `glDrawElements` → 交换缓冲 → 轮询事件。空窗口只演示清屏和事件循环。坐标系统示例比较深度测试开关。后续示例按场景安排多个视口、离屏渲染或多遍绘制。
- **Shader 内嵌**：GLSL 以 `constexpr const char* ..._source{R"glsl(#version 330 core ...)glsl"}` 原始字符串嵌入。专讲从文件读取的 `03_shaders/files` 教学目标使用 `std::ifstream` 加载独立的 `.vs` 与 `.fs`。可将一个或一对不同阶段的着色器文件拖入窗口，校验通过后才替换正在绘制的程序。实战章的 `04_setting_up` 从示例目录加载 `preview.vs` / `preview.fs`，`05_rendering_sprites`、`06_levels`、`07_ball`、`08_collision_detection`、`09_collision_resolution`、`10_particles`、`11_postprocessing`、`12_powerups`、`13_audio` 和 `14_render_text` 分别读取各自目录中的 `sprite.vs` / `sprite.fs`。后五例另读 `particle.vs` / `particle.fs`，`11_postprocessing`、`12_powerups`、`13_audio` 和 `14_render_text` 还加载 `postprocessing.vs` / `postprocessing.fs`。`14_render_text` 另读 `text.vs` / `text.fs`。
- **纹理**：stb_image（`#define STB_IMAGE_IMPLEMENTATION` + `<stb_image.h>`），路径由编译期宏 `OPENGL_LAB_ASSET_ROOT`（指向 `assets/`，未定义时回退 `"."`）经 `std::filesystem` 拼接，`stbi_image_free` 由 `stbi_image_deleter` + `std::unique_ptr` RAII 管理。
- **矩阵**：GLM 列主序，`glm::value_ptr` + `glUniformMatrix4fv(..., GL_FALSE, ...)`；`glm::lookAt/perspective/rotate/scale/radians`。
- **数据流**：CPU 顶点数据 → VBO/VAO(EBO) → vertex shader → fragment shader → 帧缓冲 → 窗口。

## 关键目录

- `apps/01_getting_started/` — 入门 7 例，从清屏、三角形与 EBO 矩形逐步引入着色器、纹理、变换、坐标与摄像机。`03_shaders/` 另有 `files/main.cpp` 和 `exercise1.cpp` 至 `exercise3.cpp`。操作见[入门索引](docs/01_getting_started/README.md#窗口操作)。
- `apps/02_lighting/` — 光照 6 例、22 页左右对照，涵盖颜色、Phong 光照、材质、光照贴图、投光物和多光源。最后两例用 WASD 移动、方向键转向、R 复位。
- `apps/03_model_loading/` — 模型加载 3 例、7 页左右对照。`01_assimp` 导入 OBJ、遍历节点并对比法线与 UV。`02_mesh` 用手写网格演示顶点复用和五张贴图。`03_model` 导入背包与舞台，按材质加载、复用贴图并演示缺图回退。三例使用固定相机。
- `apps/04_advanced_opengl/` — 高级 OpenGL 11 例、48 页左右对照：深度测试、双物体模板轮廓、RGBA 草/玻璃、面剔除、完整卷积后处理、照片天空盒/模型环境映射、高级缓冲数据、内建变量/四程序 UBO、几何房子/模型爆破/法线、矩阵实例化小行星、默认与离屏 MSAA/逐样本解析。helper 仍复制在匿名命名空间；复用已有 stb/Assimp 包，不新增 Conan 包。空格翻页，三维场景按 R 复位。07 按 C 同步换色。来源见 `docs/img/04/README.md` 与 `assets/chapter04_resources.md`。
- `apps/05_advanced_lighting/` — 高级光照 10 例、63 页左右对照：Blinn-Phong、Gamma/sRGB 路径、二维与点光源阴影、Assimp 切线材质、视差/POM、HDR、MRT 泛光、G 缓冲与球形光体积、SSAO。helper 仍逐例复制，无新 Conan 包；05/09/10 使用 Assimp。空格翻页，R 复位，06 的 Q/E 调深度尺度、07/08 调曝光，07 第 2 页按 P 切换直通，10 按 K 切换 64/16 个样本。资源见 `assets/chapter05_resources.md` 与 `docs/img/05/README.md`。
- `apps/06_pbr/` — PBR 3 例。02 的四点光源与五贴图用 5 页左右对照展示输出变换、环境项、金属度、粗糙度和锈铁法线，03 用 5 页对照展示 HDR 六面转换、E/π 卷积、环境菲涅尔权重和直接光与漫反射 IBL 的组合。04 用 12 页对照展示 GGX 预过滤、跨面过滤、源 mip 选择、RG16F BRDF LUT、镜面权重、五材质、Assimp 六部件模型和双环境。三例均为空格翻页，R 复位相机。上游 `07 PBR` 在本地按英文主线顺序编号为 06，理论篇无独立程序。helper 逐例复制，不新增包，04 使用已有 Assimp；来源见 `assets/chapter06_resources.md`、`docs/img/06/README.md`。
- `apps/07_in_practice/` — [实战](docs/07_in_practice/README.md)已有 15 篇教程、13 个主示例。《结语》保留五项自选优化练习，无独立目标。调试示例请求 3.3 Core，按上下文能力加载调试输出，缺少可用入口时使用 `glGetError`。复用 Assimp 与背包几何。空格翻页，R 切换观察方向，D、F、M、C 演示诊断。文本渲染使用 FreeType 与[随附 Lato 字体](assets/fonts/lato/README.md)，空格切换图集、基线对照和两行文本，第 3 页按 B 切换混合。《Breakout》是系列引言，无独立目标。《准备工作》演示游戏循环和资源管理，空格切换清屏和木箱预览，A/D 移动，R 复位。《渲染精灵》用空格切换绿色笑脸、旋转支点及颜色对照。第 2 页按 A/D 调角度，R 复位。《关卡》读取 `assets/levels/` 的文本矩阵，按 1–5 选页或空格翻页。前四页按 P 切换挡板状态，A/D 移动。X/C 移除一块或全部可破坏砖，R 重读当前文件。《球》用 A/D 移动挡板，空格发射，贴板时 F 切换方向，飞行时 P 暂停或继续，R 复位，1–4 选布局。《碰撞检测》沿用《球》的按键，左右对照矩形和圆形检测，C 循环查看三幅砖角特写并返回。《碰撞处理》用 B 切换仅砖块反弹，C 进入粘板对照，N 单步，1–4 选择完整模式的布局，A/D 移动，F 换向，空格发射或播放，P 暂停，R 复位。《粒子》沿用完整模式的布局和发射操作，P 暂停或继续，N 单步，B 切换加法与普通混合，T 隐藏或显示拖尾。《后期处理》沿用粒子操作，S 预览晃动，C 反色倒转，H 混沌，I 重新发射并在撞击坚固砖时暂停，N 逐步查看倒计时。《道具》打碎普通砖后独立判定六种掉落。1–6 指定道具，G 展示全部，L 切换布局，V 竖直发射，P 暂停，N 单步，R 复位。《音效》沿用道具操作，用 Windows Media Foundation 解码、XAudio2 混音。M 暂停或继续音乐，7、8、9、0 试听四种事件音。《渲染文本》用 FreeType 叠加文字。W/S 选关，Enter 确认或从胜利画面回到菜单。运行中按 K 准备第一关最后一砖，V 竖直发射。资源见[实战图片记录](docs/img/07/README.md#05-渲染精灵)、[关卡资源](docs/img/07/README.md#06-关卡)、[球的媒体记录](docs/img/07/README.md#07-球)、[碰撞检测图示](docs/img/07/README.md#08-碰撞检测)、[碰撞处理图示](docs/img/07/README.md#09-碰撞处理)、[粒子媒体记录](docs/img/07/README.md#10-粒子)、[后期处理媒体记录](docs/img/07/README.md#11-后期处理)、[道具资源](docs/img/07/README.md#12-道具)、[音效资源](docs/img/07/README.md#13-音效)和[渲染文本图示](docs/img/07/README.md#14-渲染文本)。
- `cmake/` — `OpenGLLabOptions.cmake`：公共选项、C++23 标准、警告标志、clangd compile_commands 镜像目标。
- `conan/` — `conanfile.py` 在仓库根（不在 conan/ 下）；`conan/profiles/` 存 7 个 Conan profile（mingw-gcc、mingw-clang、msvc-ninja、msvc-ninja-multi、clang-cl、clang-cl-ninja-multi、msvc-vs2026）。
- `assets/textures/` 和 `assets/models/` — 入门纹理、光照贴图、木箱、舞台和背包等资源。后三章还使用天空盒、小行星、带法线材质的箱子、HDR 环境和雕塑等。纹理与模型的使用范围见[光照贴图](assets/textures/lighting/README.md)、[背包](assets/models/trail_pack/README.md)及[第 04 章](assets/chapter04_resources.md)、[第 05 章](assets/chapter05_resources.md)、[第 06 章](assets/chapter06_resources.md)资源记录。
- `docs/<章节>/` — 分章中文教程（`01_getting_started`、`02_lighting`、`03_model_loading`、`04_advanced_opengl`、`05_advanced_lighting`、`06_pbr`、`07_in_practice`），每章 README 索引 + 篇章 md；`docs/img/<NN>/<篇>/` 存章节图片（含本仓库示例截图）。
- `docs/build.md` — 权威构建参考：完整 preset 矩阵、逐工具链命令、多配置生成器说明、运行时行为（Esc/WASD/鼠标/滚轮 FOV）。
- `src/`、`tests/`、`include/` 当前不存在，勿假设存在。

## 开发命令

默认 MinGW GCC Debug（MSYS2 UCRT64，需 `ucrt64/bin` 在 PATH）：

```powershell
conan install . -of build/mingw-gcc-debug -pr:h conan/profiles/mingw-gcc -pr:b conan/profiles/mingw-gcc -s build_type=Debug --build=missing
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug
```

运行示例（单配置布局；多配置生成器产物在 `build/<preset>/<config>/` 下）：

```powershell
.\build\mingw-gcc-debug\apps\01_getting_started\01_hello_window\01_getting_started__01_hello_window.exe
```

- 用 `cmake --list-presets=all` 查看本机预设。仓库的单配置预设覆盖 `mingw-gcc`、`mingw-clang`、`msvc-ninja`、`clang-cl` 的 Debug 和 Release。多配置预设为 `msvc-ninja-multi`、`clang-cl-ninja-multi`、`msvc-vs2026`，构建时用 `--preset <name>-debug` 或 `--preset <name>-release`。MSVC、clang-cl 和 VS2026 请在 Visual Studio Developer PowerShell 中运行。
- 警告即错误（默认关闭）：`-DOPENGL_LAB_ENABLE_WARNINGS_AS_ERRORS=ON`（CMake cache 或 preset 覆写）。
- 依赖变更后重新执行 conan install；新增示例只需新目录 + `apps/<chapter>/CMakeLists.txt` 加一行 `add_subdirectory`。
- 修改 preset、profile 或构建步骤后必须同步更新 `docs/build.md`。

## 代码规范与常见模式

- **格式**：clang-format（Google 基础，4 空格缩进，100 列，指针/引用左对齐，include 按类分组排序）；clang-tidy 已启用 bugprone/cert/clang-analyzer/concurrency/cppcoreguidelines/modernize/performance/portability/readability 九族（18 项排除，命名约定、函数规模阈值）。改完代码用 `clang-format -i` 格式化。
- **命名**：函数/变量/局部 struct 一律 `snake_case`；`constexpr` 常量 `snake_case`（如 `window_width`、`mouse_sensitivity{0.10F}`）；宏 `SCREAMING_SNAKE`。float 字面量带 `F` 后缀、unsigned 带 `U` 后缀、初始化一律花括号 `{}`、局部常量用 `const`。
- **GLSL 命名**：attribute 前缀 `a_`（`a_pos`、`a_color`、`a_normal`、`a_tex_coord`）；struct PascalCase（`Material`、`PointLight`）、成员 `snake_case`。
- **include 顺序**（固定约定）：标准库（字母序）→ 空行 → `<glad/glad.h>`（必须先于 glfw3.h，GLAD 定义 GL 类型）→ 空行 → `<GLFW/glfw3.h>` → 空行 → glm 头（`glm.hpp`、`gtc/matrix_transform.hpp`、`gtc/type_ptr.hpp`）→ 空行 → `#define STB_IMAGE_IMPLEMENTATION` + `<stb_image.h>`（纹理示例）→ 空行 → assimp 头（`Importer.hpp`、`postprocess.h`、`scene.h`，模型加载示例）→ 空行 → `<ft2build.h>` 与 `FT_FREETYPE_H`（字体示例）→ `namespace {`。
- **Doxygen**（中文）：文件头 `/** @file ... @brief ... @details ... */`；公开函数、GLFW 回调、重要常量用 `@brief`，必要时 `@details/@param/@return/@pre/@note/@see`。解释"为什么"和前置条件，避免复述代码。可 `@ref` 交叉引用同文件函数。
- **就近行内注释**：主题标签前缀 `// OpenGL:`、`// GLFW:`、`// GLM/OpenGL:`、`// Camera:`、`// stb_image:`，说明上下文、状态机、副作用、单位、资源生命周期或失败处理。**首次出现的 `gl*`/`glfw*`/`glad*` 调用必须注释**；自解释的普通 C++ 语句不加注释。
- **错误处理**：初始化失败 `std::cerr` + `return EXIT_FAILURE`；uniform 位置 -1 检查（getting_started 04-07 在 setup 缓存 `GLint`，lighting 章节在循环内联 `glGetUniformLocation`——沿用所在章节模式）；纹理加载失败打印路径。
- **CMake 叶子模式**：`add_executable(<target> main.cpp)` → `opengl_lab_apply_common_options(<target>)` → `target_link_libraries(<target> PRIVATE glad::glad glfw glm::glm-header-only)`；纹理示例追加 `stb::stb`，模型加载示例追加 `assimp::assimp`，字体示例追加 `Freetype::Freetype`，读取仓库资源的目标均需 `target_compile_definitions(... OPENGL_LAB_ASSET_ROOT="${PROJECT_SOURCE_DIR}/assets")`。注意 **`glfw` 是非命名空间目标**（不是 `glfw::glfw`）。
- **目标命名**：`<section>__<example>`（双下划线），如 `01_getting_started__04_textures`、`02_lighting__06_multiple_lights`。
- **提交**：简短祈使式摘要，可选 conventional 前缀（`chore:`/`feat:`/`fix:`）；PR 附摘要、影响的 preset/平台、已运行的验证命令；仅视觉输出变化才附截图。
- **Agent 专用**：不要提交 `build/`、`compile_commands.json`（镜像目标生成）、CMakeUserPresets.json 或 Conan 输出；工作区已有用户改动不要回滚，相关就先读懂再在其基础上继续。

## 重要文件

- `CMakeLists.txt`（根）— `include(OpenGLLabOptions)`、`opengl_lab_setup_options()`、`opengl_lab_setup_clangd_support()`、`find_package(glfw3|glad|glm|stb|assimp|freetype CONFIG REQUIRED)`（目标来自 Conan CMakeDeps）、`OPENGL_LAB_BUILD_EXAMPLES` 时 `add_subdirectory(apps)`。
- `cmake/OpenGLLabOptions.cmake` — 4 个选项：`OPENGL_LAB_BUILD_EXAMPLES`(ON)、`OPENGL_LAB_ENABLE_WARNINGS_AS_ERRORS`(OFF)、`OPENGL_LAB_WITH_QT`(OFF)、`OPENGL_LAB_WITH_OPENCV`(OFF)（后两者为 Qt/OpenCV 预留）；C++23（扩展关闭）；`-Wall -Wextra -Wpedantic`（MSVC：`/W4 /permissive-`）；`opengl_lab_mirror_compile_commands` 把 compile_commands.json 复制到源码根供 clangd。
- `conanfile.py`（**仓库根**）— `opengl_lab` v0.1.0，依赖 glfw/3.4、glad/0.1.36、glm/1.0.1、stb/cci.20240531（`force=True` 覆盖 assimp 传递的旧版 stb）、assimp/5.4.3、freetype/2.14.3；CMakeDeps + CMakeToolchain、`cmake_layout`。Conan 生成的 toolchain 在 `build/<preset>/build/<config>/generators/`。
- `CMakePresets.json` 定义 10 个隐藏配置基项、11 个可见配置预设、14 个构建预设。`CMakeUserPresets.json` 由 Conan 生成并被 Git 忽略，本机列表可能额外出现 `conan-debug` 等预设。统计仓库配置时以受版本管理的文件为准。
- 示例参考：`apps/01_getting_started/07_camera/main.cpp`（相机状态 + 回调模式）、`apps/02_lighting/06_multiple_lights/main.cpp`（多光源数组 uniform）。

## 运行时/工具链偏好

- 目标平台 Windows；主开发工具链 MSYS2 MinGW GCC（UCRT64），其余 preset 需对应工具链就绪。C++23（GCC 扩展关闭），Conan profile 固定 `cppstd 23`。
- clangd：依赖源码根 `compile_commands.json`；`.clangd` 已配严格 include 诊断、clang-tidy 覆盖、inlay hints，并移除 MSVC 的 `/Fo*`/`/Fd*`/`/FS` 标志。
- 无 sanitizer 配置；无 CI；暂不引入仓库 QA 脚本入口。
- 所有示例按 Esc 退出。第 02–06 章按空格翻页。第 07 章从《球》起按空格发射，其他操作以各章索引及窗口标题为准。Git Bash 下运行新构建 exe 若立即退出（退出码 127），检查 Git 自带 `mingw64/bin` 是否抢占运行时 DLL，可将 `ucrt64/bin` 提到 PATH 最前或改用 PowerShell。

## 测试与 QA

- **测试框架尚未配置**　仓库没有 `tests/`、CTest 测试用例或 CI。默认检查为配置与构建，按改动临时验证窗口、交互、错误处理和画面，在对应章节记录结果。Conan 生成的测试预设不代表仓库已有测试。暂不新增仓库 QA 入口。
- **约定**（新增可复用代码时启用）：在 `tests/` 下添加 `test_<feature>.cpp`，接入 CTest，用 `ctest --test-dir build/<preset>` 运行。
- `.gitignore` 已预留 `Testing/`、`.cache/` 忽略项。

## 教程文档规范（docs/ 分章教程）

以下契约适用于已有教程的修订和后续章节的新增。各章都以 `coverage.md` 维护底本、逐节映射、当前验收范围和历史证据。目录、篇数与标题数只能用于盘点。

### 进度记录与验收边界

- **当前进度**　根 README 列各章篇数、主示例数、可执行目标数和对照页数。章节索引给出学习入口与当前操作。主示例按 `apps/<章节>/<示例>/` 统计，附加目标单列。左右一对画面计一页，额外按键和同页的备用标题不另计。
- **待验收项**　在覆盖清单开头分别列出内容和实现已检查的范围、仍需核对的项目与已知缺口。清楚区分原有练习、概念扩展和缺失的正文案例。某批已提交时记录提交号，人工审核结论只按实际反馈更新。
- **历史记录**　旧命令行参数、模式编号、修订前意见和旧版数值结果保留在原批次或历史小节中，并标明适用版本。程序操作以当前索引和源码为准。变更涉及数量、操作或验收范围时，同步更新相关索引和覆盖清单。

### 上游对齐与内容完整性（必须）

- **中文底本**：以 [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/) 的对应篇章为中文写作底本。已准确且通顺的段落沿用原有措辞、顺序、讲解及案例步骤。需要修正术语、译义或技术细节时，只改涉及的句子；代码适配只改与本仓库实现相关的说明。原段落讲完之后，再就近加入细节解释和进阶补充。其它 fork 可作辅助对照。
- **固定版本**：用中文站的 [LearnOpenGL-CN 源码仓库](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN) 固定可复核的中文底本。在章节 `coverage.md` 记录分支、完整 commit SHA 和源文件路径，按记录的版本验收。采用中文站更新后的内容时，先定位对应源版本，再同步更新覆盖清单。
- **逐篇、逐小节保留**：覆盖上游对应章节的全部教程篇目，以及每篇所有层级的正文小节、子小节、练习、译注和附加资源。保留其教学顺序与层级关系；上游一篇有多个 H1 时，可按本仓库单 H1 格式规范化标题级别，但必须保留这些标题对应的内容与相对层级。标题可纠正术语、错字和排版，不能借改名、合并或降级隐藏内容缺口。
- **内容同等覆盖**：每个对应小节必须保留其概念、解释、推导步骤、公式、API 参数与状态含义、案例过程、注意事项及练习要求。允许修正错误、改善中文表达和适配工程，不能将完整教程改写为知识概要、API 速查或简化示例说明。仅有同名标题或一句概述不算覆盖；字数、标题数量与文件数量也不能代替内容核验。
- **主案例不得降为练习**：上游正文展开的案例必须在本地同等展开，不能因现有程序尚未实现而删掉、缩成“延伸阅读”，或改称留给读者的练习。例如几何着色器的房子、爆破和法线可视化，实例化的小行星带与矩阵实例属性，帧缓冲的卷积、模糊和边缘检测，均属于应保留的教学内容。上游原有练习同样必须保留，不能拿它们替代被删掉的正文案例。
- **代码适配服从教学完整性**：以本仓库 C++23 实现替换代码表达时，保留原案例的教学目标、关键操作与可观察效果。缺少实现就补齐实现，可按现有独立示例模式增加目标或增加可切换模式；不能反过来只讲现有简化程序具备的功能。自制资源可以替代资源文件，但不能因此跳过原小节所教的加载、采样、变换或模型处理步骤。概念伪代码应标明用途与前置条件，不伪称源码摘录。
- **图片与公式完整**：复制并本地化上游各小节引用的教学图片，保留其说明作用和图文顺序，确保没有因漏图而丢失推导。允许按 GFM 重排图片链接、把公式图片转写为等价 LaTeX，并修正错误图注；不能仅选一张代表图代替一组逐步示意。本仓库实测截图另行标注，不能替代原教程用于解释原理的图片。保留作者、译者、校对者及来源信息。
- **纠错保留对应内容**：参考译文或英文原文有错误时，在原小节对应位置给出正确解释，必要时用简短修订说明与规范来源交代差异。过时 API 或工程组织需要现代化时，说明语义与实现对应关系；技术纠错不能成为删除相关小节或跳过教学过程的理由。

### 编写流程与覆盖清单

1. **先盘点再编写**：新增或重修章节前，读取上游全部对应文章，提取完整标题树，并盘点正文案例、公式、图片、提示块、练习与附加资源，不能只读目录或摘要。
2. **建立逐项映射**：在 `docs/<章节>/coverage.md` 记录上游版本、每篇文件路径，以及“上游小节 → 本地小节 → 案例/源码目标或模式 → 图片/公式 → 状态与修订说明”的覆盖清单。所有上游条目都必须有去向；本仓库新增的全景图、整体回顾等单独标明为补充，不能充当上游条目的替代项。
3. **按原顺序逐节落实**：先保证原教程内容和案例完整，再加入本仓库代码解释、职责边界、全景图与进阶补充。代码适配造成表达变化时，同步调整说明与截图，并在覆盖清单中记录对应关系。
4. **分别验收内容与实现**：内容验收检查是否遗漏、缩写或改变原小节教学目标；实现验收检查代码引用、构建、运行和视觉效果。任一项未通过，均明确标记为待补齐，不能用构建成功、截图存在或链接可解析宣称整章完成。

### 格式、代码引用与讲解规范

- **来源展示**：每篇保留简洁来源链接、作者、译者与校对者；分支、完整提交号、源文件路径和验收状态集中在章节 `coverage.md`，不要在正文及章索引反复展示。仅当技术差异影响理解时，在对应位置简短说明修正依据。

- **命名**：`docs/<章节>/<NN>_<slug>.md`（snake_case，与 `apps/` 目录一致）；每章一个索引 `README.md`；图片放 `docs/img/<章节>/<NN>/`，文中用相对路径 `![](../img/<章节>/<NN>/xxx.png)`。
- **结构**：H1 中文标题 → 元数据表（原文/作者/来源，示例篇加"本仓库示例"行）→ 正文 → `## 本仓库示例`（示例路径 + 构建/运行命令，仅示例篇）→ `## 本章整体回顾` → 底部"下一节"链接（链式串联；末篇指向下一章节，章节未写时用纯文本指引而非断链）。
- **正文结构**：上述外层结构中的“正文”必须容纳上游的完整小节树；本仓库的全景说明、常见误解和进阶块就近补入，不得用统一模板覆盖或取代上游原有讲解。
- **格式**：纯 GitHub Markdown，禁止 mkdocs 语法。转换规则：`!!! X` → `> **X：**`；`<fun>x</fun>`/`<var>x</var>` → `` `x` ``；`<def>术语</def>` → `**术语**`；LaTeX `$...$` 保留（GitHub 原生渲染）。
- **代码**：C++ 示例及内嵌 GLSL 片段必须**逐字取自** `apps/` 下对应 `main.cpp`（C++23 风格：snake_case、nullptr、花括号初始化、`F`/`U` 后缀）。文件着色器案例的外部 GLSL 片段须逐字取自该目标实际加载的仓库 GLSL 文件。同一篇涉及多个案例时，逐段标明各自源码和目标/模式——第二章起与第一章 `06_textures` 按"原样逐字"（含缩进与注释）执行；第一章其余示例篇允许"内容一致（含注释）、展示层缩进/换行可重排"的引用（历史排版约定）。独立概念片段或伪代码须明确标注，不受“源码摘录”冒称；其中可执行的通用代码需现代化（nullptr、返回值检查等）。源码摘录约束不允许通过删掉尚无对应实现的小节来满足。
- **修正与完善**：以 LearnOpenGL-CN 为底本时修正术语与病句；每篇融入"局部→整体"讲解——一句话核心（关键概念先给加粗核心句）、职责边界（OpenGL 规范 / GLFW / 显卡驱动 / 应用各自负责什么）、分层解释（规范→驱动→运行时加载；状态设置 vs 状态使用）、mermaid/ASCII 全景链路图、`> **常见误解：**` 块。
- **准确性核校**：逐篇对照 [LearnOpenGL 英文原文](https://learnopengl.com/)，核校专业术语、译文含义、公式、参数和案例语义。API 行为、功能版本和限制以 [Khronos OpenGL 注册表](https://registry.khronos.org/OpenGL/) 中适用版本的 OpenGL/GLSL 规范与扩展文档为准。涉及 GLFW 或其它库时，查对应库版本的官方文档。中英文教程的同一处表述都不精确时，按规范在原段落修正，必要时简短注明依据。例如将英文教程中的 “main context” 按 GLFW 官方术语修正为「当前上下文」。本仓库的案例操作、代码摘录与可观察效果按实际源码和验证结果说明。
- **进阶扩展**：对可自然延伸的概念补充 `> **进阶（主题）：**` 块（如多线程渲染、纹理单元、深度精度、透视除法、uniform 位置缓存），每篇 1–3 处、每处 100–200 字，先给加粗结论再展开；事实须经 GLFW/OpenGL 规范核对，不虚构 API；不喧宾夺主、不改变既有结构与链接。
- **术语统一**：Esc = 退出键（非返回键）；"链接器"（非连接器）；渲染/呈现统一用"渲染"；OpenGL 上下文（非"环境"）。

### 交付验收（全部满足才能声明完成）

- **上游覆盖**：覆盖清单包含指定版本的全部篇目及各级小节，映射完整且无待补齐项；练习、译注与附加资源均有对应位置。逐项阅读核实教学内容，不只比较标题数量。
- **教学深度**：概念、公式推导、参数说明、分步案例和必要图示没有被概要化；上游正文案例没有被移作练习或仅保留简介。新增补充不抵消遗漏。
- **代码与效果**：实际示例片段与所标注源码逐字一致，引用完整、无截断调用；覆盖所有正文案例所需的程序目标或模式，并记录构建、运行与必要的视觉检查结果及未验证范围。
- **格式与资源**：无 mkdocs 残留语法，全部本地链接、锚点和图片可解析；上游教学图片与本仓库截图来源明确，作者/翻译/校对及修订依据可追溯；每篇有 ≥1 全景图、`## 本章整体回顾`，"下一节"链完整。
- **如实报告进度**：分开报告代码可运行状态与教程对齐状态；任一内容或实现条目缺失，就保留“待补齐”状态并列明缺口，不将现有的简化稿、篇数或构建结果描述为原教程已完整落地。
