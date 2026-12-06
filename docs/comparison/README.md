# Qt Designer and imguiUi comparison

Status: **pending updated screenshots and measurements**. Both previews must use the same `assets/forms/properties.ui` file. Do not compare title bars or window decorations.

## Initial screenshots and adjustment

The user supplied `qtdesigner.png` (498 × 280 image pixels) and `imguiproperty.png` (493 × 280 image pixels) in the repository root. These show one approximate 480 × 240 content size, but content bounds and display scaling have not been measured precisely. They predate the current fixture adjustment and are retained as initial evidence, not final acceptance screenshots.

The screenshots show matching widget hierarchy and ordering, but Qt placed the title substantially lower and left a large vertical gap before the name row. The user preferred the compact ImGui arrangement. A Qt 5.15.3 offscreen Fusion-style geometry probe at 480 × 240 showed that the original form allocated 107 pixels of height to the title label. An expanding vertical spacer was added below the button row in the shared form; the same probe now allocates 21 pixels to the title label. The preview's additional ImGui window padding was also removed so the form's 12-pixel margins are not applied twice.

These changes were made after the initial screenshots; the revised pair below reflects the updated fixture.

## Revised screenshot pair

The user supplied `qt.png` (493 × 276 image pixels) and `imgui.png` (490 × 279 image pixels) after the bottom-spacer and padding adjustments. Both show the title, name row, checked Visible control, and Apply/Reset buttons in the same order and compact arrangement. Their left margins appear close in the screenshots. Qt's text and controls are visibly larger than ImGui's, and the name input starts farther right in Qt; these toolkit/font metric differences require measurement before the comparison can pass. Image pixel dimensions include window decorations, and exact logical content bounds, DPI and scaling have not been established. The user-supplied originals remain in the repository root.

This is one screenshot pair, not evidence of both required comparison sizes. A second-size pair and measured bounds remain outstanding.

## Environment

- Platform: Linux 6.18.58.1-microsoft-standard-WSL2, x86_64; X display `:0`.
- Qt: 5.15.3 (`libqt5core5a` 5.15.3+dfsg-2ubuntu0.2); Designer tools 5.15.3-1.
- VSG: 1.1.14; vsgImGui: 0.7.0; Dear ImGui: 1.91.6.
- Qt style: **record during comparison**.
- ImGui: dark preview theme and default ImGui font, unless changed; record any changes.
- DPI and scaling: **record during comparison**.
- Root geometry requests 480 × 240; actual logical content bounds depend on the window manager and scaling and must be recorded below.

## Capture procedure

1. Open `assets/forms/properties.ui` in Qt5 Designer and choose **Form → Preview**.
2. Run `./build/imguiUi --ui assets/forms/properties.ui` from the repository root.
3. Capture both previews near 480 × 240 logical content size and again near 640 × 320. Resize each preview as closely as practical; record the actual content dimensions, not just outer window dimensions. Capture each full window if cropping is inconvenient; crop or compare content regions separately.
4. Save the original screenshots in this directory as `qt-480.png`, `imgui-480.png`, `qt-640.png`, and `imgui-640.png`. Record any nonstandard names and actual dimensions. A paired side-by-side image is optional if the four originals are available.
5. In `imguiUi`, edit the name, toggle Visible, click Apply and Reset, and verify output and restored defaults. Check disabled behavior separately with `tests/fixtures/enabled.ui` and `tests/fixtures/enabled_root_disabled.ui`.

## Evidence to fill in

| Target content size | Qt actual content bounds | ImGui actual content bounds | Screenshots |
|---|---|---|---|
| Approximately 480 × 240 | Exact content bounds pending | Exact content bounds pending | Revised pair: `qt.png`, `imgui.png` |
| 640 × 320 | Pending | Pending | Pending |

| Check | Result and observations |
|---|---|
| Hierarchy, text and ordering | Revised screenshots show the same controls, text and order at one size |
| Nested rows and columns | Revised screenshots show the same name and button rows at one size |
| Margins and gaps (target within 2 logical pixels where both toolkits can honor them) | Left margins appear close after adjustment; exact measurement and second size pending |
| Relative widths and spacer behavior | Pending |
| Clipping and resize behavior | Pending |
| Typing and checkbox toggle | Pending |
| Apply and Reset callbacks | Pending; prior T22c interaction confirmed by user, repeat for this comparison |
| Disabled controls and enabled sibling | Pending; prior T16c interaction confirmed by user, repeat for this comparison |

Record any differences due to fonts, toolkit-native control sizes, style or layout defects, and note unresolved deviations. No pixel-perfect comparison is required.
