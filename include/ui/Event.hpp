#pragma once

#include <ui/Form.hpp>

#include <functional>
#include <unordered_map>
#include <variant>
#include <vector>

namespace ui
{
    class FormController;

    // The form and callback captures must outlive this queue and any dispatch.
    class ClickEvents
    {
    public:
        explicit ClickEvents(Form& form) : form_(form) {}
        void onClick(std::string_view name, std::function<void()> callback);
        void removeClick(std::string_view name);
        void onToggled(std::string_view name, std::function<void(bool)> callback);
        void removeToggled(std::string_view name);
        void queueClick(WidgetId id);
        void userToggleButton(WidgetId id, bool checked);
        // Events queued by callbacks wait for the next dispatch; recursive dispatch is ignored.
        void dispatch();

    private:
        friend class FormController;
        struct Toggle { WidgetId id; bool checked; };
        void dispatchBatch(const std::vector<WidgetId>& current, const std::vector<Toggle>& toggles);
        WidgetId buttonId(std::string_view name) const;
        Form& form_;
        std::unordered_map<WidgetId, std::function<void()>> callbacks_;
        std::unordered_map<WidgetId, std::function<void(bool)>> toggleCallbacks_;
        std::vector<WidgetId> pending_;
        std::vector<Toggle> pendingToggles_;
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
        friend class FormController;
        void dispatchBatch(const std::vector<Change>& current);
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
        friend class FormController;
        void dispatchBatch(const std::vector<Change>& current);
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
        friend class FormController;
        void dispatchBatch(const std::vector<Change>& current);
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
        friend class FormController;
        void dispatchBatch(const std::vector<Change>& current);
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
        friend class FormController;
        void dispatchBatch(const std::vector<Change>& current);
        WidgetId sliderId(std::string_view name) const;
        Form& form_;
        std::unordered_map<WidgetId, std::function<void(int)>> callbacks_;
        std::vector<Change> pending_;
        bool dispatching_ = false;
    };
}
