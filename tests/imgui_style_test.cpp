#include <ui/ImGuiBackend.hpp>

#include <vsgImGui/imgui.h>
#include <vsg/utils/CoordinateSpace.h>

#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <tuple>

int main()
{
    ImGui::CreateContext();
    auto& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = {500, 500};
    io.DeltaTime = 1.0f / 60.0f;
    unsigned char* pixels = nullptr;
    int width = 0, height = 0;
    io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);

    ui::Form form("root");
    const auto first = form.addButton(form.root(), "first", "First");
    form.addButton(form.root(), "second", "Second");
    form.addStyleClass(first, "primary");
    ui::Theme theme;
    theme.defaults.background = {0.1f, 0.2f, 0.3f, 1};
    theme.classes["primary"].background = ui::Color{0.7f, 0.2f, 0.1f, 1};
    theme.types[ui::WidgetType::Button].borderWidth = 1;
    theme.types[ui::WidgetType::Button].borderColor = ui::Color{0.9f, 0.8f, 0.1f, 1};
    for (const auto type : {ui::WidgetType::TextInput, ui::WidgetType::ComboBox, ui::WidgetType::SpinBox,
                            ui::WidgetType::DoubleSpinBox, ui::WidgetType::Slider, ui::WidgetType::Checkbox})
    {
        theme.types[type].borderWidth = 1;
        theme.types[type].borderColor = ui::Color{0.9f, 0.8f, 0.1f, 1};
    }
    form.addTextInput(form.root(), "name", "Example");
    form.addCheckbox(form.root(), "visible", "Visible", true);
    form.addComboBox(form.root(), "mode", {"Automatic", "Manual"});
    form.addSpinBox(form.root(), "count", 3, -10, 10);
    form.addDoubleSpinBox(form.root(), "ratio", 1.25, -10.0, 10.0, 0.25, 2);
    form.addSlider(form.root(), "progress", 50, 0, 100);
    form.addSlider(form.root(), "verticalProgress", 25, 0, 100, 5, ui::Orientation::Vertical);
    const auto horizontalProgress = form.addProgressBar(form.root(), "horizontalProgress", 15, -10, 90);
    ui::StyleOverride horizontalProgressStyle;
    horizontalProgressStyle.background = ui::Color{0.25f, 0.30f, 0.35f, 1};
    horizontalProgressStyle.selected = ui::Color{0.95f, 0.05f, 0.05f, 1};
    horizontalProgressStyle.borderColor = ui::Color{0.9f, 0.9f, 0.9f, 1};
    horizontalProgressStyle.borderWidth = 1.0f;
    horizontalProgressStyle.rounding = 0.0f;
    form.setStyleOverride(horizontalProgress, horizontalProgressStyle);
    ui::ClickEvents clicks(form);
    ui::TextEvents edits(form);
    ui::CheckboxEvents toggles(form);
    ui::ComboBoxEvents combos(form);
    ui::SpinBoxEvents spins(form);
    ui::SliderEvents sliders(form);
    ui::Form nested("nested-root");
    const auto panel = nested.addContainer(nested.root(), "panel");
    ui::StyleOverride panelStyle;
    panelStyle.containerBackground = ui::Color{0.12f, 0.34f, 0.56f, 1};
    nested.setStyleOverride(panel, panelStyle);
    const auto row = nested.addHorizontalLayout(panel, "row");
    nested.addLabel(row, "label", "Nested label");
    const auto progressColumn = nested.addVerticalLayout(nested.root(), "progressColumn");
    const auto nestedProgress = nested.addProgressBar(progressColumn, "nestedProgress", 30, 0, 100);
    const auto verticalProgress = nested.addProgressBar(progressColumn, "verticalProgressBar", 75, 0, 100,
                                                         ui::Orientation::Vertical);
    nested.setEnabled(verticalProgress, false);
    const auto groupBox = nested.addGroupBox(nested.root(), "settingsGroup", "Settings");
    const auto groupLayout = nested.addVerticalLayout(groupBox, "settingsLayout");
    nested.addLabel(groupLayout, "groupLabel", "Inside group");
    ui::StyleOverride nestedProgressStyle;
    nestedProgressStyle.background = ui::Color{0.12f, 0.25f, 0.80f, 1};
    nestedProgressStyle.selected = ui::Color{0.95f, 0.65f, 0.05f, 1};
    nestedProgressStyle.rounding = 0.0f;
    nested.setStyleOverride(nestedProgress, nestedProgressStyle);
    ui::StyleOverride verticalProgressStyle;
    verticalProgressStyle.background = ui::Color{0.25f, 0.30f, 0.35f, 1};
    verticalProgressStyle.selected = ui::Color{0.05f, 0.95f, 0.05f, 1};
    verticalProgressStyle.disabledBackground = ui::Color{0.2f, 0.2f, 0.2f, 1};
    verticalProgressStyle.disabledForeground = ui::Color{0.05f, 0.05f, 0.95f, 1};
    verticalProgressStyle.borderColor = ui::Color{0.9f, 0.9f, 0.9f, 1};
    verticalProgressStyle.borderWidth = 1.0f;
    verticalProgressStyle.rounding = 0.0f;
    nested.setStyleOverride(verticalProgress, verticalProgressStyle);
    theme.types[ui::WidgetType::GroupBox].borderColor = ui::Color{0.95f, 0.05f, 0.85f, 1};
    theme.types[ui::WidgetType::GroupBox].borderWidth = 2.0f;
    theme.types[ui::WidgetType::GroupBox].foreground = ui::Color{0.05f, 0.85f, 0.95f, 1};
    ui::ClickEvents nestedClicks(nested);
    ui::TextEvents nestedEdits(nested);
    ui::CheckboxEvents nestedToggles(nested);

    const auto oldColor = ImGui::GetStyle().Colors[ImGuiCol_Button];
    const auto oldPadding = ImGui::GetStyle().FramePadding;
    const auto oldBorder = ImGui::GetStyle().FrameBorderSize;
    ImGui::NewFrame();
    ImGui::SetNextWindowPos({0, 0});
    ImGui::SetNextWindowSize({500, 500});
    ImGui::Begin("test");
    ui::drawForm(form, theme, clicks, edits, toggles, combos, spins, sliders);
    ui::ComboBoxEvents nestedCombos(nested);
    ui::SpinBoxEvents nestedSpins(nested);
    ui::SliderEvents nestedSliders(nested);
    const auto restored = ImGui::GetStyle().Colors[ImGuiCol_Button];
    const auto padding = ImGui::GetStyle().FramePadding;
    const auto border = ImGui::GetStyle().FrameBorderSize;
    ImGui::End();
    ImGui::SetNextWindowPos({0, 0});
    ImGui::SetNextWindowSize({300, 300});
    ImGui::Begin("nested-test");
    ui::drawForm(nested, theme, nestedClicks, nestedEdits, nestedToggles, nestedCombos, nestedSpins, nestedSliders);
    ImGui::End();
    ImGui::Render();

    const auto packedSrgb = [](ui::Color value) {
        return ImGui::ColorConvertFloat4ToU32({vsg::sRGB_to_linear(value.r), vsg::sRGB_to_linear(value.g),
                                                vsg::sRGB_to_linear(value.b), value.a});
    };
    const ImU32 primary = packedSrgb({0.7f, 0.2f, 0.1f, 1});
    const ImU32 normal = packedSrgb({0.1f, 0.2f, 0.3f, 1});
    const ImU32 buttonBorder = packedSrgb({0.9f, 0.8f, 0.1f, 1});
    const ImU32 containerFill = packedSrgb({0.12f, 0.34f, 0.56f, 1});
    const ImU32 horizontalFill = packedSrgb({0.95f, 0.05f, 0.05f, 1});
    const ImU32 verticalDisabledFill = packedSrgb({0.05f, 0.05f, 0.95f, 1});
    const ImU32 nestedTrack = packedSrgb({0.12f, 0.25f, 0.80f, 1});
    const ImU32 nestedFill = packedSrgb({0.95f, 0.65f, 0.05f, 1});
    const ImU32 groupBorder = packedSrgb({0.95f, 0.05f, 0.85f, 1});
    const ImU32 groupTitle = packedSrgb({0.05f, 0.85f, 0.95f, 1});
    bool foundPrimary = false, foundNormal = false;
    bool foundButtonBorder = false, foundContainerFill = false;
    bool foundGroupBorder = false, foundGroupTitle = false;
    const auto* data = ImGui::GetDrawData();
    struct Bounds { bool found = false; float minX = std::numeric_limits<float>::max();
                    float minY = std::numeric_limits<float>::max(); float maxX = std::numeric_limits<float>::lowest();
                    float maxY = std::numeric_limits<float>::lowest(); };
    const auto findBounds = [data](ImU32 target) {
        Bounds bounds;
        for (int list = 0; list < data->CmdListsCount; ++list)
            for (const auto& vertex : data->CmdLists[list]->VtxBuffer)
                if (vertex.col == target)
                {
                    bounds.found = true;
                    bounds.minX = std::min(bounds.minX, vertex.pos.x);
                    bounds.minY = std::min(bounds.minY, vertex.pos.y);
                    bounds.maxX = std::max(bounds.maxX, vertex.pos.x);
                    bounds.maxY = std::max(bounds.maxY, vertex.pos.y);
                }
        return bounds;
    };
    for (int i = 0; i < data->CmdListsCount; ++i)
        for (const auto& vertex : data->CmdLists[i]->VtxBuffer)
        {
            foundPrimary |= vertex.col == primary;
            foundNormal |= vertex.col == normal;
            foundButtonBorder |= vertex.col == buttonBorder;
            foundContainerFill |= vertex.col == containerFill;
            foundGroupBorder |= vertex.col == groupBorder;
            foundGroupTitle |= vertex.col == groupTitle;
        }
    const bool restoredStyle = restored.x == oldColor.x && restored.y == oldColor.y && restored.z == oldColor.z &&
                               restored.w == oldColor.w && padding.x == oldPadding.x && padding.y == oldPadding.y && border == oldBorder;
    const auto horizontalFillBounds = findBounds(horizontalFill);
    const auto verticalFillBounds = findBounds(verticalDisabledFill);
    const auto nestedTrackBounds = findBounds(nestedTrack);
    const auto nestedFillBounds = findBounds(nestedFill);
    const bool horizontalFraction = horizontalFillBounds.found &&
        std::abs((horizontalFillBounds.maxX - horizontalFillBounds.minX) - 50.0f) < 1.5f &&
        std::abs((horizontalFillBounds.maxY - horizontalFillBounds.minY) - ImGui::GetFrameHeight()) < 1.5f;
    const bool verticalFraction = verticalFillBounds.found &&
        std::abs((verticalFillBounds.maxX - verticalFillBounds.minX) - ImGui::GetFrameHeight()) < 1.5f &&
        std::abs((verticalFillBounds.maxY - verticalFillBounds.minY) - 90.0f) < 1.5f;
    const float nestedTrackWidth = nestedTrackBounds.maxX - nestedTrackBounds.minX;
    const float nestedFillWidth = nestedFillBounds.maxX - nestedFillBounds.minX;
    const bool nestedFraction = nestedTrackBounds.found && nestedFillBounds.found && nestedTrackWidth > 0.0f &&
        std::abs(nestedFillWidth / nestedTrackWidth - 0.3f) < 0.01f;

    ui::Form keyboardForm("keyboard-root");
    const auto otherSlider = keyboardForm.addSlider(keyboardForm.root(), "otherSlider", 10, 0, 100, 10);
    const auto keyboardSlider = keyboardForm.addSlider(keyboardForm.root(), "keyboardSlider", 40, 0, 100, 5);
    ui::ClickEvents keyboardClicks(keyboardForm);
    ui::TextEvents keyboardEdits(keyboardForm);
    ui::CheckboxEvents keyboardToggles(keyboardForm);
    ui::ComboBoxEvents keyboardCombos(keyboardForm);
    ui::SpinBoxEvents keyboardSpins(keyboardForm);
    ui::SliderEvents keyboardSliders(keyboardForm);
    const auto drawKeyboardFrame = [&]() {
        ImGui::NewFrame();
        ImGui::SetNextWindowPos({0, 0});
        ImGui::SetNextWindowSize({300, 100});
        ImGui::Begin("keyboard-test");
        ui::drawForm(keyboardForm, theme, keyboardClicks, keyboardEdits, keyboardToggles,
                     keyboardCombos, keyboardSpins, keyboardSliders);
        const auto minimum = ImGui::GetItemRectMin();
        const auto maximum = ImGui::GetItemRectMax();
        ImGui::End();
        ImGui::Render();
        return std::pair{minimum, maximum};
    };
    auto [sliderMin, sliderMax] = drawKeyboardFrame();
    io.AddMousePosEvent((sliderMin.x + sliderMax.x) * 0.5f, (sliderMin.y + sliderMax.y) * 0.5f);
    io.AddMouseButtonEvent(0, true);
    drawKeyboardFrame();
    io.AddMouseButtonEvent(0, false);
    drawKeyboardFrame();
    const int valueAfterClick = keyboardForm.getSliderValue("keyboardSlider");
    io.AddKeyEvent(ImGuiKey_RightArrow, true);
    drawKeyboardFrame();
    const bool steppedBySingleStep = keyboardForm.getSliderValue("keyboardSlider") == valueAfterClick + 5 &&
                                     keyboardForm.getSliderValue("otherSlider") == 10;
    io.AddKeyEvent(ImGuiKey_RightArrow, false);
    drawKeyboardFrame();
    ImGui::DestroyContext();
    if (!foundPrimary) return 1;
    if (!foundNormal) return 2;
    if (!foundButtonBorder) return 3;
    if (!foundContainerFill) return 4;
    if (!foundGroupBorder || !foundGroupTitle)
    {
        std::cerr << "group colors: border=" << foundGroupBorder << " title=" << foundGroupTitle << '\n';
        return 10;
    }
    if (!restoredStyle) return 5;
    if (!steppedBySingleStep) return 6;
    if (!horizontalFraction) return 7;
    if (!verticalFraction)
    {
        std::cerr << "vertical progress fill bounds: found=" << verticalFillBounds.found
                  << " size=" << (verticalFillBounds.maxX - verticalFillBounds.minX) << 'x'
                  << (verticalFillBounds.maxY - verticalFillBounds.minY) << '\n';
        return 8;
    }
    if (!nestedFraction)
    {
        std::cerr << "nested progress fill bounds: track=" << nestedTrackBounds.found
                  << " fill=" << nestedFillBounds.found << " ratio="
                  << (nestedTrackWidth > 0.0f ? nestedFillWidth / nestedTrackWidth : 0.0f) << '\n';
        return 9;
    }
    return 0;
}
