#include "FormComparison.hpp"

#include <ui/FormBuilder.hpp>
#include <ui/Qt5Import.hpp>

int main(int argc, char** argv)
{
    if (argc != 2) return 1;
    ui::FormBuilder builder("root");
    builder.initialSize({480, 240});
    auto root = builder.root();
    root.vertical("outer", [&](ui::LayoutBuilder& outer) {
        const auto panel = outer.container("panel", [&](ui::LayoutBuilder& panelBuilder) {
            panelBuilder.horizontal("inner", [](ui::LayoutBuilder& inner) {
                inner.textInput("disabledInput", "Disabled");
            });
        });
        ui::WidgetSizing panelSizing;
        panelSizing.horizontal.minimum = 30;
        panelSizing.vertical.minimum = 20;
        outer.setEnabled(panel, false).setSizing(panel, panelSizing);
        outer.textInput("enabledInput", "Enabled");
        ui::Spacer spacer;
        spacer.orientation = ui::Orientation::Vertical;
        outer.spacer("bottomGap", spacer);
    }, ui::Margins{12, 12, 12, 12}, 8);

    const auto built = builder.build();
    const auto imported = ui::importQt5Form(argv[1]);
    return imported.diagnostics.empty() && form_test::sameForm(built, imported.form) ? 0 : 2;
}
