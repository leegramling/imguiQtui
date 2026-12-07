#include "FormComparison.hpp"

#include <ui/FormBuilder.hpp>
#include <ui/Qt5Import.hpp>

int main(int argc, char** argv)
{
    if (argc != 2) return 1;
    ui::FormBuilder builder("root");
    builder.initialSize({320, 180});
    builder.root().vertical("rootLayout", [](ui::LayoutBuilder& column) {
        const auto account = column.groupBox("accountGroup", "Account", [](ui::LayoutBuilder& group) {
            group.vertical("accountLayout", [](ui::LayoutBuilder& content) {
                content.textInput("accountName", "Example");
                content.checkbox("enabledCheck", "Enabled");
            });
        });
        ui::WidgetSizing sizing;
        sizing.horizontal.minimum = 100;
        sizing.vertical.minimum = 40;
        column.setSizing(account, sizing);
        const auto locked = column.groupBox("lockedGroup", "Locked", [](ui::LayoutBuilder& group) {
            group.horizontal("lockedLayout", [](ui::LayoutBuilder& content) {
                content.label("lockedLabel", "Read only");
            });
        });
        column.setEnabled(locked, false);
    });
    const auto built = builder.build();
    const auto imported = ui::importQt5Form(argv[1]);
    if (!imported.diagnostics.empty() || !form_test::sameForm(built, imported.form)) return 2;
    if (built.isEnabled(*built.find("lockedLabel"))) return 3;
    const auto theme = ui::Theme::dark();
    const auto style = built.resolveStyle(*built.find("accountGroup"), theme);
    if (style.foreground != theme.palette.text || style.borderColor != theme.palette.border ||
        style.containerBackground != theme.palette.windowBackground || style.borderWidth <= 0) return 4;

    ui::FormBuilder styled("styled");
    auto root = styled.root();
    const auto group = root.groupBox("emptyGroup", "Empty", {});
    ui::StyleOverride overrideStyle;
    overrideStyle.borderWidth = 3;
    root.addStyleClass(group, "accent").setStyleOverride(group, overrideStyle);
    auto customTheme = theme;
    customTheme.classes["accent"].foreground = ui::Color{1, 0, 0, 1};
    const auto styledForm = styled.build();
    const auto resolved = styledForm.resolveStyle(group, customTheme);
    if (resolved.foreground != ui::Color{1, 0, 0, 1} || resolved.borderWidth != 3 ||
        !std::get<ui::GroupBox>(styledForm.widget(group).value).children.empty()) return 5;
    return 0;
}
