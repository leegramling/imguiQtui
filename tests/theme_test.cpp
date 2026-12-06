#include <ui/Theme.hpp>
#include <ui/Form.hpp>
#include <stdexcept>

int main()
{
    const auto lightTheme = ui::Theme::light();
    const auto darkTheme = ui::Theme::dark();
    if (lightTheme.name != "light" || darkTheme.name != "dark" ||
        !(lightTheme.palette.text == lightTheme.defaults.foreground) ||
        !(darkTheme.palette.disabledText == darkTheme.defaults.disabledForeground) ||
        lightTheme.palette.windowBackground == darkTheme.palette.windowBackground ||
        lightTheme.types.at(ui::WidgetType::Button).borderWidth != 1.0f ||
        darkTheme.types.at(ui::WidgetType::Button).borderWidth != 1.0f ||
        !(lightTheme.defaults.selected == lightTheme.palette.selection) ||
        !(darkTheme.types.at(ui::WidgetType::Button).selected == darkTheme.palette.selection) ||
        lightTheme.palette.border.r >= lightTheme.palette.surfaceBackground.r ||
        lightTheme.palette.border.g >= lightTheme.palette.surfaceBackground.g ||
        lightTheme.palette.border.b >= lightTheme.palette.surfaceBackground.b) return 10;

    ui::Theme theme;
    const ui::Color base{0.1f, 0.2f, 0.3f, 1};
    const ui::Color type{0.2f, 0.3f, 0.4f, 1};
    const ui::Color first{0.3f, 0.4f, 0.5f, 1};
    const ui::Color second{0.4f, 0.5f, 0.6f, 1};
    const ui::Color widget{0.5f, 0.6f, 0.7f, 1};
    theme.defaults.foreground = base;
    const ui::Color disabledBase{0.11f, 0.12f, 0.13f, 1};
    const ui::Color disabledType{0.21f, 0.22f, 0.23f, 1};
    const ui::Color disabledClass{0.31f, 0.32f, 0.33f, 1};
    theme.defaults.disabledForeground = disabledBase;
    theme.defaults.rounding = 1;
    theme.types[ui::WidgetType::Button].foreground = type;
    theme.types[ui::WidgetType::Button].disabledForeground = disabledType;
    theme.types[ui::WidgetType::Button].framePadding = ui::Padding{5, 6};
    theme.classes["first"].foreground = first;
    theme.classes["first"].rounding = 2;
    theme.classes["second"].foreground = second;
    theme.classes["second"].hovered = widget;
    theme.classes["second"].disabledForeground = disabledClass;

    if (!(theme.resolve(ui::WidgetType::Label).foreground == base)) return 1;
    const auto typed = theme.resolve(ui::WidgetType::Button);
    if (!(typed.foreground == type) || !(typed.framePadding == ui::Padding{5, 6}) || typed.rounding != 1) return 2;
    const auto classes = theme.resolve(ui::WidgetType::Button, {"first", "unknown", "second"});
    if (!(classes.foreground == second) || !(classes.hovered == widget) || !(classes.disabledForeground == disabledClass) ||
        !(classes.framePadding == ui::Padding{5, 6}) || classes.rounding != 2) return 3;
    ui::StyleOverride individual;
    individual.foreground = widget;
    individual.disabledForeground = base;
    individual.rounding = 0;
    const auto resolved = theme.resolve(ui::WidgetType::Button, {"first", "second"}, individual);
    if (!(resolved.foreground == widget) || !(resolved.disabledForeground == base) || resolved.rounding != 0 ||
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
