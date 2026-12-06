#include <ui/Event.hpp>

#include <stdexcept>
#include <utility>

namespace ui
{
    WidgetId ClickEvents::buttonId(std::string_view name) const
    {
        const auto id = form_.find(name);
        if (!id) throw std::invalid_argument("unknown widget: " + std::string(name));
        const auto& value = form_.widget(*id).value;
        const auto* action = std::get_if<MenuAction>(&value);
        if (!std::holds_alternative<Button>(value) && (!action || action->separator))
            throw std::invalid_argument("widget is not a button or menu action: " + std::string(name));
        return *id;
    }

    void ClickEvents::onClick(std::string_view name, std::function<void()> callback)
    {
        const auto id = buttonId(name);
        if (!callback) throw std::invalid_argument("click callback is empty");
        callbacks_.insert_or_assign(id, std::move(callback));
    }

    void ClickEvents::removeClick(std::string_view name)
    {
        callbacks_.erase(buttonId(name));
    }

    void ClickEvents::onToggled(std::string_view name, std::function<void(bool)> callback)
    {
        const auto id = buttonId(name);
        const auto* button = std::get_if<Button>(&form_.widget(id).value);
        if (!button || !button->checkable) throw std::invalid_argument("widget is not a checkable button: " + std::string(name));
        if (!callback) throw std::invalid_argument("button toggle callback is empty");
        toggleCallbacks_.insert_or_assign(id, std::move(callback));
    }

    void ClickEvents::removeToggled(std::string_view name)
    {
        const auto id = buttonId(name);
        const auto* button = std::get_if<Button>(&form_.widget(id).value);
        if (!button || !button->checkable) throw std::invalid_argument("widget is not a checkable button: " + std::string(name));
        toggleCallbacks_.erase(id);
    }

    void ClickEvents::queueClick(WidgetId id)
    {
        const auto& value = form_.widget(id).value;
        const auto* action = std::get_if<MenuAction>(&value);
        if (!std::holds_alternative<Button>(value) && (!action || action->separator))
            throw std::invalid_argument("widget is not a button or menu action");
        if (!form_.isEnabled(id)) return;
        pending_.push_back(id);
    }

    void ClickEvents::userToggleButton(WidgetId id, bool checked)
    {
        const auto& widget = form_.widget(id);
        const auto* button = std::get_if<Button>(&widget.value);
        if (!button || !button->checkable) throw std::invalid_argument("widget is not a checkable button");
        if (!form_.isEnabled(id) || button->checked == checked) return;
        form_.setButtonChecked(widget.name, checked);
        pendingToggles_.push_back({id, checked});
    }

    void ClickEvents::dispatch()
    {
        if (dispatching_) return;
        dispatching_ = true;
        std::vector<WidgetId> current;
        current.swap(pending_);
        std::vector<Toggle> toggles;
        toggles.swap(pendingToggles_);
        try { dispatchBatch(current, toggles); }
        catch (...) { dispatching_ = false; throw; }
        dispatching_ = false;
    }

    void ClickEvents::dispatchBatch(const std::vector<WidgetId>& current, const std::vector<Toggle>& toggles)
    {
        for (const auto id : current)
        {
            const auto it = callbacks_.find(id);
            if (it != callbacks_.end())
            {
                auto callback = it->second;
                callback();
            }
        }
        for (const auto& change : toggles)
        {
            const auto it = toggleCallbacks_.find(change.id);
            if (it != toggleCallbacks_.end())
            {
                auto callback = it->second;
                callback(change.checked);
            }
        }
    }

    WidgetId TextEvents::inputId(std::string_view name) const
    {
        const auto id = form_.find(name);
        if (!id) throw std::invalid_argument("unknown widget: " + std::string(name));
        if (!std::holds_alternative<TextInput>(form_.widget(*id).value))
            throw std::invalid_argument("widget is not a text input: " + std::string(name));
        return *id;
    }

    void TextEvents::onChanged(std::string_view name, std::function<void(const std::string&)> callback)
    {
        const auto id = inputId(name);
        if (!callback) throw std::invalid_argument("text callback is empty");
        callbacks_.insert_or_assign(id, std::move(callback));
    }

    void TextEvents::removeChanged(std::string_view name)
    {
        callbacks_.erase(inputId(name));
    }

    void TextEvents::userEdit(WidgetId id, std::string value)
    {
        const auto& widget = form_.widget(id);
        const auto* input = std::get_if<TextInput>(&widget.value);
        if (!input) throw std::invalid_argument("widget is not a text input");
        if (!form_.isEnabled(id)) return;
        if (input->text == value) return;
        pending_.push_back({id, value});
        form_.setText(widget.name, std::move(value));
    }

    void TextEvents::dispatch()
    {
        if (dispatching_) return;
        dispatching_ = true;
        std::vector<Change> current;
        current.swap(pending_);
        try { dispatchBatch(current); }
        catch (...) { dispatching_ = false; throw; }
        dispatching_ = false;
    }

    void TextEvents::dispatchBatch(const std::vector<Change>& current)
    {
        for (const auto& change : current)
        {
            const auto it = callbacks_.find(change.id);
            if (it != callbacks_.end())
            {
                auto callback = it->second;
                callback(change.value);
            }
        }
    }

    WidgetId CheckboxEvents::checkboxId(std::string_view name) const
    {
        const auto id = form_.find(name);
        if (!id) throw std::invalid_argument("unknown widget: " + std::string(name));
        if (!std::holds_alternative<Checkbox>(form_.widget(*id).value))
            throw std::invalid_argument("widget is not a checkbox: " + std::string(name));
        return *id;
    }

    void CheckboxEvents::onChanged(std::string_view name, std::function<void(bool)> callback)
    {
        const auto id = checkboxId(name);
        if (!callback) throw std::invalid_argument("checkbox callback is empty");
        callbacks_.insert_or_assign(id, std::move(callback));
    }

    void CheckboxEvents::removeChanged(std::string_view name)
    {
        callbacks_.erase(checkboxId(name));
    }

    void CheckboxEvents::userToggle(WidgetId id, bool value)
    {
        const auto& widget = form_.widget(id);
        const auto* checkbox = std::get_if<Checkbox>(&widget.value);
        if (!checkbox) throw std::invalid_argument("widget is not a checkbox");
        if (!form_.isEnabled(id)) return;
        if (checkbox->checked == value) return;
        pending_.push_back({id, value});
        form_.setChecked(widget.name, value);
    }

    void CheckboxEvents::dispatch()
    {
        if (dispatching_) return;
        dispatching_ = true;
        std::vector<Change> current;
        current.swap(pending_);
        try { dispatchBatch(current); }
        catch (...) { dispatching_ = false; throw; }
        dispatching_ = false;
    }

    void CheckboxEvents::dispatchBatch(const std::vector<Change>& current)
    {
        for (const auto& change : current)
        {
            const auto it = callbacks_.find(change.id);
            if (it != callbacks_.end())
            {
                auto callback = it->second;
                callback(change.value);
            }
        }
    }

    WidgetId ComboBoxEvents::comboBoxId(std::string_view name) const
    {
        const auto id = form_.find(name);
        if (!id) throw std::invalid_argument("unknown widget: " + std::string(name));
        if (!std::holds_alternative<ComboBox>(form_.widget(*id).value))
            throw std::invalid_argument("widget is not a combo box: " + std::string(name));
        return *id;
    }

    void ComboBoxEvents::onChanged(std::string_view name, std::function<void(int)> callback)
    {
        const auto id = comboBoxId(name);
        if (!callback) throw std::invalid_argument("combo box callback is empty");
        callbacks_.insert_or_assign(id, std::move(callback));
    }

    void ComboBoxEvents::removeChanged(std::string_view name)
    {
        callbacks_.erase(comboBoxId(name));
    }

    void ComboBoxEvents::userSelect(WidgetId id, int index)
    {
        const auto& widget = form_.widget(id);
        const auto* comboBox = std::get_if<ComboBox>(&widget.value);
        if (!comboBox) throw std::invalid_argument("widget is not a combo box");
        if (!form_.isEnabled(id) || comboBox->currentIndex == index) return;
        form_.setCurrentIndex(widget.name, index);
        pending_.push_back({id, index});
    }

    void ComboBoxEvents::dispatch()
    {
        if (dispatching_) return;
        dispatching_ = true;
        std::vector<Change> current;
        current.swap(pending_);
        try { dispatchBatch(current); }
        catch (...) { dispatching_ = false; throw; }
        dispatching_ = false;
    }

    void ComboBoxEvents::dispatchBatch(const std::vector<Change>& current)
    {
        for (const auto& change : current)
        {
            const auto it = callbacks_.find(change.id);
            if (it != callbacks_.end())
            {
                auto callback = it->second;
                callback(change.index);
            }
        }
    }

    WidgetId SpinBoxEvents::spinBoxId(std::string_view name, bool integer) const
    {
        const auto id = form_.find(name);
        if (!id) throw std::invalid_argument("unknown widget: " + std::string(name));
        const auto& value = form_.widget(*id).value;
        if (integer ? !std::holds_alternative<SpinBox>(value) : !std::holds_alternative<DoubleSpinBox>(value))
            throw std::invalid_argument(integer ? "widget is not an integer spin box: " + std::string(name)
                                                : "widget is not a double spin box: " + std::string(name));
        return *id;
    }

    void SpinBoxEvents::onIntChanged(std::string_view name, std::function<void(int)> callback)
    {
        const auto id = spinBoxId(name, true);
        if (!callback) throw std::invalid_argument("spin box callback is empty");
        callbacks_.insert_or_assign(id, Callback{std::move(callback)});
    }

    void SpinBoxEvents::onDoubleChanged(std::string_view name, std::function<void(double)> callback)
    {
        const auto id = spinBoxId(name, false);
        if (!callback) throw std::invalid_argument("spin box callback is empty");
        callbacks_.insert_or_assign(id, Callback{std::move(callback)});
    }

    void SpinBoxEvents::removeChanged(std::string_view name)
    {
        const auto id = form_.find(name);
        if (!id || (!std::holds_alternative<SpinBox>(form_.widget(*id).value) &&
                    !std::holds_alternative<DoubleSpinBox>(form_.widget(*id).value)))
            throw std::invalid_argument("widget is not a spin box: " + std::string(name));
        callbacks_.erase(*id);
    }

    void SpinBoxEvents::userEditInt(WidgetId id, int value)
    {
        const auto& widget = form_.widget(id);
        const auto* spin = std::get_if<SpinBox>(&widget.value);
        if (!spin) throw std::invalid_argument("widget is not an integer spin box");
        if (!form_.isEnabled(id)) return;
        const int oldValue = spin->value;
        form_.setIntValue(widget.name, value);
        const int newValue = form_.getIntValue(widget.name);
        if (newValue != oldValue) pending_.push_back({id, newValue});
    }

    void SpinBoxEvents::userEditDouble(WidgetId id, double value)
    {
        const auto& widget = form_.widget(id);
        const auto* spin = std::get_if<DoubleSpinBox>(&widget.value);
        if (!spin) throw std::invalid_argument("widget is not a double spin box");
        if (!form_.isEnabled(id)) return;
        const double oldValue = spin->value;
        form_.setDoubleValue(widget.name, value);
        const double newValue = form_.getDoubleValue(widget.name);
        if (newValue != oldValue) pending_.push_back({id, newValue});
    }

    void SpinBoxEvents::dispatch()
    {
        if (dispatching_) return;
        dispatching_ = true;
        std::vector<Change> current;
        current.swap(pending_);
        try { dispatchBatch(current); }
        catch (...) { dispatching_ = false; throw; }
        dispatching_ = false;
    }

    void SpinBoxEvents::dispatchBatch(const std::vector<Change>& current)
    {
        for (const auto& change : current)
        {
            const auto it = callbacks_.find(change.id);
            if (it == callbacks_.end()) continue;
            auto callback = it->second;
            if (std::holds_alternative<int>(change.value))
            {
                if (const auto* typed = std::get_if<std::function<void(int)>>(&callback)) (*typed)(std::get<int>(change.value));
            }
            else if (const auto* typed = std::get_if<std::function<void(double)>>(&callback)) (*typed)(std::get<double>(change.value));
        }
    }

    WidgetId SliderEvents::sliderId(std::string_view name) const
    {
        const auto id = form_.find(name);
        if (!id) throw std::invalid_argument("unknown widget: " + std::string(name));
        if (!std::holds_alternative<Slider>(form_.widget(*id).value))
            throw std::invalid_argument("widget is not a slider: " + std::string(name));
        return *id;
    }

    void SliderEvents::onChanged(std::string_view name, std::function<void(int)> callback)
    {
        const auto id = sliderId(name);
        if (!callback) throw std::invalid_argument("slider callback is empty");
        callbacks_.insert_or_assign(id, std::move(callback));
    }

    void SliderEvents::removeChanged(std::string_view name)
    {
        callbacks_.erase(sliderId(name));
    }

    void SliderEvents::userChange(WidgetId id, int value)
    {
        const auto& widget = form_.widget(id);
        const auto* slider = std::get_if<Slider>(&widget.value);
        if (!slider) throw std::invalid_argument("widget is not a slider");
        if (!form_.isEnabled(id)) return;
        const int oldValue = slider->value;
        form_.setSliderValue(widget.name, value);
        const int newValue = form_.getSliderValue(widget.name);
        if (newValue != oldValue) pending_.push_back({id, newValue});
    }

    void SliderEvents::dispatch()
    {
        if (dispatching_) return;
        dispatching_ = true;
        std::vector<Change> current;
        current.swap(pending_);
        try { dispatchBatch(current); }
        catch (...) { dispatching_ = false; throw; }
        dispatching_ = false;
    }

    void SliderEvents::dispatchBatch(const std::vector<Change>& current)
    {
        for (const auto& change : current)
        {
            const auto it = callbacks_.find(change.id);
            if (it != callbacks_.end())
            {
                auto callback = it->second;
                callback(change.value);
            }
        }
    }
}
