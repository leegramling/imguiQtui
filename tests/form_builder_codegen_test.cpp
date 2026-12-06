#include <ui/FormBuilderCodegen.hpp>
#include <ui/Qt5Import.hpp>

#include <string>

int main(int argc, char** argv)
{
    if (argc != 2) return 1;
    const auto imported = ui::importQt5Form(argv[1]);
    const auto first = ui::generateFormBuilderCpp(imported.form);
    const auto second = ui::generateFormBuilderCpp(imported.form);
    if (!first.ok() || first.source != second.source ||
        first.source.find("builder.initialSize({480, 240})") == std::string::npos ||
        first.source.find("layout_3.textInput") == std::string::npos ||
        first.source.find("nameEdit") == std::string::npos) return 2;
    if (ui::generateFormBuilderCpp(imported.form, "bad-name").ok()) return 3;

    ui::Form unsupported("unsupported");
    const auto layout = unsupported.addVerticalLayout(unsupported.root(), "layout");
    unsupported.addComboBox(layout, "combo", {"A", "B"});
    if (ui::generateFormBuilderCpp(unsupported).ok()) return 4;
    return 0;
}
