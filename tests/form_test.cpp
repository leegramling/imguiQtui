#include <ui/Form.hpp>

#include <iostream>
#include <stdexcept>

int main()
{
    ui::Form form("root");
    const auto row = form.addContainer(form.root(), "row");
    const auto first = form.addLabel(row, "first", "First");
    const auto second = form.addLabel(row, "second", "Second");

    const auto& rootChildren = std::get<ui::Container>(form.widget(form.root()).value).children;
    const auto& rowChildren = std::get<ui::Container>(form.widget(row).value).children;
    if (rootChildren != std::vector<ui::WidgetId>{row} ||
        rowChildren != std::vector<ui::WidgetId>{first, second} ||
        form.find("root") != form.root() || form.find("second") != second ||
        form.find("missing") || std::get<ui::Label>(form.widget(first).value).text != "First")
    {
        std::cerr << "Form order, lookup, or label value is incorrect\n";
        return 1;
    }

    try { form.addLabel(row, "first", "duplicate"); return 2; }
    catch (const std::invalid_argument&) {}
    try { form.widget(999); return 3; }
    catch (const std::out_of_range&) {}
    try { form.addContainer(999, "invalid"); return 4; }
    catch (const std::out_of_range&) {}
    try { form.addLabel(first, "invalid", "child"); return 5; }
    catch (const std::invalid_argument&) {}
    if (std::get<ui::Container>(form.widget(row).value).children !=
        std::vector<ui::WidgetId>{first, second} || form.find("invalid")) return 6;
    for (int i = 0; i < 100; ++i)
        form.addLabel(row, "extra" + std::to_string(i), "extra");
    if (form.find("first") != first || form.find("second") != second ||
        std::get<ui::Label>(form.widget(first).value).text != "First") return 7;
    return 0;
}
