#include "PropertiesCallbacks.hpp"

#include <ostream>

bool bindPropertiesCallbacks(ui::Form& form, ui::ClickEvents& clicks, ui::CheckboxEvents& toggles, std::ostream& output)
{
    if (form.widget(form.root()).name != "PropertiesForm") return false;
    const auto initialName = form.getText("nameEdit");
    const bool initialVisible = form.getChecked("visibleCheckBox");
    clicks.onClick("applyButton", [&form, &output] {
        output << "Apply: name=" << form.getText("nameEdit")
               << " visible=" << (form.getChecked("visibleCheckBox") ? "true" : "false") << std::endl;
    });
    clicks.onClick("resetButton", [&form, &output, initialName, initialVisible] {
        form.setText("nameEdit", initialName);
        form.setChecked("visibleCheckBox", initialVisible);
        output << "Reset: restored initial values" << std::endl;
    });
    toggles.onChanged("visibleCheckBox", [&output](bool visible) {
        output << "Visible: " << (visible ? "true" : "false") << std::endl;
    });
    return true;
}
