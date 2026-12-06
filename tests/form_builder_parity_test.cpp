#include "PropertiesBuilderForm.hpp"
#include "FormComparison.hpp"

#include <ui/Qt5Import.hpp>

int main(int argc, char** argv)
{
    if (argc != 2) return 1;
    auto codeBuilt = makePropertiesBuilderForm();
    const auto imported = ui::importQt5Form(argv[1]);
    if (!imported.diagnostics.empty() || !form_test::sameForm(codeBuilt, imported.form)) return 2;
    return 0;
}
