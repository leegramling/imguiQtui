#include "FormComponents.hpp"

#include <ui/FormController.hpp>

#include <algorithm>
#include <string>
#include <vector>

int main()
{
    ui::FormBuilder builder("componentForm");
    ui::components::LabeledTextInput firstField, secondField;
    builder.root().vertical("componentContent", [&](ui::LayoutBuilder& column) {
        firstField = ui::components::labeledTextInput(column, "search", "Search", "initial", 6);
        secondField = ui::components::labeledTextInput(column, "filter", "Filter", "all", 6);
        ui::components::actionRow(column, "actions", {{"applyButton", "Apply"}, {"resetButton", "Reset"}}, "actionSpacer");
    });
    auto form = builder.build();
    const auto search = form.find("searchEdit");
    const auto searchLabel = form.find("searchLabel");
    const auto actions = form.find("actions");
    const auto apply = form.find("applyButton");
    const auto reset = form.find("resetButton");
    const auto spacer = form.find("actionSpacer");
    const auto filter = form.find("filterEdit");
    if (!search || !searchLabel || !filter || !actions || !apply || !reset || !spacer ||
        form.getText("searchEdit") != "initial" || form.getText("filterEdit") != "all") return 1;
    if (firstField.input != *search || firstField.label != *searchLabel || firstField.row != *form.find("searchRow") ||
        secondField.input != *filter || form.widget(*searchLabel).parent != form.widget(*search).parent ||
        std::get<ui::HorizontalLayout>(form.widget(*actions).value).children !=
            std::vector<ui::WidgetId>{*apply, *reset, *spacer}) return 2;

    const auto hasClass = [&](ui::WidgetId id, const std::string& name) {
        const auto& classes = form.widget(id).styleClasses;
        return std::find(classes.begin(), classes.end(), name) != classes.end();
    };
    if (!hasClass(firstField.row, "form-field") || !hasClass(firstField.label, "form-label") ||
        !hasClass(firstField.input, "form-control") || !hasClass(secondField.row, "form-field")) return 3;

    ui::FormController controller(form);
    std::vector<std::string> events;
    controller.clicks().onClick("applyButton", [&] {
        events.push_back("click:" + controller.form().getText("searchEdit"));
    });
    controller.textEdits().onChanged("searchEdit", [&](const std::string& value) { events.push_back("search:" + value); });
    controller.textEdits().onChanged("filterEdit", [&](const std::string& value) { events.push_back("filter:" + value); });
    controller.textEdits().userEdit(*search, "query");
    controller.textEdits().userEdit(*filter, "active");
    controller.clicks().queueClick(*apply);
    controller.dispatchEvents();
    if (events != std::vector<std::string>{"click:query", "search:query", "filter:active"}) return 4;
    return 0;
}
