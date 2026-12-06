# DesignerUI / imguiUi

DesignerUI is a C++20 project that imports a supported subset of Qt Designer `.ui` files into a small retained form model and previews that form through Dear ImGui in a VulkanSceneGraph (VSG) application. Qt is used as an authoring and comparison tool; the library and preview do not link to the Qt runtime.

The overall goal is to grow this foundation into a visual designer application of our own. The longer-term direction includes editing and saving forms, common Qt-style widgets, icon and checkable buttons, application-owned C++ lambdas and business logic, and a configurable theme and styling system. The current `imguiUi` program is a preview/demo, not yet that visual designer.

## Preview comparison

These screenshots show the same properties form opened in Qt Designer Preview and in `imguiUi`. They were captured at different window sizes; the images are a visual feature comparison, not a pixel-perfect or equal-size comparison.

<p>
  <img src="qt.png" alt="Properties form in Qt Designer Preview" width="49%">
  <img src="imgui.png" alt="Properties form in imguiUi" width="49%">
</p>

The current importer supports `QWidget` containers, `QLabel`, `QPushButton`, `QLineEdit`, `QCheckBox`, horizontal and vertical layouts, and simple spacers. See [the compatibility notes](docs/compatibility.md) for supported properties and limitations.

## Requirements

On Ubuntu/Debian, install the compiler, CMake, Vulkan development files and XCB headers used by VSG's Linux windowing and clipboard support:

```sh
sudo apt update
sudo apt install build-essential cmake git pkg-config libvulkan-dev libxcb1-dev
```

A working Vulkan driver/ICD is needed to run the preview. `vulkan-tools` is optional but useful for checking Vulkan availability. Qt5 is not needed to build or run this project. To open or preview `.ui` forms with Qt Designer, install the Designer tools separately (on Ubuntu/Debian, `qttools5-dev-tools`).

## Build the VSG dependencies

The preview uses VSG and vsgImGui from the sibling `../vsg_deps` checkout. The commands below build and install them into `../vsg_deps/install`, the prefix used by this project's CMake configuration. Run them from the project root. They do not build optional companion libraries such as vsgXchange, which this preview does not use.

```sh
export VSG_DEPS="$PWD/../vsg_deps"

# Build and install VulkanSceneGraph.
cmake -S "$VSG_DEPS/VulkanSceneGraph" \
      -B "$VSG_DEPS/VulkanSceneGraph/build-imguiQtui" \
      -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_INSTALL_PREFIX="$VSG_DEPS/install"
cmake --build "$VSG_DEPS/VulkanSceneGraph/build-imguiQtui" --parallel
cmake --install "$VSG_DEPS/VulkanSceneGraph/build-imguiQtui"

# Fetch Dear ImGui/ImPlot submodules, then build and install vsgImGui.
git -C "$VSG_DEPS/vsgImGui" submodule update --init --recursive
cmake -S "$VSG_DEPS/vsgImGui" \
      -B "$VSG_DEPS/vsgImGui/build-imguiQtui" \
      -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_INSTALL_PREFIX="$VSG_DEPS/install" \
      -DCMAKE_PREFIX_PATH="$VSG_DEPS/install"
cmake --build "$VSG_DEPS/vsgImGui/build-imguiQtui" --parallel
cmake --install "$VSG_DEPS/vsgImGui/build-imguiQtui"
```

VSG must be installed before vsgImGui so CMake can find its package. The existing dependency checkout inspected for this project uses VSG 1.1.14 and vsgImGui 0.7.0; `CMakeLists.txt` requires those minimum compatible package versions. Building from other revisions may require adjustment.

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

The preview registers example callbacks: button clicks print a `Clicked:` line, text edits print `Changed:`, checkbox changes are reported, and the properties form's Apply and Reset buttons demonstrate application-side behavior. Applications can currently use the `designerui_core` and `designerui_qt5_importer` CMake targets in a parent CMake build, load forms through `ui::loadQt5Form`/`ui::importQt5Form`, and manage named controls and form state through `ui::Form`. The rendering wrapper remains an internal source component rather than an installed reusable backend package; that extraction is planned for a later task.

## Project structure

- `include/ui/` — public form, event, layout, theme and Qt5 import types.
- `src/core/`, `src/layout/`, `src/style/` — toolkit-independent model, layout and style resolution.
- `src/importers/qt5/` — Qt Designer XML importer using TinyXML-2.
- `src/backends/imgui/` — current ImGui drawing implementation.
- `examples/preview/` — VSG window, vsgImGui integration and sample callbacks.
- `assets/forms/` — Qt Designer `.ui` examples.
- `tests/` — headless model/importer tests and preview backend tests.
- `task.md` — ordered implementation ledger; `PLAN.md` — architecture and MVP contract.

See [the Mermaid class diagram](docs/architecture/classes.md) for the main model and service relationships, and [the comparison notes](docs/comparison/README.md) for screenshot evidence and the remaining visual comparison checks.

## License and third-party code

TinyXML-2 is included as a Git submodule. VSG, vsgImGui and their Dear ImGui/ImPlot dependencies are built from the sibling `vsg_deps` checkout rather than vendored in this repository. Review the relevant upstream licenses when redistributing binaries.
