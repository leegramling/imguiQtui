#include <ui/Theme.hpp>

#include <utility>

namespace
{
    void apply(ui::Style& style, const ui::StyleOverride& override)
    {
        if (override.foreground) style.foreground = *override.foreground;
        if (override.background) style.background = *override.background;
        if (override.hovered) style.hovered = *override.hovered;
        if (override.active) style.active = *override.active;
        if (override.selected) style.selected = *override.selected;
        if (override.disabledForeground) style.disabledForeground = *override.disabledForeground;
        if (override.disabledBackground) style.disabledBackground = *override.disabledBackground;
        if (override.borderColor) style.borderColor = *override.borderColor;
        if (override.borderWidth) style.borderWidth = *override.borderWidth;
        if (override.containerBackground) style.containerBackground = override.containerBackground;
        if (override.framePadding) style.framePadding = *override.framePadding;
        if (override.rounding) style.rounding = *override.rounding;
    }
}

namespace ui
{
    namespace
    {
        Theme paletteTheme(std::string name, ThemePalette palette)
        {
            Theme theme;
            theme.name = std::move(name);
            theme.palette = palette;
            theme.defaults.foreground = palette.text;
            theme.defaults.background = palette.surfaceBackground;
            theme.defaults.hovered = palette.hover;
            theme.defaults.active = palette.active;
            theme.defaults.selected = palette.selection;
            theme.defaults.disabledForeground = palette.disabledText;
            theme.defaults.disabledBackground = palette.disabledSurface;
            theme.defaults.borderColor = palette.border;
            theme.defaults.borderWidth = 1.0f;
            theme.defaults.containerBackground = palette.windowBackground;
            theme.defaults.framePadding = {6.0f, 4.0f};
            theme.defaults.rounding = 4.0f;

            for (const auto type : {WidgetType::Button, WidgetType::TextInput, WidgetType::ComboBox,
                                    WidgetType::SpinBox, WidgetType::DoubleSpinBox, WidgetType::Slider,
                                    WidgetType::Checkbox})
            {
                auto& style = theme.types[type];
                style.foreground = palette.text;
                style.background = palette.surfaceBackground;
                style.hovered = palette.hover;
                style.active = palette.active;
                style.selected = palette.selection;
                style.disabledForeground = palette.disabledText;
                style.disabledBackground = palette.disabledSurface;
                style.borderColor = palette.border;
                style.borderWidth = 1.0f;
                style.rounding = 4.0f;
            }
            theme.types[WidgetType::Label].foreground = palette.text;
            theme.types[WidgetType::GroupBox].foreground = palette.text;
            theme.types[WidgetType::GroupBox].borderColor = palette.border;
            theme.types[WidgetType::GroupBox].borderWidth = 1.0f;
            theme.types[WidgetType::GroupBox].containerBackground = palette.windowBackground;
            theme.types[WidgetType::Container].containerBackground = palette.windowBackground;
            theme.types[WidgetType::MenuBar].background = palette.surfaceBackground;
            theme.types[WidgetType::MenuBar].borderColor = palette.border;
            theme.types[WidgetType::MenuBar].borderWidth = 1.0f;
            theme.types[WidgetType::MenuBar].hovered = palette.hover;
            theme.types[WidgetType::MenuBar].active = palette.selection;
            theme.types[WidgetType::Menu].foreground = palette.text;
            theme.types[WidgetType::Menu].hovered = palette.hover;
            theme.types[WidgetType::Menu].active = palette.selection;
            theme.types[WidgetType::StatusBar].foreground = palette.mutedText;
            theme.types[WidgetType::StatusBar].background = palette.surfaceBackground;
            theme.types[WidgetType::StatusBar].borderColor = palette.border;
            theme.types[WidgetType::StatusBar].borderWidth = 1.0f;
            theme.types[WidgetType::StatusBar].containerBackground = palette.surfaceBackground;
            theme.types[WidgetType::ProgressBar].background = palette.surfaceBackground;
            theme.types[WidgetType::ProgressBar].selected = palette.accent;
            theme.types[WidgetType::ProgressBar].borderColor = palette.border;
            theme.types[WidgetType::ProgressBar].borderWidth = 1.0f;
            return theme;
        }
    }

    Theme Theme::light()
    {
        return paletteTheme("light", {
            {0.96f, 0.97f, 0.99f, 1}, {1.0f, 1.0f, 1.0f, 1},
            {0.10f, 0.14f, 0.22f, 1}, {0.34f, 0.40f, 0.50f, 1},
            {0.56f, 0.62f, 0.71f, 1}, {0.13f, 0.36f, 0.80f, 1},
            {0.84f, 0.90f, 0.99f, 1}, {0.91f, 0.94f, 0.98f, 1},
            {0.78f, 0.85f, 0.96f, 1}, {0.53f, 0.58f, 0.66f, 1},
            {0.91f, 0.93f, 0.96f, 1}});
    }

    Theme Theme::dark()
    {
        return paletteTheme("dark", {
            // Deep blue-gray slate palette with brighter text and borders for contrast.
            {0.105f, 0.137f, 0.169f, 1}, {0.141f, 0.184f, 0.224f, 1},
            {0.902f, 0.925f, 0.949f, 1}, {0.690f, 0.745f, 0.788f, 1},
            {0.365f, 0.463f, 0.529f, 1}, {0.361f, 0.749f, 0.902f, 1},
            {0.184f, 0.329f, 0.412f, 1}, {0.161f, 0.235f, 0.290f, 1},
            {0.224f, 0.337f, 0.404f, 1}, {0.490f, 0.557f, 0.604f, 1},
            {0.094f, 0.129f, 0.161f, 1}});
    }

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
