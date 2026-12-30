cmake_minimum_required(VERSION 3.16)
project(DesignerUI LANGUAGES CXX)

option(DESIGNERUI_BUILD_PREVIEW "Build the VSG preview application" OFF)
include(CTest)

add_library(designerui_core STATIC src/core/Form.cpp src/core/FormBuilder.cpp src/core/Event.cpp src/core/FormController.cpp src/testing/Testing.cpp src/layout/Layout.cpp src/style/Theme.cpp src/style/ThemeCss.cpp)
target_compile_features(designerui_core PUBLIC cxx_std_20)
target_include_directories(designerui_core PUBLIC include)

if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/externals/tinyxml2/CMakeLists.txt")
    message(FATAL_ERROR "TinyXML-2 is missing; run git submodule update --init --recursive")
endif()
set(tinyxml2_BUILD_TESTING OFF CACHE BOOL "Build TinyXML-2 tests" )
add_subdirectory(externals/tinyxml2 EXCLUDE_FROM_ALL)
add_library(designerui_qt5_importer STATIC src/importers/qt5/Import.cpp)
target_compile_features(designerui_qt5_importer PUBLIC cxx_std_20)
target_link_libraries(designerui_qt5_importer PUBLIC designerui_core PRIVATE tinyxml2::tinyxml2)

add_library(designerui_qt5_exporter STATIC src/exporters/qt5/Export.cpp)
target_compile_features(designerui_qt5_exporter PUBLIC cxx_std_20)
target_include_directories(designerui_qt5_exporter PUBLIC include)
target_link_libraries(designerui_qt5_exporter PUBLIC designerui_core PRIVATE tinyxml2::tinyxml2)

add_library(designerui_form_codegen STATIC src/codegen/FormBuilderCodegen.cpp)
target_compile_features(designerui_form_codegen PUBLIC cxx_std_20)
target_include_directories(designerui_form_codegen PUBLIC include)
target_link_libraries(designerui_form_codegen PUBLIC designerui_core)

# JSON test plans.
include(FetchContent)
set(JSON_BuildTests OFF CACHE INTERNAL "")
FetchContent_Declare(nlohmann_json
    URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
    URL_HASH SHA256=d6c65aca6b1ed68e7a182f4757257b107ae403032760ed6ef121c9d55e81757d)
FetchContent_MakeAvailable(nlohmann_json)
add_library(designerui_testing STATIC src/testing/TestPlan.cpp)
target_compile_features(designerui_testing PUBLIC cxx_std_20)
target_link_libraries(designerui_testing PUBLIC designerui_core PRIVATE nlohmann_json::nlohmann_json)

add_executable(uiToBuilder tools/uiToBuilder.cpp)
target_compile_features(uiToBuilder PRIVATE cxx_std_20)
target_link_libraries(uiToBuilder PRIVATE designerui_qt5_importer designerui_form_codegen)

add_executable(form_binding_example examples/application/main.cpp)
target_compile_features(form_binding_example PRIVATE cxx_std_20)
target_link_libraries(form_binding_example PRIVATE designerui_qt5_importer)

add_executable(form_builder_example examples/application/form_builder_example.cpp)
target_compile_features(form_builder_example PRIVATE cxx_std_20)
target_link_libraries(form_builder_example PRIVATE designerui_core)

if(DESIGNERUI_BUILD_PREVIEW)
    find_package(vsg 1.1.14 CONFIG REQUIRED)
    find_package(vsgImGui 0.7.0 CONFIG REQUIRED)
    find_package(vsgXchange 1.1.9 CONFIG QUIET)
    add_library(designerui_imgui STATIC src/backends/imgui/Draw.cpp src/backends/imgui/ImageTextures.cpp src/backends/imgui/Widgets.cpp src/backends/imgui/Testing.cpp)
    target_compile_features(designerui_imgui PUBLIC cxx_std_20)
    target_include_directories(designerui_imgui PUBLIC include)
    target_link_libraries(designerui_imgui PUBLIC designerui_core designerui_testing vsgImGui::vsgImGui)

    add_library(demo_window_form STATIC examples/demo_window/DemoWindow.cpp)
    target_include_directories(demo_window_form PUBLIC examples/demo_window)
    target_link_libraries(demo_window_form PUBLIC designerui_imgui)
    add_executable(demoWindow examples/demo_window/main.cpp)
    target_link_libraries(demoWindow PRIVATE demo_window_form)

    set(DESIGNERUI_PREVIEW_SOURCES
        examples/preview/main.cpp
        examples/preview/PropertiesCallbacks.cpp
    )
    function(add_designerui_preview target)
        add_executable(${target} ${DESIGNERUI_PREVIEW_SOURCES})
        target_compile_features(${target} PRIVATE cxx_std_20)
        target_compile_definitions(${target} PRIVATE DESIGNERUI_DEFAULT_LIGHT=$<STREQUAL:${target},uiDesigner>)
        target_link_libraries(${target} PRIVATE designerui_qt5_importer designerui_imgui vsgImGui::vsgImGui)
        if(UNIX AND NOT APPLE)
            find_package(PkgConfig REQUIRED)
            pkg_check_modules(XCB_CLIPBOARD REQUIRED IMPORTED_TARGET xcb)
            target_sources(${target} PRIVATE examples/preview/XcbClipboard.cpp)
            target_link_libraries(${target} PRIVATE PkgConfig::XCB_CLIPBOARD)
            target_compile_definitions(${target} PRIVATE DESIGNERUI_XCB_CLIPBOARD)
        endif()
        if(TARGET vsgXchange::vsgXchange)
            target_compile_definitions(${target} PRIVATE DESIGNERUI_HAS_VSGXCHANGE)
            target_link_libraries(${target} PRIVATE vsgXchange::vsgXchange)
        endif()
    endfunction()
    add_designerui_preview(imguiUi)
    add_designerui_preview(uiDesigner)
    target_compile_definitions(uiDesigner PRIVATE DESIGNERUI_WINDOW_TITLE="uiDesigner")

    add_executable(imguiUiBuilder ${DESIGNERUI_PREVIEW_SOURCES})
    target_include_directories(imguiUiBuilder PRIVATE examples/application)
    target_compile_features(imguiUiBuilder PRIVATE cxx_std_20)
    target_compile_definitions(imguiUiBuilder PRIVATE DESIGNERUI_CODE_BUILT_FORM DESIGNERUI_DEFAULT_LIGHT=0 DESIGNERUI_WINDOW_TITLE="imguiUiBuilder")
    target_link_libraries(imguiUiBuilder PRIVATE designerui_imgui vsgImGui::vsgImGui)
    if(UNIX AND NOT APPLE)
        target_sources(imguiUiBuilder PRIVATE examples/preview/XcbClipboard.cpp)
        target_link_libraries(imguiUiBuilder PRIVATE PkgConfig::XCB_CLIPBOARD)
        target_compile_definitions(imguiUiBuilder PRIVATE DESIGNERUI_XCB_CLIPBOARD)
    endif()
    if(TARGET vsgXchange::vsgXchange)
        target_compile_definitions(imguiUiBuilder PRIVATE DESIGNERUI_HAS_VSGXCHANGE)
        target_link_libraries(imguiUiBuilder PRIVATE vsgXchange::vsgXchange)
    endif()
endif()

if(BUILD_TESTING)
    add_executable(test_harness_test tests/test_harness_test.cpp)
    target_link_libraries(test_harness_test PRIVATE designerui_testing)
    add_test(NAME test_harness_test COMMAND test_harness_test)
    add_executable(core_smoke tests/core_smoke.cpp)
    target_link_libraries(core_smoke PRIVATE designerui_core)
    add_test(NAME core_smoke COMMAND core_smoke)
    add_executable(form_test tests/form_test.cpp)
    target_link_libraries(form_test PRIVATE designerui_core)
    add_test(NAME form_test COMMAND form_test)
    add_executable(group_box_test tests/group_box_test.cpp)
    target_link_libraries(group_box_test PRIVATE designerui_core)
    add_test(NAME group_box_test COMMAND group_box_test)
    add_executable(group_box_import_test tests/group_box_import_test.cpp)
    target_link_libraries(group_box_import_test PRIVATE designerui_qt5_importer)
    add_test(NAME group_box_import_test COMMAND group_box_import_test
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/group_box.ui"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/group_box_checkable.ui")
    add_executable(event_test tests/event_test.cpp)
    target_link_libraries(event_test PRIVATE designerui_core)
    add_test(NAME event_test COMMAND event_test)
    add_executable(layout_test tests/layout_test.cpp)
    target_link_libraries(layout_test PRIVATE designerui_core)
    add_test(NAME layout_test COMMAND layout_test)
    add_executable(theme_test tests/theme_test.cpp)
    target_link_libraries(theme_test PRIVATE designerui_core)
    add_test(NAME theme_test COMMAND theme_test)
    add_executable(theme_css_test tests/theme_css_test.cpp)
    target_link_libraries(theme_css_test PRIVATE designerui_core)
    add_test(NAME theme_css_test COMMAND theme_css_test)
    add_test(NAME form_builder_example COMMAND form_builder_example)
    add_executable(form_builder_parity_test tests/form_builder_parity_test.cpp)
    target_include_directories(form_builder_parity_test PRIVATE examples/application tests)
    target_link_libraries(form_builder_parity_test PRIVATE designerui_qt5_importer)
    add_test(NAME form_builder_parity_test COMMAND form_builder_parity_test "${CMAKE_CURRENT_SOURCE_DIR}/assets/forms/properties.ui")
    add_executable(form_builder_modifiers_test tests/form_builder_modifiers_test.cpp)
    target_include_directories(form_builder_modifiers_test PRIVATE tests)
    target_link_libraries(form_builder_modifiers_test PRIVATE designerui_qt5_importer)
    add_test(NAME form_builder_modifiers_test COMMAND form_builder_modifiers_test "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/size_bounds.ui")
    add_executable(form_builder_containers_test tests/form_builder_containers_test.cpp)
    target_include_directories(form_builder_containers_test PRIVATE tests)
    target_link_libraries(form_builder_containers_test PRIVATE designerui_qt5_importer)
    add_test(NAME form_builder_containers_test COMMAND form_builder_containers_test "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/nested_container.ui")
    add_executable(form_builder_combobox_test tests/form_builder_combobox_test.cpp)
    target_include_directories(form_builder_combobox_test PRIVATE tests)
    target_link_libraries(form_builder_combobox_test PRIVATE designerui_qt5_importer)
    add_test(NAME form_builder_combobox_test COMMAND form_builder_combobox_test "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/comboboxes.ui")
    add_executable(form_builder_spinboxes_test tests/form_builder_spinboxes_test.cpp)
    target_include_directories(form_builder_spinboxes_test PRIVATE tests)
    target_link_libraries(form_builder_spinboxes_test PRIVATE designerui_qt5_importer)
    add_test(NAME form_builder_spinboxes_test COMMAND form_builder_spinboxes_test "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/spinboxes.ui")
    add_executable(form_builder_sliders_test tests/form_builder_sliders_test.cpp)
    target_include_directories(form_builder_sliders_test PRIVATE tests)
    target_link_libraries(form_builder_sliders_test PRIVATE designerui_qt5_importer)
    add_test(NAME form_builder_sliders_test COMMAND form_builder_sliders_test "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/sliders.ui")
    add_executable(form_builder_progress_test tests/form_builder_progress_test.cpp)
    add_executable(form_builder_group_box_test tests/form_builder_group_box_test.cpp)
    target_link_libraries(form_builder_group_box_test PRIVATE designerui_qt5_importer)
    add_test(NAME form_builder_group_box_test COMMAND form_builder_group_box_test
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/group_box.ui")
    target_include_directories(form_builder_progress_test PRIVATE tests)
    target_link_libraries(form_builder_progress_test PRIVATE designerui_qt5_importer)
    add_test(NAME form_builder_progress_test COMMAND form_builder_progress_test "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/progress_bars.ui")
    add_executable(form_builder_buttons_test tests/form_builder_buttons_test.cpp)
    target_include_directories(form_builder_buttons_test PRIVATE tests)
    target_link_libraries(form_builder_buttons_test PRIVATE designerui_qt5_importer)
    add_test(NAME form_builder_buttons_test COMMAND form_builder_buttons_test
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/forms/button_icons.ui"
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/forms/button_modes.ui"
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/icons/save.ppm")
    add_executable(form_builder_menus_test tests/form_builder_menus_test.cpp)
    target_include_directories(form_builder_menus_test PRIVATE tests)
    target_link_libraries(form_builder_menus_test PRIVATE designerui_qt5_importer)
    add_test(NAME form_builder_menus_test COMMAND form_builder_menus_test "${CMAKE_CURRENT_SOURCE_DIR}/assets/forms/main_window.ui")
    add_executable(form_builder_export_parity_test tests/form_builder_export_parity_test.cpp)
    target_include_directories(form_builder_export_parity_test PRIVATE tests)
    target_link_libraries(form_builder_export_parity_test PRIVATE designerui_qt5_exporter designerui_qt5_importer)
    add_test(NAME form_builder_export_parity_test COMMAND form_builder_export_parity_test
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/comboboxes.ui"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/spinboxes.ui"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/sliders.ui"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/nested_container.ui"
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/forms/button_icons.ui"
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/forms/button_modes.ui"
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/forms/main_window.ui"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/progress_bars.ui"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/group_box.ui"
        "${CMAKE_CURRENT_BINARY_DIR}/builder_parity_export_")
    if(DESIGNERUI_UIC_EXECUTABLE)
        add_test(NAME form_builder_mainwindow_uic_test COMMAND ${DESIGNERUI_UIC_EXECUTABLE} "${CMAKE_CURRENT_BINARY_DIR}/builder_parity_export_7.ui" -o "${CMAKE_CURRENT_BINARY_DIR}/builder_parity_export_7.h")
        set_tests_properties(form_builder_mainwindow_uic_test PROPERTIES DEPENDS form_builder_export_parity_test)
    endif()
    add_executable(form_builder_components_test tests/form_builder_components_test.cpp)
    target_include_directories(form_builder_components_test PRIVATE examples/application)
    target_link_libraries(form_builder_components_test PRIVATE designerui_core)
    add_test(NAME form_builder_components_test COMMAND form_builder_components_test)
    add_executable(form_builder_repeated_rows_test tests/form_builder_repeated_rows_test.cpp)
    target_include_directories(form_builder_repeated_rows_test PRIVATE examples/application)
    target_link_libraries(form_builder_repeated_rows_test PRIVATE designerui_core)
    add_test(NAME form_builder_repeated_rows_test COMMAND form_builder_repeated_rows_test)
    add_executable(form_builder_record_actions_test tests/form_builder_record_actions_test.cpp)
    target_include_directories(form_builder_record_actions_test PRIVATE examples/application)
    target_link_libraries(form_builder_record_actions_test PRIVATE designerui_core)
    add_test(NAME form_builder_record_actions_test COMMAND form_builder_record_actions_test)
    add_executable(form_builder_export_test tests/form_builder_export_test.cpp)
    target_include_directories(form_builder_export_test PRIVATE examples/application tests)
    target_link_libraries(form_builder_export_test PRIVATE designerui_qt5_exporter designerui_qt5_importer)
    add_test(NAME form_builder_export_test COMMAND form_builder_export_test "${CMAKE_CURRENT_BINARY_DIR}/properties_builder_export.ui")
    find_program(DESIGNERUI_UIC_EXECUTABLE NAMES uic uic-qt5)
    if(DESIGNERUI_UIC_EXECUTABLE)
        add_test(NAME form_builder_uic_test COMMAND ${DESIGNERUI_UIC_EXECUTABLE} "${CMAKE_CURRENT_BINARY_DIR}/properties_builder_export.ui" -o "${CMAKE_CURRENT_BINARY_DIR}/properties_builder_export.h")
        set_tests_properties(form_builder_uic_test PROPERTIES DEPENDS form_builder_export_test)
        add_test(NAME form_builder_progress_uic_test COMMAND ${DESIGNERUI_UIC_EXECUTABLE} "${CMAKE_CURRENT_BINARY_DIR}/builder_parity_export_8.ui" -o "${CMAKE_CURRENT_BINARY_DIR}/builder_parity_export_8.h")
        set_tests_properties(form_builder_progress_uic_test PROPERTIES DEPENDS form_builder_export_parity_test)
        add_test(NAME form_builder_group_box_uic_test COMMAND ${DESIGNERUI_UIC_EXECUTABLE} "${CMAKE_CURRENT_BINARY_DIR}/builder_parity_export_9.ui" -o "${CMAKE_CURRENT_BINARY_DIR}/builder_parity_export_9.h")
        set_tests_properties(form_builder_group_box_uic_test PROPERTIES DEPENDS form_builder_export_parity_test)
    endif()
    add_executable(form_builder_codegen_test tests/form_builder_codegen_test.cpp)
    target_link_libraries(form_builder_codegen_test PRIVATE designerui_qt5_importer designerui_form_codegen)
    add_test(NAME form_builder_codegen_test COMMAND form_builder_codegen_test
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/forms/properties.ui"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/progress_bars.ui"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/group_box.ui")

    set(GENERATED_BUILDER_SOURCE "${CMAKE_CURRENT_BINARY_DIR}/generated_properties_form.cpp")
    add_custom_command(
        OUTPUT "${GENERATED_BUILDER_SOURCE}"
        COMMAND $<TARGET_FILE:uiToBuilder> "${CMAKE_CURRENT_SOURCE_DIR}/assets/forms/properties.ui" "${GENERATED_BUILDER_SOURCE}"
        DEPENDS uiToBuilder "${CMAKE_CURRENT_SOURCE_DIR}/assets/forms/properties.ui"
        VERBATIM)
    add_library(generated_properties_form STATIC "${GENERATED_BUILDER_SOURCE}")
    target_link_libraries(generated_properties_form PUBLIC designerui_core)
    add_executable(generated_form_smoke tests/generated_form_smoke.cpp)
    target_link_libraries(generated_form_smoke PRIVATE generated_properties_form)
    add_test(NAME generated_form_smoke COMMAND generated_form_smoke)
    add_executable(generated_form_compare tests/generated_form_compare.cpp)
    target_include_directories(generated_form_compare PRIVATE tests)
    target_link_libraries(generated_form_compare PRIVATE designerui_qt5_importer generated_properties_form)
    add_test(NAME generated_form_compare COMMAND generated_form_compare "${CMAKE_CURRENT_SOURCE_DIR}/assets/forms/properties.ui")

    set(GENERATED_BUILDER_PARITY_SOURCES
        "${CMAKE_CURRENT_BINARY_DIR}/generated_controls.cpp"
        "${CMAKE_CURRENT_BINARY_DIR}/generated_buttons.cpp"
        "${CMAKE_CURRENT_BINARY_DIR}/generated_main_window.cpp"
        "${CMAKE_CURRENT_BINARY_DIR}/generated_progress_bars.cpp"
        "${CMAKE_CURRENT_BINARY_DIR}/generated_group_boxes.cpp")
    add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/generated_controls.cpp"
        COMMAND $<TARGET_FILE:uiToBuilder> "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/builder_controls.ui" "${CMAKE_CURRENT_BINARY_DIR}/generated_controls.cpp" buildGeneratedControls
        DEPENDS uiToBuilder "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/builder_controls.ui" VERBATIM)
    add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/generated_buttons.cpp"
        COMMAND $<TARGET_FILE:uiToBuilder> "${CMAKE_CURRENT_SOURCE_DIR}/assets/forms/button_modes.ui" "${CMAKE_CURRENT_BINARY_DIR}/generated_buttons.cpp" buildGeneratedButtons
        DEPENDS uiToBuilder "${CMAKE_CURRENT_SOURCE_DIR}/assets/forms/button_modes.ui" VERBATIM)
    add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/generated_main_window.cpp"
        COMMAND $<TARGET_FILE:uiToBuilder> "${CMAKE_CURRENT_SOURCE_DIR}/assets/forms/main_window.ui" "${CMAKE_CURRENT_BINARY_DIR}/generated_main_window.cpp" buildGeneratedMainWindow
        DEPENDS uiToBuilder "${CMAKE_CURRENT_SOURCE_DIR}/assets/forms/main_window.ui" VERBATIM)
    add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/generated_progress_bars.cpp"
        COMMAND $<TARGET_FILE:uiToBuilder> "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/progress_bars.ui" "${CMAKE_CURRENT_BINARY_DIR}/generated_progress_bars.cpp" buildGeneratedProgressBars
        DEPENDS uiToBuilder "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/progress_bars.ui" VERBATIM)
    add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/generated_group_boxes.cpp"
        COMMAND $<TARGET_FILE:uiToBuilder> "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/group_box.ui" "${CMAKE_CURRENT_BINARY_DIR}/generated_group_boxes.cpp" buildGeneratedGroupBoxes
        DEPENDS uiToBuilder "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/group_box.ui" VERBATIM)
    add_library(generated_builder_parity_forms STATIC ${GENERATED_BUILDER_PARITY_SOURCES})
    target_compile_features(generated_builder_parity_forms PRIVATE cxx_std_20)
    target_link_libraries(generated_builder_parity_forms PRIVATE designerui_core)
    add_executable(generated_builder_parity_test tests/generated_builder_parity_test.cpp)
    target_include_directories(generated_builder_parity_test PRIVATE tests)
    target_link_libraries(generated_builder_parity_test PRIVATE designerui_qt5_importer generated_builder_parity_forms)
    add_test(NAME generated_builder_parity_test COMMAND generated_builder_parity_test
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/builder_controls.ui"
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/forms/button_modes.ui"
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/forms/main_window.ui"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/progress_bars.ui"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/group_box.ui")
    if(DESIGNERUI_BUILD_PREVIEW)
        add_executable(window_traits_test tests/window_traits_test.cpp)
        target_include_directories(window_traits_test PRIVATE examples/preview)
        target_link_libraries(window_traits_test PRIVATE designerui_core vsg::vsg)
        add_test(NAME window_traits_test COMMAND window_traits_test)
        add_executable(demo_window_plan_test tests/demo_window_plan_test.cpp)
        target_link_libraries(demo_window_plan_test PRIVATE demo_window_form)
        add_test(NAME demo_window_plan_test COMMAND demo_window_plan_test
            "${CMAKE_CURRENT_SOURCE_DIR}/rust/tests/plans/demo_window.json")
        add_executable(imgui_style_test tests/imgui_style_test.cpp)
        target_link_libraries(imgui_style_test PRIVATE designerui_imgui)
        add_test(NAME imgui_style_test COMMAND imgui_style_test)
        add_executable(image_textures_test tests/image_textures_test.cpp)
        target_link_libraries(image_textures_test PRIVATE designerui_imgui designerui_qt5_importer)
        add_test(NAME image_textures_test COMMAND image_textures_test "${CMAKE_CURRENT_SOURCE_DIR}/assets/forms/button_icons.ui")
    endif()
    add_executable(qt5_import_test tests/qt5_import_test.cpp)
    target_link_libraries(qt5_import_test PRIVATE designerui_qt5_importer)
    add_test(NAME qt5_import_test COMMAND qt5_import_test "${CMAKE_CURRENT_SOURCE_DIR}/assets/forms/label.ui" "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/malformed.ui" "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures" "${CMAKE_CURRENT_SOURCE_DIR}/assets/forms/stretch.ui" "${CMAKE_CURRENT_SOURCE_DIR}/assets/forms/spacer.ui")
    add_executable(properties_form_test tests/properties_form_test.cpp)
    target_link_libraries(properties_form_test PRIVATE designerui_qt5_importer)
    add_test(NAME properties_form_test COMMAND properties_form_test "${CMAKE_CURRENT_SOURCE_DIR}/assets/forms/properties.ui")
    add_executable(properties_callbacks_test tests/properties_callbacks_test.cpp examples/preview/PropertiesCallbacks.cpp)
    target_include_directories(properties_callbacks_test PRIVATE examples/preview)
    target_link_libraries(properties_callbacks_test PRIVATE designerui_qt5_importer)
    add_test(NAME properties_callbacks_test COMMAND properties_callbacks_test "${CMAKE_CURRENT_SOURCE_DIR}/assets/forms/properties.ui")
    add_executable(form_controller_test tests/form_controller_test.cpp)
    target_link_libraries(form_controller_test PRIVATE designerui_qt5_importer)
    add_test(NAME form_controller_test COMMAND form_controller_test "${CMAKE_CURRENT_SOURCE_DIR}/assets/forms/properties.ui")
    add_test(NAME form_binding_example COMMAND form_binding_example "${CMAKE_CURRENT_SOURCE_DIR}/assets/forms/properties.ui")
    add_executable(menu_import_test tests/menu_import_test.cpp)
    target_link_libraries(menu_import_test PRIVATE designerui_qt5_importer)
    add_test(NAME menu_import_test COMMAND menu_import_test "${CMAKE_CURRENT_SOURCE_DIR}/assets/forms/main_window.ui" "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/main_window_no_status.ui")
    add_executable(button_icons_test tests/button_icons_test.cpp)
    target_link_libraries(button_icons_test PRIVATE designerui_qt5_importer)
    add_test(NAME button_icons_test COMMAND button_icons_test "${CMAKE_CURRENT_SOURCE_DIR}/assets/forms/button_icons.ui" "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/button_icons_invalid.ui")
    add_executable(button_modes_test tests/button_modes_test.cpp)
    target_link_libraries(button_modes_test PRIVATE designerui_qt5_importer)
    add_test(NAME button_modes_test COMMAND button_modes_test "${CMAKE_CURRENT_SOURCE_DIR}/assets/forms/button_modes.ui")
endif()
