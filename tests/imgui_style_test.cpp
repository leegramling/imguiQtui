#include <ui/ImGuiBackend.hpp>

#include <vsgImGui/imgui.h>

int main()
{
    ImGui::CreateContext();
    auto& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = {500, 300};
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
                            ui::WidgetType::DoubleSpinBox, ui::WidgetType::Checkbox})
    {
        theme.types[type].borderWidth = 1;
        theme.types[type].borderColor = ui::Color{0.9f, 0.8f, 0.1f, 1};
    }
    form.addTextInput(form.root(), "name", "Example");
    form.addCheckbox(form.root(), "visible", "Visible", true);
    form.addComboBox(form.root(), "mode", {"Automatic", "Manual"});
    form.addSpinBox(form.root(), "count", 3, -10, 10);
    form.addDoubleSpinBox(form.root(), "ratio", 1.25, -10.0, 10.0, 0.25, 2);
    ui::ClickEvents clicks(form);
    ui::TextEvents edits(form);
    ui::CheckboxEvents toggles(form);
    ui::ComboBoxEvents combos(form);
    ui::SpinBoxEvents spins(form);
    ui::Form nested("nested-root");
    const auto panel = nested.addContainer(nested.root(), "panel");
    ui::StyleOverride panelStyle;
    panelStyle.containerBackground = ui::Color{0.12f, 0.34f, 0.56f, 1};
    nested.setStyleOverride(panel, panelStyle);
    const auto row = nested.addHorizontalLayout(panel, "row");
    nested.addLabel(row, "label", "Nested label");
    ui::ClickEvents nestedClicks(nested);
    ui::TextEvents nestedEdits(nested);
    ui::CheckboxEvents nestedToggles(nested);

    const auto oldColor = ImGui::GetStyle().Colors[ImGuiCol_Button];
    const auto oldPadding = ImGui::GetStyle().FramePadding;
    const auto oldBorder = ImGui::GetStyle().FrameBorderSize;
    ImGui::NewFrame();
    ImGui::SetNextWindowPos({0, 0});
    ImGui::SetNextWindowSize({500, 300});
    ImGui::Begin("test");
    ui::drawForm(form, theme, clicks, edits, toggles, combos, spins);
    ui::ComboBoxEvents nestedCombos(nested);
    ui::SpinBoxEvents nestedSpins(nested);
    ui::drawForm(nested, theme, nestedClicks, nestedEdits, nestedToggles, nestedCombos, nestedSpins);
    const auto restored = ImGui::GetStyle().Colors[ImGuiCol_Button];
    const auto padding = ImGui::GetStyle().FramePadding;
    const auto border = ImGui::GetStyle().FrameBorderSize;
    ImGui::End();
    ImGui::Render();

    const ImU32 primary = ImGui::ColorConvertFloat4ToU32({0.7f, 0.2f, 0.1f, 1});
    const ImU32 normal = ImGui::ColorConvertFloat4ToU32({0.1f, 0.2f, 0.3f, 1});
    const ImU32 buttonBorder = ImGui::ColorConvertFloat4ToU32({0.9f, 0.8f, 0.1f, 1});
    const ImU32 containerFill = ImGui::ColorConvertFloat4ToU32({0.12f, 0.34f, 0.56f, 1});
    bool foundPrimary = false, foundNormal = false;
    bool foundButtonBorder = false, foundContainerFill = false;
    const auto* data = ImGui::GetDrawData();
    for (int i = 0; i < data->CmdListsCount; ++i)
        for (const auto& vertex : data->CmdLists[i]->VtxBuffer)
        {
            foundPrimary |= vertex.col == primary;
            foundNormal |= vertex.col == normal;
            foundButtonBorder |= vertex.col == buttonBorder;
            foundContainerFill |= vertex.col == containerFill;
        }
    const bool restoredStyle = restored.x == oldColor.x && restored.y == oldColor.y && restored.z == oldColor.z &&
                               restored.w == oldColor.w && padding.x == oldPadding.x && padding.y == oldPadding.y && border == oldBorder;
    ImGui::DestroyContext();
    return foundPrimary && foundNormal && foundButtonBorder && foundContainerFill && restoredStyle ? 0 : 1;
}
