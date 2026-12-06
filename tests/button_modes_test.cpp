#include <ui/FormController.hpp>
#include <ui/Qt5Import.hpp>

#include <stdexcept>
#include <string>

int main(int argc, char** argv)
{
    if (argc != 2) return 1;
    auto imported = ui::importQt5Form(argv[1]);
    auto& form = imported.form;
    const auto toggleId = form.find("toggleToolButton");
    const auto initiallyCheckedId = form.find("initiallyCheckedToolButton");
    const auto momentaryId = form.find("momentaryButton");
    const auto disabledId = form.find("disabledToggle");
    if (!toggleId || !initiallyCheckedId || !momentaryId || !disabledId ||
        form.getButtonChecked("toggleToolButton") || !form.getButtonChecked("initiallyCheckedToolButton") ||
        form.isEnabled(*disabledId)) return 2;
    bool groupWarning = false;
    for (const auto& diagnostic : imported.diagnostics)
        groupWarning |= diagnostic.property == "exclusive button groups";
    if (!groupWarning) return 3;

    ui::FormController controller(form);
    int clicks = 0, toggles = 0;
    bool lastState = false;
    controller.clicks().onClick("toggleToolButton", [&] { ++clicks; });
    controller.clicks().onToggled("toggleToolButton", [&](bool checked) { ++toggles; lastState = checked; });
    controller.clicks().onClick("momentaryButton", [&] { ++clicks; });

    form.setButtonChecked("toggleToolButton", true);
    controller.dispatchEvents();
    if (toggles != 0 || !form.getButtonChecked("toggleToolButton")) return 4;
    form.setButtonChecked("toggleToolButton", false);
    controller.clicks().userToggleButton(*toggleId, true);
    if (!form.getButtonChecked("toggleToolButton") || toggles != 0) return 5;
    controller.clicks().queueClick(*toggleId);
    controller.dispatchEvents();
    if (clicks != 1 || toggles != 1 || !lastState || !form.getButtonChecked("toggleToolButton")) return 6;

    controller.clicks().userToggleButton(*toggleId, false);
    controller.dispatchEvents();
    if (toggles != 2 || lastState || form.getButtonChecked("toggleToolButton")) return 7;
    controller.clicks().queueClick(*momentaryId);
    controller.dispatchEvents();
    if (clicks != 2 || toggles != 2 || form.getButtonChecked("initiallyCheckedToolButton") != true) return 8;

    controller.clicks().userToggleButton(*disabledId, true);
    controller.clicks().queueClick(*disabledId);
    controller.dispatchEvents();
    if (form.getButtonChecked("disabledToggle") || clicks != 2 || toggles != 2) return 9;
    try { controller.clicks().onToggled("momentaryButton", [](bool) {}); return 10; }
    catch (const std::invalid_argument&) {}
    return 0;
}
