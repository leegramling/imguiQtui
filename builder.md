# Code-first UI builders: design exploration

## Question

Could applications create interfaces in C++ when a Qt Designer `.ui` file is awkward, then share those interfaces with the existing preview and eventually convert between code and `.ui`?

Yes, with an important boundary: a builder can create the same `ui::Form` model that the Qt importer creates, so both inputs use the same layout, renderer, events, themes, and application bindings. Conversion can be reliable for a documented subset of that model. Arbitrary C++ lambdas and arbitrary Qt Designer features cannot be losslessly translated to and from XML.

## What the project has today

The project already has the central ingredient: `ui::Form` is a toolkit-independent tree of named widgets, layout nodes, sizing, enabled state, and style data. Its `add...` methods create nodes and enforce some model invariants. The Qt5 importer converts a supported subset of Qt Designer XML into that same model. The ImGui backend draws the model, and `FormController` connects named widgets to application callbacks.

The current construction API is already a low-level builder in spirit, but it is imperative and exposes IDs and parent-child operations:

```cpp
ui::Form form("propertiesForm");
const auto layout = form.addVerticalLayout(form.root(), "mainLayout", {}, 8);
form.addLabel(layout, "titleLabel", "Properties");
form.addTextInput(layout, "nameEdit", "Ada");
form.addButton(layout, "applyButton", "Apply");
```

There is currently a Qt `.ui` importer, but no `.ui` exporter or C++ code generator. `FormController` callbacks are registered separately by object name. The form model does not represent every Qt Designer property or every Qt widget.

## What SwiftUI and QML suggest

SwiftUI is useful as an example of composable declarations: a view describes a hierarchy, and smaller custom views compose into larger ones. Its state and data-flow mechanisms connect application models to visible controls. For this project, the transferable idea is to make reusable components return or append a description of UI, while keeping application state and behavior explicit. The specific SwiftUI property wrappers and platform rendering model do not map directly to our C++ form tree. [Apple’s SwiftUI documentation](https://developer.apple.com/documentation/swiftui/) describes its view, control, layout, event, and data-flow model.

QML is useful as an example of a declarative object tree with properties, bindings, signals, and C++ integration. It demonstrates why declarative UI is compelling when values depend on other values and update over time. But adopting QML would mean adding its language engine, runtime object model, binding semantics, and integration boundary. That is a different product direction from a small C++ model that imports Qt Designer XML and renders through ImGui. QML concepts can inform our component and binding APIs without embedding the QML runtime. [Qt’s QML documentation](https://doc.qt.io/qt-6/qtqml-index.html) and [C++ integration guide](https://doc.qt.io/qt-6/qtqml-cppintegration-definetypes.html) describe those pieces.

The useful common thread is composition. We should offer reusable C++ component functions over the existing model, rather than introducing a second widget tree or a new scripting language.

## Suggested direction

Add a small typed C++ builder that produces an ordinary `ui::Form`. It should be an ergonomic layer over the existing model, not a replacement for it. That keeps rendering, import, theme resolution, event handling, and tests on one path.

The project constraint is that this is an additional construction path over the existing core. The Qt `.ui` importer continues to construct the same model and stays optional; builder work must not change its API or behavior. C++ callbacks also keep using the current `FormController` registration and lambda signatures.

Because the builder returns the ordinary `ui::Form`, the same `Theme` is applied by the renderer. Current per-widget style classes and overrides can be assigned after `build()` through `Form`; fluent style modifiers are a planned builder enhancement.

A possible shape is:

```cpp
ui::Form makePropertiesForm()
{
    ui::FormBuilder form("propertiesForm");
    form.initialSize({480, 260});
    form.vertical("mainLayout", {.spacing = 8}, [](ui::LayoutBuilder& column) {
        column.label("titleLabel", "Properties");
        column.horizontal("nameRow", {.spacing = 6}, [](ui::LayoutBuilder& row) {
            row.label("nameLabel", "Name:");
            row.textInput("nameEdit", "Ada").className("form-control");
        });
        column.horizontal("actions", {.spacing = 8}, [](ui::LayoutBuilder& row) {
            row.spacer("actionSpacer");
            row.button("applyButton", "Apply").className("primary");
        });
    });
    return form.build();
}
```

This is illustrative, not an approved API. The exact builder should be settled after a small prototype tests nested layouts, compiler diagnostics, styles, and names. Prefer explicit typed methods and lambdas for nested content over a large generic DSL. Keep access to the resulting `Form` so callers can still use its getters, setters, and controller.

Reusable components could be ordinary functions that accept a parent builder and a namespace/prefix for stable object names:

```cpp
void addSearchField(ui::LayoutBuilder& parent, std::string_view prefix);
void addToolbar(ui::LayoutBuilder& parent, std::string_view prefix);
```

The first component milestones should be composition helpers for common forms, labeled fields, toolbars, and action rows. These should compose existing widgets and layouts; they should not introduce one-off rendering code. If a component needs custom painting or interaction that cannot be represented by current widgets, add an explicit custom-widget extension point later.

## What “convert to `.ui` and back” can mean

There are three distinct operations, with different guarantees:

| Operation | Feasibility | Recommended guarantee |
| --- | --- | --- |
| `.ui` → `Form` | Already supported for a subset | Import supported structure; report unsupported Qt properties and widgets as diagnostics. |
| `Form` → `.ui` | Feasible for the model subset | Export a valid Qt Designer file for representable widgets, layouts, values, sizing, icons, and menu/status structure. Report fields that cannot be represented. |
| `.ui` → generated C++ builder code | Feasible for the imported subset | Generate deterministic structural construction code from the normalized `Form`; keep callbacks in a separate application-owned file. |
| Arbitrary C++ builder source → `.ui` | Not generally feasible | C++ is executable and can branch, loop, call arbitrary code, and capture runtime values. Only a constrained declarative schema or a known code-generation format can be converted reliably. |

The best round-trip promise is therefore model-level, not source-level:

```text
Qt .ui ──import──> Form model <──build── C++ component/builder code
                     │
                     ├── ImGui renderer
                     ├── theme/style resolution
                     ├── FormController bindings
                     ├── Qt .ui exporter (supported subset)
                     └── C++ structural code generator (optional)
```

For supported data, tests can compare normalized `Form` structures after `.ui` → `Form` → `.ui` → `Form`. They should not require byte-for-byte XML equality: Qt Designer may reorder or normalize XML, and formatting/comments are not part of the current form model. If preserving unknown Qt properties or original XML becomes important, keep source metadata alongside the normalized model rather than pretending those properties round-trip through fields that do not exist.

## Keep application behavior separate

Lambdas and business logic belong to the C++ application, not to `.ui` XML. Continue binding behavior through `FormController`, with a convenience binding helper only if it improves usability:

```cpp
auto form = makePropertiesForm();
ui::FormController app(form);
app.clicks().onClick("applyButton", [&] {
    saveSettings(app.form().getText("nameEdit"));
});
```

This separation gives the designer a structural form to edit and serialize while the application retains compile-time checked C++ behavior. A generated C++ file can create the structure; a hand-maintained sibling source file can register callbacks. We should not silently serialize lambdas, function pointers, or application state into `.ui` files.

## Design constraints for a first builder

- The output is a regular `ui::Form`; there is one canonical widget tree.
- Object names remain unique and stable because imported forms, callbacks, tests, and generated source refer to them.
- Components expose their internal names or provide a predictable prefixing scheme so callers can bind callbacks to nested controls.
- Layout composition uses the current layout nodes, sizing, margins, spacing, and stretch values.
- Themes and style classes remain separate from construction and can be applied by builder modifiers or after construction.
- Builder construction does not create a window, ImGui context, Vulkan resources, or event queues.
- Callback registration is separate from structural construction and remains ordinary C++.
- Unsupported conversion is explicit through diagnostics, rather than silently dropping model content.
- A custom code-created component should eventually be exportable only if it has a declared structural representation; arbitrary draw callbacks are outside the initial `.ui` conversion contract.

## Proposed sequence

1. Prototype a fluent `FormBuilder`/`LayoutBuilder` wrapper over `Form` for nested layouts and basic controls. Build a core-only example and keep all current importer tests unchanged.
2. Extend it to express the existing properties form and compare normalized models against importing `properties.ui`. This provides parity testing before implementing file export.
3. Add reusable component helpers and a core-only example that binds controls through the unchanged `FormController` API.
4. Render a code-built form through the existing ImGui backend without requiring a `.ui` file or the Qt importer.
5. Implement `Form` → `.ui` export for the supported subset after model parity tests are in place. Keep callbacks outside the file format.
6. Generate deterministic structural C++ from imported `.ui` files for the builder-supported subset, similar to `uic` setup code. Keep callback registration application-owned and verify the generated form against the imported model.
7. Consider custom widget extension points only after standard composition proves insufficient. Do not add QML or a general-purpose scripting runtime as part of the MVP.

This path gives applications a code-first option now, creates a meaningful route toward reusable components, and keeps the visual designer and code-built forms on the same model. The first concrete implementation should be a small builder prototype; full bidirectional conversion should remain a separately scoped task.
