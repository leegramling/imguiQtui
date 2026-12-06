# Qt Designer and imguiUi comparison

Status: **partial**. Both previews use the same `assets/forms/properties.ui` file. Do not compare title bars or window decorations.

## Initial screenshots and adjustment

The user supplied `qtdesigner.png` (498 × 280 image pixels) and `imguiproperty.png` (493 × 280 image pixels) in the repository root. These show one approximate 480 × 240 content size, but content bounds and display scaling have not been measured precisely. They predate the current fixture adjustment and are retained as initial evidence, not final acceptance screenshots.

The screenshots show matching widget hierarchy and ordering, but Qt placed the title substantially lower and left a large vertical gap before the name row. The user preferred the compact ImGui arrangement. A Qt 5.15.3 offscreen Fusion-style geometry probe at 480 × 240 showed that the original form allocated 107 pixels of height to the title label. An expanding vertical spacer was added below the button row in the shared form; the same probe now allocates 21 pixels to the title label. The preview's additional ImGui window padding was also removed so the form's 12-pixel margins are not applied twice.

These changes were made after the initial screenshots; the revised pair below reflects the updated fixture.

## Revised screenshot pair

The user initially supplied `qt.png` (493 × 276 image pixels) and `imgui.png` (490 × 279 image pixels) after the bottom-spacer and padding adjustments. The user later replaced these with a larger, near-matched pair: current `qt.png` is 654 × 508 image pixels and `imgui.png` is 658 × 505 image pixels. Both show the title, name row, checked Visible control, and Apply/Reset buttons in the same order and compact arrangement. The outer image sizes differ by 4 pixels in width and 3 pixels in height. Approximate content bounds, estimated inside the visible window decorations, are 642 × 479 for Qt and 650 × 476 for ImGui; these are image pixels, not verified logical dimensions. Qt's text and controls are visibly larger than ImGui's, and the name input starts farther right in Qt. DPI, scaling and Qt style have not been established. These screenshots are tracked as README comparison assets.

The earlier small-size pair is documented above; this updated pair provides evidence at a larger, approximately matched outer size. The original small-size image files have been replaced. Logical content bounds, DPI/style details and remaining interaction/resize checks are outstanding.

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
| Approximately 480 × 240 | Exact content bounds pending | Exact content bounds pending | Earlier revised pair: `qt.png` (493 × 276), `imgui.png` (490 × 279); files since overwritten |
| Larger resized window | Approx. 642 × 479 image pixels inside decorations | Approx. 650 × 476 image pixels inside decorations | Current `qt.png` (654 × 508), `imgui.png` (658 × 505); near-matched outer sizes |

| Check | Result and observations |
|---|---|
| Hierarchy, text and ordering | Both screenshot pairs show the same controls, text and order |
| Nested rows and columns | Both pairs show the same name and button rows |
| Margins and gaps (target within 2 logical pixels where both toolkits can honor them) | Left margins appear close; exact logical measurements pending |
| Relative widths and spacer behavior | Name fields span most available width in both current screenshots; exact ratios not measured |
| Clipping and resize behavior | Larger windows show no obvious clipping; comparative resize behavior not verified |
| Typing and checkbox toggle | Pending |
| Apply and Reset callbacks | Pending; prior T22c interaction confirmed by user, repeat for this comparison |
| Disabled controls and enabled sibling | Pending; prior T16c interaction confirmed by user, repeat for this comparison |

Record any differences due to fonts, toolkit-native control sizes, style or layout defects, and note unresolved deviations. No pixel-perfect comparison is required.
