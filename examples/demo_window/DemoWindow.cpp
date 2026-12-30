#include "DemoWindow.hpp"

#include <ui/FormBuilder.hpp>
#include <ui/ImGuiBackend.hpp>
#include <ui/Widgets.hpp>

#include <vsgImGui/imgui.h>

#include <string>

namespace
{
    constexpr float WindowWidth = 460.0f;
    constexpr float WindowHeight = 560.0f;

    ui::WidgetSizing width(float value)
    {
        ui::WidgetSizing sizing;
        sizing.horizontal = {value, value, value, ui::SizePolicy::Fixed, 0};
        return sizing;
    }

    // One control across the window.
    void line(ui::LayoutBuilder& column, const std::string& name, const std::string& text,
              const std::string& styleClass = {})
    {
        const auto id = column.label(name, text);
        if (!styleClass.empty()) column.addStyleClass(id, styleClass);
    }

    // A label of a fixed width and an editor in the rest of the row.
    template<class Add>
    void field(ui::LayoutBuilder& column, const std::string& name, const std::string& text, Add add)
    {
        column.horizontal(name + "_row", [&](ui::LayoutBuilder& row) {
            row.setSizing(row.label(name + "_label", text), width(88));
            row.stretch(add(row), 1);
        }, {}, 6);
    }

    ui::Form buildDemoForm()
    {
        ui::FormBuilder builder("demoForm");
        builder.root().vertical("demo", [](ui::LayoutBuilder& column) {
            line(column, "demo.widgets.title", "Widgets", "heading");
            line(column, "demo.widgets.description", "Label, button, checkbox, slider, input, and progress", "muted");
            column.button("demo.widgets.button", "Button");
            field(column, "demo.widgets.checkbox", "Checkbox",
                  [](ui::LayoutBuilder& row) { return row.checkbox("demo.widgets.checkbox", "", true); });
            field(column, "demo.widgets.slider", "Slider", [](ui::LayoutBuilder& row) {
                const auto id = row.doubleSpinBox("demo.widgets.slider", 0.5, 0, 1, 0.05, 3);
                row.addStyleClass(id, "slider");
                return id;
            });
            field(column, "demo.widgets.text", "Input",
                  [](ui::LayoutBuilder& row) { return row.textInput("demo.widgets.text", "Editable text"); });
            field(column, "demo.widgets.progress", "Progress", [](ui::LayoutBuilder& row) {
                const auto id = row.progressBar("demo.widgets.progress", 50, 0, 100);
                row.addStyleClass(id, "percent");
                return id;
            });
            line(column, "demo.divider_1", "", "divider");

            line(column, "demo.horizontal.title", "HLayout", "heading");
            column.horizontal("demo.horizontal", [](ui::LayoutBuilder& row) {
                for (const auto& [name, text] : {std::pair{"left", "Left"}, {"center", "Center"}, {"right", "Right"}})
                    row.setSizing(row.label(std::string("demo.horizontal.") + name, text), width(144));
            }, {}, 6);
            line(column, "demo.divider_2", "", "divider");

            line(column, "demo.vertical.title", "VLayout", "heading");
            line(column, "demo.vertical.top", "Top");
            line(column, "demo.vertical.middle", "Middle");
            line(column, "demo.vertical.bottom", "Bottom");
            line(column, "demo.divider_3", "", "divider");

            line(column, "demo.flex.title", "FlexLayout", "heading");
            line(column, "demo.flex.description", "Each column gets a share of the width:", "muted");
            const char* texts[] = {"First row", "Second row", "Third row", "Fourth row"};
            for (int index = 0; index < 4; ++index)
            {
                const auto name = "demo.flex.row." + std::to_string(index);
                column.horizontal(name, [&](ui::LayoutBuilder& row) {
                    row.setSizing(row.label(name + ".label", "Row " + std::to_string(index + 1)), width(70));
                    row.setSizing(row.textInput(name + ".input", texts[index]), width(175));
                    row.setSizing(row.checkbox(name + ".enabled", "", index != 1), width(44));
                    const auto value = row.doubleSpinBox(name + ".value", 0.25 * (index + 1), 0, 1, 0.05, 2);
                    row.addStyleClass(value, "slider");
                    row.stretch(value, 1);
                }, {}, 6);
            }
            line(column, "demo.divider_4", "", "divider");

            line(column, "demo.table.title", "Table", "heading");
            const char* table[][3] = {{"Name", "Type", "Value"}, {"Samples", "u32", "24"},
                                      {"Exposure", "f32", "0.0"}, {"Max bounces", "u32", "3"},
                                      {"Environment", "f32", "1.0"}};
            const char* columns[] = {"name", "type", "value"};
            for (int index = 0; index < 5; ++index)
            {
                const auto name = "demo.table." + std::to_string(index);
                column.horizontal(name, [&](ui::LayoutBuilder& row) {
                    for (int cell = 0; cell < 3; ++cell)
                    {
                        const auto id = row.label(name + "." + columns[cell], table[index][cell]);
                        row.setSizing(id, width(144));
                        if (index == 0) row.addStyleClass(id, "muted");
                    }
                }, {}, 6);
            }
        }, {4, 0, 4, 0}, 2);
        return builder.build();
    }

    ui::Theme demoTheme()
    {
        auto theme = ui::Theme::dark();
        theme.classes["muted"].foreground = theme.palette.mutedText;
        theme.classes["heading"].foreground = theme.palette.accent;
        return theme;
    }
}

DemoWindow::DemoWindow() : form_(buildDemoForm()), theme_(demoTheme()), controller_(form_)
{
    controller_.clicks().onClick("demo.widgets.button",
                                 [this] { form_.setText("demo.widgets.text", "Button clicked"); });
    controller_.spinBoxes().onDoubleChanged("demo.widgets.slider", [this](double value) {
        form_.setProgressValue("demo.widgets.progress", static_cast<int>(value * 100.0 + 0.5));
    });
}

void DemoWindow::draw(ui::TestHarness* harness)
{
    ui::Widgets widgets(harness);
    constexpr auto fixed = ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoCollapse |
                           ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize;

    ImGui::SetNextWindowPos({0, 0});
    ImGui::Begin("##launcher", nullptr, fixed | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_AlwaysAutoResize);
    if (widgets.button("window.demo.open", "Demo window"))
    {
        open_ = true;
        collapsed_ = false;
    }
    ImGui::End();
    if (!open_) return;

    ImGui::SetNextWindowPos({40, 48}, ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize({WindowWidth, collapsed_ ? 0.0f : WindowHeight});
    ImGui::Begin("##demo", nullptr, fixed);
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Demo");
    ImGui::SameLine(ImGui::GetWindowWidth() - 56.0f);
    if (widgets.button("window.demo.minimize", collapsed_ ? "+" : "-")) collapsed_ = !collapsed_;
    ImGui::SameLine();
    if (widgets.button("window.demo.close", "x")) open_ = false;
    ImGui::Separator();
    if (!collapsed_ && open_)
        ui::drawForm(form_, theme_, controller_.clicks(), controller_.textEdits(), controller_.checkboxes(),
                     controller_.comboBoxes(), controller_.spinBoxes(), controller_.sliders(), nullptr, harness);
    ImGui::End();
}

void DemoWindow::dispatch() { controller_.dispatchEvents(); }
