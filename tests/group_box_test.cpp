#include <ui/Form.hpp>
#include <ui/Layout.hpp>

#include <algorithm>
#include <stdexcept>
#include <vector>

int main()
{
    ui::Form form("root");
    const auto group = form.addGroupBox(form.root(), "settingsGroup", "Settings");
    const auto layout = form.addVerticalLayout(group, "settingsLayout");
    const auto label = form.addLabel(layout, "nameLabel", "Name");
    const auto button = form.addButton(layout, "applyButton", "Apply");

    const auto& rootChildren = std::get<ui::Container>(form.widget(form.root()).value).children;
    const auto& groupValue = std::get<ui::GroupBox>(form.widget(group).value);
    const auto& layoutChildren = std::get<ui::VerticalLayout>(form.widget(layout).value).children;
    if (rootChildren != std::vector<ui::WidgetId>{group} || groupValue.title != "Settings" ||
        groupValue.children != std::vector<ui::WidgetId>{layout} ||
        layoutChildren != std::vector<ui::WidgetId>{label, button} ||
        form.widget(layout).parent != group || form.find("settingsGroup") != group)
        return 1;

    form.setEnabled(group, false);
    if (form.isEnabled(group) || form.isEnabled(layout) || form.isEnabled(label) || form.isEnabled(button)) return 2;
    form.setEnabled(group, true);
    if (!form.isEnabled(label) || !form.isEnabled(button)) return 3;

    try { form.addGroupBox(999, "invalidParent", "Invalid"); return 4; }
    catch (const std::out_of_range&) {}
    try { form.addLabel(label, "invalidChild", "Invalid"); return 5; }
    catch (const std::invalid_argument&) {}
    try { form.addGroupBox(form.root(), "settingsGroup", "Duplicate"); return 6; }
    catch (const std::invalid_argument&) {}

    const auto metrics = [=](ui::WidgetId id) -> ui::Size {
        if (id == label) return {40, 12};
        if (id == button) return {64, 20};
        throw std::invalid_argument("unexpected widget");
    };
    const auto measured = ui::measureConstrainedLayout(form, group, metrics);
    const auto arranged = ui::arrangeLayout(form, group, {0, 0, 140, 110}, metrics);
    if (measured.preferred.width != 112 || measured.preferred.height != 70 || arranged.overflow ||
        arranged.children.size() != 3 || arranged.children[0].id != layout ||
        arranged.children[0].rect.x != 24 || arranged.children[0].rect.y != 24 ||
        arranged.children[0].rect.width != 92 || arranged.children[0].rect.height != 78 ||
        arranged.children[1].id != label || arranged.children[1].rect.x != 24 || arranged.children[1].rect.y != 24 ||
        arranged.children[2].id != button || arranged.children[2].rect.x != 24 || arranged.children[2].rect.y != 42)
        return 7;
    const auto clipped = ui::arrangeLayout(form, group, {0, 0, 20, 20}, metrics);
    if (!clipped.overflow || clipped.children.size() != 3) return 8;
    for (const auto& child : clipped.children)
        if (child.rect.width < 0 || child.rect.height < 0 || child.rect.x < 0 || child.rect.y < 0 ||
            child.rect.x + child.rect.width > 20 || child.rect.y + child.rect.height > 20)
            return 9;
    const auto explicitGroup = form.addGroupBox(form.root(), "explicitSpacingGroup", "Explicit");
    const auto explicitLayout = form.addVerticalLayout(explicitGroup, "explicitSpacingLayout", {}, 10);
    const auto explicitFirst = form.addLabel(explicitLayout, "explicitFirst", "First");
    const auto explicitSecond = form.addLabel(explicitLayout, "explicitSecond", "Second");
    const auto explicitMetrics = [=](ui::WidgetId id) -> ui::Size {
        if (id == explicitFirst || id == explicitSecond) return {20, 10};
        throw std::invalid_argument("unexpected widget");
    };
    const auto explicitArrangement = ui::arrangeLayout(form, explicitGroup, {0, 0, 100, 100}, explicitMetrics);
    if (explicitArrangement.children.size() != 3 || explicitArrangement.children[1].rect.y != 24 ||
        explicitArrangement.children[2].rect.y != 44) return 10;

    ui::Form page("page");
    const auto pageLayout = page.addVerticalLayout(page.root(), "pageLayout");
    const auto firstGroup = page.addGroupBox(pageLayout, "firstGroup", "First");
    const auto firstGroupLayout = page.addVerticalLayout(firstGroup, "firstGroupLayout");
    const auto firstGroupLabel = page.addLabel(firstGroupLayout, "firstGroupLabel", "First content");
    const auto lastGroup = page.addGroupBox(pageLayout, "lastGroup", "Last");
    const auto lastGroupLayout = page.addVerticalLayout(lastGroup, "lastGroupLayout");
    const auto lastGroupLabel = page.addLabel(lastGroupLayout, "lastGroupLabel", "Last content");
    const auto pageMetrics = [=](ui::WidgetId id) -> ui::Size {
        if (id == firstGroupLabel || id == lastGroupLabel) return {80, 12};
        throw std::invalid_argument("unexpected widget");
    };
    const auto pageArrangement = ui::arrangeLayout(page, pageLayout, {0, 0, 200, 200}, pageMetrics);
    const auto firstPosition = std::find_if(pageArrangement.children.begin(), pageArrangement.children.end(),
        [=](const ui::PositionedWidget& child) { return child.id == firstGroup; });
    const auto lastPosition = std::find_if(pageArrangement.children.begin(), pageArrangement.children.end(),
        [=](const ui::PositionedWidget& child) { return child.id == lastGroup; });
    if (pageArrangement.overflow || firstPosition == pageArrangement.children.end() ||
        lastPosition == pageArrangement.children.end() || firstPosition->rect.height != 94 ||
        lastPosition->rect.y != 94 || lastPosition->rect.y + lastPosition->rect.height != 188) return 11;
    return 0;
}
