# DesignerUI / imguiUi

DesignerUI is a C++20 project that imports a supported subset of Qt Designer `.ui` files into a small retained form model and previews that form through Dear ImGui in a VulkanSceneGraph (VSG) application. Qt is used as an authoring and comparison tool; the library and preview do not link to the Qt runtime.

The overall goal is to grow this foundation into a visual designer application of our own. The longer-term direction includes editing and saving forms, common Qt-style widgets, icon and checkable buttons, application-owned C++ lambdas and business logic, and a configurable theme and styling system. The current `imguiUi` program is a preview/demo, not yet that visual designer.

## Preview comparison

These screenshots show the same properties form opened in Qt Designer Preview and in `imguiUi`. They were captured at different window sizes; the images are a visual feature comparison, not a pixel-perfect or equal-size comparison.

<p>
  <img src="qt.png" alt="Properties form in Qt Designer Preview" width="49%">
  <img src="imgui.png" alt="Properties form in imguiUi" width="49%">
</p>

The current importer supports `QWidget` containers, `QLabel`, `QPushButton`, `QLineEdit`, `QComboBox`, `QCheckBox`, `QSpinBox`, `QDoubleSpinBox`, `QSlider`, horizontal and vertical layouts, and simple spacers. See [the compatibility notes](docs/compatibility.md) for supported properties and limitations.

## uiDesigner concept preview

`assets/forms/uiDesigner.ui` is a nonfunctional visual concept for a future designer application. Its palette lists only the current selection tool and supported widgets/layouts. The canvas and property inspector are sample content; the controls do not create widgets or edit a form.

With the preview build enabled, run the sample in its default light theme for comparison with Qt Designer:

```sh
./build/uiDesigner --ui assets/forms/uiDesigner.ui
```

![uiDesigner concept preview](uiDesigner.png)

This sample reuses the existing `imguiUi` form importer and renderer. It is a screenshot/demo shell, not the functional editor described in the long-term goal.

## Requirements

On Ubuntu/Debian, install the compiler, CMake, Vulkan development files and XCB headers used by VSG's Linux windowing and clipboard support:

```sh
sudo apt update
sudo apt install build-essential cmake git pkg-config libvulkan-dev libxcb1-dev
```

A working Vulkan driver/ICD is needed to run the preview. `vulkan-tools` is optional but useful for checking Vulkan availability. Qt5 is not needed to build or run this project. To open or preview `.ui` forms with Qt Designer, install the Designer tools separately (on Ubuntu/Debian, `qttools5-dev-tools`).

## Build the VSG dependencies

The preview uses VSG and vsgImGui from the sibling `../vsg_deps` checkout. The reusable helper builds and installs both into `../vsg_deps/install`, the prefix used by this project's CMake configuration. It defaults to a sibling `vsg_deps` directory relative to the script and can target other checkouts and prefixes:

```sh
./setup_vsg_deps.sh
# Or use a different checkout and install prefix:
./setup_vsg_deps.sh --deps-dir /path/to/vsg_deps \
                    --install-prefix /path/to/vsg_deps/install
```

The script builds into a separate `build-setup` directory, initializes vsgImGui's Dear ImGui/ImPlot submodules, and installs VSG before vsgImGui. It does not build optional companion libraries such as vsgXchange. The preview reads ASCII PPM icons directly; vsgXchange adds support for PNG and other image formats. The existing dependency checkout inspected for this project uses VSG 1.1.14 and vsgImGui 0.7.0; `CMakeLists.txt` requires those minimum compatible package versions. Building from other revisions may require adjustment. Use `--help` for build type, parallel job count, and other path options.

## Build this project

Initialize TinyXML-2, which is pinned as a Git submodule:

```sh
git submodule update --init --recursive
```

Build the core, importer and tests without the VSG preview (useful on headless machines):

```sh
cmake -S . -B build-headless -DDESIGNERUI_BUILD_PREVIEW=OFF
cmake --build build-headless --parallel
ctest --test-dir build-headless --output-on-failure
```

Build the `imguiUi` preview against the sibling dependency prefix:

```sh
cmake -S . -B build \
      -DDESIGNERUI_BUILD_PREVIEW=ON \
      -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_PREFIX_PATH="$PWD/../vsg_deps/install"
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

If VSG or vsgImGui is installed in another prefix, set `CMAKE_PREFIX_PATH` to that prefix. The default CMake option disables the preview, so explicitly enable `DESIGNERUI_BUILD_PREVIEW` to produce `build/imguiUi`.

## Use the preview

Run it from the project root and pass a Qt Designer form:

```sh
./build/imguiUi --ui assets/forms/properties.ui
```

Optional preview flags select a light theme or style a named widget as the primary action:

```sh
./build/imguiUi --ui assets/forms/properties.ui --light
./build/imguiUi --ui assets/forms/properties.ui --primary applyButton
```

Applications can also start from `ui::Theme::light()` or `ui::Theme::dark()`. Each built-in theme exposes semantic palette roles for window and surface backgrounds, text, muted text, borders, accent, selection, hover, active, and disabled states. Widget styles resolve in this order: theme defaults, widget type, style classes in the order attached, then the individual widget override. Unknown classes have no effect. Checked buttons use the selected role, while disabled widgets use their disabled foreground and surface colors.

Theme files use a constrained CSS-like syntax, not browser CSS or Qt QSS. The core API is `ui::parseThemeCss(source)` and `ui::serializeThemeCss(variants)`. The preview can load a theme file and select its light or dark variant:

```sh
./build/imguiUi --ui assets/forms/properties.ui --theme themes/example.css --variant dark
```

Theme files support `:root` and `:root[theme="light|dark"]` semantic color variables, widget type selectors such as `button` and `text-input`, and `.class` selectors. Supported style declarations are `color`, `background-color`, `border-color`, `border-width`, `border-radius`, `padding`, and `--selected`; colors use `#RRGGBB` and measurements use nonnegative pixel values up to 128. Unknown selectors, declarations, and invalid values produce line-numbered diagnostics.

See the [theme format guide](docs/themes.md) for supported roles, selectors, declarations, C++ usage, and serialization behavior.

The preview registers example callbacks: button clicks print a `Clicked:` line, text edits print `Changed:`, checkbox changes are reported, and the properties form's Apply and Reset buttons demonstrate application-side behavior. Applications can use the `designerui_core`, `designerui_qt5_importer`, and `designerui_imgui` CMake targets in a parent CMake build. Load forms through `ui::loadQt5Form` or `ui::importQt5Form`, then use `ui::FormController` to bind named widgets to capturing C++ lambdas and dispatch callbacks deterministically. See [the application binding guide](docs/integration.md#application-bindings) and run `./build/form_binding_example assets/forms/properties.ui` for a headless example.

To preview the QMainWindow menu and status bar sample, run `./build/imguiUi --ui assets/forms/main_window.ui`. Menu actions print their QAction object names to the terminal; Open and About replace the status message, Exit clears it, and disabled actions do not dispatch.

To preview text and image buttons, run `./build/imguiUi --ui assets/forms/button_icons.ui`. The sample uses a small text-based PPM icon, which does not require additional image plugins.

To compare a persistent checkable toolbar button with a momentary button, run `./build/imguiUi --ui assets/forms/button_modes.ui`. Toggle callbacks print the new checked state; the unsupported exclusive button group is reported as a warning.

To see a form constructed directly in C++ without loading a `.ui` file or linking the Qt importer, run `./build/form_builder_example`. See the [C++ form builder example](docs/integration.md#building-a-form-in-c) for its API and source location.

With the preview enabled, `./build/imguiUiBuilder` renders the C++-built properties form through the same ImGui backend without a `.ui` argument or Qt importer dependency. Pass `--light` to compare its light theme.

The core form can also be exported to Qt Designer XML for the [documented supported subset](docs/integration.md#building-a-form-in-c).

Generate C++ builder construction code from a supported `.ui` file with:

```sh
./build/uiToBuilder assets/forms/properties.ui /tmp/properties_form_generated.cpp
```

The generated factory uses `ui::FormBuilder` and links against `designerui_core`; application callbacks remain in ordinary C++ and use the existing `FormController` API.

## Project structure

- `include/ui/` — public form, event, layout, theme and Qt5 import types.
- `src/core/`, `src/layout/`, `src/style/` — toolkit-independent model, layout and style resolution.
- `src/importers/qt5/` — Qt Designer XML importer using TinyXML-2.
- `include/ui/ImGuiBackend.hpp` and `src/backends/imgui/` — reusable ImGui form drawing API and implementation.
- `examples/preview/` — VSG window, vsgImGui integration and sample callbacks.
- `assets/forms/` — Qt Designer `.ui` examples.
- `tests/` — headless model/importer tests and preview backend tests.
- `task.md` — ordered implementation ledger; `PLAN.md` — architecture and MVP contract.

See [the Mermaid class diagram](docs/architecture/classes.md) for the main model and service relationships, and [the comparison notes](docs/comparison/README.md) for screenshot evidence and the remaining visual comparison checks.

## License and third-party code

TinyXML-2 is included as a Git submodule. VSG, vsgImGui and their Dear ImGui/ImPlot dependencies are built from the sibling `vsg_deps` checkout rather than vendored in this repository. Review the relevant upstream licenses when redistributing binaries.
