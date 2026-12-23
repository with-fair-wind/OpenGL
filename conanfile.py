from conan import ConanFile
from conan.tools.cmake import CMakeDeps, CMakeToolchain, cmake_layout


class OpenGLLabConan(ConanFile):
    name = "opengl_lab"
    version = "0.1.0"
    package_type = "application"

    settings = "os", "arch", "compiler", "build_type"

    default_options = {
        # 只加载随仓库分发的 TrueType 轮廓，不需要压缩字体或 PNG 字形支持。
        "freetype/*:with_png": False,
        "freetype/*:with_zlib": False,
        "freetype/*:with_bzip2": False,
        "freetype/*:with_brotli": False,
        # 示例只导入模型，不需要 3MF 导出及其 kuba-zip 依赖。
        "assimp/*:with_3mf_exporter": False,
    }

    def requirements(self):
        self.requires("freetype/2.14.3")
        self.requires("glfw/3.4")
        self.requires("glad/0.1.36")
        self.requires("glm/1.0.1")
        # stb: assimp 传递依赖旧版 stb，这里强制整个依赖图使用项目版本（header-only，向前兼容）。
        self.requires("stb/cci.20240531", force=True)
        self.requires("assimp/5.4.3")

    def layout(self):
        cmake_layout(self)

    def generate(self):
        deps = CMakeDeps(self)
        deps.generate()

        toolchain = CMakeToolchain(self)
        toolchain.generate()

