#include "FormComparison.hpp"

#include <ui/FormBuilder.hpp>
#include <ui/FormController.hpp>
#include <ui/Qt5Import.hpp>

int main(int argc, char** argv)
{
    if (argc != 2) return 1;
    ui::FormBuilder builder("Sliders");
    builder.root().horizontal("row", [](ui::LayoutBuilder& row) {
        row.slider("horizontal", 15, -20, 80, 5, ui::Orientation::Horizontal);
        row.slider("vertical", 4, 0, 10, 2, ui::Orientation::Vertical);
    });
    auto built = builder.build();
    const auto imported = ui::importQt5Form(argv[1]);
    if (!imported.diagnostics.empty() || !form_test::sameForm(built, imported.form)) return 2;

    ui::FormController controller(built);
    int observed = -1;
    controller.sliders().onChanged("horizontal", [&](int value) { observed = value; });
    controller.sliders().userChange(*built.find("horizontal"), 20);
    controller.dispatchEvents();
    return observed == 20 && built.getSliderValue("horizontal") == 20 ? 0 : 3;
}
