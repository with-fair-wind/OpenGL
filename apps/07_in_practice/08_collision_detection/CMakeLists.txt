add_executable(07_in_practice__08_collision_detection main.cpp)
opengl_lab_apply_common_options(07_in_practice__08_collision_detection)
target_link_libraries(07_in_practice__08_collision_detection PRIVATE glad::glad glfw glm::glm-header-only stb::stb)
target_compile_definitions(07_in_practice__08_collision_detection PRIVATE
    OPENGL_LAB_SHADER_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
    OPENGL_LAB_ASSET_ROOT="${PROJECT_SOURCE_DIR}/assets"
)
