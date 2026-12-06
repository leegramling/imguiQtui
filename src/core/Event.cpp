#include <ui/Event.hpp>

#include <stdexcept>
#include <utility>

namespace ui
{
    WidgetId ClickEvents::buttonId(std::string_view name) const
    {
        const auto id = form_.find(name);
        if (!id) throw std::invalid_argument("unknown widget: " + std::string(name));
        if (!std::holds_alternative<Button>(form_.widget(*id).value))
            throw std::invalid_argument("widget is not a button: " + std::string(name));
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

    void ClickEvents::queueClick(WidgetId id)
    {
        if (!std::holds_alternative<Button>(form_.widget(id).value))
            throw std::invalid_argument("widget is not a button");
        if (!form_.isEnabled(id)) return;
        pending_.push_back(id);
    }

    void ClickEvents::dispatch()
    {
        if (dispatching_) return;
        dispatching_ = true;
        std::vector<WidgetId> current;
        current.swap(pending_);
        try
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
        }
        catch (...)
        {
            dispatching_ = false;
            throw;
        }
        dispatching_ = false;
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
        try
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
        catch (...)
        {
            dispatching_ = false;
            throw;
        }
        dispatching_ = false;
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
        try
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
        catch (...)
        {
            dispatching_ = false;
            throw;
        }
        dispatching_ = false;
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
        try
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
        catch (...)
        {
            dispatching_ = false;
            throw;
        }
        dispatching_ = false;
    }
}
