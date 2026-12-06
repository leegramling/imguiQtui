#include <ui/ImGuiBackend.hpp>

#include <ui/Layout.hpp>
#include <vsgImGui/imgui.h>
#include <vsgImGui/imgui_stdlib.h>

#include <string>

namespace
{
    ImVec4 color(const ui::Color& value) { return {value.r, value.g, value.b, value.a}; }

    class StyleScope
    {
    public:
        explicit StyleScope(const ui::Style& style)
        {
            ImGui::PushStyleColor(ImGuiCol_Text, color(style.foreground));
            ImGui::PushStyleColor(ImGuiCol_CheckMark, color(style.foreground));
            ImGui::PushStyleColor(ImGuiCol_FrameBg, color(style.background));
            ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, color(style.hovered));
            ImGui::PushStyleColor(ImGuiCol_FrameBgActive, color(style.active));
            ImGui::PushStyleColor(ImGuiCol_Button, color(style.background));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, color(style.hovered));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, color(style.active));
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(style.framePadding.x, style.framePadding.y));
            ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, style.rounding);
        }
        ~StyleScope() { ImGui::PopStyleVar(2); ImGui::PopStyleColor(8); }
        StyleScope(const StyleScope&) = delete;
        StyleScope& operator=(const StyleScope&) = delete;
    };
}

namespace ui
{
    void drawForm(const Form& form, const Theme& theme, ClickEvents& clicks, TextEvents& edits, CheckboxEvents& toggles)
    {
        const auto& children = std::get<Container>(form.widget(form.root()).value).children;
        for (WidgetId id : children)
        {
            if (const auto* label = std::get_if<Label>(&form.widget(id).value))
            {
                StyleScope style(form.resolveStyle(id, theme));
                const auto stableId = std::to_string(id);
                ImGui::PushID(stableId.c_str());
                ImGui::BeginDisabled(!form.isEnabled(id));
                ImGui::TextUnformatted(label->text.c_str());
                ImGui::EndDisabled();
                ImGui::PopID();
                continue;
            }
            if (const auto* button = std::get_if<Button>(&form.widget(id).value))
            {
                StyleScope style(form.resolveStyle(id, theme));
                const auto stableId = std::to_string(id);
                ImGui::PushID(stableId.c_str());
                ImGui::BeginDisabled(!form.isEnabled(id));
                const bool clicked = ImGui::Button(button->text.c_str());
                ImGui::EndDisabled();
                ImGui::PopID();
                if (clicked) clicks.queueClick(id);
                continue;
            }
            if (const auto* input = std::get_if<TextInput>(&form.widget(id).value))
            {
                StyleScope style(form.resolveStyle(id, theme));
                auto text = input->text;
                const auto stableId = std::to_string(id);
                ImGui::PushID(stableId.c_str());
                ImGui::BeginDisabled(!form.isEnabled(id));
                const bool changed = ImGui::InputText("##input", &text);
                ImGui::EndDisabled();
                ImGui::PopID();
                if (changed) edits.userEdit(id, std::move(text));
                continue;
            }
            if (const auto* checkbox = std::get_if<Checkbox>(&form.widget(id).value))
            {
                StyleScope style(form.resolveStyle(id, theme));
                bool checked = checkbox->checked;
                const auto stableId = std::to_string(id);
                ImGui::PushID(stableId.c_str());
                ImGui::BeginDisabled(!form.isEnabled(id));
                const bool changed = ImGui::Checkbox(checkbox->text.c_str(), &checked);
                ImGui::EndDisabled();
                ImGui::PopID();
                if (changed) toggles.userToggle(id, checked);
                continue;
            }

            const ImVec2 origin = ImGui::GetCursorScreenPos();
            const ImVec2 available = ImGui::GetContentRegionAvail();
            const auto metrics = [&form, &theme](WidgetId child) -> Size {
                StyleScope style(form.resolveStyle(child, theme));
                const auto& value = form.widget(child).value;
                if (const auto* label = std::get_if<Label>(&value))
                {
                    const auto size = ImGui::CalcTextSize(label->text.c_str());
                    return {size.x, size.y};
                }
                if (std::holds_alternative<TextInput>(value)) return {200.0f, ImGui::GetFrameHeight()};
                if (const auto* checkbox = std::get_if<Checkbox>(&value))
                {
                    const auto text = ImGui::CalcTextSize(checkbox->text.c_str(), nullptr, true);
                    const float box = ImGui::GetFrameHeight();
                    return {box + (text.x > 0 ? ImGui::GetStyle().ItemInnerSpacing.x + text.x : 0), box};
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
                const auto* input = std::get_if<TextInput>(&form.widget(positioned.id).value);
                const auto* checkbox = std::get_if<Checkbox>(&form.widget(positioned.id).value);
                const auto& rect = positioned.rect;
                if ((!label && !button && !input && !checkbox) || rect.width <= 0 || rect.height <= 0) continue;
                StyleScope style(form.resolveStyle(positioned.id, theme));
                std::string text = input ? input->text : std::string{};
                bool checked = checkbox && checkbox->checked;
                const auto stableId = std::to_string(positioned.id);
                ImGui::PushID(stableId.c_str());
                ImGui::PushClipRect({rect.x, rect.y}, {rect.x + rect.width, rect.y + rect.height}, true);
                ImGui::SetCursorScreenPos({rect.x, rect.y});
                ImGui::BeginDisabled(!form.isEnabled(positioned.id));
                bool clicked = false;
                bool changed = false;
                bool toggled = false;
                if (label) ImGui::TextUnformatted(label->text.c_str());
                else if (button) clicked = ImGui::Button(button->text.c_str(), {rect.width, rect.height});
                else if (checkbox) toggled = ImGui::Checkbox(checkbox->text.c_str(), &checked);
                else
                {
                    ImGui::SetNextItemWidth(rect.width);
                    changed = ImGui::InputText("##input", &text);
                }
                ImGui::EndDisabled();
                ImGui::PopClipRect();
                ImGui::PopID();
                if (clicked) clicks.queueClick(positioned.id);
                if (changed) edits.userEdit(positioned.id, std::move(text));
                if (toggled) toggles.userToggle(positioned.id, checked);
            }
        }
    }
}
