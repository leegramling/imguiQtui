#include "FormComparison.hpp"

#include <ui/FormBuilder.hpp>
#include <ui/Qt5Import.hpp>

int main(int argc, char** argv)
{
    if (argc != 4) return 1;
    ui::FormBuilder icons("buttonIcons");
    icons.initialSize({520, 220});
    icons.root().horizontal("buttonLayout", [&](ui::LayoutBuilder& row) {
        row.button("imageOnlyButton", "", argv[3], 28, 28);
        row.button("textImageButton", "Save", argv[3], 24, 24);
        row.button("toolButton", "Save below", argv[3], 28, 28, ui::ButtonContent::TextUnderIcon);
    }, {}, 12);

    ui::FormBuilder modes("buttonModes");
    modes.initialSize({480, 120});
    modes.root().horizontal("buttonLayout", [&](ui::LayoutBuilder& row) {
        row.button("toggleToolButton", "Pin", argv[3], 28, 28, ui::ButtonContent::TextAndIcon, true, false);
        row.button("initiallyCheckedToolButton", "Locked", argv[3], 16, 16, ui::ButtonContent::IconOnly, true, true);
        row.button("momentaryButton", "Run once");
        const auto disabled = row.button("disabledToggle", "Disabled", {}, 16, 16,
                                         ui::ButtonContent::TextOnly, true, false);
        row.setEnabled(disabled, false);
    }, {}, 12);

    const auto builtIcons = icons.build();
    const auto builtModes = modes.build();
    const auto importedIcons = ui::importQt5Form(argv[1]);
    const auto importedModes = ui::importQt5Form(argv[2]);
    if (!importedIcons.diagnostics.empty() || !form_test::sameForm(builtIcons, importedIcons.form)) return 2;
    if (!form_test::sameForm(builtModes, importedModes.form)) return 4;
    return builtModes.getButtonChecked("initiallyCheckedToolButton") && !builtModes.getButtonChecked("toggleToolButton") ? 0 : 3;
}
