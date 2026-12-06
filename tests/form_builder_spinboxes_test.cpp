#include "FormComparison.hpp"

#include <ui/FormBuilder.hpp>
#include <ui/Qt5Import.hpp>

int main(int argc, char** argv)
{
    if (argc != 2) return 1;
    ui::FormBuilder builder("SpinBoxes");
    builder.root().vertical("column", [](ui::LayoutBuilder& column) {
        column.spinBox("count", 7, -5, 15, 2);
        column.doubleSpinBox("ratio", 1.25, -1.5, 2.5, 0.25, 2);
        column.spinBox("defaultCount");
        const auto disabled = column.doubleSpinBox("disabledRatio");
        column.setEnabled(disabled, false);
    });
    const auto built = builder.build();
    const auto imported = ui::importQt5Form(argv[1]);
    if (!imported.diagnostics.empty() || !form_test::sameForm(built, imported.form) ||
        built.getIntValue("count") != 7 || built.getDoubleValue("ratio") != 1.25) return 2;
    return 0;
}
