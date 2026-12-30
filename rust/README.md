# uipanel

Retained-mode UI panels on egui, with a builder, wrapper widgets and testing by
widget name. It follows the `UiPanel` design of wgpuRender, without that
application's model and commands.

```bash
cargo run --example demo
cargo run --example demo -- --test-plan tests/plans/settings.json
cargo run --example demo_window -- --test-plan tests/plans/demo_window.json
cargo test
```

## Parts of an application

| Part | What it is |
|---|---|
| Model | Your data. Controls read it on every frame. |
| Command | Your enum. Controls send it; `UiApp::update` is the only writer. |
| `UiPanel` | One panel: `build` declares rows with a `Builder`. One per file. |
| `PanelHost` | Keeps a panel's layout tree, open sections and chosen tabs. |
| `UiApp` | Owns the hosts and the model and places the panels. |
| `ShellApp` | Optional drawing under the panels with wgpu. |

`examples/demo` is a complete application to copy. `examples/demo_window` is
wgpuRender's Demo window, with the same widget names, in a floating window
(`UiFrame::window`, with a `WindowState` that your application holds). To use the library from
another folder:

```toml
[dependencies]
uipanel = { path = "../imguiQtui/rust" }
```

## A panel

```rust
pub struct RenderPanel;

impl UiPanel for RenderPanel {
    type Model = Model;
    type Command = Command;

    fn build(&mut self, layout: &mut UiLayoutTree<Model, Command>) {
        let mut column = Builder::root(layout, "render");
        column.field(
            "render.exposure",
            "Exposure",
            Control::slider_f32(-4.0..=4.0, |m: &Model| m.exposure, Command::SetExposure),
        );
    }
}
```

When rows depend on the model (lists, the selected item), override
`needs_rebuild`, keep what `build` needs and return `true` when it changed. Name
rows after a stable record key, not their position. See
`examples/demo/panels/items.rs`.

**Controls:** label, text from the model, muted, heading, divider, button,
checkbox, f32 and u32 sliders and drag numbers, text field, combo, color,
progress and custom. **Layout:** column, row, labelled field, table, tabs and
collapsible section. Any control takes `.enabled_if(..)`.

Panels do not call egui. A missing control gets a wrapper in `src/widgets.rs`
(report to the harness, then honor its value) and a constructor in
`src/control.rs`.

## Testing

```rust
let mut ui = UiSession::new(DemoApp::default());
ui.harness.set_bool("settings.visible", false);
assert_eq!(ui.run().unwrap(), [Command::SetVisible(false)]);
```

- Each frame takes one queued action. `step` runs one frame, `run` all of them.
- An action fails if no widget on screen has that name, or the widget is
  disabled or of another type. Two widgets with one name fail too.
- Assertions read what was drawn in the last frame.
- Named actions go through the wrapper, not the mouse. Use `pointer_click` to
  check that the real widget reacts.
- A widget scrolled out of view still counts as on screen.

The same actions can be written as [JSON test plans](docs/test-plans.md), which
run headless (`plan::run_headless`) or in the real window with screenshots.

## Not included yet

Menu bar, toolbar, resizable and docked windows, keyboard shortcuts, trees, code
editor, node graph, image viewer, recording, Rhai scripts and image comparison.
Loading Qt `.ui` files stays with the C++ side.
