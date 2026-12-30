#include <ui/ImGuiBackend.hpp>
#include <ui/ImageTextures.hpp>

#include <ui/Layout.hpp>
#include <ui/Widgets.hpp>
#include <vsgImGui/imgui.h>
#include <vsg/utils/CoordinateSpace.h>

#include <algorithm>
#include <cstdint>
#include <string>

namespace
{
    ImVec4 color(const ui::Color& value)
    {
        // vsgImGui converts the default ImGuiStyle colors for an sRGB render pass.
        // Theme colors are pushed directly and need the same sRGB-to-linear conversion here.
        return vsg::sRGB_to_linear<float>(ImVec4{value.r, value.g, value.b, value.a});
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

    bool hasClass(const ui::Widget& widget, std::string_view name)
    {
        return std::find(widget.styleClasses.begin(), widget.styleClasses.end(), name) != widget.styleClasses.end();
    }

    struct Frame
    {
        const ui::Form& form;
        const ui::Theme& theme;
        ui::ClickEvents& clicks;
        ui::TextEvents& edits;
        ui::CheckboxEvents& toggles;
        ui::ComboBoxEvents& combos;
        ui::SpinBoxEvents& spins;
        ui::SliderEvents& sliders;
        const ui::ImageTextures* images;
        ui::Widgets widgets;
    };

    // Draws one widget that is not a container. Without a rectangle it follows
    // ImGui's flow and takes its default size.
    bool drawLeaf(Frame& frame, ui::WidgetId id, const ui::Rect* rect)
    {
        const auto& widget = frame.form.widget(id);
        const auto* label = std::get_if<ui::Label>(&widget.value);
        const auto* button = std::get_if<ui::Button>(&widget.value);
        const auto* input = std::get_if<ui::TextInput>(&widget.value);
        const auto* checkbox = std::get_if<ui::Checkbox>(&widget.value);
        const auto* combo = std::get_if<ui::ComboBox>(&widget.value);
        const auto* spin = std::get_if<ui::SpinBox>(&widget.value);
        const auto* doubleSpin = std::get_if<ui::DoubleSpinBox>(&widget.value);
        const auto* slider = std::get_if<ui::Slider>(&widget.value);
        const auto* progress = std::get_if<ui::ProgressBar>(&widget.value);
        if (!label && !button && !input && !checkbox && !combo && !spin && !doubleSpin && !slider && !progress)
            return false;
        if (rect && (rect->width <= 0 || rect->height <= 0)) return true;

        const auto style = frame.form.resolveStyle(id, frame.theme);
        const bool enabled = frame.form.isEnabled(id);
        const float width = rect ? rect->width : 0.0f;
        StyleScope styleScope(style, enabled);
        const auto stableId = std::to_string(id);
        ImGui::PushID(stableId.c_str());
        if (rect)
        {
            ImGui::PushClipRect({rect->x, rect->y}, {rect->x + rect->width, rect->y + rect->height}, true);
            ImGui::SetCursorScreenPos({rect->x, rect->y});
        }
        const auto& name = widget.name;
        auto& widgets = frame.widgets;
        if (label)
        {
            if (hasClass(widget, "divider")) widgets.separator(name, width);
            else widgets.label(name, label->text, enabled);
        }
        else if (progress)
        {
            ui::Size size{200.0f, ImGui::GetFrameHeight()};
            if (progress->orientation == ui::Orientation::Vertical) size = {ImGui::GetFrameHeight(), 120.0f};
            if (rect)
            {
                size = {rect->width, rect->height};
                if (progress->orientation == ui::Orientation::Vertical)
                {
                    size.width = std::min(rect->width, ImGui::GetFrameHeight());
                    ImGui::SetCursorScreenPos({rect->x + (rect->width - size.width) * 0.5f, rect->y});
                }
            }
            widgets.progressBar(name, *progress, style, enabled, size, hasClass(widget, "percent"));
        }
        else
        {
            FrameBorderScope border(style);
            if (button)
            {
                const std::uint64_t texture = frame.images ? (std::uint64_t)(frame.images->id(button->iconPath)) : 0;
                const ui::Size size = rect ? ui::Size{rect->width, rect->height} : ui::Size{0.0f, 0.0f};
                if (widgets.button(name, *button, size, style, texture, enabled))
                {
                    if (button->checkable) frame.clicks.userToggleButton(id, !button->checked);
                    frame.clicks.queueClick(id);
                }
            }
            else if (input)
            {
                auto text = input->text;
                if (widgets.textInput(name, text, enabled, width)) frame.edits.userEdit(id, std::move(text));
            }
            else if (checkbox)
            {
                bool checked = checkbox->checked;
                if (widgets.checkbox(name, checkbox->text, checked, enabled)) frame.toggles.userToggle(id, checked);
            }
            else if (combo)
            {
                int selected = combo->currentIndex;
                if (widgets.combo(name, combo->items, selected, enabled, width)) frame.combos.userSelect(id, selected);
            }
            else if (spin)
            {
                int value = spin->value;
                if (widgets.spinBox(name, *spin, value, enabled, width)) frame.spins.userEditInt(id, value);
            }
            else if (doubleSpin)
            {
                double value = doubleSpin->value;
                const bool changed = hasClass(widget, "slider")
                    ? widgets.doubleSlider(name, *doubleSpin, value, enabled, width)
                    : widgets.doubleSpinBox(name, *doubleSpin, value, enabled, width);
                if (changed) frame.spins.userEditDouble(id, value);
            }
            else
            {
                int value = slider->value;
                const ui::Size size = rect ? ui::Size{rect->width, rect->height} : ui::Size{200.0f, 0.0f};
                if (widgets.slider(name, *slider, value, enabled, size)) frame.sliders.userChange(id, value);
            }
        }
        if (rect) ImGui::PopClipRect();
        ImGui::PopID();
        return true;
    }
}

namespace ui
{
    void drawForm(const Form& form, const Theme& theme, ClickEvents& clicks, TextEvents& edits,
                  CheckboxEvents& toggles, ComboBoxEvents& combos, SpinBoxEvents& spins, SliderEvents& sliders)
    {
        drawForm(form, theme, clicks, edits, toggles, combos, spins, sliders, nullptr, nullptr);
    }

    void drawForm(const Form& form, const Theme& theme, ClickEvents& clicks, TextEvents& edits,
                  CheckboxEvents& toggles, ComboBoxEvents& combos, SpinBoxEvents& spins, SliderEvents& sliders,
                  const ImageTextures* images)
    {
        drawForm(form, theme, clicks, edits, toggles, combos, spins, sliders, images, nullptr);
    }

    void drawForm(const Form& form, const Theme& theme, ClickEvents& clicks, TextEvents& edits,
                  CheckboxEvents& toggles, ComboBoxEvents& combos, SpinBoxEvents& spins, SliderEvents& sliders,
                  const ImageTextures* images, TestHarness* harness)
    {
        Frame frame{form, theme, clicks, edits, toggles, combos, spins, sliders, images, Widgets(harness)};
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
                const bool open = ImGui::BeginMenu(menu.text.c_str(), form.isEnabled(menuId));
                for (const auto actionId : menu.actions)
                {
                    const auto& action = std::get<MenuAction>(form.widget(actionId).value);
                    const auto& name = form.widget(actionId).name;
                    if (action.separator)
                    {
                        if (open) ImGui::Separator();
                        continue;
                    }
                    StyleScope actionStyle(form.resolveStyle(actionId, theme), form.isEnabled(actionId));
                    const bool clicked = open ? frame.widgets.menuItem(name, action.text, form.isEnabled(actionId))
                                              : frame.widgets.hiddenAction(name, form.isEnabled(actionId));
                    if (clicked) clicks.queueClick(actionId);
                }
                if (!open) continue;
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
            if (drawLeaf(frame, id, nullptr)) continue;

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
                const auto& rect = positioned.rect;
                if (const auto* groupBox = std::get_if<GroupBox>(&form.widget(positioned.id).value))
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
                drawLeaf(frame, positioned.id, &rect);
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
            frame.widgets.label(form.widget(*statusBarId).name, statusBar->message);
            ImGui::EndChild();
        }
    }
}
