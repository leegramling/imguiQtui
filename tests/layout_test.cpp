#include <ui/Layout.hpp>

#include <limits>
#include <stdexcept>

int main()
{
    ui::Form form("root");
    const auto layout = form.addVerticalLayout(form.root(), "column", {2, 3, 4, 5}, 6);
    const auto first = form.addLabel(layout, "first", "First");
    const auto second = form.addLabel(layout, "second", "Second");
    const auto empty = form.addVerticalLayout(form.root(), "empty", {2, 3, 4, 5}, 6);
    const auto metrics = [first, second](ui::WidgetId id) -> ui::Size {
        if (id == first) return {10, 11};
        if (id == second) return {20, 13};
        throw std::invalid_argument("unexpected label");
    };
    const auto measured = ui::measureVerticalLayout(form, layout, metrics);
    const auto emptySize = ui::measureVerticalLayout(form, empty, metrics);
    if (measured.width != 26 || measured.height != 38 || emptySize.width != 6 || emptySize.height != 8) return 1;
    try { ui::measureVerticalLayout(form, first, metrics); return 2; }
    catch (const std::invalid_argument&) {}
    try { ui::measureVerticalLayout(form, layout, {}); return 3; }
    catch (const std::invalid_argument&) {}
    try { ui::measureVerticalLayout(form, layout, [](ui::WidgetId) { return ui::Size{-1, 2}; }); return 4; }
    catch (const std::invalid_argument&) {}
    try { ui::measureVerticalLayout(form, layout, [](ui::WidgetId) { return ui::Size{1, std::numeric_limits<float>::infinity()}; }); return 5; }
    catch (const std::invalid_argument&) {}
    return 0;
}
