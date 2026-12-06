# Qt Designer and imguiUi comparison

Status: **PASS**. Both previews use the same `assets/forms/properties.ui` file. Do not compare title bars or window decorations.

## Initial screenshots and adjustment

The user supplied `qtdesigner.png` (498 × 280 image pixels) and `imguiproperty.png` (493 × 280 image pixels) in the repository root. These show one approximate 480 × 240 content size, but content bounds and display scaling have not been measured precisely. They predate the current fixture adjustment and are retained as initial evidence, not final acceptance screenshots.

The screenshots show matching widget hierarchy and ordering, but Qt placed the title substantially lower and left a large vertical gap before the name row. The user preferred the compact ImGui arrangement. A Qt 5.15.3 offscreen Fusion-style geometry probe at 480 × 240 showed that the original form allocated 107 pixels of height to the title label. An expanding vertical spacer was added below the button row in the shared form; the same probe now allocates 21 pixels to the title label. The preview's additional ImGui window padding was also removed so the form's 12-pixel margins are not applied twice.

These changes were made after the initial screenshots; the revised pair below reflects the updated fixture.

## Revised screenshot pair

The user initially supplied `qt.png` (493 × 276 image pixels) and `imgui.png` (490 × 279 image pixels) after the bottom-spacer and padding adjustments. The user later replaced these with a larger, near-matched pair: current `qt.png` is 654 × 508 image pixels and `imgui.png` is 658 × 505 image pixels. Both show the title, name row, checked Visible control, and Apply/Reset buttons in the same order and compact arrangement. The outer image sizes differ by 4 pixels in width and 3 pixels in height. Approximate content bounds, estimated inside the visible window decorations, are 642 × 479 for Qt and 650 × 476 for ImGui; these are image pixels, not verified logical dimensions. Qt's text and controls are visibly larger than ImGui's, and the name input starts farther right in Qt. DPI, scaling and Qt style have not been established. These screenshots are tracked as README comparison assets.

## Matched content captures

Both applications displayed the current properties.ui and resized the same window from 640 × 320 to 480 × 240. The Qt images come from Qt Designer’s **Form → Preview** action using its offscreen platform, Fusion style, 100 logical DPI, and device pixel ratio 1. The ImGui images capture the X11 client window on WSL2 with VSG 1.1.14, vsgImGui 0.7.0, Dear ImGui 1.91.6, the default font and dark theme. ImGui measurements below are client pixels.

| Content size | Qt Designer | imguiUi | Name input width, Qt / ImGui |
|---|---|---|---|
| 480 × 240 | [Qt capture](qt-480.png) | [ImGui capture](imgui-480.png) | 397 / 420 px |
| 640 × 320 | [Qt capture](qt-640.png) | [ImGui capture](imgui-640.png) | 557 / 580 px |

The title, Name row, checked Visible control, and Apply/Reset row retain their order at both sizes. Both renderers place Apply 12 pixels from the left, leave 8 pixels between buttons, and end the input 12 pixels from the right. The input starts at x=71 in Qt and x=48 in ImGui because the Name label measures differently. Qt’s buttons are 80 pixels wide. ImGui sizes each button to its text and padding. All controls fit at both sizes. Shrinking by 160 pixels reduces the field width by exactly 160 in each renderer, while the buttons stay together and the bottom spacer absorbs the height change.

T22c records the user’s successful name edit, Visible toggle, Apply output and Reset to defaults. T16c and T22d3 record the disabled controls and editable sibling checks. These interaction checks and the matched captures complete T23.
