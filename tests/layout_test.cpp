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
    const auto arranged = ui::arrangeVerticalLayout(form, layout, {10, 20, 40, 50}, metrics);
    if (arranged.overflow || arranged.children.size() != 2 || arranged.children[0].id != first ||
        arranged.children[0].rect.x != 12 || arranged.children[0].rect.y != 23 ||
        arranged.children[0].rect.width != 34 || arranged.children[0].rect.height != 11 ||
        arranged.children[1].id != second || arranged.children[1].rect.x != 12 ||
        arranged.children[1].rect.y != 40 || arranged.children[1].rect.width != 34 ||
        arranged.children[1].rect.height != 13) return 6;
    const auto clipped = ui::arrangeVerticalLayout(form, layout, {0, 0, 15, 25}, metrics);
    if (!clipped.overflow || clipped.children[0].rect.width != 9 || clipped.children[0].rect.height != 11 ||
        clipped.children[1].rect.y != 20 || clipped.children[1].rect.width != 9 ||
        clipped.children[1].rect.height != 0) return 7;
    const auto negative = ui::arrangeVerticalLayout(form, layout, {0, 0, -1, -1}, metrics);
    if (!negative.overflow || negative.children[0].rect.width != 0 || negative.children[0].rect.height != 0 ||
        negative.children[1].rect.width != 0 || negative.children[1].rect.height != 0) return 8;
    try { ui::arrangeVerticalLayout(form, first, {}, metrics); return 9; }
    catch (const std::invalid_argument&) {}
    try { ui::arrangeVerticalLayout(form, layout, {0, 0, std::numeric_limits<float>::infinity(), 1}, metrics); return 10; }
    catch (const std::invalid_argument&) {}
    ui::Form nested("nested-root");
    const auto column = nested.addVerticalLayout(nested.root(), "column", {1, 1, 1, 1}, 2);
    const auto top = nested.addLabel(column, "top", "top");
    const auto row = nested.addHorizontalLayout(column, "row", {2, 2, 2, 2}, 3);
    const auto left = nested.addLabel(row, "left", "left");
    const auto right = nested.addLabel(row, "right", "right");
    const auto nestedMetrics = [=](ui::WidgetId id) -> ui::Size {
        if (id == top) return {10, 4};
        if (id == left) return {5, 6};
        if (id == right) return {7, 8};
        throw std::invalid_argument("unexpected label");
    };
    const auto rowSize = ui::measureLayout(nested, row, nestedMetrics);
    const auto columnSize = ui::measureLayout(nested, column, nestedMetrics);
    if (rowSize.width != 19 || rowSize.height != 12 || columnSize.width != 21 || columnSize.height != 20) return 11;
    try { ui::measureLayout(nested, top, nestedMetrics); return 12; }
    catch (const std::invalid_argument&) {}
    try { ui::measureLayout(nested, column, [](ui::WidgetId) { return ui::Size{0, -1}; }); return 13; }
    catch (const std::invalid_argument&) {}
    return 0;
}
