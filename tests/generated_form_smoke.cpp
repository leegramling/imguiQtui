#include <ui/Form.hpp>

ui::Form buildGeneratedForm();

int main()
{
    auto form = buildGeneratedForm();
    if (form.widgetCount() != 12 || form.getText("nameEdit") != "Example" ||
        !form.getChecked("visibleCheckBox")) return 1;
    const auto size = form.initialSize();
    if (!size || size->width != 480 || size->height != 240) return 2;
    if (std::get<ui::TextInput>(form.widget(*form.find("nameEdit")).value).text != "Example") return 3;
    return 0;
}
