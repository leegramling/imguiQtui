#include "PropertiesCallbacks.hpp"
#include <ui/Qt5Import.hpp>

#include <sstream>

int main(int argc, char** argv)
{
    if (argc != 2) return 1;
    auto form = ui::loadQt5Form(argv[1]);
    ui::ClickEvents clicks(form);
    ui::TextEvents edits(form);
    ui::CheckboxEvents toggles(form);
    std::ostringstream output;
    int textChanges = 0;
    edits.onChanged("nameEdit", [&](const std::string&) { ++textChanges; });
    if (!bindPropertiesCallbacks(form, clicks, toggles, output)) return 2;
    edits.userEdit(*form.find("nameEdit"), "Changed");
    toggles.userToggle(*form.find("visibleCheckBox"), false);
    edits.dispatch();
    toggles.dispatch();
    clicks.queueClick(*form.find("applyButton"));
    clicks.dispatch();
    if (output.str() != "Visible: false\nApply: name=Changed visible=false\n" || textChanges != 1) return 3;
    clicks.queueClick(*form.find("resetButton"));
    clicks.dispatch();
    edits.dispatch();
    toggles.dispatch();
    if (form.getText("nameEdit") != "Example" || !form.getChecked("visibleCheckBox") || textChanges != 1 ||
        output.str() != "Visible: false\nApply: name=Changed visible=false\nReset: restored initial values\n") return 4;
    ui::Form unrelated("Other");
    ui::ClickEvents otherClicks(unrelated);
    ui::CheckboxEvents otherToggles(unrelated);
    if (bindPropertiesCallbacks(unrelated, otherClicks, otherToggles, output)) return 5;
    return 0;
}
