#pragma once

#include <ui/Form.hpp>

#include <functional>
#include <unordered_map>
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
}
