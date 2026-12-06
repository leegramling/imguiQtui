#include "FormComponents.hpp"

#include <ui/FormController.hpp>

#include <string>
#include <vector>

int main()
{
    ui::FormBuilder builder("componentForm");
    builder.root().vertical("content", [](ui::LayoutBuilder& column) {
        ui::components::labeledTextInput(column, "search", "Search", "initial", 6);
        ui::components::actionRow(column, "actions", {{"applyButton", "Apply"}, {"resetButton", "Reset"}}, "actionSpacer");
    });
    auto form = builder.build();
    const auto search = form.find("searchEdit");
    const auto searchLabel = form.find("searchLabel");
    const auto actions = form.find("actions");
    const auto apply = form.find("applyButton");
    const auto reset = form.find("resetButton");
    const auto spacer = form.find("actionSpacer");
    if (!search || !searchLabel || !actions || !apply || !reset || !spacer || form.getText("searchEdit") != "initial") return 1;
    if (form.widget(*searchLabel).parent != form.widget(*search).parent ||
        std::get<ui::HorizontalLayout>(form.widget(*actions).value).children !=
            std::vector<ui::WidgetId>{*apply, *reset, *spacer}) return 2;

    ui::FormController controller(form);
    std::vector<std::string> events;
    controller.clicks().onClick("applyButton", [&] {
        events.push_back("click:" + controller.form().getText("searchEdit"));
    });
    controller.textEdits().onChanged("searchEdit", [&](const std::string& value) {
        events.push_back("edit:" + value);
    });
    controller.textEdits().userEdit(*search, "query");
    controller.clicks().queueClick(*apply);
    controller.dispatchEvents();
    if (events != std::vector<std::string>{"click:query", "edit:query"}) return 3;
    return 0;
}
