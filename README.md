# imguiQtui: a Qt `.ui` bridge for VSG and Dear ImGui

imguiQtui helps teams move existing Qt Designer forms into applications built with VulkanSceneGraph (VSG) and Dear ImGui. It reads supported Qt `.ui` files into a small C++ form model and renders them through `vsgImGui`. The importer uses TinyXML-2; the application does not need the Qt runtime.

The same form model also supports a C++ builder workflow for new interfaces. Applications can construct forms directly in C++, export supported forms back to `.ui`, or generate C++ builder code from an existing `.ui` file. This makes the project a bridge for migrating Qt interfaces and a way to develop new VSG/ImGui forms without maintaining a second UI description format.

Forms can be [tested by widget name](#testing-the-c-dear-imgui-forms) with JSON test plans. A separate Rust library for egui applications, which runs the same plan format, is described in [Rust: uipanel](#rust-uipanel).

<table>
  <tr>
    <td align="center"><strong>Qt Designer preview (dark palette)</strong></td>
    <td align="center"><strong>imguiQtui preview</strong></td>
  </tr>
  <tr>
    <td><img src="uiDesigner.png" alt="Properties form in Qt Designer with a dark palette" width="100%"></td>
    <td><img src="imguiproperty.png" alt="Properties form rendered by imguiQtui" width="100%"></td>
  </tr>
</table>

The sample form has a vertical expanding spacer after its action buttons. It keeps the controls at the top and leaves the remaining area open below; `imguiQtui` preserves that layout spacing.

## Two ways to create a form

### Import an existing Qt Designer form

Author or edit the form in Qt Designer, then run it through `imguiUi`:

```sh
./build/imguiUi --ui assets/forms/properties.ui
```

The importer maps supported widgets, properties, and layouts into the common `ui::Form` model. Applications can then bind business logic to named controls using the existing `FormController` lambda APIs. The `.ui` workflow remains optional and does not add a Qt runtime dependency.

Load the `.ui` file, then create a controller that refers to the loaded form:

```cpp
#include <ui/FormController.hpp>
#include <ui/Qt5Import.hpp>

auto form = ui::loadQt5Form("assets/forms/properties.ui");
ui::FormController controller(form);
bindPropertiesCallbacks(controller);
```

### Build the same form in C++

The builder creates the same named controls, so the same callback function can be used with either workflow:

```cpp
ui::FormBuilder builder("PropertiesForm");
builder.initialSize({480, 240});
builder.root().vertical("mainLayout", [](ui::LayoutBuilder& column) {
    column.label("titleLabel", "Properties");
    column.horizontal("nameRow", [](ui::LayoutBuilder& row) {
        row.label("nameLabel", "Name");
        row.textInput("nameEdit", "Example");
    }, {}, 8);
    column.checkbox("visibleCheckBox", "Visible", true);
    column.horizontal("buttonRow", [](ui::LayoutBuilder& row) {
        row.button("applyButton", "Apply");
        row.button("resetButton", "Reset");
        row.spacer("buttonSpacer", {ui::Orientation::Horizontal, 0, 0, ui::SizePolicy::Expanding});
    }, {}, 8);
    column.spacer("bottomSpacer", {ui::Orientation::Vertical, 0, 0, ui::SizePolicy::Expanding});
}, {12, 12, 12, 12}, 8);

auto form = builder.build();
ui::FormController controller(form);
bindPropertiesCallbacks(controller);
```

Both forms use the same callback bindings. The Apply lambda reads the current text and checkbox value. Reset uses `Form::setText` and `Form::setChecked` to update both controls:

```cpp
#include <iostream>
#include <string>

void bindPropertiesCallbacks(ui::FormController& controller)
{
    auto& form = controller.form();
    const std::string originalName = form.getText("nameEdit");
    const bool originalVisible = form.getChecked("visibleCheckBox");

    controller.clicks().onClick("applyButton", [&controller] {
        const auto& current = controller.form();
        std::cout << "Apply: name=" << current.getText("nameEdit")
                  << " visible=" << (current.getChecked("visibleCheckBox") ? "true" : "false")
                  << '\n';
    });

    controller.clicks().onClick("resetButton", [&controller, originalName, originalVisible] {
        auto& current = controller.form();
        current.setText("nameEdit", originalName);
        current.setChecked("visibleCheckBox", originalVisible);
    });
}
```

Draw with the controller's event queues and dispatch after rendering. Programmatic setters update the form silently and do not invoke user-change callbacks:

```cpp
ui::drawForm(form, theme, controller.clicks(), controller.textEdits(),
             controller.checkboxes(), controller.comboBoxes(),
             controller.spinBoxes(), controller.sliders());
controller.dispatchEvents();
```

The current supported set includes QWidget containers, QMainWindow menus and status bars, QLabel, QPushButton, QToolButton, QLineEdit, QComboBox, QCheckBox, QSpinBox, QDoubleSpinBox, QSlider, QProgressBar, horizontal and vertical layouts, and fixed or expanding horizontal and vertical spacers. See [Qt Designer compatibility](docs/compatibility.md) for supported properties and widgets not yet implemented.

### Build another form in C++

`FormBuilder` and `LayoutBuilder` compose the same `ui::Form` model used by the importer and renderer. The builder lives in `designerui_core`, so a code-built application does not need the Qt importer.

```cpp
ui::FormBuilder builder("settings");
builder.initialSize({640, 400});
builder.root().vertical("content", [](ui::LayoutBuilder& column) {
    column.label("heading", "Settings");
    const auto name = column.textInput("name", "Example");
    column.checkbox("visible", "Visible", true);
    column.button("apply", "Apply");
});
ui::Form form = builder.build();
```

Builder calls can also be generated by iterating over application data. Each record can create a row of ordinary controls with names based on a stable record key:

```cpp
builder.root().vertical("entries", [&](ui::LayoutBuilder& rows) {
    for (const auto& entry : entries) {
        rows.horizontal("row_" + entry.id, [&](ui::LayoutBuilder& row) {
            row.label("name_" + entry.id, entry.name);
            row.label("state_" + entry.id, entry.state);
            row.button("open_" + entry.id, "Open");
        });
    }
});
```

Reusable composite controls can be ordinary C++ functions that receive a `LayoutBuilder&`, create existing controls, and return IDs or handles for application binding. Keep callbacks and business logic in application code; imported and code-built forms use the same `FormController` API.

Run the small core-only builder example with:

```sh
./build/form_builder_example
```

## Move between `.ui` and builder C++

Export a supported `ui::Form` to Qt Designer XML with `ui::exportQt5Form`. The exporter returns XML and structured diagnostics for features outside the Qt `.ui` subset:

```cpp
const auto exported = ui::exportQt5Form(form);
if (exported.ok()) {
    std::ofstream("form.ui") << exported.xml;
}
```

Export covers the supported widgets and layouts, including nested containers, sizing, icons, checkable buttons, menus, and status bars. Theme classes and per-widget style overrides are ImGui styling data, so the exporter reports them as unsupported by Qt `.ui` serialization.

Generate C++ builder code from a Qt Designer form with `uiToBuilder`:

```sh
./build/uiToBuilder assets/forms/properties.ui /tmp/properties_form.cpp makePropertiesForm
```

The generated factory uses `ui::FormBuilder` and links against `designerui_core`; the Qt importer is needed by the generator at conversion time, not by the generated application. Callback lambdas are not serialized or generated. Register them in application code with `FormController`, just as for an imported form.

## Themes and styling

Built-in light and dark themes provide semantic colors for surfaces, text, borders, accents, selection, hover, active, and disabled states. The dark theme uses a deep blue-gray slate palette. Theme colors are authored in sRGB and converted to linear values when passed to Dear ImGui for VSG's sRGB render path.

The core can also load and save the project's constrained CSS-like theme format. It supports semantic color variables, light and dark variants, widget type selectors, ordered style classes, and per-widget overrides. This is not browser CSS or Qt QSS. Preview a supplied theme with:

```sh
./build/imguiUi --ui assets/forms/properties.ui --theme themes/example.css --variant dark
```

See the [theme guide](docs/themes.md) for the supported syntax and [application integration guide](docs/integration.md) for the builder, renderer, exporter, and callback APIs.

## Rust: uipanel

[`rust/`](rust/README.md) holds `uipanel`, a Rust UI library on [egui](https://github.com/emilk/egui). It is separate from the C++ build and does not read `.ui` files. The aim is for the C++ and Rust libraries to line up, starting with widget names and testing.

### The builder pattern

A panel declares its rows and controls once, in `build`. The library keeps them in a retained layout tree and draws them every frame.

```rust
use uipanel::{Builder, Control, UiLayoutTree, UiPanel};

pub struct PropertiesPanel;

impl UiPanel for PropertiesPanel {
    type Model = Model;     // your data
    type Command = Command; // your enum of edits and actions

    fn build(&mut self, layout: &mut UiLayoutTree<Model, Command>) {
        let mut column = Builder::root(layout, "properties");
        column.field(
            "properties.name",
            "Name",
            Control::text_field(|m: &Model| m.name.clone(), Command::SetName),
        );
        column.field(
            "properties.visible",
            "Visible",
            Control::checkbox(|m: &Model| m.visible, Command::SetVisible),
        );
        column.row("properties.buttons", |row| {
            row.widget("properties.apply", Control::button("Apply", |_| Command::Apply));
            row.widget("properties.reset", Control::button("Reset", |_| Command::Reset));
        });
    }
}
```

- **Names.** Every control has a unique, stable name. Tests find widgets by it.
- **Values.** The tree holds no copy of a value. A control reads it from the model and turns an edit into a command. `UiApp::update` applies the commands and is the only place that changes the model.
- **Layout.** `row`, `column`, `field`, `share` (percentage width), `table`, `tabs` and `section` (collapsible).
- **Controls.** Label, muted text, heading, divider, button, checkbox, sliders, drag numbers, text field, combo, color, progress and custom. `.enabled_if(..)` disables any of them.
- **Changing rows.** A panel with rows that follow the data returns `true` from `needs_rebuild`, and names those rows after a record key.
- **Placement.** Panels go on any edge, in the middle or in a floating window with minimize and close.

### egui wrappers and testing

Panels never call egui. Each widget is drawn by a wrapper in [`rust/src/widgets.rs`](rust/src/widgets.rs), which also reports the widget's name, type, value, enabled state and rectangle to the test harness, and takes the value a test gives it. The same panel code therefore runs in the application and in tests.

Headless tests need no window or GPU:

```rust
let mut ui = UiSession::new(DemoApp::default());
ui.harness.set_bool("settings.visible", false);
assert_eq!(ui.run().unwrap(), [Command::SetVisible(false)]);
ui.harness.assert_bool("settings.visible", false).unwrap();
```

- Each frame performs at most one queued action.
- An action fails if no widget takes it, or the widget is disabled or of the wrong type. Two widgets with one name also fail.
- Named actions bypass the mouse. `pointer_click` sends real pointer events, to check that the drawn widget reacts.
- A widget scrolled out of view still counts as present, so a passing test does not show that it can be seen.

### JSON test files

A test plan is a list of steps that refer to widgets by name. Nothing in the format is specific to Rust or egui, and the [C++ library](#testing-the-c-dear-imgui-forms) runs it too, with some differences.

```json
{
  "name": "rename",
  "window_size": [1100, 700],
  "steps": [
    { "event": "set_text", "target": "settings.title", "value": "Kitchen" },
    { "event": "assert_text", "target": "settings.title", "value": "Kitchen" },
    { "event": "pointer_click", "target": "settings.visible" },
    { "event": "assert_bool", "target": "settings.visible", "value": false },
    { "event": "capture", "name": "renamed" }
  ]
}
```

| Purpose | Events |
|---|---|
| Set a value by name | `set_bool`, `set_u32`, `set_f32`, `set_text`, `set_color` |
| Click | `click` (by name), `pointer_click` (real pointer) |
| Keyboard and timing | `type_text`, `wait_frames` |
| Check | `assert_bool`, `assert_u32`, `assert_f32`, `assert_text`, `assert_exists`, `assert_missing` |
| Screenshot | `capture` (skipped in headless runs) |

A run stops at the first failing step and reports it. Runs in the window ignore your mouse and keyboard, write `result.json` and screenshots to `test-results/<name>/` (or the plan's `output_dir`), and exit with a failure status if the plan fails. The full format and rules are in [Test plan format](rust/docs/test-plans.md).

### Build and run the Rust demo

You need a Rust toolchain with edition 2024 support. The library has been built and run with Rust 1.96 on macOS; other platforms are untested. The C++ prerequisites below are not needed. Run these from the `rust/` directory, since plan and result paths are relative to it:

```sh
cd rust
cargo build --example demo
cargo run --example demo
```

Run a JSON test in the demo window:

```sh
cargo run --example demo -- --test-plan tests/plans/settings.json
cat test-results/settings/result.json
```

A second test adds, toggles and removes rows in the Items panel:

```sh
cargo run --example demo -- --test-plan tests/plans/items.json
```

Add `--keep-open` to leave the window open after the test. The second example is wgpuRender's Demo window:

```sh
cargo run --example demo_window
cargo run --example demo_window -- --test-plan tests/plans/demo_window.json
```

Run all headless tests, including the JSON plans, with `cargo test`.

### The Demo window test

![The Rust Demo window running its test plan](rust/docs/demo_window.gif)

The test plans:

- [`demo_window.json`](rust/tests/plans/demo_window.json): the test of the Demo window, which the Rust and C++ demos both run.
- [`demo_window_slow.json`](rust/tests/plans/demo_window_slow.json): the same checks with a pause and a `capture` after each change. The GIF above is made from its captures.

To watch the slow run, from `rust/`:

```sh
cargo run --example demo_window -- --test-plan tests/plans/demo_window_slow.json
```

### Desktop testing in wgpuRender

`uipanel` follows the design of wgpuRender, a separate application whose desktop tests also drive the 3D view. This is part of its `showcase_testing.json` plan: the steps click controls and change them by name, then the mouse turns the view.

![A wgpuRender desktop test clicking controls and turning the 3D view](rust/docs/wgpu_desktop_test.gif)

The plan checks its own results. `assert_f32` confirms the position of the moved object, and `assert_image_difference` confirms that the pictures from before and after the drag differ. These mouse and image events belong to wgpuRender and are not part of `uipanel`.

### Lining up C++ and Rust

| Area | C++ (`ui::FormBuilder`) | Rust (`uipanel`) |
|---|---|---|
| Layout | `vertical`, `horizontal`, `container` | `column`, `row` |
| Grouping | `groupBox` | `section` (collapsible) |
| Text and choices | `textInput`, `comboBox` | `text_field`, `combo` |
| Numbers | `spinBox`, `doubleSpinBox`, `slider` (integer) | `drag_u32`, `drag_f32`, `slider_u32`, `slider_f32` (no signed integers) |
| Progress | integer range | fraction from 0 to 1, with text |
| Values | stored in the `Form` | read from your model |
| Events | callbacks on a `FormController` | commands applied by `UiApp::update` |
| Only on one side | spacers, menu bar, status bar, button icons, styles, `.ui` import and export | tabs, tables, color, floating windows |
| Testing by widget name | harness and JSON plans | harness and JSON plans |
| Screenshots in a test | not yet (`capture` is skipped) | in the window |

## Testing the C++ Dear ImGui forms

`ui::Widgets` ([`ui/Widgets.hpp`](include/ui/Widgets.hpp)) wraps each Dear ImGui widget, and `drawForm` draws through it. Given a `ui::TestHarness`, every control, label, progress bar and menu action is reported by its form name and takes scripted input, under the rules of the [test plan format](rust/docs/test-plans.md). Pass the harness to `drawForm` after the images argument, which may be `nullptr`. [`ui/ImGuiTesting.hpp`](include/ui/ImGuiTesting.hpp) runs a plan without a window.

The C++ Demo window matches the Rust `demo_window` example and runs the same plan file. Build it with the preview option (see [Build imguiQtui](#build-imguiqtui)):

```sh
cmake --build build --target demoWindow demo_window_plan_test
./build/demoWindow
./build/demoWindow --test-plan rust/tests/plans/demo_window.json
ctest --test-dir build -R 'demo_window|test_harness' --output-on-failure
```

A run writes `test-results/demo_window/result.json` and ignores your mouse and keyboard until the plan ends; `--keep-open` leaves the window open. Configuring downloads [nlohmann/json](https://github.com/nlohmann/json) for reading plans.

Differences from Rust:

- `capture` steps are skipped and listed in `skipped_captures`.
- `set_color` is refused, since there is no color widget.
- `set_u32` cannot give a signed spin box a negative value.
- A progress bar is read as its percentage, such as `80%`.
- A double spin box with the style class `slider` is drawn as a slider, a label with `divider` as a line, and a progress bar with `percent` shows its value.

## Install prerequisites

On Ubuntu or Debian, install the compiler, CMake, Vulkan development files, and XCB headers used by VSG's Linux windowing and clipboard support:

```sh
sudo apt update
sudo apt install build-essential cmake git pkg-config libvulkan-dev libxcb1-dev
```

A working Vulkan driver/ICD is required to run the preview. Qt is not needed to build or run imguiQtui. Install Qt Designer separately if you want to edit or preview `.ui` files; on Ubuntu/Debian the tools are available from `qttools5-dev-tools`.

## Build VSG dependencies

The preview uses VSG and vsgImGui from a sibling `../vsg_deps` checkout. Build and install them with the supplied helper:

```sh
./setup_vsg_deps.sh
```

The script installs to `../vsg_deps/install` by default. To use another checkout and prefix:

```sh
./setup_vsg_deps.sh --deps-dir /path/to/vsg_deps \
                    --install-prefix /path/to/vsg_deps/install
```

The helper builds VSG before vsgImGui and initializes vsgImGui's Dear ImGui/ImPlot submodules. Optional vsgXchange support enables common image formats such as PNG; ASCII PPM icons are supported directly. Run `./setup_vsg_deps.sh --help` for build options.

## Build imguiQtui

The first configure downloads [nlohmann/json](https://github.com/nlohmann/json), so it needs network access. Initialize the pinned TinyXML-2 submodule:

```sh
git submodule update --init --recursive
```

Build and test the headless core and importer:

```sh
cmake -S . -B build-headless -DDESIGNERUI_BUILD_PREVIEW=OFF
cmake --build build-headless --parallel
ctest --test-dir build-headless --output-on-failure
```

Build the VSG/vsgImGui preview application:

```sh
cmake -S . -B build \
      -DDESIGNERUI_BUILD_PREVIEW=ON \
      -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_PREFIX_PATH="$PWD/../vsg_deps/install"
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Two tests currently fail in both builds: `form_builder_export_test`, and `form_builder_uic_test`, which runs only where Qt's `uic` is installed.

Run the preview from the project root:

```sh
./build/imguiUi --ui assets/forms/properties.ui
```

## Project structure

- `rust/` — the `uipanel` Rust library, its examples and tests.
- `include/ui/` — public model, builder, events, theme, importer, exporter, and backend APIs.
- `src/core/`, `src/layout/`, `src/style/` — toolkit-independent form model, builders, layout, and theme handling.
- `src/importers/qt5/` — Qt Designer XML importer using TinyXML-2.
- `src/exporters/qt5/` — `.ui` exporter for the supported model subset.
- `src/codegen/` and `tools/uiToBuilder.cpp` — generator from `.ui` forms to C++ builder factories.
- `src/backends/imgui/` — reusable Dear ImGui drawing backend and widget wrappers.
- `src/testing/` — test harness and JSON plan runner.
- `examples/` and `assets/forms/` — preview applications, builder examples, the Demo window, and sample forms.
- `tests/` — headless model, import/export, code generation, and rendering checks.

See the [class diagram](docs/architecture/classes.md) for the main model and service relationships.

## Third-party code

TinyXML-2 is included as a Git submodule. VSG, vsgImGui, Dear ImGui, and ImPlot are built from the sibling `vsg_deps` checkout rather than vendored here. Review upstream licenses when redistributing binaries.
