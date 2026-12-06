#include "FormComparison.hpp"

#include <ui/FormBuilder.hpp>
#include <ui/Qt5Import.hpp>

int main(int argc, char** argv)
{
    if (argc != 2) return 1;
    ui::FormBuilder builder("ComboForm");
    builder.root().vertical("column", [](ui::LayoutBuilder& column) {
        column.comboBox("mode", {"Automatic", "Manual", "Custom"}, 2);
        column.comboBox("defaultMode", {"First", "Second"});
        column.comboBox("emptyMode", {});
    });
    const auto built = builder.build();
    const auto imported = ui::importQt5Form(argv[1]);
    if (!imported.diagnostics.empty() || !form_test::sameForm(built, imported.form) ||
        built.getCurrentIndex("mode") != 2 || built.getCurrentIndex("defaultMode") != 0 ||
        built.getCurrentIndex("emptyMode") != -1) return 2;
    return 0;
}
