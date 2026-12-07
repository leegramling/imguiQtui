#include "FormComponents.hpp"
#include "RecordActions.hpp"

#include <string>
#include <vector>

int main()
{
    const std::vector<ui::components::NamedValue> records{
        {"record-A", "Alpha", "Ready"}, {"record-B", "Beta", "Busy"}};
    ui::FormBuilder builder("recordActionForm");
    auto root = builder.root();
    ui::components::namedValueRows(root, "records", records);
    auto form = builder.build();
    ui::FormController controller(form);
    std::vector<std::string> handled;
    ui::application::bindRecordActions(controller, "records", records,
        [&](const std::string& key) { handled.push_back(key); });

    const auto firstAction = form.find(ui::application::recordActionName("records", "record-A"));
    const auto secondAction = form.find(ui::application::recordActionName("records", "record-B"));
    if (!firstAction || !secondAction) return 1;
    controller.clicks().queueClick(*secondAction);
    controller.clicks().queueClick(*firstAction);
    controller.dispatchEvents();
    if (handled != std::vector<std::string>{"record-B", "record-A"}) return 2;
    return 0;
}
