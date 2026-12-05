#include "Draw.hpp"

#include <vsgImGui/imgui.h>

#include <string>

namespace ui
{
    void drawForm(const Form& form)
    {
        const auto& children = std::get<Container>(form.widget(form.root()).value).children;
        for (WidgetId id : children)
        {
            const auto& label = std::get<Label>(form.widget(id).value);
            const auto stableId = std::to_string(id);
            ImGui::PushID(stableId.c_str());
            ImGui::TextUnformatted(label.text.c_str());
            ImGui::PopID();
        }
    }
}
