#include "FormComparison.hpp"

#include <ui/Qt5Export.hpp>
#include <ui/Qt5Import.hpp>

#include <string>
#include <fstream>

int main(int argc, char** argv)
{
    if (argc != 11) return 1;
    for (int index = 1; index < argc - 1; ++index)
    {
        const auto form = ui::loadQt5Form(argv[index]);
        const auto exported = ui::exportQt5Form(form);
        if (!exported.ok()) return 2;
        const std::string path = std::string(argv[argc - 1]) + std::to_string(index) + ".ui";
        std::ofstream output(path, std::ios::binary);
        if (!output || !(output << exported.xml)) return 3;
        output.close();
        const auto imported = ui::importQt5Form(path);
        if (!imported.diagnostics.empty() || !form_test::sameFormByName(form, imported.form)) return 4;
    }
    ui::Form styled("styled");
    const auto layout = styled.addVerticalLayout(styled.root(), "layout");
    const auto label = styled.addLabel(layout, "label", "Styled");
    styled.addStyleClass(label, "accent");
    const auto unsupported = ui::exportQt5Form(styled);
    return !unsupported.ok() && !unsupported.diagnostics.empty() ? 0 : 5;
}
