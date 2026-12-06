#include <ui/Theme.hpp>

namespace
{
    void apply(ui::Style& style, const ui::StyleOverride& override)
    {
        if (override.foreground) style.foreground = *override.foreground;
        if (override.background) style.background = *override.background;
        if (override.hovered) style.hovered = *override.hovered;
        if (override.active) style.active = *override.active;
        if (override.borderColor) style.borderColor = *override.borderColor;
        if (override.borderWidth) style.borderWidth = *override.borderWidth;
        if (override.containerBackground) style.containerBackground = override.containerBackground;
        if (override.framePadding) style.framePadding = *override.framePadding;
        if (override.rounding) style.rounding = *override.rounding;
    }
}

namespace ui
{
    Style Theme::resolve(WidgetType type, const std::vector<std::string>& classNames,
                         const StyleOverride& widgetOverride) const
    {
        Style style = defaults;
        if (const auto it = types.find(type); it != types.end()) apply(style, it->second);
        for (const auto& name : classNames)
            if (const auto it = classes.find(name); it != classes.end()) apply(style, it->second);
        apply(style, widgetOverride);
        return style;
    }
}
