#include <ui/Qt5Import.hpp>
#include <ui/Event.hpp>

#include <string>

int main(int argc, char** argv)
{
    if (argc != 2) return 1;
    const auto imported = ui::importQt5Form(argv[1]);
    const auto& form = imported.form;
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

    ui::ClickEvents clicks(form);
    int openCount = 0;
    int disabledCount = 0;
    clicks.onClick("actionOpen", [&] { ++openCount; });
    clicks.onClick("actionDisabled", [&] { ++disabledCount; });
    clicks.queueClick(*openId);
    clicks.queueClick(*disabledId);
    clicks.dispatch();
    if (openCount != 1 || disabledCount != 0) return 6;
    return 0;
}
