# Qt Designer compatibility

The importer supports a root QWidget containing one supported widget or one layout, and nested QWidget containers with at most one child widget or layout. Supported widgets are QLabel, QPushButton, QLineEdit, QComboBox and QCheckBox; supported layouts are QHBoxLayout and QVBoxLayout, with fixed or expanding spacer items. Combo boxes import ordered item text and currentIndex. They default to the first item, or -1 when empty. Nested layouts and containers render with inherited enabled state.

Supported widget properties include text, enabled state, minimum/maximum size, and the Fixed, Preferred and Expanding size policies. Checkboxes support checked state. Layouts support margins, spacing, `layoutdefault` and layout stretch. The renderer has native ImGui sizing constraints; full Qt geometry and style parity is not implemented.

Unknown semantic properties, including `styleSheet` (QSS), produce warnings and are ignored. Use `ui::importQt5Form` to obtain structured warnings containing severity, filename, object, property and message. `ui::loadQt5Form` prints warnings to standard error. Unsupported widget/layout structure, nonempty connections, malformed supported values, and duplicate names are errors. Unsupported QSS is never executed or applied.

The top-level `class` element and empty `resources` and `connections` elements are currently treated as harmless Designer metadata. Nonempty connections and resources are not supported. Other metadata and attributes have not yet been comprehensively audited; do not assume they are ignored safely. Root geometry width and height set the initial preview window size; its x/y position is ignored. The mapping from window dimensions to logical content size depends on display scaling and window decorations.

The Linux preview uses XCB clipboard transfers for UTF-8 text, without INCR support for large clipboard transfers. The installed VSG/vsgImGui keyboard path does not provide full composed Unicode input, and available glyphs depend on the ImGui font.
