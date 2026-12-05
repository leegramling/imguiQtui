cmake_minimum_required(VERSION 3.16)
project(DesignerUI LANGUAGES CXX)

option(DESIGNERUI_BUILD_PREVIEW "Build the VSG preview application" OFF)
include(CTest)

add_library(designerui_core STATIC src/core/core.cpp)
target_compile_features(designerui_core PUBLIC cxx_std_20)

if(DESIGNERUI_BUILD_PREVIEW)
    find_package(vsg 1.1.14 CONFIG REQUIRED)
    find_package(vsgImGui 0.7.0 CONFIG REQUIRED)
    add_executable(imguiUi examples/preview/main.cpp)
    target_compile_features(imguiUi PRIVATE cxx_std_20)
    target_link_libraries(imguiUi PRIVATE vsgImGui::vsgImGui)
endif()

if(BUILD_TESTING)
    add_executable(core_smoke tests/core_smoke.cpp)
    target_link_libraries(core_smoke PRIVATE designerui_core)
    add_test(NAME core_smoke COMMAND core_smoke)
endif()
