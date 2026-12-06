#include "Draw.hpp"

#include <ui/Layout.hpp>
#include <vsgImGui/imgui.h>

#include <string>

namespace ui
{
    void drawForm(const Form& form, ClickEvents& events)
    {
        const auto& children = std::get<Container>(form.widget(form.root()).value).children;
        for (WidgetId id : children)
        {
            if (const auto* label = std::get_if<Label>(&form.widget(id).value))
            {
                const auto stableId = std::to_string(id);
                ImGui::PushID(stableId.c_str());
                ImGui::TextUnformatted(label->text.c_str());
                ImGui::PopID();
                continue;
            }
            if (const auto* button = std::get_if<Button>(&form.widget(id).value))
            {
                const auto stableId = std::to_string(id);
                ImGui::PushID(stableId.c_str());
                const bool clicked = ImGui::Button(button->text.c_str());
                ImGui::PopID();
                if (clicked) events.queueClick(id);
                continue;
            }

            const ImVec2 origin = ImGui::GetCursorScreenPos();
            const ImVec2 available = ImGui::GetContentRegionAvail();
            const auto metrics = [&form](WidgetId child) -> Size {
                const auto& value = form.widget(child).value;
                if (const auto* label = std::get_if<Label>(&value))
                {
                    const auto size = ImGui::CalcTextSize(label->text.c_str());
                    return {size.x, size.y};
                }
                const auto& button = std::get<Button>(value);
                const auto size = ImGui::CalcTextSize(button.text.c_str(), nullptr, true);
                const auto padding = ImGui::GetStyle().FramePadding;
                return {size.x + 2 * padding.x, size.y + 2 * padding.y};
            };
            const auto result = arrangeLayout(form, id, {origin.x, origin.y, available.x, available.y}, metrics);
            for (const auto& positioned : result.children)
            {
                const auto* label = std::get_if<Label>(&form.widget(positioned.id).value);
                const auto* button = std::get_if<Button>(&form.widget(positioned.id).value);
                const auto& rect = positioned.rect;
                if ((!label && !button) || rect.width <= 0 || rect.height <= 0) continue;
                const auto stableId = std::to_string(positioned.id);
                ImGui::PushID(stableId.c_str());
                ImGui::PushClipRect({rect.x, rect.y}, {rect.x + rect.width, rect.y + rect.height}, true);
                ImGui::SetCursorScreenPos({rect.x, rect.y});
                bool clicked = false;
                if (label) ImGui::TextUnformatted(label->text.c_str());
                else clicked = ImGui::Button(button->text.c_str(), {rect.width, rect.height});
                ImGui::PopClipRect();
                ImGui::PopID();
                if (clicked) events.queueClick(positioned.id);
            }
        }
    }
}
