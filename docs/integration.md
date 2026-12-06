# Dependency and integration inventory

## Building a form in C++

`ui::FormBuilder` is a core-only way to construct the same `ui::Form` model used by the Qt5 importer. It does not load `.ui` files or require the importer target:

```cpp
ui::FormBuilder builder("propertiesForm");
builder.initialSize({420, 220});
builder.root().vertical("mainLayout", [](ui::LayoutBuilder& column) {
    column.label("titleLabel", "Properties");
    column.horizontal("nameRow", [](ui::LayoutBuilder& row) {
        row.label("nameLabel", "Name");
        row.textInput("nameEdit", "Example");
    }, {}, 8);
    column.button("applyButton", "Apply");
}, {12, 12, 12, 12}, 8);
auto form = builder.build();
```

The resulting form uses the existing `FormController`, renderer, and theme APIs. Register application callbacks in the same way as for imported forms; the builder defines structure and does not change callback signatures.

Built forms use the same theme as imported forms when passed to `ui::drawForm(form, theme, ...)`. Per-widget style classes and overrides are also supported by the `Form` model; apply them after `build()` using `form.addStyleClass(id, "primary")` or `form.setStyleOverride(id, override)`. Fluent style modifiers are planned separately.

Reusable composite controls can be ordinary C++ functions over `LayoutBuilder`. The sample `FormComponents.hpp` provides a labeled text input and an action row; they create normal named model widgets such as `nameEdit` and `applyButton`, so existing callback registration by name continues to work.

Run the small headless example with `./build/form_builder_example`. It links only `designerui_core` and checks the constructed tree and values.

When the VSG preview is enabled, `imguiUiBuilder` uses `makePropertiesBuilderForm()` instead of reading XML. It shares the existing ImGui renderer and application callbacks but does not link the Qt5 importer. Run `./build/imguiUiBuilder` (or add `--light`) to inspect the code-built form.

The separate `designerui_qt5_exporter` target can save supported core forms as Qt Designer XML. It leaves the importer untouched and returns structured diagnostics when a model feature is outside the export subset:

```cpp
const auto exported = ui::exportQt5Form(form);
if (!exported.ok()) {
    for (const auto& diagnostic : exported.diagnostics)
        std::cerr << diagnostic.object << ": " << diagnostic.message << '\n';
} else {
    std::ofstream("form.ui") << exported.xml;
}
```

The initial export subset covers the properties form's QWidget/layout hierarchy, labels, buttons without icons, text inputs, checkboxes, spacers, sizing policy/stretch, enabled state, and initial size. It does not export menus, combo/numeric/slider controls, style classes or style overrides, preferred sizes, or button icons.

## Generating builder code from `.ui`

`uiToBuilder` imports a Qt Designer file and writes a C++ factory function for the builder-supported subset:

```sh
./build/uiToBuilder assets/forms/properties.ui /tmp/properties_form_generated.cpp
```

The generated file defines `ui::Form buildGeneratedForm()`. It includes only the core builder API, so an application that uses the generated file does not need the Qt importer at runtime. The generator tool itself uses the importer at generation time. Unsupported model features produce diagnostics. Callback lambdas are not generated; register them as usual with `FormController` in application code.

## Reusable ImGui backend

When configured with `DESIGNERUI_BUILD_PREVIEW=ON`, CMake provides `designerui_imgui`, which publicly links `designerui_core` and `vsgImGui::vsgImGui`. Consumers include `ui/ImGuiBackend.hpp` and call `ui::drawForm(form, theme, clicks, edits, toggles, combos, spins, sliders)` while their ImGui context and frame are active. The consumer owns the context, window, frame lifecycle, and event queue objects. Dispatch queued events after drawing. The backend neither creates a context nor takes ownership of the queues or form.

For button icons, create `ui::ImageTextures` from the form and the app's `vsg::Options`, add the object to the `vsgImGui::RenderImGui` command group so its Vulkan textures compile with the render context, and pass `images.get()` to the `drawForm` overload. Keep the image registry alive until drawing stops; it owns the VSG texture and descriptor resources and releases them through reference counting. vsgXchange, when installed, enables common formats such as PNG; ASCII PPM is read directly by this backend.

The renderer keeps click focus for sliders in per-window ImGui state, so arrow keys adjust the most recently clicked slider without relying on ImGui navigation focus. Leave `ImGuiConfigFlags_NavEnableKeyboard` disabled when using this click-to-focus behavior; enabling it also lets arrow keys move ImGui navigation focus between widgets.

## Application bindings

Load a form first, then construct one `FormController` that refers to it. The form must outlive the controller. Register callbacks by object name; registration replaces the previous callback for that name and type. Use the controller's event queues when drawing, and call `dispatchEvents()` after drawing:

```cpp
auto form = ui::loadQt5Form("assets/forms/properties.ui");
ui::FormController controller(form);

controller.textEdits().onChanged("nameEdit", [](const std::string& value) {
    std::cout << "Name: " << value << '\n';
});
controller.clicks().onClick("applyButton", [&controller] {
    std::cout << "Apply: " << controller.form().getText("nameEdit") << '\n';
});

ui::drawForm(form, theme, controller.clicks(), controller.textEdits(),
             controller.checkboxes(), controller.comboBoxes(),
             controller.spinBoxes(), controller.sliders());
controller.dispatchEvents();
```

`Form` getters and setters perform name and type checks; setters update model state silently. For checkable buttons, use `form.getButtonChecked("toggleButton")` and `form.setButtonChecked("toggleButton", true)`. Bind user changes with `controller.clicks().onToggled("toggleButton", [](bool checked) { ... })`; remove the handler with `removeToggled`. Click and toggle callbacks share the click event phase, with click callbacks first. A wrong name, wrong widget type, or empty callback throws `std::invalid_argument`. Callback captures must remain alive until unregistered or the controller is destroyed.

`dispatchEvents()` snapshots all pending event types before invoking callbacks and runs them in this fixed order: clicks and button toggles, text edits, checkbox changes, combo-box changes, spin-box changes, slider changes. Model updates made by user input are visible immediately. Changes queued by callbacks wait until the next `dispatchEvents()` call, and recursive dispatch is ignored. Callback exceptions propagate; the controller resets its dispatch guard so a later dispatch can run. A callback exception aborts the current snapshot, so callbacks not yet invoked in that snapshot are discarded; newly queued events remain pending.

For imported `QMainWindow` forms, menu actions share the click callback queue and are registered by their `QAction` object names. The host ImGui window must include `ImGuiWindowFlags_MenuBar` so the backend can reserve a menu row above the central widget. The `assets/forms/main_window.ui` preview shows ordered menus, separators, disabled actions, and callback output.

An optional `QStatusBar` is available by object name. Replace or clear its message from application callbacks with `controller.setStatusMessage("statusbar", "Saved")` or an empty string. Read it with `controller.statusMessage("statusbar")`. The renderer reserves a row along the bottom of the central content when a status bar exists.

The controller references the form and is not copyable or movable. Applications should use `dispatchEvents()` as the single dispatch entry point; dispatching its individual queues separately does not provide the cross-type snapshot guarantee.

T00 inventory, 2026-12-05. The repository initially contained planning documents only: no build configuration, application source, or test framework. Git reported `CODEX_PROMPT.md`, `PLAN.md`, `task.md`, and `.gitignore` as untracked. No repository-specific `AGENTS.md` was found.

## Dependencies

- Sibling prefix: `/home/lgramling/dev/vsg_deps/install`, with headers, static libraries, and CMake package configurations. Configure future builds with `-DCMAKE_PREFIX_PATH=/home/lgramling/dev/vsg_deps/install` (or the equivalent absolute local prefix).
- Installed CMake packages: VSG 1.1.14 (`vsg::vsg`, `libvsg.a`) and vsgImGui 0.7.0 (`vsgImGui::vsgImGui`, `libvsgImGui.a`). Their source checkouts report `v1.1.13-63-g7c56d802` and `v0.7.0-2-g5014eed`, respectively; checkout revisions do not prove the installed archives' exact commits. vsgImGui exports VSG as a dependency and includes Dear ImGui; its installed header and linked runtime report ImGui 1.91.6.
- A temporary CMake consumer configured with exact package versions, compiled, linked, and ran against these targets. This verifies basic binary compatibility on this machine, not rendering, resize, or input behavior. No dependency was changed.
- Vulkan pkg-config version is 1.3.204; CMake found `/usr/lib/x86_64-linux-gnu/libvulkan.so` and XCB 1.14. CMake is 3.22.1 and GCC is 11.4.0. `/usr/bin/designer` exists; its Qt version and GUI usability have not been verified.
- At T00, no pugixml or tinyxml file was found in the sibling checkout, and `pkg-config --modversion pugixml` and `ldconfig -p` did not find pugixml. Subsequently, TinyXML-2 11.0.0 was selected and added as the `externals/tinyxml2` submodule; integrate it at T05. Initialize submodules after cloning with `git submodule update --init --recursive`. There is no existing project test framework to reuse.

## Native integration and ownership

The local reference is `../vsg_deps/vsgExamples/examples/ui/vsgimgui_example/vsgimgui_example.cpp`, with implementation in `../vsg_deps/vsgImGui/src/vsgImGui/`. The example creates `vsg::Viewer` and `vsg::Window`, adds the window to the viewer, constructs a `CommandGraph` and `RenderGraph`, adds `vsgImGui::RenderImGui`, installs `vsgImGui::SendEventsToImGui` before other event handlers, assigns record/submit and presentation tasks, and compiles the viewer. Its loop calls `advanceToNextFrame`, `handleEvents`, `update`, `recordAndSubmit`, and `present` in order. No GLFW is needed.

VSG's window and viewer manage the native window, Vulkan surface, device, swapchain, event collection, rendering and presentation. `Window.cpp` lazily initializes surface and swapchain, recreates swapchain resources, and releases window resources through `clear()`; `Viewer.cpp` invokes resize on an out-of-date swapchain. Use VSG reference-counted ownership and keep the renderer alive while the device and window resources are available. Validate actual teardown and resizing in T02/T03.

`RenderImGui(window)` initializes the Vulkan backend and creates an ImGui context if none exists; its destructor shuts down the backend and destroys the current ImGui and ImPlot contexts, including a context supplied beforehand. Use one renderer/context and do not separately destroy it. Its record traversal invokes the backend new-frame call, `ImGui::NewFrame`, child traversal, `EndFrame`, `Render`, and draw-data recording; application widgets belong in that traversal rather than a second frame loop. The event handler forwards input and marks events handled according to ImGui capture flags. Its configure-window handler updates `io.DisplaySize`, and its frame handler updates delta time. The inspected handler does not set `DisplayFramebufferScale`; verify high-DPI behavior and capture routing in T03 rather than assuming they are correct.

## Verification and future smoke test

For a headless build, the preview option is off by default. Configure with `cmake -S . -B build -DDESIGNERUI_BUILD_PREVIEW=OFF`, build with `cmake --build build`, and run tests with `ctest --test-dir build --output-on-failure`. To build the native window, configure with `-DDESIGNERUI_BUILD_PREVIEW=ON` and the VSG installation prefix.

The temporary consumer at `/tmp/imguiui-t00-probe` used `find_package(vsg 1.1.14 EXACT REQUIRED CONFIG)`, `find_package(vsgImGui 0.7.0 EXACT REQUIRED CONFIG)`, linked `vsgImGui::vsgImGui`, created a viewer and event handler, and printed `ImGui::GetVersion()`.

```sh
cmake -S /tmp/imguiui-t00-probe -B /tmp/imguiui-t00-probe/build -DCMAKE_PREFIX_PATH=/home/lgramling/dev/vsg_deps/install
cmake --build /tmp/imguiui-t00-probe/build
/tmp/imguiui-t00-probe/build/dependency_probe
```

All three passed; the executable printed `1.91.6`. This probe does not open a window. Once T02 supplies the application and build target, a proposed smoke test is:

```sh
cmake -S . -B build -DDESIGNERUI_BUILD_PREVIEW=ON -DCMAKE_PREFIX_PATH=/home/lgramling/dev/vsg_deps/install
cmake --build build --target imguiUi
./build/imguiUi
```

Confirm window appearance, resizing and clean close manually; see T02 for the results recorded in this environment.
