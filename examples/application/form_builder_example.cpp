#include "PropertiesBuilderForm.hpp"

#include <iostream>

int main()
{
    auto form = makePropertiesBuilderForm();
    if (form.widgetCount() != 12 || form.getText("nameEdit") != "Example" ||
        !form.getChecked("visibleCheckBox") || !form.initialSize()) return 1;
    std::cout << "Built properties form with " << form.widgetCount() << " widgets; nameEdit = "
              << form.getText("nameEdit") << '\n';
    return 0;
}
