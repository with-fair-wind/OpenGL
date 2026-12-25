/**
 * @file main.cpp
 * @brief 使用 Assimp 导入 OBJ 模型并渲染场景数据。
 *
 * @details
 * 手写顶点数组只适合立方体这类规则几何，真实模型通常由建模软件导出。
 * Assimp（Open Asset Import Library）把 OBJ/FBX/glTF 等几十种格式统一解析成
 * aiScene 数据结构：场景由 aiNode 节点树组织，每个节点引用若干 aiMesh，
 * mesh 再通过材质索引关联 aiMaterial。
 * 本示例加载 assets/models/crate/crate.obj，打印场景统计信息，
 * 把含三角形的 mesh 上传到独立的 VAO/EBO，然后沿节点树递归渲染，
 * 对比世界空间法线与第一组 UV，在第二页观察模型自转。
 */

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <filesystem>
#include <initializer_list>
#include <iostream>
#include <string>
#include <vector>

#include <glad/glad.h>

#include <GLFW/glfw3.h>

#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

namespace {

constexpr int window_width{1000};
constexpr int window_height{500};

#if !defined(OPENGL_LAB_ASSET_ROOT)
#define OPENGL_LAB_ASSET_ROOT "."
#endif

/** @brief 标题依次标明两个视口的显示内容。 */
constexpr std::array pages{
    "Assimp 1/2 | Normals vs UV | Space: next, Esc: exit",
    "Assimp 2/2 | Rotating normals vs UV | Space: next, Esc: exit",
};
std::size_t page_index{0U};

constexpr const char* vertex_shader_source{R"glsl(
#version 330 core
layout (location = 0) in vec3 a_pos;
layout (location = 1) in vec3 a_normal;

layout (location = 2) in vec2 a_tex_coord;

out vec2 uv;
out vec3 normal_world;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    uv = a_tex_coord;
    normal_world = mat3(transpose(inverse(model))) * a_normal;
    gl_Position = projection * view * model * vec4(a_pos, 1.0);
}
)glsl"};

constexpr const char* fragment_shader_source{R"glsl(
#version 330 core
in vec3 normal_world;
in vec2 uv;
uniform bool show_uv;
out vec4 frag_color;

void main()
{
    // 法线可视化：把 [-1, 1] 的法线分量映射到 [0, 1] 的 RGB，直观展示几何朝向。
    vec3 color = show_uv ? vec3(uv, 0.2) : normalize(normal_world) * 0.5 + 0.5;
    frag_color = vec4(color, 1.0);
}
)glsl"};

/**
 * @brief 单个 aiMesh 对应的 GPU 资源句柄。
 *
 * @details
 * VAO 记录 attribute 布局，VBO 保存交错顶点数据，EBO 保存索引。
 * index_count 是绘制一个 mesh 需要的索引数量。
 */
struct GpuMesh {
    GLuint vertex_array_object{0};
    GLuint vertex_buffer_object{0};
    GLuint element_buffer_object{0};
    GLsizei index_count{0};
};

/** @brief 每次按下空格只翻一页，不处理长按产生的重复事件。 */
void key_callback(GLFWwindow* window, int key, int, int action, int) {
    if (action != GLFW_PRESS) {
        return;
    }
    if (key == GLFW_KEY_ESCAPE) {
        // GLFW: 请求关闭，留给主循环释放图形资源。
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    } else if (key == GLFW_KEY_SPACE) {
        page_index = (page_index + 1U) % pages.size();
        // GLFW: 标题中的两项依次对应左、右视口。
        glfwSetWindowTitle(window, pages[page_index]);
    }
}

/** @brief 绘制前检查所有必需的活动 uniform，避免拼写错误导致静默跳过更新。 */
bool check_uniforms(GLuint program, std::initializer_list<const char*> names) {
    for (const char* name : names) {
        // OpenGL: 同名变量的位置也由各自的链接结果决定，必须逐个程序查询。
        if (glGetUniformLocation(program, name) == -1) {
            std::cerr << "Missing uniform: " << name << '\n';
            return false;
        }
    }
    return true;
}

/** @brief 编译单个着色阶段，失败时打印日志并返回 0。 */
GLuint compile_shader(GLenum shader_type, const char* source) {
    // OpenGL: 创建对应阶段的着色器对象。
    const GLuint shader{glCreateShader(shader_type)};
    // OpenGL: 驱动复制源码，最后一个参数为空表示源字符串以零结尾。
    glShaderSource(shader, 1, &source, nullptr);
    // OpenGL: 编译错误需要单独查询，不能靠返回值判断。
    glCompileShader(shader);

    GLint success{GL_FALSE};
    // OpenGL: 检查当前阶段能否参与链接。
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (success == GL_TRUE) {
        return shader;
    }

    std::array<char, 1024> info_log{};
    // OpenGL: 读取编译诊断，保留源码行号便于定位。
    glGetShaderInfoLog(shader, static_cast<GLsizei>(info_log.size()), nullptr, info_log.data());
    std::cerr << "Failed to compile shader:\n" << info_log.data() << '\n';
    // OpenGL: 释放编译失败的对象，不能把它交给链接器。
    glDeleteShader(shader);
    return 0U;
}

/** @brief 链接法线与 UV 可视化程序，调用方负责释放成功返回的句柄。 */
GLuint create_shader_program(const char* vertex_source, const char* fragment_source) {
    const GLuint vertex_shader{compile_shader(GL_VERTEX_SHADER, vertex_source)};
    if (vertex_shader == 0U) {
        return 0U;
    }

    const GLuint fragment_shader{compile_shader(GL_FRAGMENT_SHADER, fragment_source)};
    if (fragment_shader == 0U) {
        glDeleteShader(vertex_shader);
        return 0U;
    }

    // OpenGL: 程序对象负责链接不同着色阶段。
    const GLuint shader_program{glCreateProgram()};
    // OpenGL: 将刚才编译的各阶段接入同一程序。
    glAttachShader(shader_program, vertex_shader);
    glAttachShader(shader_program, fragment_shader);
    // OpenGL: 链接时检查阶段接口，并决定活动 uniform 的位置。
    glLinkProgram(shader_program);

    glDeleteShader(vertex_shader);
    glDeleteShader(fragment_shader);

    GLint success{GL_FALSE};
    // OpenGL: 编译成功的阶段也可能因接口不匹配而链接失败。
    glGetProgramiv(shader_program, GL_LINK_STATUS, &success);
    if (success == GL_TRUE) {
        return shader_program;
    }

    std::array<char, 1024> info_log{};
    // OpenGL: 获取程序链接诊断，区别于单个阶段的编译日志。
    glGetProgramInfoLog(shader_program, static_cast<GLsizei>(info_log.size()), nullptr,
                        info_log.data());
    std::cerr << "Failed to link shader program:\n" << info_log.data() << '\n';
    // OpenGL: 回收链接失败的程序，避免继续使用无效接口。
    glDeleteProgram(shader_program);
    return 0U;
}
/**
 * @brief 生成模型文件路径。
 */
std::string model_path(const char* relative_path) {
    std::filesystem::path path{OPENGL_LAB_ASSET_ROOT};
    path /= "models";
    path /= relative_path;
    return path.generic_string();
}

/**
 * @brief 把 Assimp 的行主序矩阵转换成 GLM 的列主序矩阵。
 *
 * @details
 * aiMatrix4x4 按行主序存储（a1..a4 是第一行），glm::mat4 构造函数按列主序接收参数，
 * 按列收集相同位置的元素，保持数学矩阵不变。直接按行传入会得到转置矩阵。
 */
glm::mat4 to_glm_mat4(const aiMatrix4x4& transform) {
    return glm::mat4{transform.a1, transform.b1, transform.c1, transform.d1,
                     transform.a2, transform.b2, transform.c2, transform.d2,
                     transform.a3, transform.b3, transform.c3, transform.d3,
                     transform.a4, transform.b4, transform.c4, transform.d4};
}

/**
 * @brief 打印 aiScene 的结构统计，帮助理解 Assimp 的数据模型。
 */
void print_scene_stats(const aiScene* scene) {
    std::cout << "scene: " << scene->mNumMeshes << " mesh(es), " << scene->mNumMaterials
              << " material(s)\n";

    for (unsigned int index{0U}; index < scene->mNumMeshes; ++index) {
        const aiMesh* mesh{scene->mMeshes[index]};
        std::cout << "  mesh[" << index << "] '" << mesh->mName.C_Str()
                  << "': " << mesh->mNumVertices << " vertices, " << mesh->mNumFaces
                  << " faces, material " << mesh->mMaterialIndex
                  << ", normals=" << (mesh->mNormals != nullptr ? "yes" : "no")
                  << ", uv=" << (mesh->mTextureCoords[0] != nullptr ? "yes" : "no") << '\n';
    }

    for (unsigned int index{0U}; index < scene->mNumMaterials; ++index) {
        const aiMaterial* material{scene->mMaterials[index]};
        aiString material_name{};
        material->Get(AI_MATKEY_NAME, material_name);

        aiString texture_path{};
        const unsigned int diffuse_count{material->GetTextureCount(aiTextureType_DIFFUSE)};
        if (diffuse_count > 0U) {
            material->GetTexture(aiTextureType_DIFFUSE, 0, &texture_path);
        }
        std::cout << "  material[" << index << "] '" << material_name.C_Str()
                  << "': diffuse maps=" << diffuse_count;
        if (diffuse_count > 0U) {
            std::cout << " (first: " << texture_path.C_Str() << ")";
        }
        std::cout << '\n';
    }
}

/**
 * @brief 把 aiMesh 的顶点和索引数据上传到 GPU。
 *
 * @details
 * 位置/法线/纹理坐标交错写入同一块 VBO，attribute 布局与 02_lighting 章节一致
 * （0 = 位置，1 = 法线，2 = 纹理坐标），渲染端因此能复用同一套解释逻辑。
 * 法线和 UV 缺失时补零：aiProcess_GenSmoothNormals 通常已经保证法线存在，
 * 这里仍然防御式处理，避免把空指针解引用进顶点数据。
 */
GpuMesh upload_mesh(const aiMesh* mesh) {
    // Assimp: mFaces 里的索引是 mesh 顶点数组的下标，三角化保留点和线，下面只收集三角形。
    std::vector<GLuint> indices;
    indices.reserve(static_cast<std::size_t>(mesh->mNumFaces) * 3U);
    for (unsigned int face_index{0U}; face_index < mesh->mNumFaces; ++face_index) {
        const aiFace& face{mesh->mFaces[face_index]};
        if (face.mNumIndices != 3U)
            continue;
        for (unsigned int corner{0U}; corner < face.mNumIndices; ++corner) {
            indices.push_back(face.mIndices[corner]);
        }
    }
    if (indices.empty()) {
        // 保留场景网格下标对应的空槽，避免后面的节点引用错位。
        return {};
    }

    std::vector<float> vertex_data;
    vertex_data.reserve(static_cast<std::size_t>(mesh->mNumVertices) * 8U);

    for (unsigned int index{0U}; index < mesh->mNumVertices; ++index) {
        const aiVector3D& position{mesh->mVertices[index]};
        vertex_data.push_back(position.x);
        vertex_data.push_back(position.y);
        vertex_data.push_back(position.z);

        if (mesh->mNormals != nullptr) {
            const aiVector3D& normal{mesh->mNormals[index]};
            vertex_data.push_back(normal.x);
            vertex_data.push_back(normal.y);
            vertex_data.push_back(normal.z);
        } else {
            vertex_data.insert(vertex_data.end(), 3, 0.0F);
        }

        if (mesh->mTextureCoords[0] != nullptr) {
            const aiVector3D& tex_coord{mesh->mTextureCoords[0][index]};
            vertex_data.push_back(tex_coord.x);
            vertex_data.push_back(tex_coord.y);
        } else {
            vertex_data.insert(vertex_data.end(), 2, 0.0F);
        }
    }

    GpuMesh gpu_mesh{};
    // OpenGL: 申请记录顶点属性与索引缓冲绑定的 VAO。
    glGenVertexArrays(1, &gpu_mesh.vertex_array_object);
    // OpenGL: 为顶点和索引申请独立的缓冲对象。
    glGenBuffers(1, &gpu_mesh.vertex_buffer_object);
    glGenBuffers(1, &gpu_mesh.element_buffer_object);

    // OpenGL: 后续属性与 EBO 绑定保存在该 VAO 中。
    glBindVertexArray(gpu_mesh.vertex_array_object);
    // OpenGL: 选择顶点数据的上传目标。
    glBindBuffer(GL_ARRAY_BUFFER, gpu_mesh.vertex_buffer_object);
    // OpenGL: 将连续的顶点记录复制到 GPU，长度以字节计。
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertex_data.size() * sizeof(float)),
                 vertex_data.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, gpu_mesh.element_buffer_object);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(indices.size() * sizeof(GLuint)),
                 indices.data(), GL_STATIC_DRAW);

    constexpr GLsizei vertex_stride{8 * static_cast<GLsizei>(sizeof(float))};
    constexpr auto normal_offset{3 * sizeof(float)};
    constexpr auto texture_offset{6 * sizeof(float)};

    // OpenGL: attribute 0 解释顶点位置。
    // OpenGL: 从当前 VBO 按步长提取位置属性。
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, vertex_stride, nullptr);
    // OpenGL: 启用对应属性，绘制时才会读取缓冲。
    glEnableVertexAttribArray(0);
    // OpenGL: attribute 1 解释法线，偏移 3 个 float。
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, vertex_stride,
                          reinterpret_cast<const void*>(normal_offset));
    glEnableVertexAttribArray(1);
    // OpenGL: attribute 2 解释纹理坐标，偏移 6 个 float。
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, vertex_stride,
                          reinterpret_cast<const void*>(texture_offset));
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);

    gpu_mesh.index_count = static_cast<GLsizei>(indices.size());
    return gpu_mesh;
}

/**
 * @brief 沿 aiNode 节点树递归渲染节点引用的所有 mesh。
 *
 * @param node 当前节点。
 * @param parent_transform 父节点累积变换（世界空间）。
 * @param shader_program 渲染使用的 program。
 * @param gpu_meshes 按场景 mesh 下标索引的 GPU 资源数组。
 */
void render_node(const aiNode* node, const glm::mat4& parent_transform, GLuint shader_program,
                 const std::vector<GpuMesh>& gpu_meshes) {
    // Assimp: 节点变换相对父节点，左乘父级累积变换得到世界变换。
    const glm::mat4 node_transform{parent_transform * to_glm_mat4(node->mTransformation)};

    for (unsigned int mesh_slot{0U}; mesh_slot < node->mNumMeshes; ++mesh_slot) {
        const unsigned int scene_mesh_index{node->mMeshes[mesh_slot]};
        const GpuMesh& gpu_mesh{gpu_meshes[scene_mesh_index]};
        if (gpu_mesh.index_count == 0) {
            continue;
        }

        // OpenGL: 按 GLM 列主序写入当前程序的变换矩阵。
        glUniformMatrix4fv(glGetUniformLocation(shader_program, "model"), 1, GL_FALSE,
                           glm::value_ptr(node_transform));
        glBindVertexArray(gpu_mesh.vertex_array_object);
        // OpenGL: 最后一个参数是当前 EBO 的字节偏移，空指针对应起点。
        glDrawElements(GL_TRIANGLES, gpu_mesh.index_count, GL_UNSIGNED_INT, nullptr);
    }

    for (unsigned int child{0U}; child < node->mNumChildren; ++child) {
        render_node(node->mChildren[child], node_transform, shader_program, gpu_meshes);
    }
}

}  // namespace

int main() {
    // GLFW: 初始化窗口系统，成功后再设置上下文属性。
    if (glfwInit() != GLFW_TRUE) {
        std::cerr << "Failed to initialize GLFW\n";
        return EXIT_FAILURE;
    }

    // GLFW: 请求 OpenGL 3.3 核心上下文。
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#if defined(__APPLE__)
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    // GLFW: 同时创建窗口和关联的上下文。
    GLFWwindow* window =
        glfwCreateWindow(window_width, window_height, pages.front(), nullptr, nullptr);
    if (window == nullptr) {
        std::cerr << "Failed to create GLFW window\n";
        // GLFW: 结束本次 GLFW 会话，释放平台资源。
        glfwTerminate();
        return EXIT_FAILURE;
    }

    // GLFW: 在加载 OpenGL 函数前先让上下文在当前线程生效。
    glfwMakeContextCurrent(window);
    // GLFW: 请求与显示器刷新同步，实际节奏取决于驱动。
    glfwSwapInterval(1);
    // GLFW: 按键事件由回调处理，避免把长按当成连续翻页。
    glfwSetKeyCallback(window, key_callback);

    // GLAD: 从当前上下文加载 OpenGL 入口，失败时不能继续绘制。
    if (gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress)) == 0) {
        std::cerr << "Failed to initialize GLAD\n";
        // GLFW: 销毁窗口及其关联的上下文。
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_FAILURE;
    }

    // OpenGL: 深度测试保留每个像素前方的表面。
    glEnable(GL_DEPTH_TEST);

    const GLuint shader_program{
        create_shader_program(vertex_shader_source, fragment_shader_source)};
    if (shader_program == 0U ||
        !check_uniforms(shader_program, {"view", "model", "projection", "show_uv"})) {
        glDeleteProgram(shader_program);
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_FAILURE;
    }

    // Assimp: Importer 负责解析并拥有 aiScene，析构时自动释放，不需要手动 delete。
    Assimp::Importer importer;

    // Assimp: 后处理把导入数据整理成 GPU 友好的形式——
    // Triangulate 把多边形拆成三角形；GenSmoothNormals 为缺法线的 mesh 生成平滑法线
    // （已有法线则保持原样）；JoinIdenticalVertices 合并重复顶点；OptimizeMeshes
    // 尝试合并兼容的 mesh。这里保留第一组 UV，与 03_model 的方向约定一致。
    // 03_model 加载图像时调用 stbi_set_flip_vertically_on_load(1)，不再翻转 UV。
    constexpr unsigned int import_flags{aiProcess_Triangulate | aiProcess_GenSmoothNormals |
                                        aiProcess_JoinIdenticalVertices | aiProcess_OptimizeMeshes};
    const std::string path{model_path("crate/crate.obj")};
    const aiScene* scene{importer.ReadFile(path, import_flags)};
    if (scene == nullptr || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) != 0U ||
        scene->mRootNode == nullptr) {
        std::cerr << "Failed to import model: " << path << ": " << importer.GetErrorString()
                  << '\n';
        glDeleteProgram(shader_program);
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_FAILURE;
    }

    print_scene_stats(scene);

    // 场景 mesh 只上传一次；同一 mesh 被多个节点引用时（实例化）直接复用 GPU 资源。
    std::vector<GpuMesh> gpu_meshes{};
    gpu_meshes.reserve(scene->mNumMeshes);
    for (unsigned int index{0U}; index < scene->mNumMeshes; ++index) {
        gpu_meshes.push_back(upload_mesh(scene->mMeshes[index]));
    }
    if (std::ranges::none_of(gpu_meshes,
                             [](const GpuMesh& mesh) { return mesh.index_count > 0; })) {
        std::cerr << "No triangle faces in model: " << path << '\n';
        glDeleteProgram(shader_program);
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_FAILURE;
    }

    const glm::mat4 view{glm::lookAt(glm::vec3{1.6F, 1.1F, 2.3F}, glm::vec3{0.0F, 0.0F, 0.0F},
                                     glm::vec3{0.0F, 1.0F, 0.0F})};
    const glm::mat4 projection{glm::perspective(glm::radians(39.0F), 1.0F, 0.1F, 100.0F)};
    // GLFW: 关闭请求在下一轮循环开始前生效。
    while (glfwWindowShouldClose(window) == GLFW_FALSE) {
        int width{};
        int height{};
        // GLFW: 视口的单位是帧缓冲像素，在高 DPI 屏幕上可能不同于窗口尺寸。
        glfwGetFramebufferSize(window, &width, &height);
        const int size{std::min(width / 2, height)};
        if (size == 0) {
            // GLFW: 窗口最小化或不足两个像素宽时休眠，直到下一条事件。
            glfwWaitEvents();
            continue;
        }

        // OpenGL: 设置两侧共用的背景色。
        glClearColor(0.05F, 0.07F, 0.10F, 1.0F);
        // OpenGL: 两个视口互不重叠，绘制前清空整帧的颜色和深度即可。
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // GLFW: 只取一次时间，两个视口共用同一个根变换。
        const float angle{
            page_index == 0U ? 0.0F : glm::radians(static_cast<float>(glfwGetTime()) * 25.0F)};
        const glm::mat4 model{glm::rotate(glm::mat4{1.0F}, angle, glm::vec3{0.0F, 1.0F, 0.0F})};
        // OpenGL: 后续 uniform 写入作用于这个已链接的程序。
        glUseProgram(shader_program);
        glUniformMatrix4fv(glGetUniformLocation(shader_program, "view"), 1, GL_FALSE,
                           glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(shader_program, "projection"), 1, GL_FALSE,
                           glm::value_ptr(projection));
        for (int side{0}; side < 2; ++side) {
            // OpenGL: 居中放置两个等大的正方形视口，奇数宽度时可能空出一列。
            glViewport((width - 2 * size) / 2 + side * size, (height - size) / 2, size, size);

            // OpenGL: 同一批顶点，左侧显示法线，右侧显示插值后的 UV。
            glUniform1i(glGetUniformLocation(shader_program, "show_uv"), side);
            render_node(scene->mRootNode, model, shader_program, gpu_meshes);
        }
        // GLFW: 两侧完成后再交换前后缓冲，保证同帧显示。
        glfwSwapBuffers(window);
        // GLFW: 派发本帧的按键、缩放和关闭事件。
        glfwPollEvents();
    }
    for (const GpuMesh& gpu_mesh : gpu_meshes) {
        if (gpu_mesh.index_count == 0) {
            continue;
        }
        // OpenGL: 在上下文仍有效时释放网格缓冲。
        glDeleteBuffers(1, &gpu_mesh.element_buffer_object);
        glDeleteBuffers(1, &gpu_mesh.vertex_buffer_object);
        // OpenGL: 删除保存顶点属性和缓冲引用的 VAO。
        glDeleteVertexArrays(1, &gpu_mesh.vertex_array_object);
    }

    glDeleteProgram(shader_program);
    glfwDestroyWindow(window);
    glfwTerminate();

    return EXIT_SUCCESS;
}
