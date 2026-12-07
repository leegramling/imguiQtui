#include <ui/ImGuiBackend.hpp>
#include <ui/ImageTextures.hpp>

#include <ui/Layout.hpp>
#include <vsgImGui/imgui.h>
#include <vsgImGui/imgui_stdlib.h>
#include <vsg/utils/CoordinateSpace.h>

#include <algorithm>
#include <cstdint>
#include <limits>
#include <string>

namespace
{
    ImVec4 color(const ui::Color& value)
    {
        // vsgImGui converts the default ImGuiStyle colors for an sRGB render pass.
        // Theme colors are pushed directly and need the same sRGB-to-linear conversion here.
        return vsg::sRGB_to_linear<float>(ImVec4{value.r, value.g, value.b, value.a});
    }
    double fastStep(double step) { return step <= std::numeric_limits<double>::max() / 10.0 ? step * 10.0 : step; }

    bool slider(const ui::Slider& model, int& value, bool enabled, ImVec2 size = {})
    {
        const int previous = value;
        const ImGuiID sliderId = ImGui::GetID("##slider");
        const ImGuiID focusStorageKey = ImGui::GetID("##designerui-focused-slider");
        ImGuiStorage* storage = ImGui::GetStateStorage();
        bool changed = false;
        if (model.orientation == ui::Orientation::Horizontal)
            changed = ImGui::SliderInt("##slider", &value, model.minimum, model.maximum);
        else
            changed = ImGui::VSliderInt("##slider", size.x > 0 && size.y > 0 ? size : ImVec2(ImGui::GetFrameHeight(), 120.0f),
                                        &value, model.minimum, model.maximum);
        if (ImGui::IsItemClicked()) storage->SetInt(focusStorageKey, static_cast<int>(sliderId));
        else if (ImGui::IsMouseClicked(0)) storage->SetInt(focusStorageKey, 0);
        const bool hasKeyboardFocus = static_cast<ImGuiID>(storage->GetInt(focusStorageKey, 0)) == sliderId;
        if (hasKeyboardFocus && enabled)
        {
            int direction = 0;
            if (model.orientation == ui::Orientation::Horizontal)
            {
                if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow, false)) direction = -1;
                else if (ImGui::IsKeyPressed(ImGuiKey_RightArrow, false)) direction = 1;
            }
            else
            {
                if (ImGui::IsKeyPressed(ImGuiKey_DownArrow, false)) direction = -1;
                else if (ImGui::IsKeyPressed(ImGuiKey_UpArrow, false)) direction = 1;
            }
            if (direction && ImGui::IsKeyPressed(model.orientation == ui::Orientation::Horizontal
                                                     ? (direction < 0 ? ImGuiKey_LeftArrow : ImGuiKey_RightArrow)
                                                     : (direction < 0 ? ImGuiKey_DownArrow : ImGuiKey_UpArrow), false))
            {
                const auto stepped = static_cast<std::int64_t>(previous) + static_cast<std::int64_t>(direction) * model.step;
                value = static_cast<int>(std::clamp<std::int64_t>(stepped, model.minimum, model.maximum));
            }
        }
        const bool valueChanged = value != previous;
        if (valueChanged && hasKeyboardFocus)
        {
            const auto minimum = ImGui::GetItemRectMin();
            const auto maximum = ImGui::GetItemRectMax();
            ImGui::GetWindowDrawList()->AddRect(minimum, maximum, ImGui::GetColorU32(ImGuiCol_NavHighlight),
                                                ImGui::GetStyle().FrameRounding, 0, 1.0f);
        }
        return valueChanged;
    }

    void drawProgressBar(const ui::ProgressBar& model, const ui::Style& style, bool enabled, ImVec2 size)
    {
        ImGui::Dummy(size);
        const ImVec2 minimum = ImGui::GetItemRectMin();
        const ImVec2 maximum = ImGui::GetItemRectMax();
        const double range = static_cast<double>(model.maximum) - static_cast<double>(model.minimum);
        const double fraction = range > 0.0
            ? std::clamp((static_cast<double>(model.value) - static_cast<double>(model.minimum)) / range, 0.0, 1.0)
            : 0.0;
        const auto track = enabled ? style.background : style.disabledBackground;
        const auto fill = enabled ? style.selected : style.disabledForeground;
        auto* drawList = ImGui::GetWindowDrawList();
        drawList->AddRectFilled(minimum, maximum, ImGui::GetColorU32(color(track)), style.rounding);
        if (fraction > 0.0)
        {
            ImVec2 fillMinimum = minimum;
            ImVec2 fillMaximum = maximum;
            if (model.orientation == ui::Orientation::Horizontal)
                fillMaximum.x = minimum.x + (maximum.x - minimum.x) * static_cast<float>(fraction);
            else
                fillMinimum.y = maximum.y - (maximum.y - minimum.y) * static_cast<float>(fraction);
            drawList->AddRectFilled(fillMinimum, fillMaximum, ImGui::GetColorU32(color(fill)), style.rounding);
        }
        if (style.borderWidth > 0.0f)
            drawList->AddRect(minimum, maximum, ImGui::GetColorU32(color(style.borderColor)), style.rounding,
                              ImDrawFlags_RoundCornersAll, style.borderWidth);
    }

    class FrameBorderScope
    {
    public:
        explicit FrameBorderScope(const ui::Style& style)
        {
            ImGui::PushStyleColor(ImGuiCol_Border, color(style.borderColor));
            ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, style.borderWidth);
        }
        ~FrameBorderScope() { ImGui::PopStyleVar(); ImGui::PopStyleColor(); }
        FrameBorderScope(const FrameBorderScope&) = delete;
        FrameBorderScope& operator=(const FrameBorderScope&) = delete;
    };

    bool button(const char* text, ImVec2 size, const ui::Style& style)
    {
        FrameBorderScope border(style);
        const bool clicked = ImGui::Button(text, size);
        return clicked;
    }

    ui::Size buttonSize(const ui::Button& model)
    {
        const bool showIcon = !model.iconPath.empty() && model.content != ui::ButtonContent::TextOnly;
        const bool showText = model.content != ui::ButtonContent::IconOnly && !model.text.empty();
        const ImVec2 text = ImGui::CalcTextSize(model.text.c_str(), nullptr, true);
        const auto padding = ImGui::GetStyle().FramePadding;
        const float gap = showIcon && showText ? ImGui::GetStyle().ItemInnerSpacing.x : 0.0f;
        if (model.content == ui::ButtonContent::TextUnderIcon && showIcon && showText)
            return {std::max(static_cast<float>(model.iconWidth), text.x) + 2.0f * padding.x,
                    static_cast<float>(model.iconHeight) + text.y + ImGui::GetStyle().ItemInnerSpacing.y + 2.0f * padding.y};
        const float contentWidth = (showIcon ? model.iconWidth : 0.0f) + (showText ? text.x : 0.0f) + gap;
        const float contentHeight = std::max(showIcon ? static_cast<float>(model.iconHeight) : 0.0f, showText ? text.y : 0.0f);
        return {contentWidth + 2.0f * padding.x, std::max(contentHeight + 2.0f * padding.y, ImGui::GetFrameHeight())};
    }

    bool button(const ui::Button& model, ImVec2 size, const ui::Style& style, ImTextureID texture, bool enabled)
    {
        const bool selected = enabled && model.checkable && model.checked;
        if (selected)
        {
            ImGui::PushStyleColor(ImGuiCol_Button, color(style.selected));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, color(style.selected));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, color(style.selected));
        }
        if (!texture || model.content == ui::ButtonContent::TextOnly)
        {
            const bool clicked = button(model.text.c_str(), size, style);
            if (selected) ImGui::PopStyleColor(3);
            return clicked;
        }
        FrameBorderScope border(style);
        const auto naturalSize = buttonSize(model);
        if (size.x <= 0.0f) size.x = naturalSize.width;
        if (size.y <= 0.0f) size.y = naturalSize.height;
        const bool clicked = ImGui::Button("##buttonWithIcon", size);
        const ImVec2 minimum = ImGui::GetItemRectMin();
        const ImVec2 maximum = ImGui::GetItemRectMax();
        const auto padding = ImGui::GetStyle().FramePadding;
        const bool showIcon = model.content != ui::ButtonContent::TextOnly;
        const bool showText = model.content != ui::ButtonContent::IconOnly && !model.text.empty();
        const ImVec2 textSize = ImGui::CalcTextSize(model.text.c_str(), nullptr, true);
        float imageX = minimum.x + (size.x - model.iconWidth) * 0.5f;
        float imageY = minimum.y + (size.y - model.iconHeight) * 0.5f;
        float textX = minimum.x + padding.x;
        float textY = minimum.y + (size.y - textSize.y) * 0.5f;
        if (model.content == ui::ButtonContent::TextUnderIcon && showText)
        {
            imageX = minimum.x + (size.x - model.iconWidth) * 0.5f;
            imageY = minimum.y + padding.y;
            textX = minimum.x + (size.x - textSize.x) * 0.5f;
            textY = imageY + model.iconHeight + ImGui::GetStyle().ItemInnerSpacing.y;
        }
        else if (showText && showIcon)
        {
            const float contentWidth = model.iconWidth + ImGui::GetStyle().ItemInnerSpacing.x + textSize.x;
            imageX = minimum.x + (size.x - contentWidth) * 0.5f;
            imageY = minimum.y + (size.y - model.iconHeight) * 0.5f;
            textX = imageX + model.iconWidth + ImGui::GetStyle().ItemInnerSpacing.x;
            textY = minimum.y + (size.y - textSize.y) * 0.5f;
        }
        if (showIcon)
            ImGui::GetWindowDrawList()->AddImage(texture, {imageX, imageY}, {imageX + model.iconWidth, imageY + model.iconHeight},
                                                 {0, 0}, {1, 1}, ImGui::GetColorU32(ImVec4(1, 1, 1, 1)));
        if (showText)
            ImGui::GetWindowDrawList()->AddText({textX, textY}, ImGui::GetColorU32(ImGuiCol_Text), model.text.c_str());
        (void)maximum;
        if (selected) ImGui::PopStyleColor(3);
        return clicked;
    }

    void fillRect(const ui::Rect& rect, const ui::Color& background)
    {
        if (rect.width <= 0 || rect.height <= 0) return;
        ImDrawList* drawList = ImGui::GetWindowDrawList();
        drawList->PushClipRect({rect.x, rect.y}, {rect.x + rect.width, rect.y + rect.height}, true);
        drawList->AddRectFilled({rect.x, rect.y}, {rect.x + rect.width, rect.y + rect.height},
                                ImGui::ColorConvertFloat4ToU32(color(background)));
        drawList->PopClipRect();
    }

    class StyleScope
    {
    public:
        explicit StyleScope(const ui::Style& style, bool enabled = true)
        {
            const auto foreground = enabled ? style.foreground : style.disabledForeground;
            const auto background = enabled ? style.background : style.disabledBackground;
            const auto hovered = enabled ? style.hovered : style.disabledBackground;
            const auto active = enabled ? style.active : style.disabledBackground;
            ImGui::PushStyleColor(ImGuiCol_Text, color(foreground));
            ImGui::PushStyleColor(ImGuiCol_TextDisabled, color(style.disabledForeground));
            ImGui::PushStyleColor(ImGuiCol_CheckMark, color(foreground));
            ImGui::PushStyleColor(ImGuiCol_FrameBg, color(background));
            ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, color(hovered));
            ImGui::PushStyleColor(ImGuiCol_FrameBgActive, color(active));
            ImGui::PushStyleColor(ImGuiCol_Button, color(background));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, color(hovered));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, color(active));
            ImGui::PushStyleColor(ImGuiCol_Header, color(background));
            ImGui::PushStyleColor(ImGuiCol_HeaderHovered, color(hovered));
            ImGui::PushStyleColor(ImGuiCol_HeaderActive, color(active));
            ImGui::PushStyleColor(ImGuiCol_MenuBarBg, color(background));
            ImGui::PushStyleColor(ImGuiCol_PopupBg, color(background));
            ImGui::PushStyleColor(ImGuiCol_ChildBg, color(background));
            ImGui::PushStyleColor(ImGuiCol_Border, color(style.borderColor));
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(style.framePadding.x, style.framePadding.y));
            ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, style.rounding);
        }
        ~StyleScope() { ImGui::PopStyleVar(2); ImGui::PopStyleColor(16); }
        StyleScope(const StyleScope&) = delete;
        StyleScope& operator=(const StyleScope&) = delete;
    };
}

namespace ui
{
    void drawForm(const Form& form, const Theme& theme, ClickEvents& clicks, TextEvents& edits,
                  CheckboxEvents& toggles, ComboBoxEvents& combos, SpinBoxEvents& spins, SliderEvents& sliders)
    {
        drawForm(form, theme, clicks, edits, toggles, combos, spins, sliders, nullptr);
    }

    void drawForm(const Form& form, const Theme& theme, ClickEvents& clicks, TextEvents& edits,
                  CheckboxEvents& toggles, ComboBoxEvents& combos, SpinBoxEvents& spins, SliderEvents& sliders,
                  const ImageTextures* images)
    {
        const auto& children = std::get<Container>(form.widget(form.root()).value).children;
        const StatusBar* statusBar = nullptr;
        std::optional<WidgetId> statusBarId;
        for (const auto id : children)
            if (const auto* candidate = std::get_if<StatusBar>(&form.widget(id).value))
            {
                statusBar = candidate;
                statusBarId = id;
            }
        for (WidgetId id : children)
        {
            const auto* bar = std::get_if<MenuBar>(&form.widget(id).value);
            if (!bar) continue;
            StyleScope menuBarStyle(form.resolveStyle(id, theme), form.isEnabled(id));
            if (!ImGui::BeginMenuBar()) continue;
            for (const auto menuId : bar->menus)
            {
                const auto& menu = std::get<Menu>(form.widget(menuId).value);
                StyleScope menuStyle(form.resolveStyle(menuId, theme), form.isEnabled(menuId));
                if (!ImGui::BeginMenu(menu.text.c_str(), form.isEnabled(menuId))) continue;
                for (const auto actionId : menu.actions)
                {
                    const auto& action = std::get<MenuAction>(form.widget(actionId).value);
                    if (action.separator) ImGui::Separator();
                    else
                    {
                        StyleScope actionStyle(form.resolveStyle(actionId, theme), form.isEnabled(actionId));
                        if (ImGui::MenuItem(action.text.c_str(), nullptr, false, form.isEnabled(actionId)))
                            clicks.queueClick(actionId);
                    }
                }
                ImGui::EndMenu();
            }
            ImGui::EndMenuBar();
        }
        float statusHeight = 0.0f;
        if (statusBar)
        {
            statusHeight = ImGui::GetFrameHeight() + 2.0f * ImGui::GetStyle().FramePadding.y;
            ImGui::BeginChild("##designerui-central", ImVec2(0.0f, -statusHeight), false,
                              ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
        }
        for (WidgetId id : children)
        {
            if (std::holds_alternative<MenuBar>(form.widget(id).value) ||
                std::holds_alternative<StatusBar>(form.widget(id).value)) continue;
            if (const auto* label = std::get_if<Label>(&form.widget(id).value))
            {
                StyleScope style(form.resolveStyle(id, theme), form.isEnabled(id));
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
                const auto buttonStyle = form.resolveStyle(id, theme);
                StyleScope style(buttonStyle, form.isEnabled(id));
                const auto stableId = std::to_string(id);
                ImGui::PushID(stableId.c_str());
                ImGui::BeginDisabled(!form.isEnabled(id));
                const auto texture = images ? images->id(button->iconPath) : ImTextureID{};
                const bool clicked = ::button(*button, {}, buttonStyle, texture, form.isEnabled(id));
                ImGui::EndDisabled();
                ImGui::PopID();
                if (clicked)
                {
                    if (button->checkable) clicks.userToggleButton(id, !button->checked);
                    clicks.queueClick(id);
                }
                continue;
            }
            if (const auto* input = std::get_if<TextInput>(&form.widget(id).value))
            {
                StyleScope style(form.resolveStyle(id, theme), form.isEnabled(id));
                auto text = input->text;
                const auto stableId = std::to_string(id);
                ImGui::PushID(stableId.c_str());
                ImGui::BeginDisabled(!form.isEnabled(id));
                FrameBorderScope border(form.resolveStyle(id, theme));
                const bool changed = ImGui::InputText("##input", &text);
                ImGui::EndDisabled();
                ImGui::PopID();
                if (changed) edits.userEdit(id, std::move(text));
                continue;
            }
            if (const auto* checkbox = std::get_if<Checkbox>(&form.widget(id).value))
            {
                StyleScope style(form.resolveStyle(id, theme), form.isEnabled(id));
                bool checked = checkbox->checked;
                const auto stableId = std::to_string(id);
                ImGui::PushID(stableId.c_str());
                ImGui::BeginDisabled(!form.isEnabled(id));
                FrameBorderScope border(form.resolveStyle(id, theme));
                const bool changed = ImGui::Checkbox(checkbox->text.c_str(), &checked);
                ImGui::EndDisabled();
                ImGui::PopID();
                if (changed) toggles.userToggle(id, checked);
                continue;
            }
            if (const auto* combo = std::get_if<ComboBox>(&form.widget(id).value))
            {
                StyleScope style(form.resolveStyle(id, theme), form.isEnabled(id));
                const auto stableId = std::to_string(id);
                ImGui::PushID(stableId.c_str());
                FrameBorderScope border(form.resolveStyle(id, theme));
                const char* preview = combo->currentIndex >= 0 ? combo->items[combo->currentIndex].c_str() : "";
                ImGui::BeginDisabled(!form.isEnabled(id));
                int selected = combo->currentIndex;
                if (ImGui::BeginCombo("##combo", preview))
                {
                    for (int index = 0; index < static_cast<int>(combo->items.size()); ++index)
                    {
                        const bool isSelected = index == selected;
                        if (ImGui::Selectable(combo->items[index].c_str(), isSelected)) selected = index;
                        if (isSelected) ImGui::SetItemDefaultFocus();
                    }
                    ImGui::EndCombo();
                }
                ImGui::EndDisabled();
                ImGui::PopID();
                if (selected != combo->currentIndex) combos.userSelect(id, selected);
                continue;
            }
            if (const auto* spin = std::get_if<SpinBox>(&form.widget(id).value))
            {
                StyleScope style(form.resolveStyle(id, theme), form.isEnabled(id));
                int value = spin->value;
                const auto stableId = std::to_string(id);
                ImGui::PushID(stableId.c_str());
                ImGui::BeginDisabled(!form.isEnabled(id));
                FrameBorderScope border(form.resolveStyle(id, theme));
                const bool changed = ImGui::InputInt("##spin", &value, spin->step, spin->step);
                ImGui::EndDisabled();
                ImGui::PopID();
                if (changed) spins.userEditInt(id, value);
                continue;
            }
            if (const auto* spin = std::get_if<DoubleSpinBox>(&form.widget(id).value))
            {
                StyleScope style(form.resolveStyle(id, theme), form.isEnabled(id));
                double value = spin->value;
                const auto stableId = std::to_string(id);
                const auto format = "%0." + std::to_string(spin->decimals) + "f";
                ImGui::PushID(stableId.c_str());
                ImGui::BeginDisabled(!form.isEnabled(id));
                FrameBorderScope border(form.resolveStyle(id, theme));
                const bool changed = ImGui::InputDouble("##doubleSpin", &value, spin->step, fastStep(spin->step), format.c_str());
                ImGui::EndDisabled();
                ImGui::PopID();
                if (changed) spins.userEditDouble(id, value);
                continue;
            }
            if (const auto* sliderModel = std::get_if<Slider>(&form.widget(id).value))
            {
                StyleScope style(form.resolveStyle(id, theme), form.isEnabled(id));
                int value = sliderModel->value;
                const auto stableId = std::to_string(id);
                ImGui::PushID(stableId.c_str());
                ImGui::BeginDisabled(!form.isEnabled(id));
                FrameBorderScope border(form.resolveStyle(id, theme));
                ImGui::SetNextItemWidth(200.0f);
                const bool changed = slider(*sliderModel, value, form.isEnabled(id));
                ImGui::EndDisabled();
                ImGui::PopID();
                if (changed) sliders.userChange(id, value);
                continue;
            }
            if (const auto* progress = std::get_if<ProgressBar>(&form.widget(id).value))
            {
                const auto style = form.resolveStyle(id, theme);
                StyleScope styleScope(style, form.isEnabled(id));
                const auto stableId = std::to_string(id);
                ImGui::PushID(stableId.c_str());
                const ImVec2 size = progress->orientation == Orientation::Horizontal
                    ? ImVec2(200.0f, ImGui::GetFrameHeight())
                    : ImVec2(ImGui::GetFrameHeight(), 120.0f);
                drawProgressBar(*progress, style, form.isEnabled(id), size);
                ImGui::PopID();
                continue;
            }

            const ImVec2 origin = ImGui::GetCursorScreenPos();
            const ImVec2 available = ImGui::GetContentRegionAvail();
            if (const auto* group = std::get_if<GroupBox>(&form.widget(id).value))
            {
                const auto groupStyle = form.resolveStyle(id, theme);
                const float sideInset = std::min(12.0f, available.x * 0.5f);
                const ImVec2 minimum{origin.x + sideInset, origin.y + ImGui::GetFrameHeight() * 0.5f};
                const ImVec2 maximum{origin.x + available.x - sideInset, origin.y + available.y};
                auto* drawList = ImGui::GetWindowDrawList();
                drawList->PushClipRect(origin, maximum, true);
                if (groupStyle.containerBackground)
                    drawList->AddRectFilled(minimum, maximum, ImGui::GetColorU32(color(*groupStyle.containerBackground)));
                if (groupStyle.borderWidth > 0.0f)
                    drawList->AddRect(minimum, maximum, ImGui::GetColorU32(color(groupStyle.borderColor)),
                                      groupStyle.rounding, ImDrawFlags_RoundCornersAll, groupStyle.borderWidth);
                const ImVec2 titleSize = ImGui::CalcTextSize(group->title.c_str());
                const ImVec2 titlePosition{minimum.x + 8.0f, origin.y};
                if (groupStyle.containerBackground)
                    drawList->AddRectFilled({titlePosition.x - 3.0f, titlePosition.y},
                        {titlePosition.x + titleSize.x + 3.0f, titlePosition.y + titleSize.y},
                        ImGui::GetColorU32(color(*groupStyle.containerBackground)));
                drawList->AddText(titlePosition, ImGui::GetColorU32(color(groupStyle.foreground)), group->title.c_str());
                drawList->PopClipRect();
            }
            if (std::holds_alternative<Container>(form.widget(id).value))
            {
                const auto style = form.resolveStyle(id, theme);
                if (style.containerBackground) fillRect({origin.x, origin.y, available.x, available.y}, *style.containerBackground);
            }
            const auto metrics = [&form, &theme](WidgetId child) -> Size {
                StyleScope style(form.resolveStyle(child, theme), form.isEnabled(child));
                const auto& value = form.widget(child).value;
                if (const auto* label = std::get_if<Label>(&value))
                {
                    const auto size = ImGui::CalcTextSize(label->text.c_str());
                    return {size.x, size.y};
                }
                if (std::holds_alternative<TextInput>(value)) return {200.0f, ImGui::GetFrameHeight()};
                if (std::holds_alternative<SpinBox>(value) || std::holds_alternative<DoubleSpinBox>(value))
                    return {200.0f, ImGui::GetFrameHeight()};
                if (const auto* sliderModel = std::get_if<Slider>(&value))
                    return sliderModel->orientation == Orientation::Horizontal
                        ? Size{200.0f, ImGui::GetFrameHeight()} : Size{ImGui::GetFrameHeight(), 120.0f};
                if (const auto* progress = std::get_if<ProgressBar>(&value))
                    return progress->orientation == Orientation::Horizontal
                        ? Size{200.0f, ImGui::GetFrameHeight()} : Size{ImGui::GetFrameHeight(), 120.0f};
                if (const auto* combo = std::get_if<ComboBox>(&value))
                {
                    float width = ImGui::GetFrameHeight();
                    for (const auto& item : combo->items) width = std::max(width, ImGui::CalcTextSize(item.c_str()).x);
                    return {width + 2 * ImGui::GetStyle().FramePadding.x, ImGui::GetFrameHeight()};
                }
                if (const auto* checkbox = std::get_if<Checkbox>(&value))
                {
                    const auto text = ImGui::CalcTextSize(checkbox->text.c_str(), nullptr, true);
                    const float box = ImGui::GetFrameHeight();
                    return {box + (text.x > 0 ? ImGui::GetStyle().ItemInnerSpacing.x + text.x : 0), box};
                }
                const auto& button = std::get<Button>(value);
                return buttonSize(button);
            };
            const auto result = arrangeLayout(form, id, {origin.x, origin.y, available.x, available.y}, metrics);
            for (const auto& positioned : result.children)
            {
                const auto* label = std::get_if<Label>(&form.widget(positioned.id).value);
                const auto* button = std::get_if<Button>(&form.widget(positioned.id).value);
                const auto* input = std::get_if<TextInput>(&form.widget(positioned.id).value);
                const auto* checkbox = std::get_if<Checkbox>(&form.widget(positioned.id).value);
                const auto* combo = std::get_if<ComboBox>(&form.widget(positioned.id).value);
                const auto* spin = std::get_if<SpinBox>(&form.widget(positioned.id).value);
                const auto* doubleSpin = std::get_if<DoubleSpinBox>(&form.widget(positioned.id).value);
                const auto* sliderModel = std::get_if<Slider>(&form.widget(positioned.id).value);
                const auto* progress = std::get_if<ProgressBar>(&form.widget(positioned.id).value);
                const auto* groupBox = std::get_if<GroupBox>(&form.widget(positioned.id).value);
                const auto& rect = positioned.rect;
                if (groupBox)
                {
                    const auto groupStyle = form.resolveStyle(positioned.id, theme);
                    const ImVec2 minimum{rect.x, rect.y + ImGui::GetFrameHeight() * 0.5f};
                    const ImVec2 maximum{rect.x + rect.width, rect.y + rect.height};
                    auto* drawList = ImGui::GetWindowDrawList();
                    drawList->PushClipRect({rect.x, rect.y}, maximum, true);
                    if (groupStyle.containerBackground)
                        drawList->AddRectFilled(minimum, maximum, ImGui::GetColorU32(color(*groupStyle.containerBackground)));
                    if (groupStyle.borderWidth > 0.0f)
                        drawList->AddRect(minimum, maximum, ImGui::GetColorU32(color(groupStyle.borderColor)),
                                          groupStyle.rounding, ImDrawFlags_RoundCornersAll, groupStyle.borderWidth);
                    const ImVec2 titleSize = ImGui::CalcTextSize(groupBox->title.c_str());
                    const ImVec2 titlePosition{rect.x + 8.0f, rect.y};
                    if (groupStyle.containerBackground)
                        drawList->AddRectFilled({titlePosition.x - 3.0f, titlePosition.y},
                            {titlePosition.x + titleSize.x + 3.0f, titlePosition.y + titleSize.y},
                            ImGui::GetColorU32(color(*groupStyle.containerBackground)));
                    drawList->AddText(titlePosition, ImGui::GetColorU32(color(groupStyle.foreground)), groupBox->title.c_str());
                    drawList->PopClipRect();
                    continue;
                }
                if (std::holds_alternative<Container>(form.widget(positioned.id).value))
                {
                    const auto style = form.resolveStyle(positioned.id, theme);
                    if (style.containerBackground) fillRect(rect, *style.containerBackground);
                    continue;
                }
                if ((!label && !button && !input && !checkbox && !combo && !spin && !doubleSpin && !sliderModel && !progress) || rect.width <= 0 || rect.height <= 0) continue;
                StyleScope style(form.resolveStyle(positioned.id, theme), form.isEnabled(positioned.id));
                std::string text = input ? input->text : std::string{};
                bool checked = checkbox && checkbox->checked;
                int selected = combo ? combo->currentIndex : -1;
                const auto stableId = std::to_string(positioned.id);
                ImGui::PushID(stableId.c_str());
                ImGui::PushClipRect({rect.x, rect.y}, {rect.x + rect.width, rect.y + rect.height}, true);
                ImGui::SetCursorScreenPos({rect.x, rect.y});
                const bool usesDisabledScope = progress == nullptr;
                if (usesDisabledScope) ImGui::BeginDisabled(!form.isEnabled(positioned.id));
                bool clicked = false;
                bool changed = false;
                bool toggled = false;
                bool selectionChanged = false;
                bool spinChanged = false;
                int intValue = spin ? spin->value : 0;
                double doubleValue = doubleSpin ? doubleSpin->value : 0.0;
                int sliderValue = sliderModel ? sliderModel->value : 0;
                if (label) ImGui::TextUnformatted(label->text.c_str());
                else if (button)
                {
                    const auto texture = images ? images->id(button->iconPath) : ImTextureID{};
                    clicked = ::button(*button, {rect.width, rect.height}, form.resolveStyle(positioned.id, theme), texture,
                                       form.isEnabled(positioned.id));
                }
                else if (checkbox)
                {
                    FrameBorderScope border(form.resolveStyle(positioned.id, theme));
                    toggled = ImGui::Checkbox(checkbox->text.c_str(), &checked);
                }
                else if (combo)
                {
                    FrameBorderScope border(form.resolveStyle(positioned.id, theme));
                    const char* preview = selected >= 0 ? combo->items[selected].c_str() : "";
                    ImGui::SetNextItemWidth(rect.width);
                    if (ImGui::BeginCombo("##combo", preview))
                    {
                        for (int index = 0; index < static_cast<int>(combo->items.size()); ++index)
                        {
                            const bool isSelected = index == selected;
                            if (ImGui::Selectable(combo->items[index].c_str(), isSelected))
                            {
                                selected = index;
                                selectionChanged = true;
                            }
                            if (isSelected) ImGui::SetItemDefaultFocus();
                        }
                        ImGui::EndCombo();
                    }
                }
                else if (spin)
                {
                    FrameBorderScope border(form.resolveStyle(positioned.id, theme));
                    ImGui::SetNextItemWidth(rect.width);
                    spinChanged = ImGui::InputInt("##spin", &intValue, spin->step, spin->step);
                }
                else if (doubleSpin)
                {
                    FrameBorderScope border(form.resolveStyle(positioned.id, theme));
                    ImGui::SetNextItemWidth(rect.width);
                    const auto format = "%0." + std::to_string(doubleSpin->decimals) + "f";
                    spinChanged = ImGui::InputDouble("##doubleSpin", &doubleValue, doubleSpin->step,
                                                     fastStep(doubleSpin->step), format.c_str());
                }
                else if (sliderModel)
                {
                    FrameBorderScope border(form.resolveStyle(positioned.id, theme));
                    ImGui::SetNextItemWidth(rect.width);
                    spinChanged = slider(*sliderModel, sliderValue, form.isEnabled(positioned.id), {rect.width, rect.height});
                }
                else if (progress)
                {
                    ImVec2 size{rect.width, rect.height};
                    if (progress->orientation == Orientation::Vertical)
                    {
                        size.x = std::min(rect.width, ImGui::GetFrameHeight());
                        ImGui::SetCursorScreenPos({rect.x + (rect.width - size.x) * 0.5f, rect.y});
                    }
                    drawProgressBar(*progress, form.resolveStyle(positioned.id, theme), form.isEnabled(positioned.id), size);
                }
                else
                {
                    FrameBorderScope border(form.resolveStyle(positioned.id, theme));
                    ImGui::SetNextItemWidth(rect.width);
                    changed = ImGui::InputText("##input", &text);
                }
                if (usesDisabledScope) ImGui::EndDisabled();
                ImGui::PopClipRect();
                ImGui::PopID();
                if (clicked)
                {
                    if (button->checkable) clicks.userToggleButton(positioned.id, !button->checked);
                    clicks.queueClick(positioned.id);
                }
                if (changed) edits.userEdit(positioned.id, std::move(text));
                if (toggled) toggles.userToggle(positioned.id, checked);
                if (selectionChanged) combos.userSelect(positioned.id, selected);
                if (spinChanged && spin) spins.userEditInt(positioned.id, intValue);
                if (spinChanged && doubleSpin) spins.userEditDouble(positioned.id, doubleValue);
                if (spinChanged && sliderModel) sliders.userChange(positioned.id, sliderValue);
            }
        }
        if (statusBar)
        {
            ImGui::EndChild();
            const ImVec2 windowPosition = ImGui::GetWindowPos();
            const ImVec2 windowPadding = ImGui::GetStyle().WindowPadding;
            const float width = std::max(0.0f, ImGui::GetWindowWidth() - 2.0f * windowPadding.x);
            const float y = windowPosition.y + ImGui::GetWindowHeight() - windowPadding.y - statusHeight;
            ImGui::SetCursorScreenPos({windowPosition.x + windowPadding.x, y});
            StyleScope statusStyle(form.resolveStyle(*statusBarId, theme), form.isEnabled(*statusBarId));
            ImGui::BeginChild("##designerui-statusbar", {width, statusHeight}, true,
                              ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
            ImGui::TextUnformatted(statusBar->message.c_str());
            ImGui::EndChild();
        }
    }
}
