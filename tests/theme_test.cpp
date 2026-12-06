#include <ui/Theme.hpp>
#include <ui/Form.hpp>
#include <stdexcept>

int main()
{
    ui::Theme theme;
    const ui::Color base{0.1f, 0.2f, 0.3f, 1};
    const ui::Color type{0.2f, 0.3f, 0.4f, 1};
    const ui::Color first{0.3f, 0.4f, 0.5f, 1};
    const ui::Color second{0.4f, 0.5f, 0.6f, 1};
    const ui::Color widget{0.5f, 0.6f, 0.7f, 1};
    theme.defaults.foreground = base;
    theme.defaults.rounding = 1;
    theme.types[ui::WidgetType::Button].foreground = type;
    theme.types[ui::WidgetType::Button].framePadding = ui::Padding{5, 6};
    theme.classes["first"].foreground = first;
    theme.classes["first"].rounding = 2;
    theme.classes["second"].foreground = second;
    theme.classes["second"].hovered = widget;

    if (!(theme.resolve(ui::WidgetType::Label).foreground == base)) return 1;
    const auto typed = theme.resolve(ui::WidgetType::Button);
    if (!(typed.foreground == type) || !(typed.framePadding == ui::Padding{5, 6}) || typed.rounding != 1) return 2;
    const auto classes = theme.resolve(ui::WidgetType::Button, {"first", "unknown", "second"});
    if (!(classes.foreground == second) || !(classes.hovered == widget) ||
        !(classes.framePadding == ui::Padding{5, 6}) || classes.rounding != 2) return 3;
    ui::StyleOverride individual;
    individual.foreground = widget;
    individual.rounding = 0;
    const auto resolved = theme.resolve(ui::WidgetType::Button, {"first", "second"}, individual);
    if (!(resolved.foreground == widget) || resolved.rounding != 0 ||
        !(resolved.background == theme.defaults.background) || !(resolved.active == theme.defaults.active)) return 4;
    if (!(theme.resolve(ui::WidgetType::Button, {"second", "first"}).foreground == first)) return 5;
    ui::Form form("root");
    const auto a = form.addButton(form.root(), "a", "A");
    const auto b = form.addButton(form.root(), "b", "B");
    form.addStyleClass(a, "first");
    form.addStyleClass(a, "second");
    form.setStyleOverride(a, individual);
    const auto styled = form.resolveStyle(a, theme);
    const auto sibling = form.resolveStyle(b, theme);
    if (!(styled.foreground == widget) || styled.rounding != 0 || !(sibling.foreground == type) || sibling.rounding != 1) return 6;
    form.setStyleOverride(a, {});
    if (!(form.resolveStyle(a, theme).foreground == second) || form.widget(a).styleClasses != std::vector<std::string>{"first", "second"}) return 7;
    try { form.addStyleClass(a, ""); return 8; }
    catch (const std::invalid_argument&) {}
    try { form.resolveStyle(999, theme); return 9; }
    catch (const std::out_of_range&) {}
    return 0;
}
