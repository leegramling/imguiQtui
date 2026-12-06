#include <ui/Qt5Import.hpp>

int main(int argc, char** argv)
{
    if (argc != 2) return 1;
    const auto imported = ui::importQt5Form(argv[1]);
    const auto& form = imported.form;
    const auto main = form.find("mainLayout"), title = form.find("titleLabel"), nameRow = form.find("nameRow");
    const auto nameLabel = form.find("nameLabel"), nameEdit = form.find("nameEdit"), visible = form.find("visibleCheckBox");
    const auto buttonRow = form.find("buttonRow"), apply = form.find("applyButton"), reset = form.find("resetButton");
    const auto spacer = form.find("buttonSpacer");
    const auto bottomSpacer = form.find("bottomSpacer");
    if (!imported.diagnostics.empty() || !main || !title || !nameRow || !nameLabel || !nameEdit || !visible ||
        !buttonRow || !apply || !reset || !spacer || !bottomSpacer) return 2;
    const auto size = form.initialSize();
    const auto& column = std::get<ui::VerticalLayout>(form.widget(*main).value);
    const auto& names = std::get<ui::HorizontalLayout>(form.widget(*nameRow).value);
    const auto& buttons = std::get<ui::HorizontalLayout>(form.widget(*buttonRow).value);
    if (!size || size->width != 480 || size->height != 240 ||
        std::get<ui::Container>(form.widget(form.root()).value).children != std::vector<ui::WidgetId>{*main} ||
        column.children != std::vector<ui::WidgetId>{*title, *nameRow, *visible, *buttonRow, *bottomSpacer} ||
        names.children != std::vector<ui::WidgetId>{*nameLabel, *nameEdit} ||
        buttons.children != std::vector<ui::WidgetId>{*apply, *reset, *spacer}) return 3;
    if (column.margins.left != 12 || column.margins.top != 12 || column.margins.right != 12 ||
        column.margins.bottom != 12 || column.spacing != 8 || names.spacing != 8 || buttons.spacing != 8 ||
        form.widget(*nameEdit).sizing.horizontal.stretch != 1 ||
        form.getText("nameEdit") != "Example" || !form.getChecked("visibleCheckBox") ||
        std::get<ui::Label>(form.widget(*title).value).text != "Properties" ||
        std::get<ui::Button>(form.widget(*apply).value).text != "Apply" ||
        std::get<ui::Button>(form.widget(*reset).value).text != "Reset" ||
        std::get<ui::Spacer>(form.widget(*spacer).value).policy != ui::SizePolicy::Expanding ||
        std::get<ui::Spacer>(form.widget(*bottomSpacer).value).orientation != ui::Orientation::Vertical) return 4;
    return 0;
}
