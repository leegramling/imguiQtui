#include <ui/Widgets.hpp>
#include <ui/ImageTextures.hpp> // Brings the conversions between ImGui and VSG vectors.

#include <vsgImGui/imgui.h>
#include <vsgImGui/imgui_stdlib.h>
#include <vsg/utils/CoordinateSpace.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>

namespace
{
    ImVec4 color(const ui::Color& value)
    {
        // vsgImGui converts the default ImGuiStyle colors for an sRGB render pass.
        // Theme colors are pushed directly and need the same sRGB-to-linear conversion here.
        return vsg::sRGB_to_linear<float>(ImVec4{value.r, value.g, value.b, value.a});
    }
    double fastStep(double step) { return step <= std::numeric_limits<double>::max() / 10.0 ? step * 10.0 : step; }

    bool sliderWithKeys(const ui::Slider& model, int& value, bool enabled, ImVec2 size = {})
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

    bool drawButton(const char* text, ImVec2 size, const ui::Style& style)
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

    bool drawButton(const ui::Button& model, ImVec2 size, const ui::Style& style, ImTextureID texture, bool enabled)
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
            const bool clicked = drawButton(model.text.c_str(), size, style);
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

    // Balances the ID and disabled stacks around one widget.
    class WidgetScope
    {
    public:
        WidgetScope(const std::string& name, bool enabled)
        {
            ImGui::PushID(name.c_str());
            ImGui::BeginDisabled(!enabled);
        }
        ~WidgetScope() { ImGui::EndDisabled(); ImGui::PopID(); }
        WidgetScope(const WidgetScope&) = delete;
        WidgetScope& operator=(const WidgetScope&) = delete;
    };

    void setWidth(float width)
    {
        if (width > 0) ImGui::SetNextItemWidth(width);
    }
}

namespace ui
{
    std::optional<TestValue> Widgets::report(const std::string& name, TestWidgetType type, TestValue value,
                                             bool enabled)
    {
        if (!harness_) return std::nullopt;
        const auto minimum = ImGui::GetItemRectMin();
        const auto maximum = ImGui::GetItemRectMax();
        return harness_->widget(name, type, std::move(value), enabled,
                                {minimum.x, minimum.y, maximum.x - minimum.x, maximum.y - minimum.y});
    }

    void Widgets::label(const std::string& name, const std::string& text, bool enabled)
    {
        WidgetScope scope(name, enabled);
        ImGui::TextUnformatted(text.c_str());
        report(name, TestWidgetType::Label, text, enabled);
    }

    void Widgets::separator(const std::string& name, float width)
    {
        const auto origin = ImGui::GetCursorScreenPos();
        if (width <= 0) width = ImGui::GetContentRegionAvail().x;
        ImGui::Dummy({width, 5.0f});
        ImGui::GetWindowDrawList()->AddLine({origin.x, origin.y + 2.0f}, {origin.x + width, origin.y + 2.0f},
                                            ImGui::GetColorU32(ImGuiCol_Separator));
        report(name, TestWidgetType::Label, std::string{}, true);
    }

    bool Widgets::button(const std::string& name, const std::string& text, bool enabled)
    {
        WidgetScope scope(name, enabled);
        const bool clicked = ImGui::Button(text.c_str());
        return report(name, TestWidgetType::Button, {}, enabled).has_value() || clicked;
    }

    bool Widgets::button(const std::string& name, const Button& model, Size size, const Style& style,
                         std::uint64_t texture, bool enabled)
    {
        WidgetScope scope(name, enabled);
        const bool clicked = drawButton(model, {size.width, size.height}, style,
                                        (ImTextureID)(texture), enabled);
        return report(name, TestWidgetType::Button, {}, enabled).has_value() || clicked;
    }

    bool Widgets::menuItem(const std::string& name, const std::string& text, bool enabled)
    {
        const bool clicked = ImGui::MenuItem(text.c_str(), nullptr, false, enabled);
        return report(name, TestWidgetType::Button, {}, enabled).has_value() || clicked;
    }

    bool Widgets::hiddenAction(const std::string& name, bool enabled)
    {
        return harness_ && harness_->widget(name, TestWidgetType::Button, {}, enabled, {}).has_value();
    }

    bool Widgets::checkbox(const std::string& name, const std::string& text, bool& value, bool enabled)
    {
        WidgetScope scope(name, enabled);
        const bool previous = value;
        ImGui::Checkbox(text.empty() ? "##checkbox" : text.c_str(), &value);
        if (const auto scripted = report(name, TestWidgetType::Checkbox, previous, enabled))
            value = std::get<bool>(*scripted);
        return value != previous;
    }

    bool Widgets::textInput(const std::string& name, std::string& value, bool enabled, float width)
    {
        WidgetScope scope(name, enabled);
        const std::string previous = value;
        setWidth(width);
        const bool edited = ImGui::InputText("##input", &value);
        if (const auto scripted = report(name, TestWidgetType::Text, previous, enabled))
        {
            value = std::get<std::string>(*scripted);
            return value != previous;
        }
        return edited;
    }

    bool Widgets::combo(const std::string& name, const std::vector<std::string>& items, int& index,
                        bool enabled, float width)
    {
        WidgetScope scope(name, enabled);
        const int previous = index;
        const bool valid = index >= 0 && index < static_cast<int>(items.size());
        const std::string current = valid ? items[index] : std::string{};
        setWidth(width);
        // Measured before drawing: an open popup replaces the last item.
        const auto origin = ImGui::GetCursorScreenPos();
        const std::array<float, 4> rect{origin.x, origin.y, ImGui::CalcItemWidth(), ImGui::GetFrameHeight()};
        if (ImGui::BeginCombo("##combo", current.c_str()))
        {
            for (int item = 0; item < static_cast<int>(items.size()); ++item)
            {
                const bool isSelected = item == index;
                if (ImGui::Selectable(items[item].c_str(), isSelected)) index = item;
                if (isSelected) ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }
        if (harness_)
            if (const auto scripted = harness_->widget(name, TestWidgetType::Choice, current, enabled, rect))
            {
                const auto& choice = std::get<std::string>(*scripted);
                const auto found = std::find(items.begin(), items.end(), choice);
                if (found == items.end()) harness_->reject("unknown option " + choice + " for " + name);
                else index = static_cast<int>(found - items.begin());
            }
        return index != previous;
    }

    bool Widgets::spinBox(const std::string& name, const SpinBox& model, int& value, bool enabled, float width)
    {
        WidgetScope scope(name, enabled);
        const int previous = value;
        setWidth(width);
        const bool edited = ImGui::InputInt("##spin", &value, model.step, model.step);
        if (const auto scripted = report(name, TestWidgetType::U32, std::int64_t{previous}, enabled))
        {
            value = static_cast<int>(std::clamp<std::int64_t>(std::get<std::int64_t>(*scripted),
                                                              model.minimum, model.maximum));
            return value != previous;
        }
        return edited;
    }

    bool Widgets::doubleSpinBox(const std::string& name, const DoubleSpinBox& model, double& value,
                                bool enabled, float width)
    {
        WidgetScope scope(name, enabled);
        const double previous = value;
        const auto format = "%0." + std::to_string(model.decimals) + "f";
        setWidth(width);
        const bool edited = ImGui::InputDouble("##doubleSpin", &value, model.step, fastStep(model.step),
                                               format.c_str());
        if (const auto scripted = report(name, TestWidgetType::F32, previous, enabled))
        {
            value = std::clamp(std::get<double>(*scripted), model.minimum, model.maximum);
            return value != previous;
        }
        return edited;
    }

    bool Widgets::doubleSlider(const std::string& name, const DoubleSpinBox& model, double& value,
                               bool enabled, float width)
    {
        WidgetScope scope(name, enabled);
        const double previous = value;
        const auto format = "%0." + std::to_string(model.decimals) + "f";
        setWidth(width);
        const bool edited = ImGui::SliderScalar("##doubleSlider", ImGuiDataType_Double, &value, &model.minimum,
                                                &model.maximum, format.c_str());
        if (const auto scripted = report(name, TestWidgetType::F32, previous, enabled))
        {
            value = std::clamp(std::get<double>(*scripted), model.minimum, model.maximum);
            return value != previous;
        }
        return edited;
    }

    bool Widgets::slider(const std::string& name, const Slider& model, int& value, bool enabled, Size size)
    {
        WidgetScope scope(name, enabled);
        const int previous = value;
        setWidth(size.width);
        const bool edited = sliderWithKeys(model, value, enabled, {size.width, size.height});
        if (const auto scripted = report(name, TestWidgetType::U32, std::int64_t{previous}, enabled))
        {
            value = static_cast<int>(std::clamp<std::int64_t>(std::get<std::int64_t>(*scripted),
                                                              model.minimum, model.maximum));
            return value != previous;
        }
        return edited;
    }

    void Widgets::progressBar(const std::string& name, const ProgressBar& model, const Style& style,
                              bool enabled, Size size, bool showPercent)
    {
        // Not disabled through ImGui: the disabled colors are drawn explicitly.
        ImGui::PushID(name.c_str());
        drawProgressBar(model, style, enabled, {size.width, size.height});
        const double range = static_cast<double>(model.maximum) - model.minimum;
        const double fraction = range > 0 ? std::clamp((model.value - static_cast<double>(model.minimum)) / range, 0.0, 1.0) : 0.0;
        const auto percent = std::to_string(std::lround(fraction * 100)) + "%";
        report(name, TestWidgetType::Label, percent, enabled);
        if (showPercent)
        {
            const auto minimum = ImGui::GetItemRectMin();
            ImGui::GetWindowDrawList()->AddText({minimum.x + 6.0f, minimum.y + (size.height - ImGui::GetFontSize()) * 0.5f},
                                                ImGui::GetColorU32(ImGuiCol_Text), percent.c_str());
        }
        ImGui::PopID();
    }
}
