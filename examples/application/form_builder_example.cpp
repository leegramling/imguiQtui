#include <ui/FormBuilder.hpp>

#include <iostream>
#include <variant>

int main()
{
    ui::FormBuilder builder("propertiesForm");
    builder.initialSize({420, 220});
    builder.root().vertical("mainLayout", [](ui::LayoutBuilder& column) {
        column.label("titleLabel", "Properties");
        column.horizontal("nameRow", [](ui::LayoutBuilder& row) {
            row.label("nameLabel", "Name");
            row.textInput("nameEdit", "Example");
        }, {}, 8);
        column.button("applyButton", "Apply");
    }, {12, 12, 12, 12}, 8);

    auto form = builder.build();
    const auto mainLayout = form.find("mainLayout");
    const auto titleLabel = form.find("titleLabel");
    const auto nameRow = form.find("nameRow");
    const auto nameInput = form.find("nameEdit");
    const auto nameLabel = form.find("nameLabel");
    const auto applyButton = form.find("applyButton");
    if (!mainLayout || !titleLabel || !nameRow || !nameLabel || !nameInput || !applyButton) return 1;
    const auto initialSize = form.initialSize();
    if (!initialSize || initialSize->width != 420 || initialSize->height != 220) return 2;

    const auto& root = std::get<ui::Container>(form.widget(form.root()).value);
    if (root.children != std::vector<ui::WidgetId>{*mainLayout}) return 3;
    const auto& column = std::get<ui::VerticalLayout>(form.widget(*mainLayout).value);
    if (column.children != std::vector<ui::WidgetId>{*titleLabel, *nameRow, *applyButton} ||
        column.margins.left != 12 || column.margins.top != 12 || column.margins.right != 12 ||
        column.margins.bottom != 12 || column.spacing != 8) return 4;
    const auto& row = std::get<ui::HorizontalLayout>(form.widget(*nameRow).value);
    if (row.children != std::vector<ui::WidgetId>{*nameLabel, *nameInput} || row.spacing != 8 ||
        std::get<ui::TextInput>(form.widget(*nameInput).value).text != "Example" ||
        std::get<ui::Button>(form.widget(*applyButton).value).text != "Apply") return 5;

    std::cout << "Built form with " << form.widgetCount() << " widgets; nameEdit = "
              << form.getText("nameEdit") << '\n';
    return 0;
}
