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
}
