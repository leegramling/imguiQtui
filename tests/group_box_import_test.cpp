#include <ui/Qt5Import.hpp>

#include <string>
#include <variant>
#include <vector>

int main(int argc, char** argv)
{
    if (argc != 3) return 1;
    const auto imported = ui::importQt5Form(argv[1]);
    const auto groupId = imported.form.find("accountGroup");
    const auto layoutId = imported.form.find("accountLayout");
    const auto inputId = imported.form.find("accountName");
    const auto secondGroupId = imported.form.find("lockedGroup");
    const auto lockedLabelId = imported.form.find("lockedLabel");
    if (!groupId || !layoutId || !inputId || !secondGroupId || !lockedLabelId) return 2;
    const auto& group = std::get<ui::GroupBox>(imported.form.widget(*groupId).value);
    if (group.title != "Account" || group.children != std::vector<ui::WidgetId>{*layoutId} ||
        imported.form.widget(*layoutId).parent != groupId ||
        std::get<ui::TextInput>(imported.form.widget(*inputId).value).text != "Example") return 3;
    const auto& sizing = imported.form.widget(*groupId).sizing;
    if (sizing.horizontal.minimum != 100 || sizing.vertical.minimum != 40) return 4;
    if (imported.form.isEnabled(*secondGroupId) || imported.form.isEnabled(*lockedLabelId) ||
        std::get<ui::GroupBox>(imported.form.widget(*secondGroupId).value).title != "Locked") return 5;

    const auto checkable = ui::importQt5Form(argv[2]);
    const auto checkableId = checkable.form.find("advancedGroup");
    if (!checkableId || std::get<ui::GroupBox>(checkable.form.widget(*checkableId).value).title != "Advanced" ||
        checkable.diagnostics.size() != 1 || checkable.diagnostics.front().object != "advancedGroup" ||
        checkable.diagnostics.front().property != "checkable QGroupBox") return 6;
    return 0;
}
