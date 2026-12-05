#include "Draw.hpp"

#include <ui/Layout.hpp>
#include <vsgImGui/imgui.h>

#include <string>

namespace ui
{
    void drawForm(const Form& form)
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

            const ImVec2 origin = ImGui::GetCursorScreenPos();
            const ImVec2 available = ImGui::GetContentRegionAvail();
            const auto metrics = [&form](WidgetId child) -> Size {
                const auto& text = std::get<Label>(form.widget(child).value).text;
                const auto size = ImGui::CalcTextSize(text.c_str());
                return {size.x, size.y};
            };
            const auto result = arrangeLayout(form, id, {origin.x, origin.y, available.x, available.y}, metrics);
            for (const auto& positioned : result.children)
            {
                const auto* label = std::get_if<Label>(&form.widget(positioned.id).value);
                const auto& rect = positioned.rect;
                if (!label || rect.width <= 0 || rect.height <= 0) continue;
                const auto stableId = std::to_string(positioned.id);
                ImGui::PushID(stableId.c_str());
                ImGui::PushClipRect({rect.x, rect.y}, {rect.x + rect.width, rect.y + rect.height}, true);
                ImGui::SetCursorScreenPos({rect.x, rect.y});
                ImGui::TextUnformatted(label->text.c_str());
                ImGui::PopClipRect();
                ImGui::PopID();
            }
        }
    }
}
