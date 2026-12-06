#include "FormComparison.hpp"

#include <ui/FormBuilder.hpp>
#include <ui/Qt5Import.hpp>

#include <stdexcept>

int main(int argc, char** argv)
{
    if (argc != 2) return 1;
    ui::FormBuilder builder("root");
    ui::WidgetSizing rootSizing;
    rootSizing.horizontal.minimum = 100;
    rootSizing.vertical.minimum = 50;
    builder.setRootSizing(rootSizing);
    auto root = builder.root();
    ui::WidgetId button = 0;
    ui::Theme theme;
    theme.classes["primary"].foreground = ui::Color{0.1f, 0.2f, 0.3f, 1};
    ui::StyleOverride overrideStyle;
    overrideStyle.borderWidth = 2.0f;
    root.horizontal("row", [&](ui::LayoutBuilder& row) {
        button = row.button("bounded", "Button");
        ui::WidgetSizing sizing;
        sizing.horizontal.minimum = 20;
        sizing.horizontal.maximum = 200;
        sizing.vertical.minimum = 10;
        sizing.vertical.maximum = 100;
        row.setSizing(button, sizing);
        row.addStyleClass(button, "primary").setStyleOverride(button, overrideStyle);
        const auto checkbox = row.checkbox("check", "");
        row.setEnabled(checkbox, true);
        ui::WidgetSizing checkSizing;
        checkSizing.horizontal.maximum = 90;
        checkSizing.vertical.maximum = 80;
        row.setSizing(checkbox, checkSizing);
    });
    try { root.setEnabled(999, false); return 4; }
    catch (const std::out_of_range&) {}
    auto form = builder.build();
    const auto imported = ui::importQt5Form(argv[1]);
    if (!imported.diagnostics.empty() || !form_test::sameForm(form, imported.form)) return 2;
    const auto resolved = form.resolveStyle(button, theme);
    if (form.widget(button).styleClasses != std::vector<std::string>{"primary"} ||
        resolved.foreground != *theme.classes["primary"].foreground || resolved.borderWidth != 2.0f) return 3;

    return 0;
}
