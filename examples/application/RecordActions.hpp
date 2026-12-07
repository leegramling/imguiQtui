#pragma once

#include "FormComponents.hpp"

#include <ui/FormController.hpp>

#include <functional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace ui::application
{
    inline std::string recordActionName(std::string_view listName, std::string_view key)
    {
        return std::string(listName) + ".record." + std::string(key) + ".action";
    }

    inline void bindRecordActions(FormController& controller, std::string listName,
                                  const std::vector<components::NamedValue>& records,
                                  std::function<void(const std::string&)> action)
    {
        if (!action) throw std::invalid_argument("record action callback is required");
        for (const auto& record : records)
        {
            const std::string key = record.key;
            controller.clicks().onClick(recordActionName(listName, key), [key, action] { action(key); });
        }
    }
}
