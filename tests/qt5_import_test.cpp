#include <ui/Qt5Import.hpp>

#include <iostream>
#include <stdexcept>
#include <string>

int main(int argc, char** argv)
{
    if (argc != 3) return 1;
    const auto form = ui::loadQt5Form(argv[1]);
    const auto label = form.find("greetingLabel");
    if (form.widget(form.root()).name != "LabelForm" || !label ||
        std::get<ui::Container>(form.widget(form.root()).value).children != std::vector<ui::WidgetId>{*label} ||
        std::get<ui::Label>(form.widget(*label).value).text != "Hello from Designer") return 2;

    for (const std::string filename : {std::string(argv[2]), std::string(argv[2]) + ".missing"})
    {
        try { ui::loadQt5Form(filename); return 3; }
        catch (const std::runtime_error& error)
        {
            const std::string message = error.what();
            if (message.find(filename) == std::string::npos || message.find("error: XML:") == std::string::npos)
            {
                std::cerr << message << '\n';
                return 4;
            }
        }
    }
    return 0;
}
