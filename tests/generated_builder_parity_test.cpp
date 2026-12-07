#include "FormComparison.hpp"

#include <ui/Qt5Import.hpp>

ui::Form buildGeneratedControls();
ui::Form buildGeneratedButtons();
ui::Form buildGeneratedMainWindow();
ui::Form buildGeneratedProgressBars();
ui::Form buildGeneratedGroupBoxes();

int main(int argc, char** argv)
{
    if (argc != 6) return 1;
    const auto controls = ui::importQt5Form(argv[1]);
    const auto buttons = ui::importQt5Form(argv[2]);
    const auto mainWindow = ui::importQt5Form(argv[3]);
    const auto progressBars = ui::importQt5Form(argv[4]);
    if (!form_test::sameFormByName(buildGeneratedControls(), controls.form)) return 2;
    if (!form_test::sameFormByName(buildGeneratedButtons(), buttons.form)) return 3;
    if (!form_test::sameFormByName(buildGeneratedMainWindow(), mainWindow.form)) return 4;
    if (!form_test::sameFormByName(buildGeneratedProgressBars(), progressBars.form)) return 5;
    const auto groups = ui::importQt5Form(argv[5]);
    if (!form_test::sameFormByName(buildGeneratedGroupBoxes(), groups.form)) return 6;
    return 0;
}
