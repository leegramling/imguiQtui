# Test plan format

A plan is a JSON file of steps that name widgets. It contains nothing specific
to Rust or egui, and the C++ ImGui library runs the same files (see the root
README for where it differs).

```json
{
  "name": "settings",
  "window_size": [1100, 700],
  "output_dir": "test-results/settings",
  "steps": [
    { "event": "set_text", "target": "settings.title", "value": "Kitchen" },
    { "event": "assert_text", "target": "settings.title", "value": "Kitchen" },
    { "event": "capture", "name": "titled" }
  ]
}
```

`window_size` (points) and `output_dir` may be left out. Unknown fields are
errors.

| Event | Fields | Fits |
|---|---|---|
| `click` | `target` | buttons, tabs, section headers |
| `set_bool` | `target`, `value` | checkbox |
| `set_u32` | `target`, `value` | u32 slider or drag number |
| `set_f32` | `target`, `value` | f32 slider or drag number |
| `set_text` | `target`, `value` | text field, combo |
| `set_color` | `target`, `value` (three numbers, linear) | color |
| `pointer_click` | `target` | any widget, with the real pointer |
| `type_text` | `text` | the field that has the keyboard |
| `wait_frames` | `count` | |
| `assert_bool`, `assert_u32`, `assert_f32`, `assert_text` | `target`, `value` | |
| `assert_exists`, `assert_missing` | `target` | |
| `capture` | `name` | saves `<name>.png`; skipped headless |

`result.json` in the output folder holds `name`, `passed`, `failed_step`
(from 1), `message`, `captures` and `skipped_captures`.

## Rules another implementation must keep

1. A widget's name is chosen by the application and is unique on screen.
2. One action per frame, then one more frame before the next step, so that the
   model's answer is visible.
3. An action that no widget takes fails the step, as does one on a disabled
   widget or a widget of another type.
4. Scripted slider and drag values are kept within the widget's range. A combo
   value must be one of its choices.
5. `assert_text` also reads labels and progress text. `assert_f32` allows a
   difference of 0.0001.
6. While a plan runs in a window, the user's pointer and keys are ignored.
