# task.md — smallest-step execution ledger

Status values: NOT STARTED / IN PROGRESS / PASS / PARTIAL / BLOCKED. Execute one task per Codex invocation, in dependency order. Tests must be run, not merely written. A blocked manual check remains blocked. Suggested file paths may be adapted and recorded. Default build commands (adapt to actual generator/configuration): `cmake -S . -B build`, `cmake --build build --config Debug`, `ctest --test-dir build -C Debug --output-on-failure`. For headless testing, provide a documented option to disable the preview target.

The VSG/vsgImGui test and preview application executable and CMake target are named `imguiUi`. Inspect the existing sibling dependency checkout at `../vsg_deps` before choosing or acquiring dependencies; its installation prefix is `../vsg_deps/install`. Use the pinned TinyXML-2 submodule at `externals/tinyxml2` for XML parsing; initialize it with `git submodule update --init --recursive` after cloning.

If a task contains more than one independently testable change, split it before coding. Preserve dependency references. Completion answer is filled in by Codex after execution, not pre-approved.

## T00 — Inventory repository and verify dependency integration

**Status:** PASS  
**Depends on:** None

**Goal:** Inventory repository and verify dependency integration.

**Notes:** Inspect `../vsg_deps`, including its `install` prefix, CMake package configurations, headers, libraries, source checkouts and examples. Check VSG, vsgImGui, Dear ImGui and any XML parser needed by the plan; record what is available, versions, compatibility and missing dependencies without assuming a library is usable merely because it exists. Record how to configure against the prefix (for example, `CMAKE_PREFIX_PATH`), build commands, native VSG window and surface lifecycle, vsgImGui API and ownership. Do not install or modify dependencies during this inspection.

**Questions:** Which native VSG window/viewer and vsgImGui APIs are available in the installed versions?

**Files:** `docs/integration.md`, `task.md`

**Completion tests:** Record git status, tool/dependency versions and paths, relevant CMake targets and upstream example/API references, missing dependencies, and a concrete `imguiUi` smoke-test command. No source changes.

**Completion answer (fill after work):**
- Result and evidence: Inspected sibling VSG/vsgImGui sources, installed packages and examples; documented versions, integration ownership, missing XML parser and prospective `imguiUi` smoke test in `docs/integration.md`.
- Commands and test results: `git status --short --untracked-files=all`; `cmake --version`; `c++ --version`; `pkg-config --modversion vulkan`; `pkg-config --modversion pugixml` (not found); `ldconfig -p`; source/header/package inspection with `rg` and `sed`; source checkout `git describe --tags --always --dirty`. A temporary consumer configured with `cmake -S /tmp/imguiui-t00-probe -B /tmp/imguiui-t00-probe/build -DCMAKE_PREFIX_PATH=/home/lgramling/dev/vsg_deps/install`, built with `cmake --build /tmp/imguiui-t00-probe/build`, and ran with `/tmp/imguiui-t00-probe/build/dependency_probe`: all passed, output `1.91.6`.
- Actual files changed: `docs/integration.md`, `task.md` (temporary probe under `/tmp`).
- Questions resolved / decisions / blockers: VSG 1.1.14 and vsgImGui 0.7.0 CMake targets link successfully; the local example and implementation identify native window, frame, context and event APIs. Pugixml was not found by the checks performed; resolve at T05. Rendering, framebuffer scale and GUI operation remain unverified until their respective tasks.
- Was the smallest step taken to complete the goal? Yes; inventory and a minimal external link probe establish availability without implementing application functionality.
- Remaining work: T01; later tasks verify actual GUI integration. TinyXML-2 was subsequently selected and added as a submodule for T05.

---

## T01 — Create headless core build and test target

**Status:** PASS  
**Depends on:** T00

**Goal:** Create headless core build and test target.

**Notes:** Reuse existing CMake and tests; no graphics linkage.

**Questions:** Which existing test framework is available?

**Files:** `CMakeLists.txt`, `tests/core_smoke.cpp`

**Completion tests:** Configure/build core and run CTest; one smoke test passes without Qt or GPU.

**Completion answer (fill after work):**
- Result and evidence: Created a C++20 static core target and a minimal CTest executable; no graphics, Qt, or XML dependency is configured or linked. The core is intentionally empty until T04.
- Commands and test results: `cmake -S . -B build -DDESIGNERUI_BUILD_PREVIEW=OFF`, `cmake --build build`, and `ctest --test-dir build --output-on-failure` all passed; 1/1 test passed without a window or GPU.
- Actual files changed: `CMakeLists.txt`, `src/core/core.cpp`, `tests/core_smoke.cpp`, `docs/integration.md`, `task.md`.
- Questions resolved / decisions / blockers: No existing project test framework was present; use a minimal executable and CTest. Preview defaults off and explicitly reports unavailable if enabled before T02.
- Was the smallest step taken to complete the goal? Yes; the smoke test checks that the core target builds and links without introducing application behavior.
- Remaining work: T02 creates the `imguiUi` native window; T04 introduces core form behavior.

---

## T02 — Open a native VSG Vulkan window

**Status:** PASS  
**Depends on:** T00

**Goal:** Open a native VSG Vulkan window in the `imguiUi` application.

**Notes:** Create the `imguiUi` executable/CMake target using vsg::Window and vsg::Viewer following a verified upstream example; VSG owns rendering and window lifecycle. No ImGui yet. No GLFW dependency.

**Questions:** How does native VSG manage the window, surface, resize and teardown?

**Files:** `examples/preview/`, `CMakeLists.txt`

**Completion tests:** Manual: clear-color VSG frame appears in native VSG window, resize and close cleanly; validation errors absent if layers available.

**Completion answer (fill after work):**
- Result and evidence: Implemented the `imguiUi` VSG window and clear-only render graph. The user confirmed that the solid-color window appears, resizes vertically and horizontally, and closes normally.
- Commands and test results: `cmake -S . -B build -DDESIGNERUI_BUILD_PREVIEW=ON -DCMAKE_PREFIX_PATH=/home/lgramling/dev/vsg_deps/install`, `cmake --build build`, and `ctest --test-dir build --output-on-failure` passed (1/1 test). `timeout 10s ./build/imguiUi` produced no output and ended with timeout status 124; the process was terminated rather than closed normally. `ls /usr/share/vulkan/explicit_layer.d` did not list the Khronos validation layer.
- Actual files changed: `CMakeLists.txt`, `examples/preview/main.cpp`, `docs/integration.md`, `task.md`.
- Questions resolved / decisions / blockers: VSG owns the native window, surface and swapchain; its render graph handles resize. The user performed the visual and interactive check. Khronos validation layers were not found in the inspected directory, so validation-layer output was not checked.
- Was the smallest step taken to complete the goal? Yes; the target uses the installed VSG APIs and a clear-only graph without ImGui or additional dependencies.
- Remaining work: T03 adds the vsgImGui integration. Validation-layer checking remains available when the Khronos layer is installed.

---

## T03 — Render one native ImGui button in VSG demo

**Status:** PASS  
**Depends on:** T02

**Goal:** Render one native ImGui button in VSG demo.

**Notes:** Use compatible vsgImGui; exactly one context and frame lifecycle.

**Questions:** How are input capture and framebuffer scale routed?

**Files:** `examples/preview/`

**Completion tests:** Manual: button renders and click increments counter once; resize and keyboard input work; no duplicate event delivery.

**Completion answer (fill after work):**
- Result and evidence: Added one vsgImGui renderer and event handler, an increment button and a text field for checking keyboard input. The user confirmed the button renders, increments once per click, keyboard input works, and the UI remains usable after resizing.
- Commands and test results: `cmake -S . -B build -DDESIGNERUI_BUILD_PREVIEW=ON -DCMAKE_PREFIX_PATH=/home/lgramling/dev/vsg_deps/install`, `cmake --build build`, and `ctest --test-dir build --output-on-failure` all passed; 1/1 headless test passed. No interactive test was run in this session.
- Actual files changed: `CMakeLists.txt`, `examples/preview/main.cpp`, `task.md`.
- Questions resolved / decisions / blockers: `RenderImGui` owns the ImGui context and frame lifecycle; `SendEventsToImGui` forwards input before the close handler. The installed handler updates display size but does not explicitly set framebuffer scale; high-DPI behavior remains unverified. The user observed no duplicate click delivery during the interaction check.
- Was the smallest step taken to complete the goal? Yes; the text field provides a direct keyboard-input check alongside the required button, without adding application architecture.
- Remaining work: T04 adds the core form. Confirm high-DPI scaling if needed on a scaled display.

---

## T04 — Add value-based form and stable widget IDs

**Status:** PASS  
**Depends on:** T01

**Goal:** Add value-based form and stable widget IDs.

**Notes:** Only container and label data initially; no renderer.

**Questions:** How are duplicate names rejected?

**Files:** `include/ui/Form.hpp`, `src/core/`, `tests/`

**Completion tests:** Test root/child order, lookup, duplicate names and unknown ID handling.

**Completion answer (fill after work):**
- Result and evidence: Added a vector-backed form with index IDs, ordered container children, labels and name lookup. Tests cover root/child order, values, missing names, duplicates, invalid IDs, invalid parents and stable IDs after growth.
- Commands and test results: `cmake -S . -B build -DDESIGNERUI_BUILD_PREVIEW=ON -DCMAKE_PREFIX_PATH=/home/lgramling/dev/vsg_deps/install`, `cmake --build build`, `ctest --test-dir build --output-on-failure`; `cmake -S . -B /tmp/imguiui-headless-t04 -DDESIGNERUI_BUILD_PREVIEW=OFF`, `cmake --build /tmp/imguiui-headless-t04`, `ctest --test-dir /tmp/imguiui-headless-t04 --output-on-failure`. Both builds and both tests in each configuration passed.
- Actual files changed: `CMakeLists.txt`, `include/ui/Form.hpp`, `src/core/Form.cpp`, `src/core/core.cpp` (removed empty placeholder), `tests/form_test.cpp`, `task.md`.
- Questions resolved / decisions / blockers: Duplicate names throw `std::invalid_argument`; invalid IDs throw `std::out_of_range`, and missing names return an empty optional. IDs are stable indices; references to widget data can be invalidated when the form grows.
- Was the smallest step taken to complete the goal? Yes; only container/label values and append-only structure were added, with no renderer or importer.
- Remaining work: T05 imports a label from Qt XML.

---

## T05 — Import one QLabel from Qt5 XML

**Status:** PASS  
**Depends on:** T04

**Goal:** Import one QLabel from Qt5 XML.

**Notes:** Use TinyXML-2 from `externals/tinyxml2`; integrate its CMake target and validate root and text. Initialize the submodule if needed.

**Questions:** How are XML diagnostics represented?

**Files:** `src/importers/qt5/`, `assets/forms/label.ui`, `tests/`

**Completion tests:** Parse fixture; verify name/text; malformed XML and missing file fail with diagnostics.

**Completion answer (fill after work):**
- Result and evidence: Added the TinyXML-2-backed importer and a Designer-format fixture with a QWidget root and one named QLabel. The test verifies the root, child order, name and text, and checks diagnostics for malformed XML and a missing file.
- Commands and test results: `cmake -S . -B build -DDESIGNERUI_BUILD_PREVIEW=ON -DCMAKE_PREFIX_PATH=/home/lgramling/dev/vsg_deps/install`, `cmake --build build`, `ctest --test-dir build --output-on-failure`; `cmake -S . -B /tmp/imguiui-headless-t04 -DDESIGNERUI_BUILD_PREVIEW=OFF`, `cmake --build /tmp/imguiui-headless-t04`, `ctest --test-dir /tmp/imguiui-headless-t04 --output-on-failure`. Both configurations built and passed 3/3 tests.
- Actual files changed: `CMakeLists.txt`, `include/ui/Qt5Import.hpp`, `src/importers/qt5/Import.cpp`, `assets/forms/label.ui`, `tests/fixtures/malformed.ui`, `tests/qt5_import_test.cpp`, `task.md`.
- Questions resolved / decisions / blockers: Import failures throw `std::runtime_error` with filename, severity and detail. The importer deliberately accepts only the single-label subset at this step and rejects unsupported structures; richer diagnostics and feature coverage remain later work. The fixture has not been checked manually in Qt Designer.
- Was the smallest step taken to complete the goal? Yes; XML parsing lives in a separate target and handles the single-label fixture and required failure cases without graphics or Qt runtime linkage.
- Remaining work: T06 renders the imported label; later importer tasks expand the supported subset.

---

## T06 — Render imported label

**Status:** PASS  
**Depends on:** T03,T05

**Goal:** Render imported label.

**Notes:** Wrapper uses stable ID and TextUnformatted; no hardcoded label.

**Questions:** Where is render context passed?

**Files:** `src/backends/imgui/`, `examples/preview/`

**Completion tests:** Manual: --ui label.ui draws its text; changing XML changes display without recompilation.

**Completion answer (fill after work):**
- Result and evidence: `imguiUi --ui <path>` imports the form and renders its label with `TextUnformatted` and an ID derived from its stable widget index. The user confirmed that the original and modified XML display their respective label text without recompilation.
- Commands and test results: `cmake --build build` and `ctest --test-dir build --output-on-failure` passed (3/3 tests). `./build/imguiUi --ui /tmp/imguiui-no-such-file.ui` exited 1 with the filename and XML error. Created a modified fixture with `sed 's/Hello from Designer/Changed without recompiling/' assets/forms/label.ui > /tmp/imguiui-label-changed.ui` for the manual check.
- Actual files changed: `CMakeLists.txt`, `examples/preview/main.cpp`, `src/backends/imgui/Draw.hpp`, `src/backends/imgui/Draw.cpp`, `task.md`.
- Questions resolved / decisions / blockers: The render callback receives the imported form by reference; vsgImGui supplies the active frame/context. The current renderer handles the single-label subset supported by T05; general traversal comes with later layout work.
- Was the smallest step taken to complete the goal? Yes; the renderer draws imported data without adding layout or other widget support.
- Remaining work: T07 imports vertical layouts.

---

## T07a — Represent a vertical layout

**Status:** PASS  
**Depends on:** T05

**Goal:** Represent a vertical layout and its ordered children, margins and spacing in the form.

**Notes:** Add only the core value model; XML import is T07b. Use zero margins and spacing as deterministic fallback values until import supplies explicit values or layout defaults.

**Questions:** What defaults apply when properties omitted?

**Files:** `include/ui/Form.hpp`, `src/core/`, `tests/`

**Completion tests:** Test two ordered children, explicit margins and spacing, fallback defaults, invalid parents and stable IDs.

**Completion answer (fill after work):**
- Result and evidence: Added a vertical layout value with ordered children, margins and spacing; tests cover explicit and zero defaults, invalid parents and negative spacing, and existing stable-ID behavior.
- Commands and test results: `cmake --build build` and `ctest --test-dir build --output-on-failure`; `cmake --build /tmp/imguiui-headless-t04` and `ctest --test-dir /tmp/imguiui-headless-t04 --output-on-failure`. Both configurations built and passed 3/3 tests.
- Actual files changed: `include/ui/Form.hpp`, `src/core/Form.cpp`, `tests/form_test.cpp`, `task.md`.
- Questions resolved / decisions / blockers: Unspecified core margins and spacing default to zero; these are deterministic fallbacks, not claims about Qt style defaults. Negative values are rejected. T07b handles XML defaults.
- Was the smallest step taken to complete the goal? Yes; this adds only the data needed for the next importer step, without parsing or layout calculation.
- Remaining work: T07b imports vertical layouts.

---

## T07b — Import vertical layout

**Status:** PASS  
**Depends on:** T07a,T05

**Goal:** Import a Qt vertical layout with ordered labels, margins and spacing.

**Notes:** Apply explicit properties and supported `layoutdefault` values; use documented core fallback where omitted. Keep unsupported structures diagnostic.

**Questions:** How should malformed or unsupported layout properties be reported?

**Files:** `src/importers/qt5/`, `tests/`, `assets/forms/`

**Completion tests:** Import two ordered labels; test explicit margins and spacing, `layoutdefault`, fallback defaults and malformed input.

**Completion answer (fill after work):**
- Result and evidence: Imported QVBoxLayout items in order, with explicit margins and spacing, `layoutdefault` values and zero fallback. Tests exercise two labels, override precedence, defaults, and malformed spacing.
- Commands and test results: `cmake --build build` and `ctest --test-dir build --output-on-failure`; `cmake --build /tmp/imguiui-headless-t04` and `ctest --test-dir /tmp/imguiui-headless-t04 --output-on-failure`. Both passed 3/3 tests. `./build/imguiUi --ui tests/fixtures/vertical_explicit.ui` exited 1 with the expected message that layout rendering is not yet supported.
- Actual files changed: `CMakeLists.txt`, `src/importers/qt5/Import.cpp`, `examples/preview/main.cpp`, `tests/qt5_import_test.cpp`, `tests/fixtures/vertical_explicit.ui`, `tests/fixtures/vertical_default.ui`, `tests/fixtures/vertical_fallback.ui`, `tests/fixtures/vertical_invalid.ui`, `task.md`.
- Questions resolved / decisions / blockers: Invalid layout values report filename, layout name and property. Explicit margins and spacing override `layoutdefault`; absent values use zero as a deterministic fallback, which may differ from Qt style defaults. The preview rejects layout rendering until T11 instead of attempting to draw an unsupported value.
- Was the smallest step taken to complete the goal? Yes; only vertical layout import and its required diagnostics were added, without geometry or rendering.
- Remaining work: T08 measures and arranges vertical layouts.

---

## T08a — Measure vertical layout

**Status:** PASS  
**Depends on:** T07b

**Goal:** Measure a vertical layout using injected label metrics.

**Notes:** Measure bottom-up using synthetic leaf metrics; arrangement and overflow are T08b. Keep geometry independent of GPU.

**Questions:** How are margins, spacing and empty layouts measured?

**Files:** `include/ui/Layout.hpp`, `src/layout/`, `tests/`

**Completion tests:** Assert exact measured dimensions for two labels, margins, gap and an empty layout; validate leaf metric inputs.

**Completion answer (fill after work):**
- Result and evidence: Added GPU-independent measurement for a vertical layout of labels using injected metrics. Tests cover two labels, margins, spacing, empty layout, invalid metrics and incorrect layout type.
- Commands and test results: `cmake --build build`, `ctest --test-dir build --output-on-failure`, `cmake --build /tmp/imguiui-headless-t04`, and `ctest --test-dir /tmp/imguiui-headless-t04 --output-on-failure` all passed; 4/4 tests passed in each configuration.
- Actual files changed: `CMakeLists.txt`, `include/ui/Layout.hpp`, `src/layout/Layout.cpp`, `tests/layout_test.cpp`, `task.md`.
- Questions resolved / decisions / blockers: Width is widest child plus horizontal margins; height is the sum of child heights, intervening gaps and vertical margins. Empty layouts measure their margins only. Metrics must be finite and nonnegative; nested layout measurement is deferred to T10.
- Was the smallest step taken to complete the goal? Yes; measurement is independently tested without adding arrangement or rendering.
- Remaining work: T08b arranges rectangles and reports overflow.

---

## T08b — Arrange vertical layout

**Status:** PASS  
**Depends on:** T08a

**Goal:** Arrange vertical layout children into rectangles using measured sizes.

**Notes:** Clamp negative available sizes; report overflow and clip when minima exceed available space.

**Questions:** How is overflow reported?

**Files:** `include/ui/Layout.hpp`, `src/layout/`, `tests/`

**Completion tests:** Assert exact rectangles for two labels, margins, gap and undersized container; no negative extent.

**Completion answer (fill after work):**
- Result and evidence: Added vertical child rectangles with content-area clipping and an overflow flag. Tests cover exact positions, margins, spacing, undersized and negative bounds, and invalid input.
- Commands and test results: `cmake --build build`, `ctest --test-dir build --output-on-failure`, `cmake --build /tmp/imguiui-headless-t04`, and `ctest --test-dir /tmp/imguiui-headless-t04 --output-on-failure` all passed; 4/4 tests passed in each configuration.
- Actual files changed: `include/ui/Layout.hpp`, `src/layout/Layout.cpp`, `tests/layout_test.cpp`, `task.md`.
- Questions resolved / decisions / blockers: Overflow is true when the measured size exceeds the clamped bounds; child rectangles are clipped to the content area, with nonnegative sizes. Children receive the content width and measured height. Nested layouts and more advanced sizing remain for later tasks.
- Was the smallest step taken to complete the goal? Yes; arrangement builds on the existing measurement and stays independent of the renderer.
- Remaining work: T09 imports horizontal and nested layouts.

---

## T09a — Represent horizontal layouts

**Status:** PASS  
**Depends on:** T07b

**Goal:** Represent horizontal layouts and nested layout children in the form.

**Notes:** Add the core row value and allow rows and columns as parents. XML import is T09b; geometry remains T10.

**Questions:** How are horizontal and vertical layout values represented consistently?

**Files:** `include/ui/Form.hpp`, `src/core/`, `tests/`

**Completion tests:** Test nested row inside column, ordered IDs, margins, spacing, invalid parents and negative sizes.

**Completion answer (fill after work):**
- Result and evidence: Added horizontal layout values with ordered children, margins and spacing. Tests cover a row nested in a column, a column nested in a row, invalid parents and negative margins.
- Commands and test results: `cmake --build build`, `ctest --test-dir build --output-on-failure`, `cmake --build /tmp/imguiui-headless-t04`, and `ctest --test-dir /tmp/imguiui-headless-t04 --output-on-failure` passed; 4/4 tests passed in each configuration.
- Actual files changed: `include/ui/Form.hpp`, `src/core/Form.cpp`, `tests/form_test.cpp`, `task.md`.
- Questions resolved / decisions / blockers: Rows mirror columns and share validation of nonnegative margins and spacing; both accept ordered children. XML import and geometry remain separate steps.
- Was the smallest step taken to complete the goal? Yes; this adds only the form model needed for nested layout import.
- Remaining work: T09b imports horizontal and nested layouts.

---

## T09b — Import horizontal and nested layouts

**Status:** PASS  
**Depends on:** T09a,T07b

**Goal:** Import horizontal and recursively nested layouts.

**Notes:** Preserve item order and existing layout property/default handling.

**Questions:** How is invalid nesting diagnosed?

**Files:** `src/importers/qt5/`, `tests/`

**Completion tests:** Test nested row inside column, ordered IDs and invalid layout item diagnostics.

**Completion answer (fill after work):**
- Result and evidence: The importer now recursively handles QHBoxLayout and QVBoxLayout items, preserving order and layout properties. Tests cover a row inside a column and a malformed item containing multiple widgets.
- Commands and test results: `cmake --build build`, `ctest --test-dir build --output-on-failure`, `cmake --build /tmp/imguiui-headless-t04`, and `ctest --test-dir /tmp/imguiui-headless-t04 --output-on-failure` passed; 4/4 tests passed in each configuration.
- Actual files changed: `src/importers/qt5/Import.cpp`, `tests/qt5_import_test.cpp`, `tests/fixtures/nested_layout.ui`, `tests/fixtures/nested_invalid.ui`, `task.md`.
- Questions resolved / decisions / blockers: Invalid layout items report the file and containing layout; layout properties and defaults use the same rules for rows and columns. Rendering nested layouts remains deferred to T11.
- Was the smallest step taken to complete the goal? Yes; this extends the existing importer without implementing layout geometry or rendering.
- Remaining work: T10 arranges horizontal and nested layouts.

---

## T10a — Measure horizontal and nested layouts

**Status:** PASS  
**Depends on:** T08b,T09b

**Goal:** Measure horizontal and nested layouts using injected leaf metrics.

**Notes:** Measure rows and columns bottom-up; arrangement remains T10b.

**Questions:** How do row and column measurements combine child sizes?

**Files:** `src/layout/`, `tests/`

**Completion tests:** Assert exact measurements for nested rows and columns with synthetic metrics, margins and spacing.

**Completion answer (fill after work):**
- Result and evidence: Added bottom-up measurement of nested rows and columns using injected label metrics; tests assert exact sizes, margins and gaps.
- Commands and test results: `cmake --build build`, `ctest --test-dir build --output-on-failure`, `cmake --build /tmp/imguiui-headless-t04`, and `ctest --test-dir /tmp/imguiui-headless-t04 --output-on-failure` passed; 4/4 tests passed in each configuration.
- Actual files changed: `include/ui/Layout.hpp`, `src/layout/Layout.cpp`, `tests/layout_test.cpp`, `task.md`.
- Questions resolved / decisions / blockers: A layout sums child sizes and gaps along its axis, takes the maximum across the other axis, and adds margins. The previous single-column API remains available until arrangement is generalized.
- Was the smallest step taken to complete the goal? Yes; this adds and tests measurement without changing arrangement or rendering.
- Remaining work: T10b arranges nested layouts.

---

## T10b — Arrange horizontal and nested layouts

**Status:** PASS  
**Depends on:** T10a,T08b

**Goal:** Arrange horizontal and nested layouts using measured sizes.

**Notes:** Reuse vertical algorithm where sensible; clip and report overflow.

**Questions:** How are cross-axis preferred sizes handled?

**Files:** `src/layout/`, `tests/`

**Completion tests:** Assert exact nested rectangles with synthetic metrics; repeat after container resize.

**Completion answer (fill after work):**
- Result and evidence: Added recursive arrangement for rows and columns, returning ordered descendant rectangles and overflow. Tests assert exact nested positions at two sizes and clipping in an undersized container.
- Commands and test results: `cmake --build build`, `ctest --test-dir build --output-on-failure`, `cmake --build /tmp/imguiui-headless-t04`, and `ctest --test-dir /tmp/imguiui-headless-t04 --output-on-failure` passed; 4/4 tests passed in each configuration.
- Actual files changed: `include/ui/Layout.hpp`, `src/layout/Layout.cpp`, `tests/layout_test.cpp`, `task.md`.
- Questions resolved / decisions / blockers: Children use measured size along the layout axis and fill available cross-axis space. Bounds are clipped and overflow is reported; extra space allocation and size policies remain T17.
- Was the smallest step taken to complete the goal? Yes; arrangement uses existing measurements and adds no renderer or size-policy behavior.
- Remaining work: T11 draws nested imported layouts.

---

## T11 — Draw nested imported layouts

**Status:** PASS  
**Depends on:** T06,T10b

**Goal:** Draw nested imported layouts.

**Notes:** Use assigned rectangles, matching ImGui metrics and content origin.

**Questions:** Which wrapper sizes are controllable?

**Files:** `src/backends/imgui/`, `examples/preview/`

**Completion tests:** Manual: nested label form has correct row/column order, gaps and resize behavior; compare Qt preview.

**Completion answer (fill after work):**
- Result and evidence: Nested layouts use ImGui text metrics and arranged, clipped rectangles; the preview fills the native window so resizing changes available content. The user confirmed that the nested form in Qt Designer Preview and imguiUi looks the same in the requested order, gap and resize comparison.
- Commands and test results: `cmake --build build`, `ctest --test-dir build --output-on-failure`, `cmake --build /tmp/imguiui-headless-t04`, and `ctest --test-dir /tmp/imguiui-headless-t04 --output-on-failure` passed; 4/4 tests passed in each configuration. Fixture metadata was updated afterward; `ctest --test-dir build --output-on-failure` rechecks it.
- Actual files changed: `src/backends/imgui/Draw.cpp`, `examples/preview/main.cpp`, `tests/fixtures/nested_layout.ui`, `task.md`.
- Questions resolved / decisions / blockers: ImGui label text is positioned by cursor and clipped to assigned rectangles; its intrinsic height is determined by the font. Native widget height control remains for later widgets. The user confirmed the requested manual Qt Designer and imguiUi comparison.
- Was the smallest step taken to complete the goal? Yes; only imported labels and existing layout rectangles are rendered, with no new widget support.
- Remaining work: T12 imports and renders QPushButton.

---

## T12a — Represent button values

**Status:** PASS  
**Depends on:** T11

**Goal:** Represent a named button and its text in the form.

**Notes:** Core value only; import and rendering follow in T12b and T12c. No callbacks yet.

**Questions:** How are buttons with identical text distinguished in the form?

**Files:** `include/ui/Form.hpp`, `src/core/`, `tests/`

**Completion tests:** Test button text, distinct IDs for identical text, duplicate names and invalid parents.

**Completion answer (fill after work):**
- Result and evidence: Added button text values and insertion into forms. Tests cover identical visible text with distinct IDs, name lookup, duplicate names and invalid parents.
- Commands and test results: `cmake --build build`, `ctest --test-dir build --output-on-failure`, `cmake --build /tmp/imguiui-headless-t04`, and `ctest --test-dir /tmp/imguiui-headless-t04 --output-on-failure` passed; 4/4 tests passed in each configuration.
- Actual files changed: `include/ui/Form.hpp`, `src/core/Form.cpp`, `tests/form_test.cpp`, `task.md`.
- Questions resolved / decisions / blockers: Buttons use stable widget IDs and unique object names independent of their visible text. Import, metrics, rendering and callbacks remain later work.
- Was the smallest step taken to complete the goal? Yes; this adds only the value and its form behavior.
- Remaining work: T12b imports QPushButton.

---

## T12b — Import QPushButton

**Status:** PASS  
**Depends on:** T12a

**Goal:** Import QPushButton names and text from Qt XML.

**Notes:** Reuse shared text property parsing; no callback system yet.

**Questions:** How are invalid button properties diagnosed?

**Files:** `src/importers/qt5/`, `tests/`

**Completion tests:** Parse buttons with identical text and distinct names; reject malformed button properties.

**Completion answer (fill after work):**
- Result and evidence: Imported named QPushButton values using the shared text-property parser. Tests cover two buttons with identical text and different IDs, and malformed button text diagnostics.
- Commands and test results: `cmake --build build`, `ctest --test-dir build --output-on-failure`, `cmake --build /tmp/imguiui-headless-t04`, and `ctest --test-dir /tmp/imguiui-headless-t04 --output-on-failure` passed; 4/4 tests passed in each configuration. `./build/imguiUi --ui tests/fixtures/buttons.ui` exited 1 with the expected unsupported-rendering message.
- Actual files changed: `src/importers/qt5/Import.cpp`, `examples/preview/main.cpp`, `tests/qt5_import_test.cpp`, `tests/fixtures/buttons.ui`, `tests/fixtures/button_invalid.ui`, `task.md`.
- Questions resolved / decisions / blockers: Invalid text properties report the file and widget name. The preview rejects buttons until T12c, avoiding an unsupported renderer path.
- Was the smallest step taken to complete the goal? Yes; this adds import and tests without adding button rendering or callbacks.
- Remaining work: T12c renders QPushButton.

---

## T12c — Render QPushButton

**Status:** PASS  
**Depends on:** T12b

**Goal:** Render imported buttons with stable ImGui IDs.

**Notes:** Button labels come from XML; no callback system yet.

**Questions:** How are identical visible labels distinguished in ImGui?

**Files:** `src/backends/imgui/`, `tests/`

**Completion tests:** Manual: two identically labeled buttons render as distinct ImGui items.

**Completion answer (fill after work):**
- Result and evidence: Added ImGui button drawing, stable ID scopes, button text/padding metrics and support for button leaves in layout measurement. The user confirmed that both identically labeled Apply buttons appear and respond independently to hover and press.
- Commands and test results: `cmake --build build`, `ctest --test-dir build --output-on-failure`, `cmake --build /tmp/imguiui-headless-t04`, and `ctest --test-dir /tmp/imguiui-headless-t04 --output-on-failure` passed; 4/4 tests passed in each configuration.
- Actual files changed: `src/layout/Layout.cpp`, `src/backends/imgui/Draw.cpp`, `examples/preview/main.cpp`, `tests/layout_test.cpp`, `task.md`.
- Questions resolved / decisions / blockers: Each button gets an ID scope based on its stable widget ID, independent of the visible text. Button size uses current font and frame padding. Callbacks are T13.
- Was the smallest step taken to complete the goal? Yes; only the needed button metrics and drawing were added, without callbacks.
- Remaining work: T13 adds deferred click callbacks.

---

## T13a — Add deferred click callback queue

**Status:** PASS  
**Depends on:** T12c

**Goal:** Add a headless deferred click callback queue.

**Notes:** Resolve button object name once; support unregister and defer events queued during dispatch. Rendering integration is T13b.

**Questions:** What happens if callback queues another event?

**Files:** `include/ui/Event.hpp`, `src/core/`, `tests/`

**Completion tests:** Test capturing lambda called once after dispatch, unknown names and wrong types rejected, unregister, and callback-induced events deferred to a later dispatch.

**Completion answer (fill after work):**
- Result and evidence: Added a headless button click queue with capturing callbacks, name/type validation, unregister and deferred dispatch. Tests cover recursive dispatch, callback-generated events and self-unregistration.
- Commands and test results: `cmake --build build`, `ctest --test-dir build --output-on-failure`, `cmake --build /tmp/imguiui-headless-t04`, and `ctest --test-dir /tmp/imguiui-headless-t04 --output-on-failure` passed; 5/5 tests passed in each configuration.
- Actual files changed: `CMakeLists.txt`, `include/ui/Event.hpp`, `src/core/Event.cpp`, `tests/event_test.cpp`, `task.md`.
- Questions resolved / decisions / blockers: Names resolve to stable button IDs on registration; registering again replaces that button's callback. Dispatch snapshots queued events, so events queued during callbacks wait for the next dispatch; recursive dispatch is ignored. Form and callback captures must outlive the queue and dispatch.
- Was the smallest step taken to complete the goal? Yes; the callback queue is independently tested without rendering or graphics.
- Remaining work: T13b connects rendering and dispatches after traversal.

---

## T13b — Connect button clicks to deferred callbacks

**Status:** PASS  
**Depends on:** T13a,T12c

**Goal:** Queue ImGui button clicks and dispatch callbacks after traversal.

**Notes:** No exception may cross an external callback; document callback capture lifetimes.

**Questions:** Where can dispatch occur after rendering traversal?

**Files:** `src/backends/imgui/`, `examples/preview/`, `tests/`

**Completion tests:** Automated queue/dispatch checks and manual click produces one callback after traversal.

**Completion answer (fill after work):**
- Result and evidence: ImGui button presses enqueue stable IDs; the application dispatches after VSG record/submit and presentation. The demo registers callbacks that print the clicked object name. The user confirmed each Apply button produced exactly one corresponding object-name message when clicked.
- Commands and test results: `cmake --build build`, `ctest --test-dir build --output-on-failure`, `cmake --build /tmp/imguiui-headless-t04`, and `ctest --test-dir /tmp/imguiui-headless-t04 --output-on-failure` passed; 5/5 tests passed in each configuration. After a renderer-only edit, the preview build and its 5/5 tests passed again.
- Actual files changed: `src/backends/imgui/Draw.hpp`, `src/backends/imgui/Draw.cpp`, `examples/preview/main.cpp`, `task.md`.
- Questions resolved / decisions / blockers: Rendering queues events only; callbacks dispatch after traversal. Render exceptions are captured in the render callback and rethrown after presentation; callback exceptions are caught by the application loop's outer handler. The form and captured callback values must outlive dispatch.
- Was the smallest step taken to complete the goal? Yes; integration reuses the tested queue and demonstrates one callback per button without adding other event types.
- Remaining work: T14 adds QLineEdit values and change callbacks.

---

## T14a — Add text-input values

**Status:** PASS  
**Depends on:** T13b

**Goal:** Add a text-input value and typed getter/setter to the form.

**Notes:** Store UTF-8 in a mutable string. Import, events and rendering are later T14 steps.

**Questions:** What are setter emission semantics?

**Files:** `include/ui/Form.hpp`, `src/core/`, `tests/`

**Completion tests:** Test initial UTF-8 text, long values, setter, missing name and wrong type.

**Completion answer (fill after work):**
- Result and evidence: Added a text-input value with typed name-based access. Tests cover initial UTF-8, long and empty values, missing names and type errors.
- Commands and test results: `cmake --build build`, `ctest --test-dir build --output-on-failure`, `cmake --build /tmp/imguiui-headless-t04`, and `ctest --test-dir /tmp/imguiui-headless-t04 --output-on-failure` passed; 5/5 tests passed in each configuration.
- Actual files changed: `include/ui/Form.hpp`, `src/core/Form.cpp`, `tests/form_test.cpp`, `task.md`.
- Questions resolved / decisions / blockers: Programmatic setters only update the stored value and do not emit events. Returned text references can be invalidated by form growth or updating the value.
- Was the smallest step taken to complete the goal? Yes; no XML, event or rendering behavior was introduced.
- Remaining work: T14b imports QLineEdit.

---

## T14b — Import QLineEdit

**Status:** PASS  
**Depends on:** T14a

**Goal:** Import initial QLineEdit text and object name.

**Notes:** Preserve empty and UTF-8 values; reject unsupported properties.

**Completion tests:** Parse initial and empty text; diagnose malformed properties.

**Completion answer:** Imported named QLineEdit values, including UTF-8, empty and omitted text; malformed text properties report the file and widget. Changed `src/importers/qt5/Import.cpp`, `examples/preview/main.cpp`, `tests/qt5_import_test.cpp`, `tests/fixtures/text_inputs.ui`, `tests/fixtures/text_input_invalid.ui`, and `task.md`. `cmake --build build`, `ctest --test-dir build --output-on-failure`, `cmake --build /tmp/imguiui-headless-t04`, and `ctest --test-dir /tmp/imguiui-headless-t04 --output-on-failure` passed (5/5 tests each). Running `./build/imguiUi --ui tests/fixtures/text_inputs.ui` reports unsupported rendering until T14d. Was the smallest step taken to complete the goal? Yes: import is tested independently of rendering and events. Remaining: T14c adds change callbacks.

---

## T14c — Add deferred text-change callbacks

**Status:** PASS  
**Depends on:** T14a

**Goal:** Queue typed text change events and dispatch them after traversal.

**Notes:** Programmatic setters do not emit; user edits emit once per change. Support unregister and defer callback-induced events.

**Completion tests:** Test changed and unchanged values, registration type checks, deferred dispatch and unregister.

**Completion answer:** Added typed deferred text-change notifications, including unchanged-value suppression, name/type checks, unregister and callback-induced event deferral. Programmatic `setText` remains silent. Changed `include/ui/Event.hpp`, `src/core/Event.cpp`, `tests/event_test.cpp`, and `task.md`. `cmake --build build`, `ctest --test-dir build --output-on-failure`, `cmake --build /tmp/imguiui-headless-t04`, and `ctest --test-dir /tmp/imguiui-headless-t04 --output-on-failure` passed (5/5 tests each). Was the smallest step taken to complete the goal? Yes: the queue is tested headlessly without rendering. Remaining: T14d connects ImGui editing.

---

## T14d — Render and edit QLineEdit

**Status:** PASS  
**Depends on:** T14b,T14c

**Goal:** Render imported QLineEdit and queue user change events.

**Notes:** Use the supported ImGui string adapter; callbacks dispatch after traversal.

**Completion tests:** Manual edit including non-ASCII and long string; verify one callback per change.

**Completion answer:** Added `std::string` ImGui text input, layout metrics and deferred change dispatch; demo callbacks print the name and new value. Changed `src/layout/Layout.cpp`, `src/backends/imgui/Draw.hpp`, `src/backends/imgui/Draw.cpp`, `examples/preview/main.cpp`, and `task.md`. `cmake --build build`, `ctest --test-dir build --output-on-failure`, `cmake --build /tmp/imguiui-headless-t04`, and `ctest --test-dir /tmp/imguiui-headless-t04 --output-on-failure` passed (5/5 tests each). The user reported pasting Café did not reach the field or callback. Added an XCB desktop clipboard adapter in `examples/preview/XcbClipboard.hpp`, `examples/preview/XcbClipboard.cpp`, and `CMakeLists.txt`; preview build and 5/5 CTest tests pass. The user confirmed that pasting Café works and supplied one callback line containing a longer pasted value. Was the smallest step taken to complete the goal? Yes: this connects existing value and event types and adds the missing native clipboard integration. Remaining: T15 adds checkboxes. The clipboard adapter supports direct UTF8_STRING transfers only, not INCR transfers. The installed vsgImGui key handler forwards only character values below 255, the native XCB path supplies key symbols rather than composed text, and full Unicode keyboard input and font coverage remain unverified.

---

## T15a — Add checkbox values

**Status:** PASS  
**Depends on:** T14d

**Goal:** Add checkbox text and checked values with typed accessors.

**Notes:** Core model only; import, events and rendering follow.

**Questions:** What happens on unchanged value?

**Files:** `include/ui/Form.hpp`, `src/core/`, `tests/`

**Completion tests:** Test initial checked state, typed setter, missing names and type errors.

**Completion answer (fill after work):**
- Result and evidence: Added checkbox text and checked values with typed getters and setters; tests cover initial true/false values, updates, missing names and wrong types.
- Commands and test results: `cmake --build build`, `ctest --test-dir build --output-on-failure`, `cmake --build /tmp/imguiui-headless-t04`, and `ctest --test-dir /tmp/imguiui-headless-t04 --output-on-failure` passed; 5/5 tests passed in each configuration.
- Actual files changed: `include/ui/Form.hpp`, `src/core/Form.cpp`, `tests/form_test.cpp`, `task.md`.
- Questions resolved / decisions / blockers: Checkboxes default unchecked; programmatic setters update state silently, matching text setter semantics.
- Was the smallest step taken to complete the goal? Yes; no checkbox parsing, events or rendering was added.
- Remaining work: T15b imports QCheckBox.

---

## T15b — Import QCheckBox

**Status:** PASS  
**Depends on:** T15a

**Goal:** Import checkbox text and initial checked state.

**Completion tests:** Test checked, unchecked and malformed property input.

**Completion answer:** Added checkbox text and checked-state import, including unchecked default and malformed value diagnostics. Changed `src/importers/qt5/Import.cpp`, `examples/preview/main.cpp`, `tests/qt5_import_test.cpp`, `tests/fixtures/checkboxes.ui`, `tests/fixtures/checkbox_invalid.ui`, and `task.md`. `cmake --build build`, `ctest --test-dir build --output-on-failure`, `cmake --build /tmp/imguiui-headless-t04`, and `ctest --test-dir /tmp/imguiui-headless-t04 --output-on-failure` passed (5/5 tests each). `./build/imguiUi --ui tests/fixtures/checkboxes.ui` reports rendering unavailable until T15d. Was the smallest step taken to complete the goal? Yes: import was tested without checkbox events or drawing. Remaining: T15c adds deferred bool callbacks.

---

## T15c — Add deferred checkbox changes

**Status:** PASS  
**Depends on:** T15a

**Goal:** Add typed deferred bool callbacks for user toggles.

**Completion tests:** Test changed/unchanged values, type checks, unregister and deferred dispatch.

**Completion answer:** Added deferred boolean callbacks with unchanged-value suppression, type checks, unregister and callback-induced event deferral. Programmatic `setChecked` remains silent. Changed `include/ui/Event.hpp`, `src/core/Event.cpp`, `tests/event_test.cpp`, and `task.md`. `cmake --build build`, `ctest --test-dir build --output-on-failure`, `cmake --build /tmp/imguiui-headless-t04`, and `ctest --test-dir /tmp/imguiui-headless-t04 --output-on-failure` passed (5/5 tests each). Was the smallest step taken to complete the goal? Yes: checkbox events are tested independently of rendering. Remaining: T15d connects ImGui toggles.

---

## T15d — Render and toggle QCheckBox

**Status:** PASS  
**Depends on:** T15b,T15c

**Goal:** Draw imported checkboxes and dispatch user changes after traversal.

**Completion tests:** Manual toggle once per click and verify callback output.

**Completion answer:** Added checkbox metrics, rendering and deferred toggle callbacks. Changed `src/layout/Layout.cpp`, `src/backends/imgui/Draw.hpp`, `src/backends/imgui/Draw.cpp`, `examples/preview/main.cpp`, and `task.md`. `cmake --build build`, `ctest --test-dir build --output-on-failure`, `cmake --build /tmp/imguiui-headless-t04`, and `ctest --test-dir /tmp/imguiui-headless-t04 --output-on-failure` passed (5/5 tests each). The user confirmed the initial checked states and one matching callback per toggle using `./build/imguiUi --ui tests/fixtures/checkboxes.ui`. Was the smallest step taken to complete the goal? Yes: the renderer uses the existing checkbox value and event queue. Remaining: T16 handles enabled state.

---

## T16a — Model effective enabled state

**Status:** PASS  
**Depends on:** T15d

**Goal:** Store enabled state and resolve it through ancestors.

**Notes:** Model and test propagation; XML import and disabled interaction follow.

**Questions:** How is effective enabled state computed?

**Files:** `include/ui/Form.hpp`, `src/core/`, `tests/`

**Completion tests:** Test disabled parent, child and enabled sibling; state restoration and invalid IDs.

**Completion answer (fill after work):**
- Result and evidence: Added local enabled flags and parent IDs; effective state walks ancestors. Tests cover disabled parents, enabled siblings, restoration, root disabling and invalid IDs.
- Commands and test results: `cmake --build build`, `ctest --test-dir build --output-on-failure`, `cmake --build /tmp/imguiui-headless-t04`, and `ctest --test-dir /tmp/imguiui-headless-t04 --output-on-failure` passed; 5/5 tests passed in each configuration.
- Actual files changed: `include/ui/Form.hpp`, `src/core/Form.cpp`, `tests/form_test.cpp`, `task.md`.
- Questions resolved / decisions / blockers: A widget is effectively enabled only if its local flag and all ancestor flags are true; disabling a parent does not overwrite child flags.
- Was the smallest step taken to complete the goal? Yes; this implements and tests core state without importing properties or changing interaction.
- Remaining work: T16b imports enabled state.

---

## T16b — Import enabled state

**Status:** PASS  
**Depends on:** T16a

**Goal:** Import supported Qt enabled properties for widgets and containers.

**Completion tests:** Test enabled and disabled widgets and malformed values.

**Completion answer:** Imported the `enabled` boolean for the supported root QWidget and QLabel, QPushButton, QLineEdit and QCheckBox widgets. Tests cover explicit true/false, omitted defaults, disabled root propagation and malformed values. Nested QWidget containers remain outside the current importer subset. Changed `src/importers/qt5/Import.cpp`, `examples/preview/main.cpp`, `tests/qt5_import_test.cpp`, `tests/fixtures/enabled.ui`, `tests/fixtures/enabled_root_disabled.ui`, `tests/fixtures/enabled_invalid.ui`, and `task.md`. `cmake --build build`, `ctest --test-dir build --output-on-failure`, `cmake --build /tmp/imguiui-headless-t04`, and `ctest --test-dir /tmp/imguiui-headless-t04 --output-on-failure` passed (5/5 tests each). `./build/imguiUi --ui tests/fixtures/enabled.ui` reports unsupported disabled rendering until T16c. Was the smallest step taken to complete the goal? Yes: this imports state and avoids silently rendering disabled controls as active, without implementing interaction. Remaining: T16c applies disabled behavior.

---

## T16c — Disable interaction through ancestors

**Status:** PASS  
**Depends on:** T16b

**Goal:** Apply effective enabled state to rendering and user event queues.

**Completion tests:** Automated event checks and manual disabled widget interaction with an enabled sibling.

**Completion answer:** Applied effective enabled state to ImGui controls and suppress user events from disabled widgets; programmatic setters still work. Changed `src/core/Event.cpp`, `src/backends/imgui/Draw.cpp`, `examples/preview/main.cpp`, `tests/event_test.cpp`, `tests/qt5_import_test.cpp`, `tests/fixtures/enabled.ui`, `tests/fixtures/enabled_root_disabled.ui`, and `task.md`. `cmake --build build`, `ctest --test-dir build --output-on-failure`, `cmake --build /tmp/imguiui-headless-t04`, and `ctest --test-dir /tmp/imguiui-headless-t04 --output-on-failure` passed (5/5 tests each); preview build and tests passed again after fixture clarification. Tests cover a disabled parent of each interactive control, re-enabling, and silent programmatic setters. The user confirmed that enabled fields accept text, the disabled button and checkbox do not respond, and the disabled-root field cannot be edited. Was the smallest step taken to complete the goal? Yes: it applies the existing effective-state model to the renderer and event queues. Remaining: T17 addresses size constraints and stretch.

---

## T17a — Model size constraints and stretch

**Status:** PASS  
**Depends on:** T10b,T15d

**Goal:** Store per-axis minimum, preferred, maximum, policy and stretch values.

**Notes:** Core data and validation only; allocation and XML import are later steps.

**Questions:** Does a reproduced case justify Yoga?

**Files:** `include/ui/Form.hpp`, `src/core/`, `tests/`

**Completion tests:** Validate defaults, valid per-axis constraints and stretch, invalid ranges and invalid IDs.

**Completion answer (fill after work):**
- Result and evidence: Added per-axis optional minimum, preferred and maximum sizes, fixed/preferred/expanding policy, and nonnegative stretch. Tests cover defaults, valid values, invalid ordering, invalid stretch, nonfinite values and invalid IDs.
- Commands and test results: `cmake --build build`, `ctest --test-dir build --output-on-failure`, `cmake --build /tmp/imguiui-headless-t04`, and `ctest --test-dir /tmp/imguiui-headless-t04 --output-on-failure` passed; 5/5 tests passed in each configuration.
- Actual files changed: `include/ui/Form.hpp`, `src/core/Form.cpp`, `tests/form_test.cpp`, `task.md`.
- Questions resolved / decisions / blockers: Constraints are optional, default policy is preferred and default stretch is zero. Values must be finite, nonnegative and ordered; setters validate both axes before updating. No reproduced case justifies Yoga.
- Was the smallest step taken to complete the goal? Yes; this adds only the validated core data, without changing layout or import.
- Remaining work: T17b measures constrained sizes.

---

## T17b — Measure constrained sizes

**Status:** PASS  
**Depends on:** T17a

**Goal:** Measure minimum and preferred sizes with widget constraints.

**Completion tests:** Verify fixed, preferred and expanding measurements with min/max bounds.

**Completion answer:** Added bottom-up minimum and preferred size measurement for constrained nested layouts. Tests cover preferred and expanding values, fixed sizing, min/max clamping and invalid metrics. Changed `include/ui/Layout.hpp`, `src/layout/Layout.cpp`, `tests/layout_test.cpp`, and `task.md`. `cmake --build build`, `ctest --test-dir build --output-on-failure`, `cmake --build /tmp/imguiui-headless-t04`, and `ctest --test-dir /tmp/imguiui-headless-t04 --output-on-failure` passed (5/5 tests each). Unspecified minimum defaults to the intrinsic measurement, capped by an explicit maximum; unspecified preferred defaults to intrinsic, clamped to minimum/maximum; fixed policy sets minimum to preferred. Was the smallest step taken to complete the goal? Yes: this adds a separately tested measurement API without changing allocation. Remaining: T17c applies constraints and stretch during arrangement.

---

## T17c — Allocate constrained sizes and stretch

**Status:** PASS  
**Depends on:** T17b

**Goal:** Allocate layout space using policies, bounds and stretch.

**Completion tests:** Assert allocation at two widths, 1:2 stretch, fixed size, max saturation and minimum overflow.

**Completion answer:** Updated nested arrangement to use constrained minimum/preferred measurements, shrink proportionally toward minima, distribute remaining space by stretch, cap at maximums and preserve fixed sizes. Tests cover 1:2 stretch at multiple widths, maximum saturation and redistribution, fixed cross-axis extent, shrinking and minimum overflow. Changed `src/layout/Layout.cpp`, `tests/layout_test.cpp`, and `task.md`. `cmake --build build`, `ctest --test-dir build --output-on-failure`, `cmake --build /tmp/imguiui-headless-t04`, and `ctest --test-dir /tmp/imguiui-headless-t04 --output-on-failure` passed (5/5 tests each). Preferred children with zero stretch retain preferred size along the main axis; expanding children with zero stretch use weight one. Was the smallest step taken to complete the goal? Yes: allocation uses the existing model and headless tests, without importing new XML properties. Remaining: T17d imports Qt sizing properties.

---

## T17d1 — Import Qt size bounds

**Status:** PASS  
**Depends on:** T17c

**Goal:** Import Qt minimumSize and maximumSize for supported widgets.

**Completion tests:** Verify both axes, omitted bounds, malformed sizes and conflicting min/max bounds.

**Completion answer:** Imported per-axis `minimumSize` and `maximumSize` on the supported root QWidget and leaf widgets; tests cover both axes, omitted bounds, malformed size elements and conflicting bounds. Changed `src/importers/qt5/Import.cpp`, `tests/qt5_import_test.cpp`, `tests/fixtures/size_bounds.ui`, `tests/fixtures/size_bounds_invalid.ui`, `tests/fixtures/size_bounds_conflict.ui`, and `task.md`. `cmake --build build`, `ctest --test-dir build --output-on-failure`, `cmake --build /tmp/imguiui-headless-t04`, and `ctest --test-dir /tmp/imguiui-headless-t04 --output-on-failure` passed (5/5 tests each). Imported leaf bounds are available to layout; root bounds are stored but not yet applied to the native window. Was the smallest step taken to complete the goal? Yes: only size bounds were added, with policy and stretch import deferred. Remaining: T17d2 imports size policies.

---

## T17d2 — Import Qt size policies

**Status:** PASS  
**Depends on:** T17d1

**Goal:** Import supported fixed, preferred and expanding size policies.

**Completion tests:** Verify per-axis policies and reject unsupported values.

**Completion answer:** Imported Fixed, Preferred and Expanding policies and nonnegative per-axis `horstretch`/`verstretch` values on the supported root and leaf widgets. Unsupported policy values and malformed stretch report the file, widget and property. Changed `src/importers/qt5/Import.cpp`, `tests/qt5_import_test.cpp`, `tests/fixtures/size_policy.ui`, `tests/fixtures/size_policy_invalid.ui`, `tests/fixtures/size_policy_stretch_invalid.ui`, and `task.md`. `cmake --build build`, `ctest --test-dir build --output-on-failure`, `cmake --build /tmp/imguiui-headless-t04`, and `ctest --test-dir /tmp/imguiui-headless-t04 --output-on-failure` passed (5/5 tests each). Was the smallest step taken to complete the goal? Yes: policy parsing is independent of layout-level stretch parsing. Remaining: T17d3 imports layout stretch and verifies allocation.

---

## T17d3 — Import Qt layout stretch

**Status:** PASS  
**Depends on:** T17d2

**Goal:** Import nonnegative layout stretch factors in item order.

**Completion tests:** Verify 1:2 stretch allocation from an imported form and reject malformed stretch.

**Completion answer:** Imported comma-separated nonnegative layout stretch factors in item order for rows and columns, including nested layouts. Tests load `assets/forms/stretch.ui` and verify 1:2 extra-space allocation; malformed and mismatched factor lists report file and layout. Changed `CMakeLists.txt`, `src/importers/qt5/Import.cpp`, `tests/qt5_import_test.cpp`, `assets/forms/stretch.ui`, `tests/fixtures/stretch_invalid.ui`, `tests/fixtures/stretch_count_invalid.ui`, and `task.md`. `cmake --build build`, `ctest --test-dir build --output-on-failure`, `cmake --build /tmp/imguiui-headless-t04`, and `ctest --test-dir /tmp/imguiui-headless-t04 --output-on-failure` passed (5/5 tests each). The user confirmed the visual resize behavior using `./build/imguiUi --ui assets/forms/stretch.ui`. Positive layout stretch overrides widget stretch on the layout axis; zero leaves the widget's own stretch unchanged. Was the smallest step taken to complete the goal? Yes: this connects XML factors to the tested allocation model and adds a visual fixture. Remaining: T18 adds spacers.

---

## T18a — Model spacer values

**Status:** PASS  
**Depends on:** T17d3

**Goal:** Represent spacer orientation, size hint and supported size policy.

**Notes:** Core value only; import, allocation and visual checks follow.

**Questions:** Which spacer values and defaults are valid?

**Files:** `include/ui/Form.hpp`, `src/core/`, `tests/`

**Completion tests:** Test orientation, dimensions, policy, order and invalid values.

**Completion answer (fill after work):**
- Result and evidence: Added spacer values with orientation, dimensions and fixed/expanding policies. Tests cover defaults, stored values, ordering through the form, invalid dimensions, unsupported policy and invalid parents.
- Commands and test results: `cmake --build build`, `ctest --test-dir build --output-on-failure`, `cmake --build /tmp/imguiui-headless-t04`, and `ctest --test-dir /tmp/imguiui-headless-t04 --output-on-failure` passed; 5/5 tests passed in each configuration.
- Actual files changed: `include/ui/Form.hpp`, `src/core/Form.cpp`, `tests/form_test.cpp`, `task.md`.
- Questions resolved / decisions / blockers: Defaults are horizontal, zero size and expanding; only fixed and expanding spacer policies are accepted. Allocation behavior is deferred.
- Was the smallest step taken to complete the goal? Yes; the spacer model is independently tested without import or layout changes.
- Remaining work: T18b imports Qt spacer items.

---

## T18b — Import QSpacerItem

**Status:** PASS
**Depends on:** T18a

**Goal:** Import Qt spacer orientation, size hint and supported size type.

**Completion tests:** Verify imported values and actionable diagnostics for unsupported or malformed spacer properties.

**Completion answer:** Added spacer import for horizontal/vertical orientation, size hints and Fixed/Expanding size types. Tests cover ordering, defaults, explicit values and unsupported size-type diagnostics. Changed `src/importers/qt5/Import.cpp`, `examples/preview/main.cpp`, `tests/qt5_import_test.cpp`, `tests/fixtures/spacers.ui`, `tests/fixtures/spacer_invalid.ui`, and `task.md`. `cmake --build build`, `ctest --test-dir build --output-on-failure`, `cmake --build /tmp/imguiui-headless-t04`, and `ctest --test-dir /tmp/imguiui-headless-t04 --output-on-failure` passed (5/5 tests each). `./build/imguiUi --ui tests/fixtures/spacers.ui` reports unsupported rendering until T18d. Omitted spacer values use the model's horizontal, zero-size, expanding defaults. Was the smallest step taken to complete the goal? Yes: this imports spacer values without adding allocation or rendering. Remaining: T18c allocates spacers.

---

## T18c — Allocate spacers

**Status:** PASS
**Depends on:** T18b

**Goal:** Measure and allocate fixed and expanding spacers.

**Completion tests:** Test expanding spacer consumes remaining extent, cross-axis behavior and unchanged button order.

**Completion answer:** Added spacer measurement and allocation without invoking leaf metrics. Expanding spacers consume available space along their orientation; fixed and cross-axis dimensions retain their size hints. Tests cover expanding space, fixed values, cross-axis behavior and button order. Changed `src/layout/Layout.cpp`, `tests/layout_test.cpp`, and `task.md`. `cmake --build build`, `ctest --test-dir build --output-on-failure`, `cmake --build /tmp/imguiui-headless-t04`, and `ctest --test-dir /tmp/imguiui-headless-t04 --output-on-failure` passed (5/5 tests each). Was the smallest step taken to complete the goal? Yes: the layout engine uses the spacer model without adding rendering. Remaining: T18d renders spacer forms and checks resizing.

---

## T18d — Render forms containing spacers

**Status:** PASS
**Depends on:** T18c

**Goal:** Render forms containing invisible spacers and verify resizing.

**Completion tests:** Manual resize confirms spacer expands and buttons stay in order.

**Completion answer:** Enabled preview of forms with invisible spacers and added `assets/forms/spacer.ui`, containing left and right buttons separated by an expanding spacer. An import/layout test verifies order and expansion. Changed `CMakeLists.txt`, `examples/preview/main.cpp`, `assets/forms/spacer.ui`, `tests/qt5_import_test.cpp`, and `task.md`. `cmake --build build`, `ctest --test-dir build --output-on-failure`, `cmake --build /tmp/imguiui-headless-t04`, and `ctest --test-dir /tmp/imguiui-headless-t04 --output-on-failure` passed (5/5 tests each). The user confirmed the gap expands with the window and buttons stay in order. Was the smallest step taken to complete the goal? Yes: existing layout output already omits drawing spacers; the preview only needed the unsupported-spacer guard removed and a fixture. Remaining: T19 adds theme resolution.

---

## T19a — Implement theme resolution

**Status:** PASS
**Depends on:** T15d

**Goal:** Implement theme resolution.

**Notes:** Resolve defaults, type styles, named classes and per-widget override; storing widget classes follows in T19b. No ImGui yet.

**Questions:** What is precedence for multiple classes? Use insertion order, last wins.

**Files:** `include/ui/Theme.hpp`, `src/style/`, `tests/`

**Completion tests:** Test each precedence layer and preservation of unspecified properties.

**Completion answer (fill after work):**
- Result and evidence: Added concrete theme defaults, sparse style overrides and a headless resolver for widget types, ordered classes and per-widget overrides. Tests verify every layer, last-class precedence and preservation of unspecified properties.
- Commands and test results: `cmake --build build`, `ctest --test-dir build --output-on-failure`, `cmake --build /tmp/imguiui-headless-t04`, and `ctest --test-dir /tmp/imguiui-headless-t04 --output-on-failure` passed; 6/6 tests passed in each configuration.
- Actual files changed: `CMakeLists.txt`, `include/ui/Theme.hpp`, `src/style/Theme.cpp`, `tests/theme_test.cpp`, `task.md`.
- Questions resolved / decisions / blockers: Later classes win; unknown classes have no effect. Zero-valued overrides remain valid. Widget storage and rendering are separate steps.
- Was the smallest step taken to complete the goal? Yes; resolution is isolated and tested without ImGui.
- Remaining work: T19b attaches classes and overrides to form widgets.

---

## T19b — Attach styles to widgets

**Status:** PASS
**Depends on:** T19a

**Goal:** Store ordered style classes and per-widget overrides in the form.

**Completion tests:** Verify class insertion order, widget isolation, overrides and invalid IDs.

**Completion answer:** Added ordered widget style classes, per-widget overrides and type-aware form style resolution. Tests verify insertion order, overrides, sibling isolation and invalid inputs. Changed `include/ui/Form.hpp`, `src/core/Form.cpp`, `tests/theme_test.cpp`, and `task.md`. `cmake --build build`, `ctest --test-dir build --output-on-failure`, `cmake --build /tmp/imguiui-headless-t04`, and `ctest --test-dir /tmp/imguiui-headless-t04 --output-on-failure` passed (6/6 tests each). Was the smallest step taken to complete the goal? Yes: form style data and resolution remain independent of ImGui. Remaining: T20 applies the resolved styles.

---

## T20 — Apply resolved ImGui styles with RAII

**Status:** PASS
**Depends on:** T19b,T18d

**Goal:** Apply resolved ImGui styles with RAII.

**Notes:** Scoped colors/padding/rounding, consistent measurement.

**Questions:** Which styles are unsupported by native widgets?

**Files:** `src/backends/imgui/`, `tests/`, `examples/preview/`

**Completion tests:** Manual dark/light and primary override; adjacent widget style unaffected; headless ImGui context test if feasible.

**Completion answer (fill after work):**
- Result and evidence: Applied resolved colors, padding and rounding using scoped ImGui push/pop in drawing and measurement. Added light-theme and primary-class preview options. A headless ImGui test verifies primary and normal button colors and style restoration; the user confirmed the dark and light previews, primary override, adjacent button style, and hover/press behavior.
- Commands and test results: `cmake --build build`, `ctest --test-dir build --output-on-failure`, `cmake --build /tmp/imguiui-headless-t04`, and `ctest --test-dir /tmp/imguiui-headless-t04 --output-on-failure` passed; preview configuration passed 7/7 tests and headless configuration 6/6 tests.
- Actual files changed: `CMakeLists.txt`, `src/backends/imgui/Draw.hpp`, `src/backends/imgui/Draw.cpp`, `examples/preview/main.cpp`, `tests/imgui_style_test.cpp`, `task.md`.
- Questions resolved / decisions / blockers: The same resolved style is active for measurement and drawing. Labels use foreground; buttons, inputs and checkboxes use frame/button colors and padding. Checkbox and input heights remain controlled by ImGui's native frame height and clipping.
- Was the smallest step taken to complete the goal? Yes; style scopes reuse the existing resolver and an isolated ImGui test without adding QSS or new widgets.
- Remaining work: T21 audits importer diagnostics for unsupported UI features.

---

## T21a — Diagnose unsupported UI structure

**Status:** PASS
**Depends on:** T20

**Goal:** Diagnose unsupported widgets, layouts, connections and malformed structure.

**Notes:** Structural nodes are errors; property warnings and metadata audit follow in T21b.

**Questions:** Do structural errors identify the file, object and unsupported element?

**Files:** `src/importers/qt5/`, `tests/`, `docs/compatibility.md`

**Completion tests:** Tests for QGridLayout, custom widget, connections, invalid layout item attributes and duplicate names; diagnostics identify object/element and severity.

**Completion answer (fill after work):**
- Result and evidence: Improved unsupported widget/layout and connection diagnostics with object context, and reject unhandled layout-item attributes. Tests cover QGridLayout, custom widget, connections, duplicate names and unsupported item alignment.
- Commands and test results: `cmake --build build`, `ctest --test-dir build --output-on-failure`, `cmake --build /tmp/imguiui-headless-t04`, and `ctest --test-dir /tmp/imguiui-headless-t04 --output-on-failure` passed; 7/7 preview and 6/6 headless tests passed.
- Actual files changed: `src/importers/qt5/Import.cpp`, `tests/qt5_import_test.cpp`, five diagnostic fixtures in `tests/fixtures/`, and `task.md`.
- Questions resolved / decisions / blockers: Structural failures remain errors with filename, object or sender, and unsupported class or element; unsupported item attributes are no longer silently ignored.
- Was the smallest step taken to complete the goal? Yes; property warnings and metadata classification remain separate.
- Remaining work: T21b adds semantic-property warnings and compatibility documentation.

---

## T21b — Diagnose unsupported properties and metadata

**Status:** PASS
**Depends on:** T21a

**Goal:** Report unsupported semantic properties as warnings and document intentionally ignored metadata.

**Notes:** Preserve structural errors; diagnostics must identify file, object, property and severity.

**Completion tests:** Tests for QSS and other unsupported properties, ignored metadata and diagnostic severity; update compatibility documentation.

**Completion answer:** Added structured warnings for unsupported widget, layout and spacer properties, including QSS; the convenience loader prints warnings rather than silently dropping them. Structural failures and malformed supported values remain errors. Documented supported features, intentionally ignored top-level metadata and known limitations in `docs/compatibility.md`. Changed `include/ui/Qt5Import.hpp`, `src/importers/qt5/Import.cpp`, `tests/qt5_import_test.cpp`, `tests/fixtures/unsupported_properties.ui`, `docs/compatibility.md`, and `task.md`. `cmake --build build`, `ctest --test-dir build --output-on-failure`, `cmake --build /tmp/imguiui-headless-t04`, and `ctest --test-dir /tmp/imguiui-headless-t04 --output-on-failure` passed (7/7 preview and 6/6 headless tests). Was the smallest step taken to complete the goal? Yes: warnings are available through an explicit import result while the existing loader remains usable. Remaining: T22 assembles the properties form; broader metadata and attribute coverage remains documented as unaudited.

---

## T22a — Import root geometry

**Status:** PASS
**Depends on:** T21b

**Goal:** Import root geometry and use its dimensions for the initial preview window.

**Notes:** Root geometry supplies initial content size; ignore its x/y position. The properties fixture and callbacks follow in T22b and T22c.

**Questions:** How are absent and malformed root geometry values handled?

**Files:** `include/ui/Form.hpp`, `src/core/`, `src/importers/qt5/`, `examples/preview/`, `tests/`

**Completion tests:** Import valid and malformed root geometry; verify stored dimensions and initial window trait selection.

**Completion answer (fill after work):**
- Result and evidence: Imported root geometry width and height into the form and applied them to initial VSG window traits. Tests cover valid, missing and malformed geometry, and default and explicit window traits.
- Commands and test results: `cmake --build build`, `ctest --test-dir build --output-on-failure`, `cmake --build /tmp/imguiui-headless-t04`, and `ctest --test-dir /tmp/imguiui-headless-t04 --output-on-failure` passed; 8/8 preview and 6/6 headless tests passed.
- Actual files changed: `CMakeLists.txt`, `include/ui/Form.hpp`, `src/core/Form.cpp`, `src/importers/qt5/Import.cpp`, `examples/preview/main.cpp`, `examples/preview/WindowTraits.hpp`, `tests/qt5_import_test.cpp`, `tests/window_traits_test.cpp`, root geometry fixtures, `docs/compatibility.md`, and `task.md`.
- Questions resolved / decisions / blockers: Absent geometry leaves VSG's default size; invalid or nonpositive dimensions are errors. Root x/y is validated but not used. Display scaling and decoration may affect observed logical content bounds.
- Was the smallest step taken to complete the goal? Yes; this adds only root size import and window trait selection, tested without a GUI.
- Remaining work: T22b creates the properties form.

---

## T22b — Create the properties form

**Status:** PASS
**Depends on:** T22a

**Goal:** Create a Designer-compatible properties form with the planned widgets and layout.

**Completion tests:** Headless import asserts all names, order, initial values, margins, spacing and stretch.

**Completion answer:** Added `assets/forms/properties.ui` with the title, name row, visible checkbox, Apply/Reset row and expanding spacer. A headless test checks all names, order, initial values, margins, spacing and stretch with no import warnings. `uic -o /tmp/imguiui-properties-form.h assets/forms/properties.ui` passed. Changed `assets/forms/properties.ui`, `tests/properties_form_test.cpp`, `CMakeLists.txt`, and `task.md`. `cmake --build build`, `ctest --test-dir build --output-on-failure`, `cmake --build /tmp/imguiui-headless-t04`, and `ctest --test-dir /tmp/imguiui-headless-t04 --output-on-failure` passed (9/9 preview and 7/7 headless tests). Was the smallest step taken to complete the goal? Yes: the fixture and import test add no application callbacks. Remaining: T22c wires Apply and Reset and requires a manual interaction check.

---

## T22c — Wire properties form callbacks

**Status:** PASS
**Depends on:** T22b

**Goal:** Wire Apply, Reset and checkbox behavior using lambdas.

**Completion tests:** Manual Apply prints current values; Reset restores defaults without emitting programmatic change events.

**Completion answer:** Bound Apply, Reset and Visible callbacks for the properties fixture. Apply prints current values; Reset restores the imported initial values through silent programmatic setters. A headless test verifies callback output and reset semantics. Changed `CMakeLists.txt`, `examples/preview/main.cpp`, `examples/preview/PropertiesCallbacks.hpp`, `examples/preview/PropertiesCallbacks.cpp`, `tests/properties_callbacks_test.cpp`, and `task.md`. `cmake --build build`, `ctest --test-dir build --output-on-failure`, `cmake --build /tmp/imguiui-headless-t04`, and `ctest --test-dir /tmp/imguiui-headless-t04 --output-on-failure` passed (10/10 preview and 8/8 headless tests). The user confirmed editing the name, toggling Visible, Apply output, and Reset restoring defaults in the preview. Was the smallest step taken to complete the goal? Yes: the callbacks use the imported form and existing deferred event queues. Remaining: T23 compares the two previews at two sizes.

---

## T22d1 — Import nested QWidget containers

**Status:** PASS
**Depends on:** T22c

**Goal:** Import supported nested QWidget containers and their child layout or widget.

**Notes:** Reuse the existing container model and enabled-state propagation. Layout and rendering are separate steps; preserve structural diagnostics.

**Completion tests:** Headless tests for nested containers, layout order, disabled-parent propagation and malformed/unsupported content.

**Completion answer:** Imported nested QWidget containers with one optional child widget or layout, enabled state, size bounds and size policies; unknown semantic properties produce warnings. Tests verify child order, disabled-parent propagation, sizing and malformed multiple children. Changed `src/importers/qt5/Import.cpp`, `examples/preview/main.cpp`, `tests/qt5_import_test.cpp`, `tests/fixtures/nested_container.ui`, `tests/fixtures/nested_container_invalid.ui`, `docs/compatibility.md`, and `task.md`. `cmake --build build`, `ctest --test-dir build --output-on-failure`, `cmake --build /tmp/imguiui-headless-t04`, and `ctest --test-dir /tmp/imguiui-headless-t04 --output-on-failure` passed (10/10 preview and 8/8 headless tests). The preview rejects nested containers with a clear message until T22d3. Was the smallest step taken to complete the goal? Yes: import is isolated from layout and rendering. Remaining: T22d2 arranges nested containers.

---

## T22d2 — Arrange nested QWidget containers

**Status:** PASS
**Depends on:** T22d1

**Goal:** Measure and arrange nested QWidget containers using their supported child layout.

**Completion tests:** Headless nested-container geometry, size constraints, clipping and resize tests.

**Completion answer:** Added nested container measurement and arrangement with supported child bounds, clipping and overflow. Tests verify nested geometry, maximum size, undersized clipping and resize behavior. Changed `src/layout/Layout.cpp`, `tests/layout_test.cpp`, `docs/compatibility.md`, and `task.md`. `cmake --build build`, `ctest --test-dir build --output-on-failure`, `cmake --build /tmp/imguiui-headless-t04`, and `ctest --test-dir /tmp/imguiui-headless-t04 --output-on-failure` passed (10/10 preview and 8/8 headless tests). Containers with multiple direct children remain unsupported; a layout is required. Was the smallest step taken to complete the goal? Yes: geometry is tested headlessly while rendering remains blocked. Remaining: T22d3 renders nested containers.

---

## T22d3 — Render nested QWidget containers

**Status:** PASS
**Depends on:** T22d2

**Goal:** Draw nested QWidget containers with inherited enabled state.

**Completion tests:** Manual Qt Designer comparison and disabled-parent interaction check.

**Completion answer:** Enabled nested QWidget rendering through the existing container geometry and inherited enabled-state checks, including direct root-child containers. A headless ImGui test exercises nested container rendering. Changed `src/layout/Layout.cpp`, `include/ui/Layout.hpp`, `examples/preview/main.cpp`, `tests/imgui_style_test.cpp`, `tests/fixtures/nested_container.ui`, `tests/qt5_import_test.cpp`, `docs/compatibility.md`, and `task.md`. `cmake --build build`, `ctest --test-dir build --output-on-failure`, `cmake --build /tmp/imguiui-headless-t04`, and `ctest --test-dir /tmp/imguiui-headless-t04 --output-on-failure` passed (10/10 preview and 8/8 headless tests); `uic -o /tmp/imguiui-nested-container.h tests/fixtures/nested_container.ui` passed. The user supplied `qt2.png` (217 × 120) and `imgui2.png` (1294 × 1065), showing fields in matching order but at very different window sizes. Added explicit 480 × 240 root geometry, margins, spacing and a bottom spacer to make a repeated comparison meaningful. A temporary Qt offscreen probe of the revised fixture reported the panel and first input disabled and the second input enabled. The user confirmed the revised visual and interaction check. Was the smallest step taken to complete the goal? Yes: the existing layout traversal renders descendants and honors their effective enabled state. Remaining: T23 completes the properties-form comparison.

---

## T23 — Compare Qt5 Designer and VSG/ImGui previews

**Status:** PASS
**Depends on:** T22c,T22d3

**Goal:** Compare Qt5 Designer and VSG/ImGui previews.

**Notes:** Follow PLAN.md protocol; record screenshots and measurements; do not fabricate evidence.

**Questions:** Are differences due to font metrics, style or layout defect?

**Files:** `docs/comparison/`

**Completion tests:** Both previews at two sizes, paired screenshots, comparison checklist, interaction tests; unresolved required deviations block PASS.

**Completion answer:** Captured Qt Designer Preview and imguiUi at 640 × 320 and after shrinking to 480 × 240. Both maintained the explicit margins, button spacing and row order. The Name field shrank by 160 pixels in both. Native font and control sizes account for the different input origins. The user confirmed callback and disabled-state behavior in T22c, T16c and T22d3. See [measurements and four screenshots](docs/comparison/README.md). Was the smallest step taken? Yes. This comparison required no runtime changes. Remaining: T24 clean build verification.

---

## T24 — Verify clean MVP build and document use

**Status:** PASS
**Depends on:** T23

**Goal:** Verify clean MVP build and document use.

**Notes:** No new features; clean build and regression run.

**Questions:** Which platform-specific limitations remain?

**Files:** `README.md`, `docs/compatibility.md`, `task.md`

**Completion tests:** Clean configure/build/CTest, demo launch, no Qt runtime linkage (inspect platform binary dependencies), all gates recorded.

**Completion answer:** Configured two fresh CMake build directories with DESIGNERUI_BUILD_PREVIEW set to ON and OFF, built all targets, and ran CTest. All 10 preview and 8 headless tests passed. The clean preview ran with assets/forms/properties.ui until the three-second smoke timeout (124). On Linux, ldd listed Vulkan, XCB and system libraries with no Qt library or missing dependency. The README documents both builds and the launch command. Unicode composition, clipboard transfer limits and supported .ui features are documented in docs/compatibility.md. Was the smallest step taken? Yes. Verification required only a ledger update. Remaining: post-MVP toolkit expansion.

---

# Post-MVP widget and wrapper expansion

These tasks extend the project after the existing MVP comparison and clean-build gates. Split each task into the smallest independently testable model, import, event and renderer steps before implementation. Keep the core free of Qt, ImGui and VSG; reuse the existing deferred event and style rules.

## T25 — Extract a reusable ImGui wrapper library

**Status:** PASS
**Depends on:** T24

**Goal:** Provide a documented CMake backend target with reusable wrappers for the supported label, button, text input and checkbox controls.

**Notes:** Separate the backend from the `imguiUi` example, centralize scoped style, stable IDs, measurement and drawing, and retain the existing VSG/vsgImGui integration. Define ownership and event-dispatch boundaries; do not add a second ImGui context or windowing system.

**Completion tests:** Build a separate consumer against the backend target; headless ImGui tests cover rendering, sizing, style restoration and event delivery; verify `imguiUi` regressions.

**Completion answer:** Extracted the drawing implementation into the reusable `designerui_imgui` CMake target and exposed `ui::drawForm` through `ui/ImGuiBackend.hpp`. Both `imguiUi` and `uiDesigner` link the target. Updated the ImGui style test to consume the public target and header. Documented that applications own the ImGui context, frame, window, and event queues, and dispatch queued events after drawing. Preview configure/build and CTest passed (10/10); headless configure/build and CTest passed (8/8). Was the smallest step taken? Yes. The renderer was extracted without changing widget behavior or adding a second context. Remaining: T26 QComboBox and T26a button/container styling.

---

## T26 — Support QComboBox

**Status:** PASS
**Depends on:** T25

**Goal:** Import and render a combo box with ordered items and a selected index, using a reusable ImGui wrapper and deferred typed change callbacks.

**Notes:** Define supported item text, initial selection, invalid-index behavior and programmatic setter semantics; diagnose unsupported item properties.

**Completion tests:** Headless model/import/event tests plus a Qt Designer fixture and manual selection/resize comparison.

**Completion answer:** QComboBox model, importer and ImGui rendering are complete. Ordered items, default and explicit currentIndex, empty lists, enabled state, sizing and invalid index handling are covered. The user manually confirmed that selecting an item works, the disabled combo remains unchanged, and resizing works. All 10 preview tests and all 8 headless tests pass. See T26.1–T26.3 for step evidence. Remaining: none.

### T26.1 — Add combo box model and value accessors

**Status:** PASS
**Goal:** Store ordered item strings and a selected index in the form model, with typed accessors and validated programmatic updates.
**Decisions:** Empty combos use index -1. Nonempty combos default to index 0. Out-of-range setters throw `std::out_of_range`; unchanged values are accepted.
**Completion tests:** Model tests cover empty items, ordering, defaults, updates, unchanged updates and invalid indices.
**Completion answer:** Added `ui::ComboBox` with ordered item strings and a selected index, plus Form accessors for adding, reading, and updating the index. Empty lists use -1. Nonempty lists select index 0 by default. Invalid explicit selections throw `std::out_of_range`; setting the current selection again is accepted. Extended the form model test for ordering, default and explicit selection, empty items, unchanged updates, and invalid names/types/indices. Updated the class diagram. `cmake --build /tmp/imguiui-headless-t04 --target form_test --parallel 4` and `/tmp/imguiui-headless-t04/form_test` passed. Was the smallest step taken? Yes, this step only adds retained combo state and typed accessors. Remaining: T26.2 importer support.

### T26.2 — Import QComboBox items and currentIndex

**Status:** PASS
**Depends on:** T26.1
**Goal:** Import ordered item text and the selected index, diagnosing unsupported item properties and invalid indices.
**Completion tests:** Qt Designer fixtures and importer tests for ordering, default selection, currentIndex and diagnostics.
**Completion answer:** Imported ordered QComboBox item text, optional currentIndex and enabled/sizing properties. Missing currentIndex selects item 0, while an empty list uses -1. Unsupported item properties produce structured warnings; malformed items and invalid indices produce errors. Added fixtures for explicit/default/empty selections and invalid indices. `cmake --build build --parallel 4` and `ctest --test-dir build --output-on-failure` passed (10/10). Was the smallest step taken? Yes, this step only handles XML import and diagnostics. Remaining: T26.3 rendering and selection events.

### T26.3 — Render combo box and dispatch selection events

**Status:** PASS
**Depends on:** T26.2
**Goal:** Draw a combo box through the reusable ImGui backend and provide deferred typed selection change callbacks.
**Completion tests:** Headless rendering/event tests and manual Qt Designer comparison for selection, disabled state and resizing.
**Completion answer:** Added a combo selection event queue that updates model state immediately, dispatches typed selected-index callbacks after drawing, ignores unchanged and disabled selections, and defers callback-triggered changes to the next dispatch. Added direct and nested-layout ImGui rendering, selection logging in the preview, and `assets/forms/combobox.ui` with enabled and disabled examples. Preview build and CTest passed (10/10); headless build and CTest passed (8/8); `uic assets/forms/combobox.ui` passed. The user confirmed that selection, disabled behavior, and resizing work. Was the smallest step taken? Yes, it reuses the existing retained form and deferred event design. Remaining: none.

---

## T26a — Style button borders and container backgrounds

**Status:** PASS
**Depends on:** T25

**Goal:** Give supported Qt controls that have frames in Qt Designer matching one-pixel ImGui borders in the light theme, and let applications assign background colors to individual QWidget containers.

**Notes:** Apply the scoped border to QPushButton, QLineEdit, QComboBox and the QCheckBox indicator. Labels have no frame by default. Resolve border color, border width, and optional container fill through the existing theme and widget overrides. Draw each container fill behind its children, clipped to its assigned rectangle. Keep unstyled containers transparent.

**Completion tests:** Check that widget styles are restored after drawing and that borders preserve control size and interaction. In the uiDesigner sample, give the palette and inspector distinct background colors and verify that fills follow their bounds on resize and leave child controls visible.

**Progress:** Added semantic palette roles and built-in light/dark themes, selected and disabled styles, menu/status bar theme mappings, and scoped backend colors. Updated the preview theme selection, README usage and precedence notes, class diagram, and theme role assertions. The full project builds successfully. Manual light/dark comparison remains pending.

**Completion answer:** PENDING — needs visual confirmation of light and dark states in text, buttons, inputs, checkboxes and sliders.

---

## T27 — Support QSpinBox and QDoubleSpinBox

**Status:** PASS
**Depends on:** T25

**Goal:** Import and render integer and floating-point numeric inputs using reusable ImGui wrappers and deferred typed callbacks.

**Notes:** Define supported ranges, initial values, step, decimal precision and clamping; diagnose unsupported properties. Provide separate typed APIs and callbacks for integer and floating-point controls. Apply theme and border styles to both.

**Completion tests:** Headless range, initial-value, setter and callback tests; Qt Designer fixtures and manual editing/comparison for both types.

**Progress:** Added the numeric model, Qt5 import support, ImGui controls, typed deferred callbacks and regression fixtures. Preview CTest passed (10/10), headless CTest passed (8/8), and `uic tests/fixtures/spinboxes.ui` passed. The user confirmed both controls behave the same as Qt Designer.

**Completion answer:** QSpinBox and QDoubleSpinBox import their ranges, values, step sizes, enabled state and supported decimal precision. Initial and edited values clamp to the range; doubles round to the configured precision. Added separate typed getters, setters and deferred callbacks, ImGui rendering for direct and nested controls, and warnings for unsupported widget properties. Preview CTest passed (10/10); headless CTest passed (8/8); `uic` accepted the fixture; the user confirmed both controls behave the same as Qt Designer. Remaining: none.

---

## T28 — Support QSlider

**Status:** PASS
**Depends on:** T25

**Goal:** Import and render horizontal and vertical integer sliders with range, value and deferred change callbacks.

**Notes:** Import orientation, minimum/maximum, initial value, singleStep and enabled state; clamp values to the range. Mouse dragging selects integer positions throughout the range, while arrow keys change by singleStep. Diagnose unsupported slider features such as pageStep and tick marks.

**Completion tests:** Headless orientation/range/value/event tests; Designer fixtures and manual drag, keyboard and resize checks.

**Progress:** Added QSlider model/import support, horizontal and vertical ImGui rendering, step-aware keyboard changes, deferred callbacks and fixtures. A headless multi-slider interaction test verifies a clicked slider changes by singleStep without changing another slider. Preview CTest passed (10/10), headless CTest passed (8/8), `uic tests/fixtures/sliders.ui` passed, and the user confirmed dragging and arrow-key behavior.

**Completion answer:** Added horizontal and vertical QSlider model, importer, ImGui controls, theme mapping, value accessors and deferred integer callbacks. Mouse dragging selects any integer in range; arrow keys on the clicked slider change by singleStep. Unsupported properties such as pageStep generate diagnostics. Preview CTest passed (10/10), headless CTest passed (8/8), `uic` accepted the fixture, and the user confirmed drag and arrow-key behavior. Remaining: none.

---

## T29 — Bind application logic to loaded forms

**Status:** PASS
**Depends on:** T25

**Goal:** Provide a documented application-facing API to load a form, resolve named widgets and bind typed C++ lambdas and business logic.

**Notes:** Support registration, replacement and unregistration; typed getters/setters and deferred events for supported controls; clear lifetime and error handling. Allow an application-owned controller or binding registry to connect logic after loading, without executing code or embedding lambdas in XML. Review current separate event queues and establish deterministic ordering and reentrancy semantics before expanding them.

**Completion tests:** Build an independent example application that loads a form, binds capturing lambdas, reads and updates values, unregisters handlers and handles wrong names/types. Headless tests cover lifetimes, silent setters, deferred events and callback-induced changes; manually verify a user interaction.

**Progress:** Added `ui::FormController` as the application-facing binding and dispatch API, a separate `form_binding_example`, and tests for typed names, silent setters, replacement/unregistration, capture lifetime, fixed cross-type dispatch order, callback-induced deferral and exception recovery. Preview CTest passed (12/12); headless CTest passed (10/10); the independent example runs. The user manually confirmed editing Name, toggling Visible, and using Apply and Reset in the controller-backed preview.

**Completion answer:** Applications can bind typed C++ callbacks to named widgets through `ui::FormController`, update and read form values, and dispatch deferred UI events after drawing. Registration replacement, unregistration, callback capture lifetime, dispatch ordering, reentrancy, and errors are documented and covered by headless tests. The independent example and controller-backed preview work, and the user confirmed the form interactions manually.

---

## T29a — Support a QMainWindow menu bar

**Status:** PASS
**Depends on:** T25,T29

**Goal:** Load a Qt Designer QMainWindow with a central QWidget and a QMenuBar. Render its menus above the central content and let applications bind named actions to C++ callbacks.

**Notes:** Resolve QMenu and QAction references by object name and preserve the order specified by Qt Designer's addaction elements. Support text, separators and disabled actions. Report unresolved references and unsupported menu features.

**Completion tests:** Open the same fixture in Qt Designer and imguiUi. Verify menu order, ensure a selected action dispatches its callback once and a disabled action dispatches none, and check that the menu bar reserves space when resizing.

**Progress:** Added QMainWindow/QMenuBar import with named QAction bindings, menu and action ordering, separators, enabled state, Qt mnemonic display handling, and a sample form. The ImGui preview renders the menu bar using its host window's menu-bar region. The project builds and the headless import/callback test passes (1/1). The user confirmed the menu interaction and resize behavior in Qt Designer and the preview.

**Completion answer:** QMainWindow forms now import a central widget and an ordered QMenuBar. Named QAction callbacks dispatch once through FormController; separators, disabled actions and Qt mnemonic display text are handled. The user confirmed menu order, action behavior and resize space in Qt Designer and the preview.

---

## T29b — Support a QMainWindow status bar

**Status:** PASS
**Depends on:** T29a

**Goal:** Import an optional QStatusBar and display an application-controlled message along the bottom of the window.

**Notes:** Reuse the QMainWindow support from T29a. Let application code set, replace and clear the message by status bar object name. Reserve space below the central widget while the window resizes.

**Completion tests:** Compare status bar placement in Qt Designer and imguiUi. In the sample, have a menu action update the status message. Verify replacement, clearing, resize behavior and a form with the status bar omitted.

**Progress:** Added optional QStatusBar import, bottom-row rendering that reserves central content space, and controller APIs to read, replace and clear messages by object name. Open/About replace the sample message and Exit clears it. The project builds and headless menu/status tests pass (1/1), including a form without a status bar. The user confirmed status placement, resize behavior, and message update/clear actions against Qt Designer.

**Completion answer:** QMainWindow forms can include an optional QStatusBar with an application-controlled message. `FormController` supports reading, replacing and clearing the message by object name. The renderer reserves bottom space and keeps the status row at the bottom during resizing. Headless tests cover message changes and forms without a status bar, and the user confirmed the visual behavior.

---

## T30 — Support images and icons on buttons

**Status:** PASS
**Depends on:** T25

**Goal:** Import and render button images/icons suitable for toolbar buttons through reusable ImGui wrappers.

**Notes:** Define the supported Qt icon/pixmap properties and resource/path subset, icon size, text-and-image layout, diagnostics for missing/unsupported assets, and clear texture ownership and release. Keep image loading and GPU resources out of the core model; use the existing VSG/vsgImGui integration without a second window or ImGui context.

**Completion tests:** Headless tests for import, resource resolution and missing assets; Qt Designer fixture and manual checks for image-only and image-plus-text buttons, resizing and cleanup.

**Progress:** Added QPushButton/QToolButton icon import for local `normaloff` paths, icon size and supported text/icon placement. Paths resolve relative to each `.ui`; missing files and Qt resource URLs produce structured warnings. Added a VSG/vsgImGui texture registry with reference-counted cleanup, direct ASCII PPM loading, and optional vsgXchange formats. The build succeeds; import/resource tests pass (1/1), the CPU texture-loading test passes (1/1), and Qt `uic` accepts both fixtures. The user confirmed image-only, mixed-content, text-under-icon, and resize behavior in the preview.

**Completion answer:** QPushButton and QToolButton can display local image icons with configurable icon sizes and supported text/icon placement. Paths resolve relative to the `.ui`; missing files, Qt resource URLs, and alternate icon states are diagnosed. VSG texture resources are owned by `ImageTextures` and released with its lifetime. The user confirmed the icon layouts and resizing in the preview.

---

## T31 — Support checkable and persistent button modes

**Status:** PASS
**Depends on:** T29

**Goal:** Support momentary buttons and checkable buttons that stay up or down, including imported initial state and typed toggle callbacks.

**Notes:** Define Qt `checkable`/`checked` mapping, programmatic setters without implicit events, disabled behavior, repeated clicks and pressed versus persistent checked appearance. Explicitly diagnose unsupported exclusive button-group behavior until it is implemented.

**Completion tests:** Headless import/state/event tests plus manual checks that a checkable toolbar-style button stays down after release, toggles once per click and remains independent of momentary buttons.

**Progress:** Added `checkable`/`checked` import and model state for QPushButton/QToolButton, silent programmatic setters, typed `onToggled` callbacks, deferred toggle notifications, and persistent checked styling. QButtonGroup and `autoExclusive` generate warnings. The project builds; button state/event tests pass (1/1), all CTest checks pass (16/16), and Qt `uic` accepts the fixture. The user confirmed toggling, persistent checked appearance, callback output, and momentary button independence.

**Completion answer:** QPushButton and QToolButton now support momentary and persistent checkable modes. Initial checked state imports from Qt Designer; programmatic setters remain silent; user toggles emit typed deferred callbacks. Disabled controls do not toggle, checked styling persists after release, and unsupported exclusive groups produce warnings. The user confirmed toggle and momentary behavior.

---

## T32a — Add semantic palettes and complete widget states

**Status:** PASS
**Depends on:** T25

**Goal:** Add named light and dark palettes with semantic color roles, checked/selected and disabled appearances, and documented theme precedence.

**Notes:** Define roles for window/surface backgrounds, text/muted text, border, accent, selection, hover, active, checked and disabled states. Provide built-in light and dark palettes without copying upstream palette assets. Preserve precedence: palette defaults, widget type, ordered classes, per-widget override. Keep resolution independent of ImGui; apply disabled and checked states through scoped backend styling. Verify readable contrast.

**Completion tests:** Headless semantic role, palette, precedence and state tests; backend scoped-style restoration tests; manual light/dark comparison across text, buttons, inputs, checkboxes and sliders.

**Completion answer:** Built-in light and dark palettes now provide semantic roles for surfaces, text, borders, selection, hover, active, and disabled states. Widget styles preserve palette → type → ordered classes → widget override precedence. The user confirmed both themes work and verified the improved light border contrast.

---

## T32b — Load and save constrained CSS themes

**Status:** PASS
**Depends on:** T32a

**Goal:** Let applications load and save reusable themes using a documented CSS-like subset with Bootstrap-style custom properties.

**Notes:** Support CSS custom properties, light/dark variant selectors, supported widget-type selectors, and ordered `.class` selectors. Map supported declarations to the semantic roles and style properties from T32a. Validate colors, spacing and rounding; return structured diagnostics for malformed, unsupported and unknown declarations. Do not provide a browser CSS engine or full Qt QSS compatibility.

**Completion tests:** Headless parser, diagnostics, validation, precedence and serialization round-trip tests for multiple variants; preview-selectable variants and manual visual checks.

**Progress:** Added the constrained parser/serializer API with built-in light/dark variants, semantic root variables, widget-type and class selectors, supported visual declarations, range/color validation, and line-numbered diagnostics. The preview accepts `--theme` and `--variant`; added an example theme, usage documentation, a class diagram update, and parser round-trip/diagnostic tests. The project builds and the focused theme tests pass (2/2). The user confirmed the example theme preview in both light and dark variants.

**Completion answer:** Applications can parse and serialize the supported CSS-like theme subset, use built-in light/dark variants and semantic palette variables, and apply type and class styling. Invalid or unsupported values return line-numbered diagnostics. The preview loads theme files with `--theme` and selects variants with `--variant`; the user confirmed the example theme in both modes.

---

## T33 — Add a core C++ form builder

**Status:** PASS
**Depends on:** T25

**Goal:** Construct a `ui::Form` from C++ with a small typed, nested builder API over the existing core model.

**Notes:** Keep Qt5 import unchanged and optional. The builder produces the same `Form` consumed by the existing renderer and controller. Start with root, vertical/horizontal layouts, labels, buttons, and text inputs; do not add a second widget model or callback system.

**Completion tests:** Build and run a headless example linked to `designerui_core` only. Assert its widget tree, names, layout order, and values. Existing Qt5 importer tests remain unchanged and pass.

**Progress:** Added a typed nested builder over the existing `Form` methods for vertical/horizontal layouts, labels, buttons, and text inputs. Added a headless example target linked only to `designerui_core`; its checks cover the widget tree, names/order, values, initial size, margins, and spacing. Documented the core-only path. The project builds and all CTest checks pass (18/18); no importer code or callback APIs changed.

**Completion answer:** Applications can construct a nested `ui::Form` directly in C++ with `FormBuilder` and `LayoutBuilder` for vertical/horizontal layouts, labels, buttons, and text inputs. The core-only example verifies hierarchy and values. It uses the existing model and leaves `.ui` import and `FormController` callback APIs unchanged.

---

## T34 — Match a builder form to a Qt import

**Status:** PASS
**Depends on:** T33

**Goal:** Verify that C++ construction and `.ui` import create equivalent core forms for the same supported interface.

**Notes:** Extend the builder only as needed to express `assets/forms/properties.ui`. Compare normalized model data, including widget types/names, hierarchy, values, sizing, and layout properties. Do not require XML formatting or generated source equality.

**Completion tests:** Headless parity test builds the C++ form and imports the Qt fixture, then compares their normalized structures. The existing importer test suite still passes without importer changes.

**Progress:** Extended `LayoutBuilder` with checkbox, spacer, and orientation-aware stretch support. Added a code-built version of `properties.ui` and a normalized tree comparison test against the existing Qt importer. The parity test passes; the full CTest suite passes (19/19). No importer implementation changes were needed.

**Completion answer:** `FormBuilder` now constructs a code version of `assets/forms/properties.ui`, including checkbox state, spacers, layout sizing and stretch. A headless parity test compares the normalized model tree with the imported fixture. All CTest checks pass (19/19), and the existing importer implementation remains unchanged.

---

## T35 — Compose reusable C++ UI components

**Status:** PASS
**Depends on:** T33

**Goal:** Let applications compose named subcomponents, such as a labeled input and an action row, from builder functions.

**Notes:** Use the same builder and `Form` model. Keep object names unique and predictable for application bindings. Preserve the existing `FormController` callback registration and lambda signatures exactly; do not put callbacks in component serialization.

**Completion tests:** Headless example composes two components, checks their names and values, and registers/dispatches a capturing lambda with the existing `FormController` API.

**Progress:** Added C++ component helpers for labeled text inputs and action rows, and used them to compose the properties form. Added a core-only headless test for predictable names and existing `FormController` click/text lambda registration and dispatch. All CTest checks pass (20/20).

**Completion answer:** Applications can compose labeled text inputs and action rows from ordinary C++ helper functions. The helpers create stable object names in the existing `Form` model. A headless test confirms current `FormController` click and text-edit lambdas register and dispatch unchanged. All CTest checks pass (20/20).

---

## T36 — Preview a C++-built form without Qt import

**Status:** PASS
**Depends on:** T34,T35

**Goal:** Render a builder-created form through the existing ImGui backend without loading a `.ui` file or linking the Qt5 importer.

**Notes:** Keep the current `.ui` preview workflow intact. Use the same `FormController` callbacks and rendering path. Avoid running a second ImGui/VSG context or introducing a builder-only backend.

**Completion tests:** Build the code-first preview target without `designerui_qt5_importer`; verify headless bindings and manually compare its controls with the imported properties form.

**Progress:** Added the `imguiUiBuilder` preview target using the existing VSG/ImGui render path and code-built properties form. It links the ImGui backend and application callbacks without linking the Qt5 importer, and has its own `--light`/theme options. The target builds, the link command contains no Qt5 importer, and all CTest checks pass (20/20). The user confirmed the code-built preview looks and behaves like the imported properties form.

**Completion answer:** Code-built forms now render through `imguiUiBuilder` using the existing ImGui backend and application callbacks without loading `.ui` XML or linking the Qt5 importer. The user confirmed its visual and interaction parity with the imported properties form.

---

## T37 — Export supported forms to Qt Designer `.ui`

**Status:** PASS
**Depends on:** T34,T35

**Goal:** Save builder-created `Form` models as valid Qt Designer files for the supported widget and layout subset.

**Notes:** Export from the core model through a separate Qt5 exporter target; do not change or replace import. Start with the properties form subset and diagnose unsupported model features. Keep callback lambdas and application logic outside `.ui` files. Model parity tests provide coverage before serialization.

**Completion tests:** Export a builder form, validate it with Qt `uic`, re-import it, and compare the normalized model with the original. Existing `.ui` import workflow and fixtures remain unchanged.

**Progress:** Added a separate exporter target and structured diagnostics for model features outside the initial QWidget/layout/basic-control subset. Added a test that exports the C++ properties form, re-imports it, and compares normalized models; Qt `uic` validates the generated file. All CTest checks pass (22/22); the existing `.ui` import path and importer implementation remain unchanged.

**Completion answer:** Builder-created forms in the supported QWidget/layout/basic-control subset can be exported to Qt Designer XML with `exportQt5Form`. Unsupported model features return structured object-specific diagnostics. The exported properties form passes Qt `uic` and re-imports to an equivalent normalized model. All CTest checks pass (22/22).

---

## T38 — Generate C++ builder code from Qt `.ui`

**Status:** PASS
**Depends on:** T34,T35

**Goal:** Generate deterministic C++ construction code from an imported `.ui` form, similar to `uic` generating setup code.

**Notes:** Generate code for the `FormBuilder`-supported subset and return diagnostics for unsupported model features. The generated factory creates the same `ui::Form` using core only; applications register their existing `FormController` lambdas separately and unchanged. This is structural code generation, not translation of arbitrary C++ logic.

**Completion tests:** Generate code for `properties.ui`, compile and run it without the Qt importer linked into the generated-form executable, then compare its normalized model to the imported form. Repeated generation produces identical source.

**Progress:** Added a form-to-C++ generator library and `uiToBuilder` command-line tool. CMake generates builder source for `properties.ui`, compiles and runs a form executable linked only to `designerui_core`, and compares its normalized model with the imported form. Deterministic output and unsupported-feature diagnostics are tested. The full CTest suite passes (25/25).

**Completion answer:** `uiToBuilder` generates deterministic C++ construction code for the supported `FormBuilder` subset. The generated properties form compiles and runs without linking the Qt importer and matches the imported form's normalized model. Unsupported features return diagnostics; application callbacks remain registered separately through the existing `FormController` API. All CTest checks pass (25/25).

---

# Builder parity expansion

The core `Form` model and Qt importer support more controls than the first `FormBuilder` MVP. Extend the fluent API a small widget family at a time, compare each code-built fixture with its imported `.ui` counterpart, and keep the importer and callback APIs unchanged.

## T39 — Add common builder configuration and style modifiers

**Status:** COMPLETE
**Depends on:** T35

**Goal:** Configure enabled state, sizing constraints, style classes, and per-widget overrides while building forms.

**Notes:** Keep styles in the existing `Form` model and resolve them through the existing `Theme`; do not add a second style system. Preserve min/max sizes, size policies, stretch, and palette → type → ordered class → widget override precedence.

**Completion tests:** Headless tests build and configure a widget, check resolved style and sizing, and compare the configuration with an equivalent imported fixture.

**Completion answer:** Builder APIs now configure root and direct child enabled state, sizing, style classes, and per-widget style overrides. Styling continues through the existing Theme resolver and precedence rules. The sizing and enabled model matches `tests/fixtures/size_bounds.ui`; the test also verifies resolved class and widget override styling. All 26 CTest tests pass.

---

## T40 — Add nested QWidget containers to the builder

**Status:** COMPLETE
**Depends on:** T39

**Goal:** Compose nested containers with child layouts and widgets using the builder.

**Notes:** Create the existing `Container` model nodes; keep object names and parent relationships stable. Do not change the importer.

**Completion tests:** Build the nested-container fixture in C++, compare normalized forms with `.ui` import, and run existing container importer tests.

**Completion answer:** `LayoutBuilder::container` now creates a `Container` model node and exposes its contents through a nested builder scope. The new parity test covers nested containers, layouts, parent relationships, enabled state, sizing, and spacer data. All 27 CTest tests pass.

---

## T41 — Add QComboBox construction to the builder

**Status:** COMPLETE
**Depends on:** T39

**Goal:** Build combo boxes with ordered items, current index, and enabled/sizing configuration.

**Notes:** Match the existing model and importer behavior, including the empty-items case and valid selected-index rules.

**Completion tests:** Build the combo-box fixture in C++, compare it with its imported model, and verify existing typed change callbacks work unchanged.

**Completion answer:** `LayoutBuilder::comboBox` now accepts ordered items and an optional selected index, using the existing `Form::addComboBox` validation and defaults. The parity test covers selected, default-selected, and empty combos; existing controller callback tests still pass unchanged. All 28 CTest tests pass.

---

## T42 — Add spin boxes to the builder

**Status:** COMPLETE
**Depends on:** T39

**Goal:** Build integer and floating-point spin boxes with range, initial value, step, and decimal precision.

**Notes:** Preserve current validation, clamping, and separate typed accessors/callbacks. Keep the API on the existing `Form` model.

**Completion tests:** Build the spin-box fixture in C++, compare both control types with importer output, and verify existing typed callbacks.

**Completion answer:** `LayoutBuilder` now constructs integer and double spin boxes through the existing Form APIs. The fixture parity test checks default and custom values, ranges, steps, decimals, and disabled state. Typed controller tests remain green. All 29 CTest tests pass.

---

## T43 — Add sliders to the builder

**Status:** COMPLETE
**Depends on:** T39

**Goal:** Build horizontal and vertical sliders with range, value, step, and sizing configuration.

**Notes:** Preserve the existing `Slider` model and event behavior.

**Completion tests:** Build the slider fixture in C++, compare orientation/range/value with `.ui` import, and verify the existing typed change callback.

**Completion answer:** `LayoutBuilder::slider` now covers both orientations and uses existing value/range/step validation. The fixture test compares both orientations and confirms the typed slider change callback still fires. All 30 CTest tests pass.

---

## T44 — Add icon and checkable button options to the builder

**Status:** COMPLETE
**Depends on:** T39

**Goal:** Construct buttons with local icons, content placement, and persistent checked state.

**Notes:** Support the existing QPushButton/QToolButton model fields and image-path ownership. Keep programmatic setters silent and preserve current click/toggle callback signatures.

**Completion tests:** Build the button icon and button mode fixtures in C++, compare imported model values, and verify existing icon rendering and toggle behavior tests.

**Completion answer:** `LayoutBuilder::button` now exposes the existing icon path, icon size, content placement, checkable, and checked options while preserving its existing simple call form. The test compares icon and mode fixtures, including initially checked and disabled buttons; existing rendering and toggle tests pass. All 31 CTest tests pass.

---

## T45 — Add menus and status bars to the builder

**Status:** COMPLETE
**Depends on:** T39

**Goal:** Build menu bars, ordered menus/actions/separators, and optional status bars for the existing form model.

**Notes:** Preserve object-name bindings, disabled actions, status-message APIs, and the current FormController lambda pattern.

**Completion tests:** Build the main-window fixture in C++, compare normalized structure with `.ui` import, and verify named menu callbacks and status updates.

**Completion answer:** Builder APIs now create ordered menu bars, menus, actions, separators, and status bars using existing Form methods. A name-normalized parity test handles importer menu IDs and verifies disabled actions, callback binding, and status message updates. All 32 CTest tests pass.

---

## T46 — Extend `.ui` export and C++ generation to builder parity

**Status:** COMPLETE
**Depends on:** T40,T41,T42,T43,T44,T45

**Goal:** Export and generate builder code for the widget families added in T39–T45.

**Notes:** Keep import unchanged. Unsupported Qt features outside the core model continue to produce explicit diagnostics. Generated application callbacks remain separate.

**Completion tests:** Round-trip representative forms with `uic`, re-import and compare normalized models, compile generated C++ against `designerui_core` only, and run the existing importer/rendering regression suite.

**Completion answer:** The exporter now round-trips nested containers, combo boxes, integer/double spin boxes, sliders, icon/checkable buttons, menus, and status bars. Unrepresentable style classes and overrides produce explicit diagnostics. `uiToBuilder` now generates the same widget set plus enabled state, sizing, style modifiers, menus, and status bars. Generated code for controls, button modes, and a main window compiles against `designerui_core` only and matches imported models by object name. `uic` accepts the extended widget and main-window exports. All 35 CTest tests pass; `git diff --check` is clean.

---

# Post-MVP common widget additions

Keep each widget addition small and layered: core model, import, rendering, builder, then export and code generation. Do not change the existing `.ui` import workflow or callback conventions. These tasks start with read-only progress display and non-checkable titled containers; data views and exclusive radio groups remain larger follow-ups.

## T47 — Add a core QProgressBar model

**Status:** COMPLETE
**Depends on:** T46

**Goal:** Store progress value, minimum, maximum, orientation, and enabled state with validated accessors.

**Completion tests:** Headless model tests cover default and custom ranges, clamping or rejected values, orientation, and invalid bounds.

**Completion answer:** Added `ProgressBar` to the core form model with default and custom bounds, horizontal/vertical orientation, clamped value accessors, theme type identification, and the existing inherited enabled state. The focused `form_test` passes, and the full project build succeeds.

## T48 — Import basic QProgressBar properties

**Status:** COMPLETE
**Depends on:** T47

**Goal:** Import value, minimum, maximum, orientation, and enabled state; diagnose unsupported progress-bar properties.

**Completion tests:** Fixtures cover defaults, custom horizontal/vertical ranges, disabled state, and malformed bounds.

**Completion answer:** Qt `.ui` import now handles QProgressBar defaults, value/range, orientation, enabled state, clamps out-of-range values, and warns for unsupported properties. Fixtures cover horizontal/vertical and disabled bars, invalid orientation/ranges, and unsupported properties. `qt5_import_test` passes.

## T49 — Render QProgressBar with theme styling

**Status:** COMPLETE
**Depends on:** T48

**Goal:** Draw the progress fraction and track through the existing ImGui backend and theme.

**Completion tests:** Headless tests cover fraction, orientation, disabled styling, and style restoration; manually compare a preview fixture.

**Completion answer:** Progress bars now render horizontal and vertical tracks with fractional fills, theme accent, borders, and disabled colors. Layout measurement and drawing both handle progress bars inside nested layouts. The headless renderer, layout, and importer tests pass; the preview in `progress.png` confirms the bars are visible.

## T50 — Add QProgressBar to the C++ builder

**Status:** COMPLETE
**Depends on:** T49

**Goal:** Add a builder method that constructs the existing progress model without adding another style or event system.

**Completion tests:** Build a progress fixture in C++, compare it with `.ui` import, and verify its resolved theme style.

**Completion answer:** Added `LayoutBuilder::progressBar` with range and orientation arguments. The builder fixture matches `.ui` import, including clamping and disabled state, and confirms the dark theme resolves the progress bar track, accent fill, and border. `form_builder_progress_test` passes.

## T51 — Export and generate QProgressBar forms

**Status:** COMPLETE
**Depends on:** T50

**Goal:** Add progress bars to Qt `.ui` export and deterministic builder code generation.

**Completion tests:** Round-trip with `uic`, re-import and compare models, and compile generated code against `designerui_core` only.

**Completion answer:** Qt `.ui` export now writes QProgressBar class, range, value, orientation, and enabled state. Builder code generation emits deterministic `progressBar` calls and enabled configuration. Export round-trip, `uic`, code generation, and generated-source parity tests all pass; generated code compiles linked to `designerui_core` only.

## T52 — Add a titled container model for QGroupBox

**Status:** COMPLETE
**Depends on:** T46

**Goal:** Represent a non-checkable group box title and ordered child widgets using the existing form tree.

**Completion tests:** Headless model tests cover title, parent/child order, enabled inheritance, and invalid IDs.

**Completion answer:** Added a titled `GroupBox` node with ordered children and form insertion support. Layout measurement and arrangement traverse its nested layout, and headless tests cover title, hierarchy, enabled inheritance, invalid IDs/parents, and layout traversal.

## T53 — Import non-checkable QGroupBox containers

**Status:** COMPLETE
**Depends on:** T52

**Goal:** Import QGroupBox title, enabled state, sizing, and nested layout while diagnosing checkable group boxes and unsupported properties.

**Completion tests:** Qt Designer fixtures cover title, nested controls, disabled state, and unsupported checkable mode.

**Completion answer:** The Qt importer now creates group-box model nodes, preserves title, enabled state and sizing, and imports nested layouts and controls. Checkable group boxes emit an explicit unsupported-feature diagnostic. Import fixtures and headless assertions pass.

## T54 — Render QGroupBox with theme styling

**Status:** PASS
**Depends on:** T53

**Goal:** Draw a titled, bordered group container around its children using existing theme colors and layout behavior.

**Completion tests:** Headless tests cover child layout, border and title styling, clipping, and style restoration; manually compare a preview fixture.

**Completion answer:** Added theme colors for group-box title, frame, and background. Group frames receive a 12 px outer horizontal margin inside their parent; child content has a further 12 px horizontal inset, a 24 px title band, and an 8 px bottom inset. If the group's immediate child layout has no spacing, its stacked controls receive a 6 px gap; configured nonzero spacing is preserved. Group boxes with preferred vertical sizing share extra height in their parent vertical layout while leaving a 12 px bottom gutter after the last group. Headless tests check group dimensions, exact child positions, default and explicit spacing, nonnegative clipped bounds, extra-height distribution, and the bottom gutter. The ImGui style test verifies title and border colors and style restoration. After reviewing `t54.png` and iterating on the requested padding and trailing space, the user confirmed the final visual result looks good. Commands: `cmake --build build --parallel 4` passed; `ctest --test-dir build -R 'group_box|layout_test|imgui_style_test' --output-on-failure` passed (4/4). An earlier full CTest run had 40/41 passing; `form_builder_export_test` reports existing unsupported style classes on `nameRow`, `nameLabel`, and `nameEdit`. Changed files: `src/layout/Layout.cpp`, `src/style/Theme.cpp`, `src/backends/imgui/Draw.cpp`, `tests/group_box_test.cpp`, `tests/imgui_style_test.cpp`, `task.md`. Was the smallest step taken? Yes: the change uses the existing layout solver and tests its shared group-box sizing and spacing behavior. Remaining: T55.

## T55 — Add QGroupBox to the C++ builder

**Status:** PASS
**Depends on:** T54

**Goal:** Add a nested group-box builder method that preserves object names and supports the existing configuration modifiers.

**Completion tests:** Build the group-box fixture in C++, compare it with `.ui` import, and check theme resolution.

**Completion answer:** Added `LayoutBuilder::groupBox(name, title, content)`, returning the existing group model's ID and passing a nested builder scope to the content callback. The new headless test builds the existing `group_box.ui` fixture and compares its full model with import, including names, hierarchy, sizing, initial window size and disabled state. It also verifies theme resolution, style-class and per-widget overrides, and empty content callbacks. `cmake --build build --parallel 4` passed; `ctest --test-dir build -R 'group_box|form_builder_(containers|modifiers|progress)_test|theme_test' --output-on-failure` passed (7/7). Changed files: `include/ui/FormBuilder.hpp`, `src/core/FormBuilder.cpp`, `tests/form_builder_group_box_test.cpp`, `CMakeLists.txt`, `task.md`. Was the smallest step taken to complete the goal? Yes: one builder method reuses the existing model and configuration modifiers. Remaining: T56 exports and generates group-box forms.

## T56 — Export and generate QGroupBox forms

**Status:** PASS
**Depends on:** T55

**Goal:** Add non-checkable group boxes to Qt `.ui` export and deterministic builder code generation.

**Completion tests:** Round-trip with `uic`, re-import and compare models, and compile generated code against `designerui_core` only.

**Completion answer:** The Qt exporter writes QGroupBox title, enabled state, sizing, and nested content; unsupported multiple direct children produce a diagnostic. Builder generation emits deterministic nested `groupBox` calls using the existing configuration emission. Extended the existing round-trip, code-generation and compiled-model parity tests with `group_box.ui`, and added a `uic` check for its exported file. `cmake --build build --parallel 4` passed, including generated group-box source in the target linked only to `designerui_core`. `ctest --test-dir build -R 'group_box|form_builder_export_parity|form_builder_codegen|generated_builder_parity|form_builder_.*uic' --output-on-failure` passed (10/10). Changed files: `src/exporters/qt5/Export.cpp`, `src/codegen/FormBuilderCodegen.cpp`, `CMakeLists.txt`, `tests/form_builder_export_parity_test.cpp`, `tests/form_builder_codegen_test.cpp`, `tests/generated_builder_parity_test.cpp`, `task.md`. Was the smallest step taken to complete the goal? Yes: added group-box handling to the existing exporter/generator and reused their parity test infrastructure. Remaining: T57–T59 are already complete; no later unfinished task is listed.

---

# Reusable and data-driven builder components

These tasks compose ordinary supported controls into reusable application components. A component is a C++ function that receives a `LayoutBuilder`; it does not require Qt Designer custom-widget plugins, a new core widget type, or changes to `.ui` import. Build each form from its current data snapshot; live add/remove updates can be planned separately if needed.

## T57 — Create reusable composite builder components

**Status:** COMPLETE
**Depends on:** T46

**Goal:** Provide reusable component functions that accept builder scope, data, and a stable name prefix, then compose existing controls and return IDs or a small handle for application binding.

**Notes:** Keep components independent of rendering and Qt. Preserve existing Theme and FormController APIs; register application callbacks outside the component function.

**Completion tests:** Build two instances of the same component, verify distinct stable names, hierarchy, values and style classes, and bind each returned control through the existing controller.

**Completion answer:** The reusable labeled text-input component now returns row, label, and input IDs, applies reusable style classes, and retains deterministic names from its prefix. The headless component test builds two instances, checks their data and hierarchy, then binds and dispatches changes through `FormController`.

## T58 — Build repeated rows from runtime data

**Status:** COMPLETE
**Depends on:** T57

**Goal:** Demonstrate a data-driven form by iterating over a supplied collection and calling `vertical()` or `horizontal()` once per record to build ordered rows.

**Notes:** Derive object names from stable record keys rather than display text or current row index. An empty collection creates an empty list container. The form represents one snapshot of the supplied collection.

**Completion tests:** A headless example/test covers empty, single-record and multi-record collections, verifies row order and contents, and confirms stable names for repeated builds with reordered data.

**Completion answer:** Added `namedValueRows`, which builds a vertical snapshot list and one horizontal row per record using its stable key in generated object names. Headless coverage checks empty, single and multiple records, data/order, style classes, and stable names after reordering.

## T59 — Bind row actions to record-specific application logic

**Status:** COMPLETE
**Depends on:** T58

**Goal:** Register existing `FormController` lambdas for each generated row action, capturing the record key by value so each button invokes the correct application behavior.

**Notes:** Keep lambdas out of the component structure and serialized `.ui`/builder code. Use the same named callback APIs used by imported forms.

**Completion tests:** Dispatch actions from multiple generated rows and verify each callback receives or resolves the matching record key; retain the imported-form callback regression tests.

**Completion answer:** Each generated data row now has a stable named action button. The separate application binding helper registers `FormController` lambdas that capture each key and callback by value; headless dispatch tests verify clicks resolve to the correct record keys.

---

# Simplify the ImGui renderer

Refactor `src/backends/imgui/Draw.cpp` in small steps. Preserve the public `drawForm` overloads, stable IDs, cursor-based direct-child placement, arranged rectangles, popup behavior, image handling, and deferred callback dispatch. Keep backend helpers private and the core free of ImGui dependencies. Resolve style and effective enabled state once per widget draw where practical. Use the existing value model and typed helpers; do not introduce a widget class hierarchy, runtime registration system, persistent style cache, or performance claims without measurements.

Keep intentional behavior corrections separate from mechanical extraction. Test observable drawing, geometry, interaction, and state restoration rather than helper names or branch counts. Reuse existing tests and add focused coverage only where it protects the change. Each task requires a completion answer after execution, including “Was the smallest step taken to complete the goal?” Record unrelated baseline failures separately; never describe an unrun or failed check as passing.

## T60 — Establish renderer behavior coverage

**Status:** NOT STARTED
**Depends on:** T56

**Goal:** Identify and cover the behavior that must survive the refactor.

**Notes:** Inspect current renderer tests first. Use representative direct and arranged forms, recording their intended sizing differences. Document existing failures, including the properties builder export failure, without fixing unrelated code.

**Completion tests:** Run existing renderer, layout and event tests. Fill only meaningful gaps for direct/arranged IDs, clipping, disabled controls, edit events, combo popups and style restoration; distinguish observed behavior from intended corrections.

---

## T61 — Extract shared group-box frame drawing

**Status:** NOT STARTED
**Depends on:** T60

**Goal:** Replace the two group-frame drawing blocks with one private helper.

**Notes:** Pass the resolved style and final frame rectangle. Preserve the current distinction between direct-child outer-margin calculation and already arranged group rectangles. Preserve title placement, background, border and clipping.

**Completion tests:** Direct and arranged groups retain their frame/title geometry and colors, including empty titles, custom styles and nested groups. Run group layout and renderer regressions.

---

## T62 — Apply disabled styling to group titles

**Status:** NOT STARTED
**Depends on:** T61

**Goal:** Use effective enabled state when choosing the group title color.

**Notes:** Use the existing disabled foreground color and inherited enabled state. Keep geometry and enabled-group colors unchanged.

**Completion tests:** A group disabled directly or through an ancestor uses the resolved disabled title color in both placement modes; enabled titles and following widgets retain their own colors.

---

## T63 — Handle empty group-frame rectangles

**Status:** NOT STARTED
**Depends on:** T62

**Goal:** Avoid drawing group frames with zero, negative or insufficient height.

**Notes:** Guard and clamp frame geometry before emitting draw-list primitives, including the title-height offset. Preserve ancestor clipping and avoid inverted border rectangles.

**Completion tests:** Render zero-width, zero-height and shorter-than-title groups in both placement modes. Verify valid geometry, no draw output for empty bounds, clipping and successful drawing of the next widget.

---

## T64 — Scope widget IDs, clipping and disabled state

**Status:** NOT STARTED
**Depends on:** T63

**Goal:** Use small private scope helpers to balance widget drawing state.

**Notes:** Extend the existing StyleScope/FrameBorderScope approach. Preserve progress bars’ explicit disabled-color handling and stack order. Keep Begin/End rules appropriate to each ImGui API; menu and child-window extraction follows later.

**Completion tests:** Verify state restoration after normal drawing, early exits and a controlled exception after scopes are entered. A subsequent widget/frame must draw successfully with the original state.

---

## T65 — Extract widget measurement

**Status:** NOT STARTED
**Depends on:** T64

**Goal:** Move the leaf-metrics lambda out of drawForm into a private measurement helper.

**Notes:** Preserve current font/style metrics and dimensions. Replace the implicit final std::get<Button> fallback with explicit supported-type handling and a clear error for unsupported measurement requests.

**Completion tests:** Existing layout rectangles remain unchanged for text, icon buttons, inputs, combos, spin boxes, sliders and progress bars; measurement restores style. Unsupported types are diagnosed deterministically.

---

## T66 — Share label drawing between placement modes

**Status:** NOT STARTED
**Depends on:** T65

**Goal:** Introduce the private drawing context and placement description while unifying label rendering.

**Notes:** The context holds references to the form, theme, event queues and optional textures. Placement distinguishes normal ImGui flow from an assigned rectangle. Keep the public API unchanged; retain existing implementations for other controls until their own tasks.

**Completion tests:** Direct and arranged labels retain text, stable IDs, clipping, disabled styling and cursor behavior; style and state restoration remain correct.

---

## T67 — Share button drawing between placement modes

**Status:** NOT STARTED
**Depends on:** T66

**Goal:** Route both button branches through one typed drawing helper.

**Notes:** Reuse existing button wrappers. Keep sizing differences explicit in placement and keep click/checkable-button event submission next to the button implementation.

**Completion tests:** Verify identical visible labels have distinct IDs, icons and content modes retain geometry, selected/disabled colors remain correct, and a click queues the expected events once for later dispatch.

---

## T68 — Share text-input drawing between placement modes

**Status:** NOT STARTED
**Depends on:** T67

**Goal:** Route text inputs through one typed drawing helper.

**Notes:** Keep the temporary editable string local to the text-input helper. Preserve the string adapter, direct sizing, arranged width, stable focus and deferred change notifications.

**Completion tests:** Direct and arranged inputs retain edited UTF-8/long values and focus across frames, suppress unchanged notifications, respect disabled state and dispatch callbacks after drawing.

---

## T69 — Share checkbox drawing between placement modes

**Status:** NOT STARTED
**Depends on:** T68

**Goal:** Route checkboxes through one typed drawing helper.

**Notes:** Keep checked-state temporaries and toggle-event submission local to the helper; preserve existing sizing and layout spacing.

**Completion tests:** In both placement modes, toggling updates the intended named checkbox once, identical labels remain independent, disabled controls do not change and style is restored.

---

## T70 — Share combo-box drawing between placement modes

**Status:** NOT STARTED
**Depends on:** T69

**Goal:** Route combo boxes through one typed drawing helper.

**Notes:** Preserve popup Begin/End behavior, selected-item focus and arranged width. Compare the final selected index with the initial value so selecting the current item retains existing unchanged-event semantics.

**Completion tests:** Cover empty items, initial selection, choosing another item and choosing the current item in both modes. Verify popup selection is usable with arranged clipping and notifications occur only for actual changes.

---

## T71 — Share integer spin-box drawing between placement modes

**Status:** NOT STARTED
**Depends on:** T70

**Goal:** Route integer spin boxes through one typed drawing helper.

**Notes:** Keep the editable integer and event submission local; preserve range/step handling, direct sizing and arranged width.

**Completion tests:** Edits and step actions in both modes preserve bounds and event behavior; disabled values remain unchanged and state is restored.

---

## T72 — Share double spin-box drawing between placement modes

**Status:** NOT STARTED
**Depends on:** T71

**Goal:** Route double spin boxes through one typed drawing helper.

**Notes:** Preserve decimal formatting, normal/fast steps and the overflow-safe fastStep helper. Keep temporary values local.

**Completion tests:** Both modes retain precision, range and step behavior, disabled handling and event semantics; the subsequent control inherits no temporary style or ID state.

---

## T73 — Share slider drawing between placement modes

**Status:** NOT STARTED
**Depends on:** T72

**Goal:** Route sliders through one typed drawing helper.

**Notes:** Preserve horizontal/vertical dimensions, the existing keyboard-focus behavior and local edited values. Use slider-specific event handling rather than the shared spinChanged flag.

**Completion tests:** Both orientations and placement modes retain mouse/keyboard editing, single-step behavior, focus isolation, disabled state and change notifications.

---

## T74 — Share progress-bar drawing between placement modes

**Status:** NOT STARTED
**Depends on:** T73

**Goal:** Route progress bars through one typed drawing helper.

**Notes:** Preserve direct default sizes, arranged vertical centering, fractions and explicit disabled palette handling. Progress bars emit no edit events.

**Completion tests:** Verify fractional fill bounds, both orientations, vertical centering, disabled colors, clipping and style restoration for both placement modes.

---

## T75 — Replace repeated type probes with exhaustive dispatch

**Status:** NOT STARTED
**Depends on:** T74

**Goal:** Use one std::visit dispatch to select the typed drawing helper for each widget.

**Notes:** Remove obsolete direct/arranged branches, pointer collections and shared edit flags. Explicitly handle structural, menu and spacer variants according to their traversal role. Avoid a generic silent fallback so new variant alternatives require an intentional handler.

**Completion tests:** Build all variant handlers and run renderer, event and layout regressions. Verify intentional non-rendering nodes remain harmless and unexpected use is diagnosed; public API and event timing remain unchanged.

---

## T76 — Extract menu-bar rendering

**Status:** NOT STARTED
**Depends on:** T75

**Goal:** Move menu traversal and action drawing into a private helper.

**Notes:** Keep action IDs, ordering, separators, enabled inheritance and deferred clicks intact. Balance menu scopes correctly, including when a menu does not open.

**Completion tests:** Menu fixtures retain ordering, disabled actions and single deferred action callbacks; menu/style stacks are restored when menus are closed or open.

---

## T77 — Extract status-bar and central-area handling

**Status:** NOT STARTED
**Depends on:** T76

**Goal:** Move status-bar discovery/drawing and central-area lifetime handling into private helpers.

**Notes:** Leave drawForm responsible for orchestration: menus, central content, then status bar. Preserve status-height reservation and ImGui child-window Begin/End semantics, including cleanup on exceptions.

**Completion tests:** Forms with and without status bars retain central bounds, status position, clipping and message text across resize. Child-window and style state restore on normal and exceptional exits.

---

## T78 — Validate the complete renderer refactor

**Status:** NOT STARTED
**Depends on:** T77

**Goal:** Confirm preserved rendering and interaction across the supported widget set.

**Notes:** Use the same imported and builder-created forms as the baseline. Review remaining conditions for actual behavioral decisions; do not pursue a numerical limit on if statements. Record the intentional disabled-title and empty-frame corrections separately.

**Completion tests:** Run the applicable renderer, layout, event, importer and builder suites and a headless build with preview disabled. Compare actual previews for properties, group boxes, numeric controls, progress bars, icon/checkable buttons and menus/status bars; exercise edits, callbacks and resize. Record visual evidence and any unrelated failures before marking PASS.

---
