add_executable(07_in_practice__01_debugging main.cpp)
opengl_lab_apply_common_options(07_in_practice__01_debugging)
target_link_libraries(07_in_practice__01_debugging PRIVATE glad::glad glfw glm::glm-header-only assimp::assimp)
target_compile_definitions(07_in_practice__01_debugging PRIVATE
    OPENGL_LAB_ASSET_ROOT="${PROJECT_SOURCE_DIR}/assets"
)
