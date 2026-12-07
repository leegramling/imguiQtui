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
    ui::Form progressForm("progress-root");
    const auto progressColumn = progressForm.addVerticalLayout(progressForm.root(), "progressColumn", {}, 4);
    const auto progressBar = progressForm.addProgressBar(progressColumn, "loadProgress", 25, 0, 100);
    const auto progressMetrics = [progressBar](ui::WidgetId id) -> ui::Size {
        if (id == progressBar) return {120, 16};
        throw std::invalid_argument("unexpected progress widget");
    };
    const auto progressSize = ui::measureLayout(progressForm, progressColumn, progressMetrics);
    const auto progressConstrained = ui::measureConstrainedLayout(progressForm, progressColumn, progressMetrics);
    const auto progressArrangement = ui::arrangeLayout(progressForm, progressColumn, {0, 0, 200, 40}, progressMetrics);
    if (progressSize.width != 120 || progressSize.height != 16 || progressConstrained.preferred.width != 120 ||
        progressConstrained.preferred.height != 16 || progressArrangement.overflow || progressArrangement.children.size() != 1 ||
        progressArrangement.children.front().id != progressBar || progressArrangement.children.front().rect.width != 200 ||
        progressArrangement.children.front().rect.height != 16) return 16;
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
    const auto tree = ui::arrangeLayout(nested, column, {0, 0, 30, 25}, nestedMetrics);
    if (tree.overflow || tree.children.size() != 4 || tree.children[0].id != top ||
        tree.children[0].rect.x != 1 || tree.children[0].rect.y != 1 ||
        tree.children[0].rect.width != 28 || tree.children[0].rect.height != 4 ||
        tree.children[1].id != row || tree.children[1].rect.x != 1 || tree.children[1].rect.y != 7 ||
        tree.children[1].rect.width != 28 || tree.children[1].rect.height != 12 ||
        tree.children[2].id != left || tree.children[2].rect.x != 3 || tree.children[2].rect.y != 9 ||
        tree.children[2].rect.width != 5 || tree.children[2].rect.height != 8 ||
        tree.children[3].id != right || tree.children[3].rect.x != 11 || tree.children[3].rect.y != 9 ||
        tree.children[3].rect.width != 7 || tree.children[3].rect.height != 8) return 14;
    const auto resized = ui::arrangeLayout(nested, column, {0, 0, 40, 30}, nestedMetrics);
    if (resized.overflow || resized.children[0].rect.width != 38 || resized.children[1].rect.width != 38 ||
        resized.children[2].rect.x != 3 || resized.children[3].rect.x != 11) return 15;
    const auto small = ui::arrangeLayout(nested, column, {0, 0, 15, 12}, nestedMetrics);
    if (!small.overflow || small.children.size() != 4 || small.children[1].rect.height != 4 ||
        small.children[2].rect.height != 0 || small.children[3].rect.height != 0) return 16;
    try { ui::arrangeLayout(nested, top, {}, nestedMetrics); return 17; }
    catch (const std::invalid_argument&) {}
    ui::Form buttons("buttons");
    const auto buttonRow = buttons.addHorizontalLayout(buttons.root(), "row", {}, 2);
    const auto buttonA = buttons.addButton(buttonRow, "a", "Apply");
    const auto buttonB = buttons.addButton(buttonRow, "b", "Apply");
    const auto buttonMetrics = [](ui::WidgetId) { return ui::Size{12, 8}; };
    const auto buttonLayout = ui::arrangeLayout(buttons, buttonRow, {0, 0, 30, 8}, buttonMetrics);
    if (buttonLayout.overflow || buttonLayout.children.size() != 2 ||
        buttonLayout.children[0].id != buttonA || buttonLayout.children[0].rect.width != 12 ||
        buttonLayout.children[1].id != buttonB || buttonLayout.children[1].rect.x != 14) return 18;
    ui::WidgetSizing leftSizing;
    leftSizing.horizontal = {2, 9, 10, ui::SizePolicy::Expanding, 1};
    nested.setSizing(left, leftSizing);
    ui::WidgetSizing rightSizing;
    rightSizing.horizontal = {2, 4, 8, ui::SizePolicy::Fixed, 0};
    nested.setSizing(right, rightSizing);
    const auto constrainedRow = ui::measureConstrainedLayout(nested, row, nestedMetrics);
    const auto constrainedColumn = ui::measureConstrainedLayout(nested, column, nestedMetrics);
    if (constrainedRow.minimum.width != 13 || constrainedRow.preferred.width != 20 ||
        constrainedRow.minimum.height != 12 || constrainedRow.preferred.height != 12 ||
        constrainedColumn.minimum.width != 15 || constrainedColumn.preferred.width != 22 ||
        constrainedColumn.minimum.height != 20 || constrainedColumn.preferred.height != 20) return 19;
    ui::WidgetSizing capped;
    capped.horizontal.maximum = 3;
    nested.setSizing(top, capped);
    const auto cappedColumn = ui::measureConstrainedLayout(nested, column, nestedMetrics);
    if (cappedColumn.minimum.width != 15 || cappedColumn.preferred.width != 22) return 20;
    ui::Form capForm("cap-root");
    const auto capRow = capForm.addHorizontalLayout(capForm.root(), "row");
    const auto capLabel = capForm.addLabel(capRow, "label", "label");
    capForm.setSizing(capLabel, capped);
    const auto capSize = ui::measureConstrainedLayout(capForm, capRow, [](ui::WidgetId) { return ui::Size{10, 4}; });
    if (capSize.minimum.width != 3 || capSize.preferred.width != 3) return 23;
    try { ui::measureConstrainedLayout(nested, top, nestedMetrics); return 21; }
    catch (const std::invalid_argument&) {}
    try { ui::measureConstrainedLayout(nested, column, [](ui::WidgetId) { return ui::Size{-1, 0}; }); return 22; }
    catch (const std::invalid_argument&) {}
    ui::Form allocation("allocation-root");
    const auto allocationRow = allocation.addHorizontalLayout(allocation.root(), "allocation-row");
    const auto a = allocation.addLabel(allocationRow, "a", "a");
    const auto b = allocation.addLabel(allocationRow, "b", "b");
    const auto fixed = allocation.addLabel(allocationRow, "fixed", "fixed");
    ui::WidgetSizing aSizing, bSizing, fixedSizing;
    aSizing.horizontal = {5, 10, 20, ui::SizePolicy::Expanding, 1};
    bSizing.horizontal = {5, 10, 100, ui::SizePolicy::Expanding, 2};
    fixedSizing.horizontal = {10, 10, 10, ui::SizePolicy::Fixed, 0};
    fixedSizing.vertical = {4, 4, 4, ui::SizePolicy::Fixed, 0};
    allocation.setSizing(a, aSizing); allocation.setSizing(b, bSizing); allocation.setSizing(fixed, fixedSizing);
    const auto simpleMetrics = [](ui::WidgetId) { return ui::Size{10, 4}; };
    const auto width45 = ui::arrangeLayout(allocation, allocationRow, {0, 0, 45, 12}, simpleMetrics);
    if (width45.overflow || width45.children[0].rect.width != 15 || width45.children[1].rect.width != 20 ||
        width45.children[2].rect.width != 10 || width45.children[2].rect.height != 4) return 24;
    const auto width90 = ui::arrangeLayout(allocation, allocationRow, {0, 0, 90, 12}, simpleMetrics);
    if (width90.overflow || width90.children[0].rect.width != 20 || width90.children[1].rect.width != 60 ||
        width90.children[2].rect.width != 10) return 25;
    const auto width25 = ui::arrangeLayout(allocation, allocationRow, {0, 0, 25, 12}, simpleMetrics);
    if (width25.overflow || width25.children[0].rect.width != 7.5f || width25.children[1].rect.width != 7.5f ||
        width25.children[2].rect.width != 10) return 26;
    const auto width15 = ui::arrangeLayout(allocation, allocationRow, {0, 0, 15, 12}, simpleMetrics);
    if (!width15.overflow || width15.children[0].rect.width != 5 || width15.children[1].rect.width != 5 ||
        width15.children[2].rect.width != 5) return 27;
    ui::Form spacerForm("spacer-root");
    const auto spacerRow = spacerForm.addHorizontalLayout(spacerForm.root(), "row");
    const auto before = spacerForm.addButton(spacerRow, "before", "Before");
    const auto spacerId = spacerForm.addSpacer(spacerRow, "gap", {ui::Orientation::Horizontal, 5, 0, ui::SizePolicy::Expanding});
    const auto after = spacerForm.addButton(spacerRow, "after", "After");
    const auto spacerMetrics = [](ui::WidgetId) { return ui::Size{10, 8}; };
    const auto spacerSize = ui::measureConstrainedLayout(spacerForm, spacerRow, spacerMetrics);
    const auto spacerLayout = ui::arrangeLayout(spacerForm, spacerRow, {0, 0, 100, 20}, spacerMetrics);
    if (spacerSize.minimum.width != 25 || spacerLayout.overflow || spacerLayout.children.size() != 3 ||
        spacerLayout.children[0].id != before || spacerLayout.children[1].id != spacerId ||
        spacerLayout.children[1].rect.width != 80 || spacerLayout.children[2].id != after ||
        spacerLayout.children[2].rect.x != 90) return 28;
    ui::Form crossForm("cross-root");
    const auto crossRow = crossForm.addHorizontalLayout(crossForm.root(), "row");
    const auto crossGap = crossForm.addSpacer(crossRow, "verticalGap", {ui::Orientation::Vertical, 4, 8, ui::SizePolicy::Expanding});
    const auto crossButton = crossForm.addButton(crossRow, "button", "Button");
    const auto crossLayout = ui::arrangeLayout(crossForm, crossRow, {0, 0, 100, 20}, spacerMetrics);
    if (crossLayout.overflow || crossLayout.children[0].id != crossGap || crossLayout.children[0].rect.width != 4 ||
        crossLayout.children[0].rect.height != 20 || crossLayout.children[1].id != crossButton ||
        crossLayout.children[1].rect.x != 4) return 29;
    ui::Form fixedForm("fixed-root");
    const auto fixedRow = fixedForm.addHorizontalLayout(fixedForm.root(), "row");
    fixedForm.addSpacer(fixedRow, "fixedGap", {ui::Orientation::Horizontal, 7, 1, ui::SizePolicy::Fixed});
    const auto fixedLayout = ui::arrangeLayout(fixedForm, fixedRow, {0, 0, 100, 20}, spacerMetrics);
    if (fixedLayout.overflow || fixedLayout.children[0].rect.width != 7 || fixedLayout.children[0].rect.height != 1) return 30;
    ui::Form containers("container-root");
    const auto outer = containers.addVerticalLayout(containers.root(), "outer");
    const auto panel = containers.addContainer(outer, "panel");
    const auto inner = containers.addHorizontalLayout(panel, "inner");
    const auto innerInput = containers.addTextInput(inner, "innerInput");
    const auto sibling = containers.addTextInput(outer, "sibling");
    ui::WidgetSizing panelSizing;
    panelSizing.horizontal.minimum = 30;
    panelSizing.vertical.minimum = 20;
    containers.setSizing(panel, panelSizing);
    const auto containerMetrics = [](ui::WidgetId) { return ui::Size{15, 10}; };
    const auto containerMeasure = ui::measureConstrainedLayout(containers, outer, containerMetrics);
    const auto containerLayout = ui::arrangeLayout(containers, outer, {0, 0, 100, 50}, containerMetrics);
    if (containerMeasure.minimum.width != 30 || containerMeasure.minimum.height != 30 || containerLayout.overflow ||
        containerLayout.children.size() != 4 || containerLayout.children[0].id != panel ||
        containerLayout.children[0].rect.width != 100 || containerLayout.children[0].rect.height != 20 ||
        containerLayout.children[1].id != inner || containerLayout.children[1].rect.width != 100 ||
        containerLayout.children[2].id != innerInput || containerLayout.children[2].rect.width != 15 ||
        containerLayout.children[3].id != sibling || containerLayout.children[3].rect.y != 20) return 31;
    panelSizing.horizontal.maximum = 40;
    containers.setSizing(panel, panelSizing);
    const auto cappedPanel = ui::arrangeLayout(containers, outer, {0, 0, 100, 50}, containerMetrics);
    if (cappedPanel.overflow || cappedPanel.children[0].rect.width != 40 || cappedPanel.children[1].rect.width != 40) return 32;
    const auto clippedContainer = ui::arrangeLayout(containers, outer, {0, 0, 20, 15}, containerMetrics);
    if (!clippedContainer.overflow || clippedContainer.children[0].rect.width != 20 ||
        clippedContainer.children[0].rect.height != 15 || clippedContainer.children[3].rect.height != 0) return 33;
    const auto resizedContainer = ui::arrangeLayout(containers, outer, {0, 0, 35, 60}, containerMetrics);
    if (resizedContainer.overflow || resizedContainer.children[0].rect.width != 35 || resizedContainer.children[3].rect.y != 20) return 34;
    return 0;
}
