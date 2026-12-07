#include <ui/Form.hpp>
#include <ui/Layout.hpp>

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
    const auto arranged = ui::arrangeLayout(form, group, {0, 0, 100, 40}, metrics);
    if (measured.preferred.width != 64 || measured.preferred.height != 32 || arranged.overflow ||
        arranged.children.size() != 3 || arranged.children[0].id != layout ||
        arranged.children[1].id != label || arranged.children[2].id != button)
        return 7;
    return 0;
}
