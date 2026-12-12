cmake_minimum_required(VERSION 3.20)
project(SOSAGE VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

include(FetchContent)

set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)

FetchContent_Declare(glfw GIT_REPOSITORY https://github.com/glfw/glfw.git GIT_TAG 3.4 GIT_SHALLOW TRUE)
FetchContent_Declare(glm GIT_REPOSITORY https://github.com/g-truc/glm.git GIT_TAG 1.0.1 GIT_SHALLOW TRUE)
FetchContent_Declare(imgui GIT_REPOSITORY https://github.com/ocornut/imgui.git GIT_TAG v1.91.9-docking GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(glfw glm imgui)

add_library(glad STATIC third_party/glad/src/gl.c)
target_include_directories(glad PUBLIC third_party/glad/include)

add_library(imgui STATIC
  ${imgui_SOURCE_DIR}/imgui.cpp
  ${imgui_SOURCE_DIR}/imgui_draw.cpp
  ${imgui_SOURCE_DIR}/imgui_tables.cpp
  ${imgui_SOURCE_DIR}/imgui_widgets.cpp
  ${imgui_SOURCE_DIR}/imgui_demo.cpp
  ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
  ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp)
target_include_directories(imgui PUBLIC ${imgui_SOURCE_DIR} ${imgui_SOURCE_DIR}/backends)
target_link_libraries(imgui PUBLIC glfw)

add_library(sosage_core STATIC
  src/core/Log.cpp
  src/render/Primitives.cpp
  src/script/Behaviour.cpp
  src/scene/Scene.cpp)
target_include_directories(sosage_core PUBLIC src)
target_link_libraries(sosage_core PUBLIC glm::glm)

add_library(sosage_render STATIC
  src/render/Mesh.cpp
  src/render/Framebuffer.cpp
  src/render/Renderer.cpp)
target_link_libraries(sosage_render PUBLIC sosage_core glad)

add_executable(sosage_editor
  src/editor/main.cpp
  src/editor/Editor.cpp
  src/game/SampleBehaviours.cpp)
target_link_libraries(sosage_editor PRIVATE sosage_render imgui glfw)

add_executable(sosage_tests tests/core_tests.cpp)
target_link_libraries(sosage_tests PRIVATE sosage_core)

enable_testing()
add_test(NAME core COMMAND sosage_tests)

if(MSVC)
  target_compile_options(sosage_core PRIVATE /W3 /utf-8)
  target_compile_options(sosage_render PRIVATE /W3 /utf-8)
  target_compile_options(sosage_editor PRIVATE /W3 /utf-8)
  set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT sosage_editor)
else()
  target_compile_options(sosage_core PRIVATE -Wall -Wextra)
  target_compile_options(sosage_render PRIVATE -Wall -Wextra)
  target_compile_options(sosage_editor PRIVATE -Wall -Wextra)
endif()
