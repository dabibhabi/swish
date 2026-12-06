# Utils test target: one test_<topic>_<Header>.cpp per src/utils header (see src/utils/README.md).
# GLFW-free by construction: it links only Catch2 + GLM (+ the Vulkan *headers* for utils/vulkan/,
# never the loader). The .cpp files under test are utils/io/File.cpp and the two Vulkan-free bookkeeping classes of
# renderer/Passes (PassRegistry, ImageRegistry).
# The Camera / RoadScene / CarEntity sources stay in swish_tests (they need GLFW).
# Every test_*.cpp here is picked up automatically (re-checked each build); test_debug_TomlGlm.cpp lives in swish_tests.
file(GLOB UTILS_TEST_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/test_*.cpp)
list(FILTER UTILS_TEST_SOURCES EXCLUDE REGEX "test_debug_TomlGlm\\.cpp$")
add_executable(swish_utils_tests
    ${UTILS_TEST_SOURCES}
    ${CMAKE_SOURCE_DIR}/src/utils/io/File.cpp
    ${CMAKE_SOURCE_DIR}/src/utils/io/AppPaths.cpp
    # renderer/Passes: the registry + image registry are Vulkan-handle bookkeeping only (no Vulkan calls)
    ${CMAKE_SOURCE_DIR}/src/renderer/Passes/PassRegistry.cpp
    ${CMAKE_SOURCE_DIR}/src/renderer/Passes/ImageRegistry.cpp
    ${CMAKE_SOURCE_DIR}/src/renderer/Passes/PassDeclarationValidator.cpp
    # Shader hot-reload (S5): pure parts + injectable edges; PipelineRebuild is a std::function registry.
    ${CMAKE_SOURCE_DIR}/src/renderer/PipelineRebuild/PipelineRebuild.cpp
    ${CMAKE_SOURCE_DIR}/src/renderer/ShaderHotReload/ShaderHotReload.cpp
)

# ShaderHotReload.cpp is an empty TU unless SWISH_DEBUG_UI is defined (release binary unchanged). Define it for that
# one source only: its header has no #ifdef, so this does not change any type seen by the other test sources.
set_source_files_properties(${CMAKE_SOURCE_DIR}/src/renderer/ShaderHotReload/ShaderHotReload.cpp
    PROPERTIES COMPILE_DEFINITIONS SWISH_DEBUG_UI)

target_include_directories(swish_utils_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/shaders/common   # renderer/Bindings.h includes bindings.glsl
)

target_link_libraries(swish_utils_tests PRIVATE Catch2::Catch2WithMain swish_utils swish_warnings)

# utils/vulkan/*.h include <vulkan/vulkan.h> but the tests call no Vulkan function: headers only.
if(TARGET Vulkan::Headers)
    target_link_libraries(swish_utils_tests PRIVATE Vulkan::Headers)
else()
    target_include_directories(swish_utils_tests PRIVATE ${Vulkan_INCLUDE_DIRS})
endif()

if(ENABLE_SANITIZERS)
    target_compile_options(swish_utils_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(swish_utils_tests PRIVATE -fsanitize=address,undefined)
endif()

catch_discover_tests(swish_utils_tests PROPERTIES SKIP_RETURN_CODE 4)  # SKIP is a skip, not a fail
