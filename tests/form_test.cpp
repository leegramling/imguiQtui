#include <ui/Form.hpp>

#include <iostream>
#include <limits>
#include <stdexcept>

int main()
{
    ui::Form form("root");
    const auto row = form.addContainer(form.root(), "row");
    const auto first = form.addLabel(row, "first", "First");
    const auto second = form.addLabel(row, "second", "Second");

    const auto& rootChildren = std::get<ui::Container>(form.widget(form.root()).value).children;
    const auto& rowChildren = std::get<ui::Container>(form.widget(row).value).children;
    if (rootChildren != std::vector<ui::WidgetId>{row} ||
        rowChildren != std::vector<ui::WidgetId>{first, second} ||
        form.find("root") != form.root() || form.find("second") != second ||
        form.find("missing") || std::get<ui::Label>(form.widget(first).value).text != "First")
    {
        std::cerr << "Form order, lookup, or label value is incorrect\n";
        return 1;
    }

    try { form.addLabel(row, "first", "duplicate"); return 2; }
    catch (const std::invalid_argument&) {}
    try { form.widget(999); return 3; }
    catch (const std::out_of_range&) {}
    try { form.addContainer(999, "invalid"); return 4; }
    catch (const std::out_of_range&) {}
    try { form.addLabel(first, "invalid", "child"); return 5; }
    catch (const std::invalid_argument&) {}
    if (std::get<ui::Container>(form.widget(row).value).children !=
        std::vector<ui::WidgetId>{first, second} || form.find("invalid")) return 6;
    for (int i = 0; i < 100; ++i)
        form.addLabel(row, "extra" + std::to_string(i), "extra");
    if (form.find("first") != first || form.find("second") != second ||
        std::get<ui::Label>(form.widget(first).value).text != "First") return 7;
    const auto layout = form.addVerticalLayout(form.root(), "layout", {1, 2, 3, 4}, 5);
    const auto top = form.addLabel(layout, "top", "Top");
    const auto bottom = form.addLabel(layout, "bottom", "Bottom");
    const auto defaults = form.addVerticalLayout(form.root(), "defaults");
    const auto& actual = std::get<ui::VerticalLayout>(form.widget(layout).value);
    const auto& fallback = std::get<ui::VerticalLayout>(form.widget(defaults).value);
    if (actual.children != std::vector<ui::WidgetId>{top, bottom} || actual.margins.left != 1 ||
        actual.margins.top != 2 || actual.margins.right != 3 || actual.margins.bottom != 4 ||
        actual.spacing != 5 || fallback.margins.left != 0 || fallback.margins.top != 0 ||
        fallback.margins.right != 0 || fallback.margins.bottom != 0 || fallback.spacing != 0 ||
        form.find("top") != top || form.find("bottom") != bottom) return 8;
    try { form.addVerticalLayout(form.root(), "negative", {}, -1); return 9; }
    catch (const std::invalid_argument&) {}
    try { form.addVerticalLayout(first, "bad-parent"); return 10; }
    catch (const std::invalid_argument&) {}
    const auto rowLayout = form.addHorizontalLayout(layout, "nested-row", {4, 3, 2, 1}, 7);
    const auto left = form.addLabel(rowLayout, "left", "Left");
    const auto right = form.addLabel(rowLayout, "right", "Right");
    const auto nestedColumn = form.addVerticalLayout(rowLayout, "nested-column");
    const auto& rowValue = std::get<ui::HorizontalLayout>(form.widget(rowLayout).value);
    if (std::get<ui::VerticalLayout>(form.widget(layout).value).children !=
            std::vector<ui::WidgetId>{top, bottom, rowLayout} ||
        rowValue.children != std::vector<ui::WidgetId>{left, right, nestedColumn} ||
        rowValue.margins.left != 4 || rowValue.margins.top != 3 || rowValue.margins.right != 2 ||
        rowValue.margins.bottom != 1 || rowValue.spacing != 7 || form.find("nested-row") != rowLayout) return 11;
    try { form.addHorizontalLayout(form.root(), "negative-row", {-1, 0, 0, 0}); return 12; }
    catch (const std::invalid_argument&) {}
    try { form.addHorizontalLayout(first, "bad-row-parent"); return 13; }
    catch (const std::invalid_argument&) {}
    const auto button1 = form.addButton(rowLayout, "apply", "Apply");
    const auto button2 = form.addButton(rowLayout, "applyAgain", "Apply");
    if (button1 == button2 || form.find("apply") != button1 || form.find("applyAgain") != button2 ||
        std::get<ui::Button>(form.widget(button1).value).text != "Apply" ||
        std::get<ui::Button>(form.widget(button2).value).text != "Apply") return 14;
    try { form.addButton(rowLayout, "apply", "Other"); return 15; }
    catch (const std::invalid_argument&) {}
    try { form.addButton(first, "invalid-button", "No"); return 16; }
    catch (const std::invalid_argument&) {}
    const auto input = form.addTextInput(rowLayout, "nameEdit", "Café");
    if (form.find("nameEdit") != input || form.getText("nameEdit") != "Café") return 17;
    const std::string longText(4096, 'x');
    form.setText("nameEdit", longText + " 世界");
    if (form.getText("nameEdit") != longText + " 世界") return 18;
    form.setText("nameEdit", "");
    if (!form.getText("nameEdit").empty()) return 19;
    try { form.getText("missing"); return 20; }
    catch (const std::invalid_argument&) {}
    try { form.setText("first", "bad"); return 21; }
    catch (const std::invalid_argument&) {}
    const auto combo = form.addComboBox(rowLayout, "mode", {"Automatic", "Manual", "Custom"});
    const auto emptyCombo = form.addComboBox(rowLayout, "emptyMode", {});
    const auto selectedCombo = form.addComboBox(rowLayout, "selectedMode", {"A", "B"}, 1);
    const auto& comboValue = std::get<ui::ComboBox>(form.widget(combo).value);
    if (comboValue.items != std::vector<std::string>{"Automatic", "Manual", "Custom"} ||
        form.getCurrentIndex("mode") != 0 || form.getCurrentIndex("emptyMode") != -1 ||
        form.getCurrentIndex("selectedMode") != 1 || form.find("mode") != combo) return 44;
    form.setCurrentIndex("mode", 2);
    form.setCurrentIndex("mode", 2);
    form.setCurrentIndex("emptyMode", -1);
    if (form.getCurrentIndex("mode") != 2 || form.getCurrentIndex("emptyMode") != -1) return 45;
    try { form.setCurrentIndex("mode", 3); return 46; }
    catch (const std::out_of_range&) {}
    try { form.setCurrentIndex("mode", -2); return 47; }
    catch (const std::out_of_range&) {}
    try { form.addComboBox(rowLayout, "badMode", {"A"}, 1); return 48; }
    catch (const std::out_of_range&) {}
    try { form.getCurrentIndex("first"); return 49; }
    catch (const std::invalid_argument&) {}
    try { form.getCurrentIndex("missing"); return 50; }
    catch (const std::invalid_argument&) {}
    const auto integerSpin = form.addSpinBox(rowLayout, "integerSpin", 12, -5, 10, 2);
    const auto doubleSpin = form.addDoubleSpinBox(rowLayout, "doubleSpin", 1.236, -2.0, 2.0, 0.25, 2);
    if (form.getIntValue("integerSpin") != 10 || form.getDoubleValue("doubleSpin") != 1.24 ||
        !std::holds_alternative<ui::SpinBox>(form.widget(integerSpin).value) ||
        !std::holds_alternative<ui::DoubleSpinBox>(form.widget(doubleSpin).value)) return 51;
    form.setIntValue("integerSpin", -8);
    form.setDoubleValue("doubleSpin", 1.236);
    if (form.getDoubleValue("doubleSpin") != 1.24) return 57;
    form.setDoubleValue("doubleSpin", 3.0);
    if (form.getIntValue("integerSpin") != -5 || form.getDoubleValue("doubleSpin") != 2.0) return 52;
    try { form.addSpinBox(rowLayout, "badSpin", 0, 10, -10); return 53; }
    catch (const std::invalid_argument&) {}
    try { form.addDoubleSpinBox(rowLayout, "badDoubleSpin", 0, 0, 1, 0, 2); return 54; }
    catch (const std::invalid_argument&) {}
    try { form.setDoubleValue("doubleSpin", std::numeric_limits<double>::infinity()); return 55; }
    catch (const std::invalid_argument&) {}
    try { form.getIntValue("first"); return 56; }
    catch (const std::invalid_argument&) {}
    const auto horizontalSlider = form.addSlider(rowLayout, "horizontalSlider", 5, -10, 20, 3);
    const auto verticalSlider = form.addSlider(rowLayout, "verticalSlider", 4, 0, 10, 2, ui::Orientation::Vertical);
    if (form.getSliderValue("horizontalSlider") != 5 ||
        std::get<ui::Slider>(form.widget(horizontalSlider).value).step != 3 ||
        std::get<ui::Slider>(form.widget(verticalSlider).value).orientation != ui::Orientation::Vertical) return 58;
    form.setSliderValue("horizontalSlider", 99);
    if (form.getSliderValue("horizontalSlider") != 20) return 59;
    try { form.addSlider(rowLayout, "badSlider", 0, 10, 0); return 60; }
    catch (const std::invalid_argument&) {}
    try { form.addSlider(rowLayout, "badOrientation", 0, 0, 10, 1, static_cast<ui::Orientation>(9)); return 61; }
    catch (const std::invalid_argument&) {}
    const auto defaultProgress = form.addProgressBar(rowLayout, "defaultProgress");
    const auto progress = form.addProgressBar(rowLayout, "progress", 45, 0, 80);
    const auto verticalProgress = form.addProgressBar(rowLayout, "verticalProgress", 15, -10, 20,
                                                       ui::Orientation::Vertical);
    const auto& defaultProgressModel = std::get<ui::ProgressBar>(form.widget(defaultProgress).value);
    if (form.getProgressValue("defaultProgress") != 0 || defaultProgressModel.minimum != 0 ||
        defaultProgressModel.maximum != 100 || defaultProgressModel.orientation != ui::Orientation::Horizontal ||
        form.getProgressValue("progress") != 45 || form.getProgressValue("verticalProgress") != 15 ||
        std::get<ui::ProgressBar>(form.widget(progress).value).orientation != ui::Orientation::Horizontal ||
        std::get<ui::ProgressBar>(form.widget(verticalProgress).value).orientation != ui::Orientation::Vertical ||
        !form.isEnabled(progress)) return 62;
    form.setProgressValue("progress", 100);
    if (form.getProgressValue("progress") != 80) return 63;
    form.setProgressValue("progress", -10);
    if (form.getProgressValue("progress") != 0) return 64;
    form.setEnabled(verticalProgress, false);
    if (form.isEnabled(verticalProgress)) return 65;
    try { form.addProgressBar(rowLayout, "badProgressRange", 0, 10, 0); return 66; }
    catch (const std::invalid_argument&) {}
    try { form.addProgressBar(rowLayout, "badProgressOrientation", 0, 0, 10,
                              static_cast<ui::Orientation>(9)); return 67; }
    catch (const std::invalid_argument&) {}
    try { form.getProgressValue("first"); return 68; }
    catch (const std::invalid_argument&) {}
    try { form.getProgressValue("missing"); return 69; }
    catch (const std::invalid_argument&) {}
    const auto checked = form.addCheckbox(rowLayout, "visible", "Visible", true);
    const auto unchecked = form.addCheckbox(rowLayout, "defaultCheck", "Default");
    if (!form.getChecked("visible") || form.getChecked("defaultCheck") ||
        std::get<ui::Checkbox>(form.widget(checked).value).text != "Visible" ||
        form.find("defaultCheck") != unchecked) return 22;
    form.setChecked("visible", false);
    form.setChecked("defaultCheck", true);
    if (form.getChecked("visible") || !form.getChecked("defaultCheck")) return 23;
    try { form.getChecked("missing"); return 24; }
    catch (const std::invalid_argument&) {}
    try { form.setChecked("first", true); return 25; }
    catch (const std::invalid_argument&) {}
    if (!form.isEnabled(left) || !form.isEnabled(first)) return 26;
    form.setEnabled(rowLayout, false);
    if (form.isEnabled(left) || form.isEnabled(right) || !form.isEnabled(first) ||
        form.widget(left).enabled != true) return 27;
    form.setEnabled(layout, false);
    form.setEnabled(rowLayout, true);
    if (form.isEnabled(left) || !form.isEnabled(first)) return 28;
    form.setEnabled(layout, true);
    if (!form.isEnabled(left) || !form.isEnabled(first)) return 29;
    form.setEnabled(form.root(), false);
    if (form.isEnabled(left) || form.isEnabled(first)) return 30;
    try { form.isEnabled(99999); return 31; }
    catch (const std::out_of_range&) {}
    try { form.setEnabled(99999, true); return 32; }
    catch (const std::out_of_range&) {}
    const auto& defaultSizing = form.widget(first).sizing;
    if (defaultSizing.horizontal.minimum || defaultSizing.horizontal.preferred || defaultSizing.horizontal.maximum ||
        defaultSizing.horizontal.policy != ui::SizePolicy::Preferred || defaultSizing.horizontal.stretch != 0) return 33;
    ui::WidgetSizing sizing;
    sizing.horizontal = {10, 20, 30, ui::SizePolicy::Expanding, 2};
    sizing.vertical = {5, 5, 5, ui::SizePolicy::Fixed, 0};
    form.setSizing(first, sizing);
    if (form.widget(first).sizing.horizontal.maximum != 30 ||
        form.widget(first).sizing.horizontal.stretch != 2 ||
        form.widget(first).sizing.vertical.policy != ui::SizePolicy::Fixed) return 34;
    sizing.horizontal.minimum = 40;
    try { form.setSizing(first, sizing); return 35; }
    catch (const std::invalid_argument&) {}
    if (form.widget(first).sizing.horizontal.minimum != 10) return 36;
    sizing.horizontal.minimum = 10;
    sizing.vertical.stretch = -1;
    try { form.setSizing(first, sizing); return 37; }
    catch (const std::invalid_argument&) {}
    sizing.vertical.stretch = 0;
    sizing.vertical.preferred = std::numeric_limits<float>::infinity();
    try { form.setSizing(first, sizing); return 38; }
    catch (const std::invalid_argument&) {}
    try { form.setSizing(99999, {}); return 39; }
    catch (const std::out_of_range&) {}
    const auto spacer = form.addSpacer(rowLayout, "gap", {ui::Orientation::Horizontal, 20, 4, ui::SizePolicy::Expanding});
    const auto defaultSpacer = form.addSpacer(rowLayout, "defaultGap");
    const auto& gap = std::get<ui::Spacer>(form.widget(spacer).value);
    const auto& defaultGap = std::get<ui::Spacer>(form.widget(defaultSpacer).value);
    if (gap.orientation != ui::Orientation::Horizontal || gap.width != 20 || gap.height != 4 ||
        gap.policy != ui::SizePolicy::Expanding || defaultGap.width != 0 || defaultGap.height != 0 ||
        defaultGap.policy != ui::SizePolicy::Expanding || form.find("gap") != spacer) return 40;
    try { form.addSpacer(rowLayout, "bad-gap", {ui::Orientation::Vertical, -1, 0, ui::SizePolicy::Fixed}); return 41; }
    catch (const std::invalid_argument&) {}
    try { form.addSpacer(rowLayout, "bad-policy", {ui::Orientation::Vertical, 0, 0, ui::SizePolicy::Preferred}); return 42; }
    catch (const std::invalid_argument&) {}
    try { form.addSpacer(first, "bad-parent-gap"); return 43; }
    catch (const std::invalid_argument&) {}
    return 0;
}
