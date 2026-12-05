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
    const auto layout = form.addVerticalLayout(form.root(), "layout", {1, 2, 3, 4}, 5);
    const auto top = form.addLabel(layout, "top", "Top");
    const auto bottom = form.addLabel(layout, "bottom", "Bottom");
    const auto defaults = form.addVerticalLayout(form.root(), "defaults");
    const auto& actual = std::get<ui::VerticalLayout>(form.widget(layout).value);
    const auto& fallback = std::get<ui::VerticalLayout>(form.widget(defaults).value);
    if (actual.children != std::vector<ui::WidgetId>{top, bottom} || actual.margins.left != 1 ||
        actual.margins.top != 2 || actual.margins.right != 3 || actual.margins.bottom != 4 ||
        actual.spacing != 5 || fallback.margins.left != 0 || fallback.margins.top != 0 ||
        fallback.margins.right != 0 || fallback.margins.bottom != 0 || fallback.spacing != 0 ||
        form.find("top") != top || form.find("bottom") != bottom) return 8;
    try { form.addVerticalLayout(form.root(), "negative", {}, -1); return 9; }
    catch (const std::invalid_argument&) {}
    try { form.addVerticalLayout(first, "bad-parent"); return 10; }
    catch (const std::invalid_argument&) {}
    return 0;
}
