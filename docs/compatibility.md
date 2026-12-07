# Qt Designer compatibility

The importer supports a root QWidget or QMainWindow. QMainWindow imports its central QWidget, QMenuBar with ordered QMenus/QActions, and optional QStatusBar. Supported widgets are QLabel, QPushButton, QToolButton, QLineEdit, QComboBox, QCheckBox, QSpinBox, QDoubleSpinBox, QSlider and QProgressBar; supported layouts are QHBoxLayout and QVBoxLayout, with fixed or expanding spacer items. Combo boxes import ordered item text and currentIndex. They default to the first item, or -1 when empty. Spin boxes import value, minimum, maximum, singleStep and enabled; QDoubleSpinBox also imports decimals. QSlider imports value, minimum, maximum, singleStep, orientation and enabled. QProgressBar imports value, minimum, maximum, orientation and enabled. Values outside their range are clamped. Slider mouse dragging selects integer positions throughout the range, while arrow keys change by singleStep. Progress bars use theme track, fill, border, and disabled colors. Nested layouts and containers render with inherited enabled state.

Supported widget properties include text, enabled state, minimum/maximum size, and the Fixed, Preferred and Expanding size policies. QPushButton and QToolButton support a single `iconset` `normaloff` image path relative to the `.ui` file, icon size, the listed QToolButton text/icon placements, and `checkable`/`checked` state. Qt resource URLs (`:/...`), `.qrc` collections, alternate icon states and themes are diagnosed and ignored. P3 ASCII PPM is loaded by the backend directly; other image formats use vsgXchange when that optional dependency is available. Images are owned by the VSG backend texture registry and released with it. Checkboxes support checked state. Checkable button state changes through a separate typed toggle callback; programmatic setters do not emit events. `autoExclusive` and QButtonGroup metadata produce warnings because exclusive groups are not implemented. Integer and double spin boxes require ordered finite ranges and a positive singleStep; decimal precision is supported from 0 through 9. Layouts support margins, spacing, `layoutdefault` and layout stretch. The renderer has native ImGui sizing constraints; full Qt geometry and style parity is not implemented.

## Common Qt Designer widgets not supported yet

This is a list of common unsupported widget types, not an exhaustive inventory of every Qt class. The importer currently reports unsupported widget structure as an error; these widgets are not silently replaced with another control.

| Qt Designer widget | Typical use | Current status |
| --- | --- | --- |
| `QTableWidget`, `QTableView` | Tabular data and editable cells | Not imported or rendered |
| `QListWidget`, `QListView` | Item lists and selections | Not imported or rendered |
| `QTreeWidget`, `QTreeView` | Hierarchical data | Not imported or rendered |
| `QTabWidget`, `QToolBox`, `QStackedWidget` | Switching between pages | Not imported or rendered |
| `QGroupBox`, `QFrame`, `QScrollArea`, `QSplitter` | Grouping, scrolling, or resizable panes | Not imported as containers |
| `QRadioButton` | Mutually exclusive choices | Not imported or rendered; exclusive button groups are also unsupported |
| `QProgressBar`, `QDial` | Progress and rotary value controls | Not imported or rendered |
| `QTextEdit`, `QPlainTextEdit` | Multiline text editing | Not imported or rendered |
| `QDateEdit`, `QTimeEdit`, `QDateTimeEdit`, `QCalendarWidget` | Date and time entry | Not imported or rendered |
| Custom/promoted widgets | Application-specific controls | Not imported unless explicitly added to the supported widget model |

Table, list, and tree widgets are likely candidates for a future data-backed model and builder API so applications can populate rows or items from runtime data.

Unknown semantic properties, including `styleSheet` (QSS), produce warnings and are ignored. Use `ui::importQt5Form` to obtain structured warnings containing severity, filename, object, property and message. `ui::loadQt5Form` prints warnings to standard error. Unsupported widget/layout structure, nonempty connections, malformed supported values, and duplicate names are errors. Unsupported QSS is never executed or applied.

The top-level `class` element and empty `resources` and `connections` elements are treated as harmless Designer metadata. Resource collection includes are recognized and diagnosed as unsupported; nonempty connections are errors. Other metadata and attributes have not yet been comprehensively audited; do not assume they are ignored safely. Root geometry width and height set the initial preview window size; its x/y position is ignored. The mapping from window dimensions to logical content size depends on display scaling and window decorations.

The Linux preview uses XCB clipboard transfers for UTF-8 text, without INCR support for large clipboard transfers. The installed VSG/vsgImGui keyboard path does not provide full composed Unicode input, and available glyphs depend on the ImGui font.
