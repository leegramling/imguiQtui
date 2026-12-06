# DesignerUI — MVP implementation plan

## Objective
Build a C++20 library that loads Qt5 Designer `.ui` XML into a retained form and renders it through Dear ImGui in a VulkanSceneGraph (VSG) application using native VSG windowing and vsgImGui. The same unmodified `.ui` file must open in Qt5 Designer Preview and the demo application, enabling a side-by-side comparison.

The test and preview application executable and CMake target are named `imguiUi`. Inspect the existing dependencies in `../vsg_deps`, including the `../vsg_deps/install` prefix, before selecting or acquiring dependencies.

## Long-term direction
After the MVP acceptance gates, evolve the reusable ImGui backend and form model into a foundation for our own visual designer application. The designer should eventually load, edit, preview and save supported Qt Designer `.ui` forms, while applications bind named widgets to their own typed C++ lambdas and business logic. Add support for common controls, image/icon buttons and persistent up/down button modes, and expand themes and styling. The user interface files describe UI state and resources; they do not execute application code. The post-MVP tasks in `task.md` record incremental steps toward this goal; they do not expand the current MVP acceptance contract.

## Scope and architecture
- Qt5 Designer is an authoring and comparison tool only; no Qt runtime linkage in the library or demo.
- VSG owns windowing, input, scene rendering and Vulkan resources. Use `vsg::Window`, `vsg::Viewer` and VSG event handlers with compatible vsgImGui. Verify the installed APIs and upstream examples; do not create a second ImGui context or duplicate input/frame processing. No GLFW dependency.
- Core owns the form, widget values, names/IDs and events. Importer translates XML to core types. Layout assigns rectangles. Style resolver provides concrete styles. ImGui backend uses wrapper functions. Demo owns integration and application callbacks.
- Use C++20 value types, `std::variant`, `std::vector`, stable index IDs for immutable structure, and `std::function`. No shared ownership or dynamic_cast-based widget hierarchy. Follow VSG's own ownership conventions at its boundary.
- Use CMake, CTest, TinyXML-2 from the pinned `externals/tinyxml2` submodule, and the existing test framework or a minimal headless test executable. Pin compatible dependency versions; do not upgrade unrelated dependencies.

```text
Qt5 Designer .ui -> Qt importer -> Form / widget state
                                      |        ^
                              Style + Layout   | events / callbacks
                                      v        |
                               ImGui wrappers -> vsgImGui / VSG
                                                   ^
                                            VSG native window/input
```

## MVP compatibility contract

| Qt5 element | Core representation | Supported behavior |
|---|---|---|
| QWidget | Container | Root and nested layout container |
| QLabel | Label | Plain text |
| QPushButton | Button | Text, click callback |
| QLineEdit | TextInput | Initial text, editable UTF-8 value, change callback |
| QCheckBox | Checkbox | Text, initial checked state, toggle callback |
| QHBoxLayout | Row | Ordered children, spacing, margins |
| QVBoxLayout | Column | Ordered children, spacing, margins |
| QSpacerItem | Spacer | Minimum extent and simple expanding spacer |

Support object names, enabled state, explicit layout margins/spacing, simple minimum/preferred/fixed/expanding sizing and nonnegative stretch factors. Support `layoutdefault` where present; document fallback defaults. Root geometry supplies initial demo content size, not absolute child positioning. Effective disabled state propagates through ancestors. Hidden state, if implemented, excludes the subtree from layout. Unsupported classes, layouts, connections, properties or policies must produce actionable diagnostics (file, object, element/property, severity). Distinguish unsupported semantic properties from harmless Designer metadata. Duplicate names and malformed structure fail deterministically; never silently drop unsupported widgets. No execution of XML content.

## Layout strategy
Start with a tiny horizontal/vertical layout solver: measure bottom-up using injected leaf metrics; arrange top-down into rectangles. ImGui wrappers receive positions/sizes and use supported size APIs. Keep layout independent of ImGui types. A leaf may not support arbitrary height; document and test actual constraints. Clamp negative available sizes; when minima exceed space, report overflow and clip rather than inventing negative geometry. Test nested rows/columns, margins, spacing, expanding spacers and stretch with synthetic metrics. Do not introduce Yoga unless a reproduced MVP failure shows the simple solver is inadequate; record the case and ask before adding it. Yoga is not an exact Qt layout emulator.

## Styles and events
`Theme`, `Style`, `StyleOverride` and a resolver: defaults -> widget type -> named style class -> per-widget override. Interaction colors are resolved by the backend. Support a modest subset: foreground, frame background, hovered/active colors, frame padding and rounding. Use scoped ImGui push/pop and stable IDs independent of displayed text. Measure with the same style/font used for drawing. Named classes can be set in C++; optional Qt dynamic property `styleClass` may be added only after core styling passes. No QSS parser.

Illustrative API (adjust minimally after repository inspection):

```cpp
auto form = ui::Form::load("assets/forms/properties.ui");
form.setTheme(ui::Theme::dark());
form.onClick("applyButton", [&] { apply(form.getText("nameEdit")); });
form.onChanged<bool>("visibleCheckBox", [&](bool v) { model.setVisible(v); });
form.addStyleClass("applyButton", "primary");
// During the application's existing ImGui frame:
form.draw();
// After traversal, before the next frame:
form.dispatchEvents();
```

Callbacks resolve names to stable IDs at registration; type mismatch is an error. User edits emit once per change; programmatic setters do not emit by default. Events dispatch after traversal; callback-induced events are deferred to a subsequent dispatch. Document capture lifetime requirements and unregister callbacks. No exceptions cross external callbacks. Keep GPU and Qt out of core tests.

## Suggested repository layout (adapt to existing project)
```text
PLAN.md
 task.md
 CMakeLists.txt
 include/ui/       # Form, Widget, Theme, Layout, Event
 src/core/
 src/importers/qt5/
 src/layout/
 src/style/
 src/backends/imgui/
 examples/preview/ # VSG + vsgImGui integration
 assets/forms/     # actual Designer-compatible fixtures
 tests/
 docs/comparison/  # screenshots, environment, comparison notes
```

## Comparison protocol and release acceptance
Create one small properties form: title label; horizontal Name label/input row; Visible checkbox; horizontal Apply/Reset button row with spacer. Set explicit margins, spacing and stretch. Use Qt5 Designer Form > Preview (Ctrl+R) and demo `--ui <path>` with the exact same file. Capture both at 480x240 and 640x320 logical content sizes (or nearest achievable size, record actual). Record platform, DPI, Qt style, ImGui theme/font, dependency versions and content bounds. Compare hierarchy, text, order, row/column nesting, margins, spacing, relative width allocation, clipping and resize behavior. Compare content only, not title bars. Qt and ImGui native control metrics/colors differ; no pixel-perfect requirement. Target explicit margins/gaps within 2 logical pixels where both toolkits can honor them; explain any exceptions. Provide a side-by-side image or paired screenshots and a written checklist. Exercise typing, toggling, Apply and Reset; confirm callback output and disabled behavior. Missing GPU/Designer access is a blocked manual gate, never a pass.

MVP complete when all tasks and automated tests pass, the same form renders in both tools, required screenshots and manual evidence exist, and all unsupported features are documented. A clean build must not require Qt runtime. No C ABI, Rust port, grid/form layouts, docking, custom widgets, absolute positioning, QSS, code generation, hot reload or pixel-diff automation in MVP.

## References
- https://github.com/vsg-dev/VulkanSceneGraph
- https://github.com/vsg-dev/vsgImGui
- https://github.com/vsg-dev/vsgExamples
- https://github.com/ocornut/imgui/blob/master/docs/FAQ.md
- https://qthub.com/static/doc/qt5/qtdesigner/designer-ui-file-format.html
- https://qthub.com/static/doc/qt5/qtdesigner/designer-preview.html
- https://github.com/leethomason/tinyxml2
- https://github.com/react/yoga (deferred)
