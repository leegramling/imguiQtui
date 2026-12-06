#include <ui/Event.hpp>

#include <stdexcept>

int main()
{
    ui::Form form("root");
    const auto button = form.addButton(form.root(), "apply", "Apply");
    const auto label = form.addLabel(form.root(), "label", "Label");
    ui::ClickEvents events(form);
    int calls = 0;
    events.onClick("apply", [&] {
        ++calls;
        if (calls == 1) { events.queueClick(button); events.dispatch(); }
    });
    events.queueClick(button);
    if (calls != 0) return 1;
    events.dispatch();
    if (calls != 1) return 2;
    events.dispatch();
    if (calls != 2) return 3;
    events.queueClick(button);
    events.removeClick("apply");
    events.dispatch();
    if (calls != 2) return 4;
    try { events.onClick("missing", [] {}); return 5; }
    catch (const std::invalid_argument&) {}
    try { events.onClick("label", [] {}); return 6; }
    catch (const std::invalid_argument&) {}
    try { events.queueClick(label); return 7; }
    catch (const std::invalid_argument&) {}
    try { events.queueClick(999); return 8; }
    catch (const std::out_of_range&) {}
    events.onClick("apply", [&] { events.removeClick("apply"); ++calls; });
    events.queueClick(button);
    events.queueClick(button);
    events.dispatch();
    if (calls != 3) return 9;
    const auto input = form.addTextInput(form.root(), "name", "initial");
    ui::TextEvents textEvents(form);
    std::vector<std::string> changes;
    textEvents.onChanged("name", [&](const std::string& value) {
        changes.push_back(value);
        if (value == "first") { textEvents.userEdit(input, "second"); textEvents.dispatch(); }
    });
    form.setText("name", "programmatic");
    textEvents.dispatch();
    if (!changes.empty()) return 10;
    textEvents.userEdit(input, "programmatic");
    textEvents.userEdit(input, "first");
    if (!changes.empty() || form.getText("name") != "first") return 11;
    textEvents.dispatch();
    if (changes != std::vector<std::string>{"first"} || form.getText("name") != "second") return 12;
    textEvents.dispatch();
    if (changes != std::vector<std::string>{"first", "second"}) return 13;
    textEvents.userEdit(input, "third");
    textEvents.removeChanged("name");
    textEvents.dispatch();
    if (changes.size() != 2) return 14;
    try { textEvents.onChanged("missing", [](const std::string&) {}); return 15; }
    catch (const std::invalid_argument&) {}
    try { textEvents.onChanged("apply", [](const std::string&) {}); return 16; }
    catch (const std::invalid_argument&) {}
    try { textEvents.userEdit(button, "bad"); return 17; }
    catch (const std::invalid_argument&) {}
    const auto checkbox = form.addCheckbox(form.root(), "visible", "Visible");
    ui::CheckboxEvents checkEvents(form);
    std::vector<bool> toggles;
    checkEvents.onChanged("visible", [&](bool value) {
        toggles.push_back(value);
        if (value) { checkEvents.userToggle(checkbox, false); checkEvents.dispatch(); }
    });
    form.setChecked("visible", true);
    checkEvents.dispatch();
    if (!toggles.empty()) return 18;
    checkEvents.userToggle(checkbox, true);
    form.setChecked("visible", false);
    checkEvents.userToggle(checkbox, true);
    if (!toggles.empty() || !form.getChecked("visible")) return 19;
    checkEvents.dispatch();
    if (toggles != std::vector<bool>{true} || form.getChecked("visible")) return 20;
    checkEvents.dispatch();
    if (toggles != std::vector<bool>{true, false}) return 21;
    checkEvents.userToggle(checkbox, true);
    checkEvents.removeChanged("visible");
    checkEvents.dispatch();
    if (toggles.size() != 2) return 22;
    try { checkEvents.onChanged("missing", [](bool) {}); return 23; }
    catch (const std::invalid_argument&) {}
    try { checkEvents.onChanged("apply", [](bool) {}); return 24; }
    catch (const std::invalid_argument&) {}
    try { checkEvents.userToggle(button, true); return 25; }
    catch (const std::invalid_argument&) {}
    const auto combo = form.addComboBox(form.root(), "mode", {"Automatic", "Manual", "Custom"});
    ui::ComboBoxEvents comboEvents(form);
    std::vector<int> selections;
    comboEvents.onChanged("mode", [&](int index) {
        selections.push_back(index);
        if (index == 1) { comboEvents.userSelect(combo, 2); comboEvents.dispatch(); }
    });
    form.setCurrentIndex("mode", 2);
    comboEvents.dispatch();
    if (!selections.empty()) return 29;
    comboEvents.userSelect(combo, 1);
    comboEvents.userSelect(combo, 1);
    if (!selections.empty() || form.getCurrentIndex("mode") != 1) return 30;
    comboEvents.dispatch();
    if (selections != std::vector<int>{1} || form.getCurrentIndex("mode") != 2) return 31;
    comboEvents.dispatch();
    if (selections != std::vector<int>{1, 2}) return 32;
    comboEvents.userSelect(combo, 1);
    comboEvents.removeChanged("mode");
    comboEvents.dispatch();
    if (selections.size() != 2) return 33;
    try { comboEvents.onChanged("missing", [](int) {}); return 34; }
    catch (const std::invalid_argument&) {}
    try { comboEvents.onChanged("apply", [](int) {}); return 35; }
    catch (const std::invalid_argument&) {}
    try { comboEvents.userSelect(button, 1); return 36; }
    catch (const std::invalid_argument&) {}
    const auto disabledComboParent = form.addContainer(form.root(), "disabledComboParent");
    const auto disabledCombo = form.addComboBox(disabledComboParent, "disabledMode", {"A", "B"});
    int disabledSelections = 0;
    comboEvents.onChanged("disabledMode", [&](int) { ++disabledSelections; });
    form.setEnabled(disabledComboParent, false);
    comboEvents.userSelect(disabledCombo, 1);
    comboEvents.dispatch();
    if (disabledSelections != 0 || form.getCurrentIndex("disabledMode") != 0) return 37;
    const auto disabledParent = form.addContainer(form.root(), "disabledParent");
    const auto disabledButton = form.addButton(disabledParent, "disabledButton", "Button");
    const auto disabledInput = form.addTextInput(disabledParent, "disabledInput", "original");
    const auto disabledCheck = form.addCheckbox(disabledParent, "disabledCheck", "Check", false);
    int disabledCalls = 0;
    events.onClick("disabledButton", [&] { ++disabledCalls; });
    textEvents.onChanged("disabledInput", [&](const std::string&) { ++disabledCalls; });
    checkEvents.onChanged("disabledCheck", [&](bool) { ++disabledCalls; });
    form.setEnabled(disabledParent, false);
    events.queueClick(disabledButton);
    textEvents.userEdit(disabledInput, "changed");
    checkEvents.userToggle(disabledCheck, true);
    events.dispatch(); textEvents.dispatch(); checkEvents.dispatch();
    if (disabledCalls != 0 || form.getText("disabledInput") != "original" || form.getChecked("disabledCheck")) return 26;
    form.setText("disabledInput", "programmatic");
    form.setChecked("disabledCheck", true);
    if (form.getText("disabledInput") != "programmatic" || !form.getChecked("disabledCheck")) return 27;
    form.setEnabled(disabledParent, true);
    events.queueClick(disabledButton);
    textEvents.userEdit(disabledInput, "changed");
    checkEvents.userToggle(disabledCheck, false);
    events.dispatch(); textEvents.dispatch(); checkEvents.dispatch();
    if (disabledCalls != 3) return 28;
    const auto integerSpin = form.addSpinBox(form.root(), "integerSpin", 2, -5, 5, 1);
    const auto doubleSpin = form.addDoubleSpinBox(form.root(), "doubleSpin", 0.5, -1.0, 1.0, 0.25, 2);
    const auto disabledSpinParent = form.addContainer(form.root(), "disabledSpinParent");
    const auto disabledSpin = form.addSpinBox(disabledSpinParent, "disabledSpin", 1, 0, 5);
    ui::SpinBoxEvents spinEvents(form);
    std::vector<int> integerChanges;
    std::vector<double> doubleChanges;
    spinEvents.onIntChanged("integerSpin", [&](int value) {
        integerChanges.push_back(value);
        if (value == 4) { spinEvents.userEditDouble(doubleSpin, 0.75); spinEvents.dispatch(); }
    });
    spinEvents.onDoubleChanged("doubleSpin", [&](double value) { doubleChanges.push_back(value); });
    form.setIntValue("integerSpin", 3);
    spinEvents.dispatch();
    if (!integerChanges.empty()) return 38;
    spinEvents.userEditInt(integerSpin, 8);
    if (form.getIntValue("integerSpin") != 5) return 39;
    spinEvents.userEditInt(integerSpin, 4);
    if (!integerChanges.empty() || form.getIntValue("integerSpin") != 4) return 40;
    spinEvents.dispatch();
    if (integerChanges != std::vector<int>{5, 4} || doubleChanges.size() != 0 || form.getDoubleValue("doubleSpin") != 0.75) return 41;
    spinEvents.dispatch();
    if (doubleChanges != std::vector<double>{0.75}) return 42;
    form.setEnabled(disabledSpinParent, false);
    spinEvents.onIntChanged("disabledSpin", [&](int) { ++disabledCalls; });
    spinEvents.userEditInt(disabledSpin, 3);
    spinEvents.dispatch();
    if (form.getIntValue("disabledSpin") != 1 || disabledCalls != 3) return 43;
    spinEvents.removeChanged("integerSpin");
    spinEvents.userEditInt(integerSpin, 3);
    spinEvents.dispatch();
    if (integerChanges.size() != 2) return 44;
    try { spinEvents.onIntChanged("missing", [](int) {}); return 45; }
    catch (const std::invalid_argument&) {}
    try { spinEvents.onDoubleChanged("integerSpin", [](double) {}); return 46; }
    catch (const std::invalid_argument&) {}
    try { spinEvents.userEditInt(button, 0); return 47; }
    catch (const std::invalid_argument&) {}
    const auto horizontalSlider = form.addSlider(form.root(), "horizontalSlider", 3, 0, 10, 2);
    const auto verticalSlider = form.addSlider(form.root(), "verticalSlider", 5, -5, 5, 1, ui::Orientation::Vertical);
    ui::SliderEvents sliderEvents(form);
    std::vector<int> sliderChanges;
    sliderEvents.onChanged("horizontalSlider", [&](int value) {
        sliderChanges.push_back(value);
        if (value == 8) { sliderEvents.userChange(verticalSlider, -2); sliderEvents.dispatch(); }
    });
    sliderEvents.onChanged("verticalSlider", [&](int value) { sliderChanges.push_back(value); });
    form.setSliderValue("horizontalSlider", 4);
    sliderEvents.dispatch();
    if (!sliderChanges.empty()) return 48;
    sliderEvents.userChange(horizontalSlider, 99);
    sliderEvents.userChange(horizontalSlider, 8);
    if (form.getSliderValue("horizontalSlider") != 8 || !sliderChanges.empty()) return 49;
    sliderEvents.dispatch();
    if (sliderChanges != std::vector<int>{10, 8} || form.getSliderValue("verticalSlider") != -2) return 50;
    sliderEvents.dispatch();
    if (sliderChanges != std::vector<int>{10, 8, -2}) return 51;
    sliderEvents.removeChanged("horizontalSlider");
    sliderEvents.userChange(horizontalSlider, 7);
    sliderEvents.dispatch();
    if (sliderChanges.size() != 3) return 52;
    try { sliderEvents.onChanged("missing", [](int) {}); return 53; }
    catch (const std::invalid_argument&) {}
    try { sliderEvents.userChange(button, 1); return 54; }
    catch (const std::invalid_argument&) {}
    return 0;
}
