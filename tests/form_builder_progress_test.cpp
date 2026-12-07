#include "FormComparison.hpp"

#include <ui/FormBuilder.hpp>
#include <ui/Qt5Import.hpp>
#include <ui/Theme.hpp>

int main(int argc, char** argv)
{
    if (argc != 2) return 1;
    ui::FormBuilder builder("ProgressBars");
    builder.root().vertical("progressLayout", [](ui::LayoutBuilder& column) {
        column.progressBar("defaultProgress");
        column.progressBar("horizontalProgress", 45, -10, 90);
        const auto vertical = column.progressBar("verticalProgress", 15, 0, 10, ui::Orientation::Vertical);
        column.setEnabled(vertical, false);
    });
    auto built = builder.build();
    const auto imported = ui::importQt5Form(argv[1]);
    if (!imported.diagnostics.empty() || !form_test::sameForm(built, imported.form)) return 2;
    const auto vertical = built.find("verticalProgress");
    if (!vertical || built.getProgressValue("verticalProgress") != 10 || built.isEnabled(*vertical) ||
        !std::holds_alternative<ui::ProgressBar>(built.widget(*vertical).value)) return 3;
    const auto style = built.resolveStyle(*vertical, ui::Theme::dark());
    if (style.background != ui::Theme::dark().palette.surfaceBackground ||
        style.selected != ui::Theme::dark().palette.accent || style.borderWidth <= 0.0f) return 4;
    return 0;
}
