#include <ui/Event.hpp>

#include <stdexcept>

int main()
{
    ui::Form form("root");
    const auto button = form.addButton(form.root(), "apply", "Apply");
    const auto label = form.addLabel(form.root(), "label", "Label");
    ui::ClickEvents events(form);
    int calls = 0;
    events.onClick("apply", [&] {
        ++calls;
        if (calls == 1) { events.queueClick(button); events.dispatch(); }
    });
    events.queueClick(button);
    if (calls != 0) return 1;
    events.dispatch();
    if (calls != 1) return 2;
    events.dispatch();
    if (calls != 2) return 3;
    events.queueClick(button);
    events.removeClick("apply");
    events.dispatch();
    if (calls != 2) return 4;
    try { events.onClick("missing", [] {}); return 5; }
    catch (const std::invalid_argument&) {}
    try { events.onClick("label", [] {}); return 6; }
    catch (const std::invalid_argument&) {}
    try { events.queueClick(label); return 7; }
    catch (const std::invalid_argument&) {}
    try { events.queueClick(999); return 8; }
    catch (const std::out_of_range&) {}
    events.onClick("apply", [&] { events.removeClick("apply"); ++calls; });
    events.queueClick(button);
    events.queueClick(button);
    events.dispatch();
    if (calls != 3) return 9;
    return 0;
}
