#include "FormComparison.hpp"

#include <ui/Qt5Import.hpp>

ui::Form buildGeneratedForm();

int main(int argc, char** argv)
{
    if (argc != 2) return 1;
    auto generated = buildGeneratedForm();
    const auto imported = ui::importQt5Form(argv[1]);
    if (!imported.diagnostics.empty() || !form_test::sameForm(generated, imported.form)) return 2;
    return 0;
}
