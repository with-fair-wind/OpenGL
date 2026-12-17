add_executable(07_in_practice__02_text_rendering main.cpp)
opengl_lab_apply_common_options(07_in_practice__02_text_rendering)
target_link_libraries(07_in_practice__02_text_rendering PRIVATE glad::glad glfw glm::glm-header-only Freetype::Freetype)
target_compile_definitions(07_in_practice__02_text_rendering PRIVATE
    OPENGL_LAB_ASSET_ROOT="${PROJECT_SOURCE_DIR}/assets"
)
