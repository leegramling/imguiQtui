#include <ui/FormController.hpp>
#include <ui/Qt5Import.hpp>

#include <iostream>
#include <stdexcept>
#include <string>

namespace
{
    struct ApplicationState
    {
        int applied = 0;
        std::string lastName;
        bool lastVisible = true;
    };
}

int main(int argc, char** argv)
{
    if (argc != 2)
    {
        std::cerr << "Usage: form_binding_example <form.ui>\n";
        return 1;
    }

    try
    {
        auto form = ui::loadQt5Form(argv[1]);
        ui::FormController controller(form);
        ApplicationState app;
        const auto initialName = form.getText("nameEdit");
        const auto initialVisible = form.getChecked("visibleCheckBox");

        controller.textEdits().onChanged("nameEdit", [&app](const std::string& value) {
            app.lastName = value;
            std::cout << "Name changed: " << value << '\n';
        });
        controller.checkboxes().onChanged("visibleCheckBox", [&app](bool value) {
            app.lastVisible = value;
        });
        controller.clicks().onClick("applyButton", [&app, &controller] {
            app.lastName = controller.form().getText("nameEdit");
            app.lastVisible = controller.form().getChecked("visibleCheckBox");
            ++app.applied;
            std::cout << "Apply: " << app.lastName << ", visible=" << app.lastVisible << '\n';
        });
        controller.clicks().onClick("resetButton", [&controller, initialName, initialVisible] {
            controller.form().setText("nameEdit", initialName);
            controller.form().setChecked("visibleCheckBox", initialVisible);
            std::cout << "Reset to imported values\n";
        });

        controller.textEdits().userEdit(*form.find("nameEdit"), "Bound application");
        controller.checkboxes().userToggle(*form.find("visibleCheckBox"), false);
        controller.clicks().queueClick(*form.find("applyButton"));
        controller.dispatchEvents();
        if (app.applied != 1 || app.lastName != "Bound application" || app.lastVisible) return 2;

        controller.clicks().removeClick("resetButton");
        controller.clicks().queueClick(*form.find("resetButton"));
        controller.dispatchEvents();
        if (form.getText("nameEdit") != "Bound application" || form.getChecked("visibleCheckBox")) return 3;
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
