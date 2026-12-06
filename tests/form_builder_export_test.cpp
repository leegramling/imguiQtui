#include "PropertiesBuilderForm.hpp"
#include "FormComparison.hpp"

#include <ui/Qt5Export.hpp>
#include <ui/Qt5Import.hpp>

#include <fstream>

int main(int argc, char** argv)
{
    if (argc != 2) return 1;
    const auto form = makePropertiesBuilderForm();
    const auto exported = ui::exportQt5Form(form);
    if (!exported.ok()) return 2;
    std::ofstream output(argv[1], std::ios::binary);
    if (!output || !(output << exported.xml)) return 3;
    output.close();
    const auto imported = ui::importQt5Form(argv[1]);
    if (!imported.diagnostics.empty() || !form_test::sameForm(form, imported.form)) return 4;

    ui::Form unsupported("unsupported");
    const auto layout = unsupported.addVerticalLayout(unsupported.root(), "layout");
    const auto combo = unsupported.addComboBox(layout, "unsupportedCombo", {"one"});
    unsupported.addStyleClass(combo, "accent");
    if (ui::exportQt5Form(unsupported).ok()) return 5;
    return 0;
}
