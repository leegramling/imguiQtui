#include "FormComparison.hpp"

#include <ui/FormBuilder.hpp>
#include <ui/FormController.hpp>
#include <ui/Qt5Import.hpp>


int main(int argc, char** argv)
{
    if (argc != 2) return 1;
    ui::FormBuilder builder("mainWindow");
    builder.initialSize({640, 420});
    builder.menuBar("menubar", [](ui::MenuBarBuilder& bar) {
        bar.menu("menuFile", "File", [](ui::MenuBuilder& menu) {
            menu.action("actionOpen", "Open");
            menu.separator("menuFile_separator_1");
            menu.action("actionDisabled", "Disabled action", false);
            menu.action("actionExit", "Exit");
        });
        bar.menu("menuHelp", "Help", [](ui::MenuBuilder& menu) {
            menu.action("actionAbout", "About");
        });
    });
    auto root = builder.root();
    root.container("centralwidget", [](ui::LayoutBuilder& central) {
        central.vertical("verticalLayout", [](ui::LayoutBuilder& content) {
            content.label("headingLabel", "QMainWindow menu bar");
            content.label("instructionLabel", "Open File or Help and choose an action.");
        }, {}, 8);
    });
    builder.statusBar("statusbar");
    auto built = builder.build();
    const auto imported = ui::importQt5Form(argv[1]);
    if (!form_test::sameFormByName(built, imported.form)) return 2;

    ui::FormController controller(built);
    controller.clicks().onClick("actionOpen", [&] { controller.setStatusMessage("statusbar", "Open selected"); });
    controller.clicks().queueClick(*built.find("actionOpen"));
    controller.dispatchEvents();
    return controller.statusMessage("statusbar") == "Open selected" &&
           !built.isEnabled(*built.find("actionDisabled")) ? 0 : 3;
}
