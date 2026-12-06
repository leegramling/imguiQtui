#pragma once

#include <ui/Form.hpp>

#include <functional>
#include <unordered_map>
#include <variant>
#include <vector>

namespace ui
{
    // The form and callback captures must outlive this queue and any dispatch.
    class ClickEvents
    {
    public:
        explicit ClickEvents(const Form& form) : form_(form) {}
        void onClick(std::string_view name, std::function<void()> callback);
        void removeClick(std::string_view name);
        void queueClick(WidgetId id);
        // Events queued by callbacks wait for the next dispatch; recursive dispatch is ignored.
        void dispatch();

    private:
        WidgetId buttonId(std::string_view name) const;
        const Form& form_;
        std::unordered_map<WidgetId, std::function<void()>> callbacks_;
        std::vector<WidgetId> pending_;
        bool dispatching_ = false;
    };

    // User edits update the form immediately; notifications are deferred.
    // The form and callback captures must outlive this queue and any dispatch.
    class TextEvents
    {
    public:
        explicit TextEvents(Form& form) : form_(form) {}
        void onChanged(std::string_view name, std::function<void(const std::string&)> callback);
        void removeChanged(std::string_view name);
        void userEdit(WidgetId id, std::string value);
        void dispatch();

    private:
        struct Change { WidgetId id; std::string value; };
        WidgetId inputId(std::string_view name) const;
        Form& form_;
        std::unordered_map<WidgetId, std::function<void(const std::string&)>> callbacks_;
        std::vector<Change> pending_;
        bool dispatching_ = false;
    };

    // The form and callback captures must outlive this queue and any dispatch.
    class CheckboxEvents
    {
    public:
        explicit CheckboxEvents(Form& form) : form_(form) {}
        void onChanged(std::string_view name, std::function<void(bool)> callback);
        void removeChanged(std::string_view name);
        void userToggle(WidgetId id, bool value);
        void dispatch();

    private:
        struct Change { WidgetId id; bool value; };
        WidgetId checkboxId(std::string_view name) const;
        Form& form_;
        std::unordered_map<WidgetId, std::function<void(bool)>> callbacks_;
        std::vector<Change> pending_;
        bool dispatching_ = false;
    };

    // The form and callback captures must outlive this queue and any dispatch.
    class ComboBoxEvents
    {
    public:
        explicit ComboBoxEvents(Form& form) : form_(form) {}
        void onChanged(std::string_view name, std::function<void(int)> callback);
        void removeChanged(std::string_view name);
        void userSelect(WidgetId id, int index);
        void dispatch();

    private:
        struct Change { WidgetId id; int index; };
        WidgetId comboBoxId(std::string_view name) const;
        Form& form_;
        std::unordered_map<WidgetId, std::function<void(int)>> callbacks_;
        std::vector<Change> pending_;
        bool dispatching_ = false;
    };

    class SpinBoxEvents
    {
    public:
        explicit SpinBoxEvents(Form& form) : form_(form) {}
        void onIntChanged(std::string_view name, std::function<void(int)> callback);
        void onDoubleChanged(std::string_view name, std::function<void(double)> callback);
        void removeChanged(std::string_view name);
        void userEditInt(WidgetId id, int value);
        void userEditDouble(WidgetId id, double value);
        void dispatch();
    private:
        struct Change { WidgetId id; std::variant<int, double> value; };
        using Callback = std::variant<std::function<void(int)>, std::function<void(double)>>;
        WidgetId spinBoxId(std::string_view name, bool integer) const;
        Form& form_;
        std::unordered_map<WidgetId, Callback> callbacks_;
        std::vector<Change> pending_;
        bool dispatching_ = false;
    };

    class SliderEvents
    {
    public:
        explicit SliderEvents(Form& form) : form_(form) {}
        void onChanged(std::string_view name, std::function<void(int)> callback);
        void removeChanged(std::string_view name);
        void userChange(WidgetId id, int value);
        void dispatch();
    private:
        struct Change { WidgetId id; int value; };
        WidgetId sliderId(std::string_view name) const;
        Form& form_;
        std::unordered_map<WidgetId, std::function<void(int)>> callbacks_;
        std::vector<Change> pending_;
        bool dispatching_ = false;
    };
}
