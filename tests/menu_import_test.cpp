#include <ui/Qt5Import.hpp>
#include <ui/FormController.hpp>

#include <string>

int main(int argc, char** argv)
{
    if (argc != 3) return 1;
    auto imported = ui::importQt5Form(argv[1]);
    auto& form = imported.form;
    const auto menuBarId = form.find("menubar");
    const auto centralId = form.find("centralwidget");
    const auto openId = form.find("actionOpen");
    const auto disabledId = form.find("actionDisabled");
    const auto exitId = form.find("actionExit");
    const auto aboutId = form.find("actionAbout");
    if (!menuBarId || !centralId || !openId || !disabledId || !exitId || !aboutId) return 2;
    const auto& bar = std::get<ui::MenuBar>(form.widget(*menuBarId).value);
    if (bar.menus.size() != 2) return 3;
    const auto& file = std::get<ui::Menu>(form.widget(bar.menus[0]).value);
    const auto& help = std::get<ui::Menu>(form.widget(bar.menus[1]).value);
    if (file.text != "File" || help.text != "Help" || file.actions.size() != 4 ||
        file.actions[0] != *openId || file.actions[2] != *disabledId || file.actions[3] != *exitId ||
        !std::get<ui::MenuAction>(form.widget(file.actions[1]).value).separator ||
        help.actions != std::vector<ui::WidgetId>{*aboutId} || form.isEnabled(*disabledId)) return 4;
    if (std::get<ui::Container>(form.widget(form.root()).value).children.front() != *menuBarId) return 5;
    const auto statusId = form.find("statusbar");
    if (!statusId || !std::holds_alternative<ui::StatusBar>(form.widget(*statusId).value) ||
        !form.getStatusMessage("statusbar").empty()) return 7;
    form.setStatusMessage("statusbar", "first");
    form.setStatusMessage("statusbar", "replaced");
    if (form.getStatusMessage("statusbar") != "replaced") return 8;
    form.setStatusMessage("statusbar", {});
    if (!form.getStatusMessage("statusbar").empty()) return 9;

    const auto noStatus = ui::loadQt5Form(argv[2]);
    if (noStatus.find("statusbar")) return 10;

    ui::FormController controller(form);
    int openCount = 0;
    int disabledCount = 0;
    controller.clicks().onClick("actionOpen", [&] {
        ++openCount;
        controller.setStatusMessage("statusbar", "Open selected");
    });
    controller.clicks().onClick("actionAbout", [&] {
        controller.setStatusMessage("statusbar", "About selected");
    });
    controller.clicks().onClick("actionExit", [&] { controller.setStatusMessage("statusbar", {}); });
    controller.clicks().onClick("actionDisabled", [&] { ++disabledCount; });
    controller.clicks().queueClick(*openId);
    controller.dispatchEvents();
    if (openCount != 1 || controller.statusMessage("statusbar") != "Open selected") return 6;
    controller.clicks().queueClick(*aboutId);
    controller.dispatchEvents();
    if (controller.statusMessage("statusbar") != "About selected") return 11;
    controller.clicks().queueClick(*disabledId);
    controller.dispatchEvents();
    if (disabledCount != 0) return 12;
    controller.clicks().queueClick(*exitId);
    controller.dispatchEvents();
    if (!controller.statusMessage("statusbar").empty()) return 13;
    return 0;
}
