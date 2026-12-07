#include <ui/Form.hpp>

#include <stdexcept>
#include <cmath>
#include <algorithm>
#include <limits>
#include <utility>

namespace
{
    void validateLayout(ui::Margins margins, int spacing)
    {
        if (margins.left < 0 || margins.top < 0 || margins.right < 0 || margins.bottom < 0 || spacing < 0)
            throw std::invalid_argument("layout margins and spacing must be nonnegative");
    }

    void validateSizing(const ui::AxisSizing& axis)
    {
        for (const auto value : {axis.minimum, axis.preferred, axis.maximum})
            if (value && (!std::isfinite(*value) || *value < 0))
                throw std::invalid_argument("size constraints must be finite and nonnegative");
        if ((axis.minimum && axis.maximum && *axis.minimum > *axis.maximum) ||
            (axis.minimum && axis.preferred && *axis.minimum > *axis.preferred) ||
            (axis.preferred && axis.maximum && *axis.preferred > *axis.maximum))
            throw std::invalid_argument("size constraints must satisfy minimum <= preferred <= maximum");
        if (axis.stretch < 0) throw std::invalid_argument("stretch must be nonnegative");
        if (axis.policy != ui::SizePolicy::Fixed && axis.policy != ui::SizePolicy::Preferred &&
            axis.policy != ui::SizePolicy::Expanding)
            throw std::invalid_argument("invalid size policy");
    }

    double roundDecimals(double value, int decimals)
    {
        const double scale = std::pow(10.0, decimals);
        if (std::abs(value) <= std::numeric_limits<double>::max() / scale)
            value = std::round(value * scale) / scale;
        return value;
    }
}

namespace ui
{
    Form::Form(std::string rootName)
    {
        widgets_.push_back({std::move(rootName), Container{}});
    }

    void Form::setInitialSize(ContentSize size)
    {
        if (size.width <= 0 || size.height <= 0) throw std::invalid_argument("initial size must be positive");
        initialSize_ = size;
    }

    const Widget& Form::widget(WidgetId id) const
    {
        return widgets_.at(id);
    }

    std::optional<WidgetId> Form::find(std::string_view name) const noexcept
    {
        for (WidgetId id = 0; id < widgets_.size(); ++id)
            if (widgets_[id].name == name) return id;
        return std::nullopt;
    }

    void Form::setEnabled(WidgetId id, bool enabled)
    {
        widgets_.at(id).enabled = enabled;
    }

    bool Form::isEnabled(WidgetId id) const
    {
        const Widget* current = &widgets_.at(id);
        while (current)
        {
            if (!current->enabled) return false;
            current = current->parent ? &widgets_.at(*current->parent) : nullptr;
        }
        return true;
    }

    void Form::setSizing(WidgetId id, WidgetSizing sizing)
    {
        auto& target = widgets_.at(id);
        validateSizing(sizing.horizontal);
        validateSizing(sizing.vertical);
        target.sizing = std::move(sizing);
    }

    void Form::addStyleClass(WidgetId id, std::string name)
    {
        auto& target = widgets_.at(id);
        if (name.empty()) throw std::invalid_argument("style class name must not be empty");
        target.styleClasses.push_back(std::move(name));
    }

    void Form::setStyleOverride(WidgetId id, StyleOverride style)
    {
        widgets_.at(id).styleOverride = std::move(style);
    }

    Style Form::resolveStyle(WidgetId id, const Theme& theme) const
    {
        const auto& target = widgets_.at(id);
        const auto& value = target.value;
        WidgetType type;
        if (std::holds_alternative<Container>(value)) type = WidgetType::Container;
        else if (std::holds_alternative<GroupBox>(value)) type = WidgetType::GroupBox;
        else if (std::holds_alternative<StatusBar>(value)) type = WidgetType::StatusBar;
        else if (std::holds_alternative<Label>(value)) type = WidgetType::Label;
        else if (std::holds_alternative<Button>(value)) type = WidgetType::Button;
        else if (std::holds_alternative<MenuBar>(value)) type = WidgetType::MenuBar;
        else if (std::holds_alternative<Menu>(value) || std::holds_alternative<MenuAction>(value)) type = WidgetType::Menu;
        else if (std::holds_alternative<TextInput>(value)) type = WidgetType::TextInput;
        else if (std::holds_alternative<ComboBox>(value)) type = WidgetType::ComboBox;
        else if (std::holds_alternative<SpinBox>(value)) type = WidgetType::SpinBox;
        else if (std::holds_alternative<DoubleSpinBox>(value)) type = WidgetType::DoubleSpinBox;
        else if (std::holds_alternative<Slider>(value)) type = WidgetType::Slider;
        else if (std::holds_alternative<ProgressBar>(value)) type = WidgetType::ProgressBar;
        else if (std::holds_alternative<Checkbox>(value)) type = WidgetType::Checkbox;
        else if (std::holds_alternative<Spacer>(value)) type = WidgetType::Spacer;
        else if (std::holds_alternative<HorizontalLayout>(value)) type = WidgetType::Row;
        else type = WidgetType::Column;
        return theme.resolve(type, target.styleClasses, target.styleOverride);
    }

    WidgetId Form::addContainer(WidgetId parent, std::string name)
    {
        return add(parent, {std::move(name), Container{}});
    }

    WidgetId Form::addGroupBox(WidgetId parent, std::string name, std::string title)
    {
        return add(parent, {std::move(name), GroupBox{std::move(title), {}}});
    }

    WidgetId Form::addLabel(WidgetId parent, std::string name, std::string text)
    {
        return add(parent, {std::move(name), Label{std::move(text)}});
    }

    WidgetId Form::addButton(WidgetId parent, std::string name, std::string text, std::string iconPath,
                             int iconWidth, int iconHeight, ButtonContent content, bool checkable, bool checked)
    {
        if ((!iconPath.empty() && (iconWidth <= 0 || iconHeight <= 0)) ||
            (content != ButtonContent::TextAndIcon && content != ButtonContent::IconOnly &&
             content != ButtonContent::TextOnly && content != ButtonContent::TextUnderIcon) || (checked && !checkable))
            throw std::invalid_argument("button icon, content layout, or checked state is invalid");
        return add(parent, {std::move(name), Button{std::move(text), std::move(iconPath), iconWidth, iconHeight, content, checkable, checked}});
    }

    bool Form::getButtonChecked(std::string_view name) const
    {
        const auto id = find(name);
        if (!id) throw std::invalid_argument("unknown widget: " + std::string(name));
        const auto* button = std::get_if<Button>(&widgets_[*id].value);
        if (!button || !button->checkable) throw std::invalid_argument("widget is not a checkable button: " + std::string(name));
        return button->checked;
    }

    void Form::setButtonChecked(std::string_view name, bool checked)
    {
        const auto id = find(name);
        if (!id) throw std::invalid_argument("unknown widget: " + std::string(name));
        auto* button = std::get_if<Button>(&widgets_[*id].value);
        if (!button || !button->checkable) throw std::invalid_argument("widget is not a checkable button: " + std::string(name));
        button->checked = checked;
    }

    WidgetId Form::addMenuBar(std::string name)
    {
        return add(root(), {std::move(name), MenuBar{}});
    }

    WidgetId Form::addMenu(WidgetId menuBar, std::string name, std::string text)
    {
        return add(menuBar, {std::move(name), Menu{std::move(text), {}}});
    }

    WidgetId Form::addMenuAction(WidgetId menu, std::string name, std::string text, bool enabled)
    {
        const auto id = add(menu, {std::move(name), MenuAction{std::move(text), false}});
        setEnabled(id, enabled);
        return id;
    }

    WidgetId Form::addMenuSeparator(WidgetId menu, std::string name)
    {
        return add(menu, {std::move(name), MenuAction{{}, true}});
    }

    void Form::setMenuOrder(WidgetId menuBar, std::vector<WidgetId> menus)
    {
        auto* bar = std::get_if<MenuBar>(&widgets_.at(menuBar).value);
        if (!bar) throw std::invalid_argument("widget is not a menu bar");
        if (menus.size() != bar->menus.size()) throw std::invalid_argument("menu order must include every menu exactly once");
        auto remaining = bar->menus;
        for (const auto menu : menus)
        {
            if (std::find(remaining.begin(), remaining.end(), menu) == remaining.end())
                throw std::invalid_argument("menu order contains an unknown or duplicate menu");
            remaining.erase(std::find(remaining.begin(), remaining.end(), menu));
        }
        bar->menus = std::move(menus);
    }

    WidgetId Form::addStatusBar(std::string name)
    {
        return add(root(), {std::move(name), StatusBar{}});
    }

    const std::string& Form::getStatusMessage(std::string_view name) const
    {
        const auto id = find(name);
        if (!id) throw std::invalid_argument("unknown widget: " + std::string(name));
        const auto* statusBar = std::get_if<StatusBar>(&widgets_[*id].value);
        if (!statusBar) throw std::invalid_argument("widget is not a status bar: " + std::string(name));
        return statusBar->message;
    }

    void Form::setStatusMessage(std::string_view name, std::string message)
    {
        const auto id = find(name);
        if (!id) throw std::invalid_argument("unknown widget: " + std::string(name));
        auto* statusBar = std::get_if<StatusBar>(&widgets_[*id].value);
        if (!statusBar) throw std::invalid_argument("widget is not a status bar: " + std::string(name));
        statusBar->message = std::move(message);
    }

    WidgetId Form::addTextInput(WidgetId parent, std::string name, std::string text)
    {
        return add(parent, {std::move(name), TextInput{std::move(text)}});
    }

    WidgetId Form::addComboBox(WidgetId parent, std::string name, std::vector<std::string> items,
                               std::optional<int> currentIndex)
    {
        const int selected = currentIndex.value_or(items.empty() ? -1 : 0);
        if (selected < -1 || selected >= static_cast<int>(items.size()) || (items.empty() && selected != -1))
            throw std::out_of_range("combo box current index is outside its item list");
        return add(parent, {std::move(name), ComboBox{std::move(items), selected}});
    }

    WidgetId Form::addSpinBox(WidgetId parent, std::string name, int value, int minimum, int maximum, int step)
    {
        if (minimum > maximum || step <= 0) throw std::invalid_argument("spin box range must be ordered and step must be positive");
        return add(parent, {std::move(name), SpinBox{std::clamp(value, minimum, maximum), minimum, maximum, step}});
    }

    WidgetId Form::addDoubleSpinBox(WidgetId parent, std::string name, double value, double minimum,
                                    double maximum, double step, int decimals)
    {
        if (!std::isfinite(minimum) || !std::isfinite(maximum) || !std::isfinite(step) || !std::isfinite(value) ||
            minimum > maximum || step <= 0 || decimals < 0 || decimals > 9)
            throw std::invalid_argument("double spin box requires finite ordered bounds, positive step and 0..9 decimals");
        value = std::clamp(roundDecimals(value, decimals), minimum, maximum);
        return add(parent, {std::move(name), DoubleSpinBox{value, minimum, maximum, step, decimals}});
    }

    int Form::getIntValue(std::string_view name) const
    {
        const auto id = find(name);
        if (!id) throw std::invalid_argument("unknown widget: " + std::string(name));
        const auto* spin = std::get_if<SpinBox>(&widgets_[*id].value);
        if (!spin) throw std::invalid_argument("widget is not an integer spin box: " + std::string(name));
        return spin->value;
    }

    void Form::setIntValue(std::string_view name, int value)
    {
        const auto id = find(name);
        if (!id) throw std::invalid_argument("unknown widget: " + std::string(name));
        auto* spin = std::get_if<SpinBox>(&widgets_[*id].value);
        if (!spin) throw std::invalid_argument("widget is not an integer spin box: " + std::string(name));
        spin->value = std::clamp(value, spin->minimum, spin->maximum);
    }

    double Form::getDoubleValue(std::string_view name) const
    {
        const auto id = find(name);
        if (!id) throw std::invalid_argument("unknown widget: " + std::string(name));
        const auto* spin = std::get_if<DoubleSpinBox>(&widgets_[*id].value);
        if (!spin) throw std::invalid_argument("widget is not a double spin box: " + std::string(name));
        return spin->value;
    }

    void Form::setDoubleValue(std::string_view name, double value)
    {
        const auto id = find(name);
        if (!id) throw std::invalid_argument("unknown widget: " + std::string(name));
        auto* spin = std::get_if<DoubleSpinBox>(&widgets_[*id].value);
        if (!spin) throw std::invalid_argument("widget is not a double spin box: " + std::string(name));
        if (!std::isfinite(value)) throw std::invalid_argument("double spin box value must be finite");
        value = std::clamp(value, spin->minimum, spin->maximum);
        value = roundDecimals(value, spin->decimals);
        spin->value = std::clamp(value, spin->minimum, spin->maximum);
    }

    WidgetId Form::addSlider(WidgetId parent, std::string name, int value, int minimum, int maximum,
                             int step, Orientation orientation)
    {
        if (minimum > maximum || step <= 0) throw std::invalid_argument("slider range must be ordered and step must be positive");
        if (orientation != Orientation::Horizontal && orientation != Orientation::Vertical)
            throw std::invalid_argument("invalid slider orientation");
        return add(parent, {std::move(name), Slider{std::clamp(value, minimum, maximum), minimum, maximum, step, orientation}});
    }

    int Form::getSliderValue(std::string_view name) const
    {
        const auto id = find(name);
        if (!id) throw std::invalid_argument("unknown widget: " + std::string(name));
        const auto* slider = std::get_if<Slider>(&widgets_[*id].value);
        if (!slider) throw std::invalid_argument("widget is not a slider: " + std::string(name));
        return slider->value;
    }

    void Form::setSliderValue(std::string_view name, int value)
    {
        const auto id = find(name);
        if (!id) throw std::invalid_argument("unknown widget: " + std::string(name));
        auto* slider = std::get_if<Slider>(&widgets_[*id].value);
        if (!slider) throw std::invalid_argument("widget is not a slider: " + std::string(name));
        slider->value = std::clamp(value, slider->minimum, slider->maximum);
    }

    WidgetId Form::addProgressBar(WidgetId parent, std::string name, int value, int minimum, int maximum,
                                  Orientation orientation)
    {
        if (minimum > maximum) throw std::invalid_argument("progress bar range must be ordered");
        if (orientation != Orientation::Horizontal && orientation != Orientation::Vertical)
            throw std::invalid_argument("invalid progress bar orientation");
        return add(parent, {std::move(name), ProgressBar{std::clamp(value, minimum, maximum), minimum, maximum, orientation}});
    }

    int Form::getProgressValue(std::string_view name) const
    {
        const auto id = find(name);
        if (!id) throw std::invalid_argument("unknown widget: " + std::string(name));
        const auto* progress = std::get_if<ProgressBar>(&widgets_[*id].value);
        if (!progress) throw std::invalid_argument("widget is not a progress bar: " + std::string(name));
        return progress->value;
    }

    void Form::setProgressValue(std::string_view name, int value)
    {
        const auto id = find(name);
        if (!id) throw std::invalid_argument("unknown widget: " + std::string(name));
        auto* progress = std::get_if<ProgressBar>(&widgets_[*id].value);
        if (!progress) throw std::invalid_argument("widget is not a progress bar: " + std::string(name));
        progress->value = std::clamp(value, progress->minimum, progress->maximum);
    }

    int Form::getCurrentIndex(std::string_view name) const
    {
        const auto id = find(name);
        if (!id) throw std::invalid_argument("unknown widget: " + std::string(name));
        const auto* comboBox = std::get_if<ComboBox>(&widgets_[*id].value);
        if (!comboBox) throw std::invalid_argument("widget is not a combo box: " + std::string(name));
        return comboBox->currentIndex;
    }

    void Form::setCurrentIndex(std::string_view name, int currentIndex)
    {
        const auto id = find(name);
        if (!id) throw std::invalid_argument("unknown widget: " + std::string(name));
        auto* comboBox = std::get_if<ComboBox>(&widgets_[*id].value);
        if (!comboBox) throw std::invalid_argument("widget is not a combo box: " + std::string(name));
        if (currentIndex < -1 || currentIndex >= static_cast<int>(comboBox->items.size()) ||
            (comboBox->items.empty() && currentIndex != -1))
            throw std::out_of_range("combo box current index is outside its item list");
        comboBox->currentIndex = currentIndex;
    }

    const std::string& Form::getText(std::string_view name) const
    {
        const auto id = find(name);
        if (!id) throw std::invalid_argument("unknown widget: " + std::string(name));
        const auto* input = std::get_if<TextInput>(&widgets_[*id].value);
        if (!input) throw std::invalid_argument("widget is not a text input: " + std::string(name));
        return input->text;
    }

    void Form::setText(std::string_view name, std::string text)
    {
        const auto id = find(name);
        if (!id) throw std::invalid_argument("unknown widget: " + std::string(name));
        auto* input = std::get_if<TextInput>(&widgets_[*id].value);
        if (!input) throw std::invalid_argument("widget is not a text input: " + std::string(name));
        input->text = std::move(text);
    }

    WidgetId Form::addCheckbox(WidgetId parent, std::string name, std::string text, bool checked)
    {
        return add(parent, {std::move(name), Checkbox{std::move(text), checked}});
    }

    WidgetId Form::addSpacer(WidgetId parent, std::string name, Spacer spacer)
    {
        if (!std::isfinite(spacer.width) || !std::isfinite(spacer.height) || spacer.width < 0 || spacer.height < 0)
            throw std::invalid_argument("spacer dimensions must be finite and nonnegative");
        if (spacer.orientation != Orientation::Horizontal && spacer.orientation != Orientation::Vertical)
            throw std::invalid_argument("invalid spacer orientation");
        if (spacer.policy != SizePolicy::Fixed && spacer.policy != SizePolicy::Expanding)
            throw std::invalid_argument("unsupported spacer size policy");
        return add(parent, {std::move(name), spacer});
    }

    bool Form::getChecked(std::string_view name) const
    {
        const auto id = find(name);
        if (!id) throw std::invalid_argument("unknown widget: " + std::string(name));
        const auto* checkbox = std::get_if<Checkbox>(&widgets_[*id].value);
        if (!checkbox) throw std::invalid_argument("widget is not a checkbox: " + std::string(name));
        return checkbox->checked;
    }

    void Form::setChecked(std::string_view name, bool checked)
    {
        const auto id = find(name);
        if (!id) throw std::invalid_argument("unknown widget: " + std::string(name));
        auto* checkbox = std::get_if<Checkbox>(&widgets_[*id].value);
        if (!checkbox) throw std::invalid_argument("widget is not a checkbox: " + std::string(name));
        checkbox->checked = checked;
    }

    WidgetId Form::addVerticalLayout(WidgetId parent, std::string name, Margins margins, int spacing)
    {
        validateLayout(margins, spacing);
        return add(parent, {std::move(name), VerticalLayout{{}, margins, spacing}});
    }

    WidgetId Form::addHorizontalLayout(WidgetId parent, std::string name, Margins margins, int spacing)
    {
        validateLayout(margins, spacing);
        return add(parent, {std::move(name), HorizontalLayout{{}, margins, spacing}});
    }

    WidgetId Form::add(WidgetId parent, Widget child)
    {
        const auto& parentValue = widgets_.at(parent).value;
        if (!std::holds_alternative<Container>(parentValue) && !std::holds_alternative<GroupBox>(parentValue) &&
            !std::holds_alternative<VerticalLayout>(parentValue) &&
            !std::holds_alternative<HorizontalLayout>(parentValue) && !std::holds_alternative<MenuBar>(parentValue) &&
            !std::holds_alternative<Menu>(parentValue))
            throw std::invalid_argument("parent cannot contain children");
        if (find(child.name)) throw std::invalid_argument("duplicate widget name: " + child.name);

        const WidgetId id = widgets_.size();
        child.parent = parent;
        widgets_.push_back(std::move(child));
        try
        {
            auto& value = widgets_[parent].value;
            if (auto* container = std::get_if<Container>(&value)) container->children.push_back(id);
            else if (auto* group = std::get_if<GroupBox>(&value)) group->children.push_back(id);
            else if (auto* vertical = std::get_if<VerticalLayout>(&value)) vertical->children.push_back(id);
            else if (auto* horizontal = std::get_if<HorizontalLayout>(&value)) horizontal->children.push_back(id);
            else if (auto* menuBar = std::get_if<MenuBar>(&value)) menuBar->menus.push_back(id);
            else std::get<Menu>(value).actions.push_back(id);
        }
        catch (...)
        {
            widgets_.pop_back();
            throw;
        }
        return id;
    }
}
