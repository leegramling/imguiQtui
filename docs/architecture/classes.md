# Main class and type relationships

This diagram documents the current public model and service types. Rectangles such as `Widget`, `Style`, and `LayoutResult` are structs, not class hierarchies. The ImGui backend and VSG preview also contain free functions and application integration code; they are not represented as model classes here.

```mermaid
classDiagram
    direction LR

    class Form {
        -vector~Widget~ widgets_
        -optional~ContentSize~ initialSize_
        +root() WidgetId
        +find(name) optional~WidgetId~
        +widget(id) Widget
        +setText(name, text)
        +setChecked(name, checked)
        +getButtonChecked(name) bool
        +setButtonChecked(name, checked)
        +setIntValue(name, value)
        +setDoubleValue(name, value)
        +addComboBox(parent, name, items, currentIndex) WidgetId
        +addSpinBox(parent, name, value, minimum, maximum, step) WidgetId
        +addDoubleSpinBox(parent, name, value, minimum, maximum, step, decimals) WidgetId
        +addSlider(parent, name, value, minimum, maximum, step, orientation) WidgetId
        +addMenuBar(name) WidgetId
        +addMenu(menuBar, name, text) WidgetId
        +addMenuAction(menu, name, text, enabled) WidgetId
        +addStatusBar(name) WidgetId
        +setStatusMessage(name, message)
        +getStatusMessage(name) string
        +getSliderValue(name) int
        +setSliderValue(name, value)
        +getCurrentIndex(name) int
        +setCurrentIndex(name, currentIndex)
        +resolveStyle(id, theme) Style
    }
    class FormBuilder {
        +initialSize(size)
        +root() LayoutBuilder
        +build() Form
    }
    class LayoutBuilder {
        +label(name, text) WidgetId
        +button(name, text) WidgetId
        +textInput(name, text) WidgetId
        +checkbox(name, text, checked) WidgetId
        +spacer(name, spacer) WidgetId
        +stretch(child, factor)
        +vertical(name, content, margins, spacing) WidgetId
        +horizontal(name, content, margins, spacing) WidgetId
    }

    class Widget {
        +string name
        +WidgetValue value
        +optional~WidgetId~ parent
        +bool enabled
        +WidgetSizing sizing
        +vector~string~ styleClasses
        +StyleOverride styleOverride
    }

    class WidgetValue {
        <<variant>>
        Container
        Label
        Button
        MenuBar
        Menu
        MenuAction
        StatusBar
        TextInput
        ComboBox
        SpinBox
        DoubleSpinBox
        Slider
        Checkbox
        Spacer
        VerticalLayout
        HorizontalLayout
    }

    class Container {
        +vector~WidgetId~ children
    }
    class Label {
        +string text
    }
    class Button {
        +string text
        +string iconPath
        +int iconWidth
        +int iconHeight
        +ButtonContent content
        +bool checkable
        +bool checked
    }
    class ButtonContent {
        <<enumeration>>
        TextAndIcon
        IconOnly
        TextOnly
        TextUnderIcon
    }
    class MenuBar {
        +vector~WidgetId~ menus
    }
    class Menu {
        +string text
        +vector~WidgetId~ actions
    }
    class MenuAction {
        +string text
        +bool separator
    }
    class StatusBar {
        +string message
    }
    class TextInput {
        +string text
    }
    class ComboBox {
        +vector~string~ items
        +int currentIndex
    }
    class SpinBox {
        +int value
        +int minimum
        +int maximum
        +int step
    }
    class DoubleSpinBox {
        +double value
        +double minimum
        +double maximum
        +double step
        +int decimals
    }
    class Slider {
        +int value
        +int minimum
        +int maximum
        +int step
        +Orientation orientation
    }
    class Checkbox {
        +string text
        +bool checked
    }
    class VerticalLayout {
        +vector~WidgetId~ children
        +Margins margins
        +int spacing
    }
    class HorizontalLayout {
        +vector~WidgetId~ children
        +Margins margins
        +int spacing
    }
    class Spacer {
        +Orientation orientation
        +float width
        +float height
        +SizePolicy policy
    }
    class WidgetSizing {
        +AxisSizing horizontal
        +AxisSizing vertical
    }
    class AxisSizing {
        +optional~float~ minimum
        +optional~float~ preferred
        +optional~float~ maximum
        +SizePolicy policy
        +int stretch
    }
    class Margins {
        +int left
        +int top
        +int right
        +int bottom
    }
    class ContentSize {
        +int width
        +int height
    }
    class SizePolicy {
        <<enumeration>>
        Fixed
        Preferred
        Expanding
    }
    class Orientation {
        <<enumeration>>
        Horizontal
        Vertical
    }
    class WidgetType {
        <<enumeration>>
        Container
        Label
        Button
        TextInput
        ComboBox
        SpinBox
        DoubleSpinBox
        Slider
        Checkbox
        Spacer
        Row
        Column
    }

    class Theme {
        +string name
        +ThemePalette palette
        +Style defaults
        +map~WidgetType, StyleOverride~ types
        +map~string, StyleOverride~ classes
        +static light() Theme
        +static dark() Theme
        +resolve(type, classes, override) Style
    }
    class Style {
        +Color foreground
        +Color background
        +Color hovered
        +Color active
        +Color selected
        +Color disabledForeground
        +Color disabledBackground
        +Padding framePadding
        +float rounding
    }
    class ThemePalette {
        +Color windowBackground
        +Color surfaceBackground
        +Color text
        +Color mutedText
        +Color border
        +Color accent
        +Color selection
        +Color hover
        +Color active
        +Color disabledText
        +Color disabledSurface
    }
    class ThemeCssResult {
        +map~string, Theme~ variants
        +vector~ThemeDiagnostic~ diagnostics
        +ok() bool
    }
    class ThemeDiagnostic {
        +size_t line
        +string message
    }
    class StyleOverride {
        +optional~Color~ foreground
        +optional~Color~ background
        +optional~Color~ hovered
        +optional~Color~ active
    }
    class Color {
        +float r
        +float g
        +float b
        +float a
    }
    class Padding {
        +float x
        +float y
    }

    class ClickEvents {
        -Form reference
        -callbackMap callbacks
        +onClick(name, callback)
        +onToggled(name, callback)
        +userToggleButton(id, checked)
        +queueClick(id)
        +dispatch()
    }
    class TextEvents {
        -Form reference
        -callbackMap callbacks
        +onChanged(name, callback)
        +userEdit(id, value)
        +dispatch()
    }
    class CheckboxEvents {
        -Form reference
        -callbackMap callbacks
        +onChanged(name, callback)
        +userToggle(id, value)
        +dispatch()
    }
    class ComboBoxEvents {
        -Form reference
        -callbackMap callbacks
        +onChanged(name, callback)
        +userSelect(id, index)
        +dispatch()
    }
    class SpinBoxEvents {
        -Form reference
        -typedCallbackMap callbacks
        +onIntChanged(name, callback)
        +onDoubleChanged(name, callback)
        +userEditInt(id, value)
        +userEditDouble(id, value)
        +dispatch()
    }
    class SliderEvents {
        -Form reference
        -callbackMap callbacks
        +onChanged(name, callback)
        +userChange(id, value)
        +dispatch()
    }
    class FormController {
        -Form reference
        -ClickEvents clicks
        -TextEvents textEdits
        -CheckboxEvents checkboxes
        -ComboBoxEvents comboBoxes
        -SpinBoxEvents spinBoxes
        -SliderEvents sliders
        +form() Form
        +dispatchEvents()
    }

    class ImageTextures {
        -unordered_map~string, Texture~ textures
        +compile(context)
        +id(path, deviceID) ImTextureID
    }
    class VsgImGuiTexture {
        +compile(context)
        +id(deviceID) ImTextureID
    }

    class ImportResult {
        +Form form
        +vector~ImportDiagnostic~ diagnostics
    }
    class ImportDiagnostic {
        +Severity severity
        +string file
        +string object
        +string property
        +string message
    }
    class Severity {
        <<enumeration>>
        Warning
    }
    class Qt5Import {
        <<free functions>>
        +importQt5Form(filename) ImportResult
        +loadQt5Form(filename) Form
    }
    class ExportResult {
        +string xml
        +vector~ExportDiagnostic~ diagnostics
        +ok() bool
    }
    class ExportDiagnostic {
        +string object
        +string message
    }
    class Qt5Export {
        <<free functions>>
        +exportQt5Form(form) ExportResult
    }
    class FormBuilderCode {
        +string source
        +vector~CppGenerationDiagnostic~ diagnostics
        +ok() bool
    }
    class CppGenerationDiagnostic {
        +string object
        +string message
    }
    class FormBuilderCodegen {
        <<free functions>>
        +generateFormBuilderCpp(form, functionName) FormBuilderCode
    }

    class LayoutResult {
        +vector~PositionedWidget~ children
        +bool overflow
    }
    class PositionedWidget {
        +WidgetId id
        +Rect rect
    }
    class Rect {
        +float x
        +float y
        +float width
        +float height
    }
    class SizeMeasurement {
        +Size minimum
        +Size preferred
    }
    class Size {
        +float width
        +float height
    }
    class LayoutFunctions {
        <<functions>>
        measureLayout(form, id, metrics) Size
        measureConstrainedLayout(form, id, metrics) SizeMeasurement
        arrangeLayout(form, id, bounds, metrics) LayoutResult
    }

    Form *-- Widget : owns indexed values
    FormBuilder *-- Form : constructs
    LayoutBuilder --> Form : adds existing model nodes
    Form o-- ContentSize : optional initial size
    Form ..> Theme : resolves widget styles
    Form ..> WidgetSizing
    Widget *-- WidgetValue : stores one variant
    Widget *-- WidgetSizing
    Widget *-- StyleOverride
    WidgetValue ..> Container
    WidgetValue ..> Label
    WidgetValue ..> Button
    Button ..> ButtonContent
    WidgetValue ..> MenuBar
    WidgetValue ..> Menu
    WidgetValue ..> MenuAction
    WidgetValue ..> StatusBar
    WidgetValue ..> TextInput
    WidgetValue ..> ComboBox
    WidgetValue ..> Checkbox
    WidgetValue ..> Spacer
    WidgetValue ..> VerticalLayout
    WidgetValue ..> HorizontalLayout
    VerticalLayout o-- Margins
    HorizontalLayout o-- Margins
    MenuBar o-- Menu
    Menu o-- MenuAction
    WidgetSizing *-- AxisSizing
    AxisSizing ..> SizePolicy
    Spacer ..> Orientation
    Spacer ..> SizePolicy
    Theme *-- Style
    Theme *-- ThemePalette
    ThemeCssResult o-- Theme
    ThemeCssResult *-- ThemeDiagnostic
    Theme o-- StyleOverride
    Theme ..> WidgetType
    Style *-- Color
    Style *-- Padding
    StyleOverride ..> Color
    ImportDiagnostic ..> Severity
    ClickEvents --> Form : references
    TextEvents --> Form : updates
    CheckboxEvents --> Form : updates
    ComboBoxEvents --> Form : updates
    SpinBoxEvents --> Form : updates
    SliderEvents --> Form : updates
    FormController --> Form : references
    FormController *-- ClickEvents
    FormController *-- TextEvents
    FormController *-- CheckboxEvents
    FormController *-- ComboBoxEvents
    FormController *-- SpinBoxEvents
    FormController *-- SliderEvents
    ImageTextures ..> Form : reads icon paths
    ImageTextures *-- VsgImGuiTexture : owns GPU textures
    ImportResult *-- Form
    ImportResult *-- ImportDiagnostic
    Qt5Import ..> ImportResult : creates
    Qt5Import ..> Form : creates
    Qt5Export ..> Form : serializes supported subset
    Qt5Export ..> ExportResult : returns
    ExportResult *-- ExportDiagnostic
    FormBuilderCodegen ..> Form : reads
    FormBuilderCodegen ..> FormBuilderCode : returns
    FormBuilderCode *-- CppGenerationDiagnostic
    LayoutFunctions ..> Form : measures and arranges
    LayoutFunctions ..> SizeMeasurement
    LayoutFunctions ..> LayoutResult
    LayoutResult *-- PositionedWidget
    PositionedWidget *-- Rect
```
