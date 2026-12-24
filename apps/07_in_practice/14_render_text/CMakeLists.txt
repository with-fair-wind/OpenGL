add_executable(07_in_practice__14_render_text main.cpp)
opengl_lab_apply_common_options(07_in_practice__14_render_text)
target_link_libraries(07_in_practice__14_render_text PRIVATE glad::glad glfw glm::glm-header-only stb::stb Freetype::Freetype)
target_compile_definitions(07_in_practice__14_render_text PRIVATE
    OPENGL_LAB_SHADER_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
    OPENGL_LAB_ASSET_ROOT="${PROJECT_SOURCE_DIR}/assets"
)

# Windows 10+ 的系统音频库。MinGW 的导入库名带 XAudio2 版本号。
target_link_libraries(07_in_practice__14_render_text PRIVATE mfplat mfreadwrite mfuuid ole32)
if(MINGW)
    target_link_libraries(07_in_practice__14_render_text PRIVATE xaudio2_9)
else()
    target_link_libraries(07_in_practice__14_render_text PRIVATE xaudio2)
endif()
