#pragma once

#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace ui
{
    struct Color
    {
        float r, g, b, a;
        bool operator==(const Color&) const = default;
    };

    struct Padding
    {
        float x, y;
        bool operator==(const Padding&) const = default;
    };

    struct ThemePalette
    {
        Color windowBackground{0.05f, 0.06f, 0.09f, 1};
        Color surfaceBackground{0.09f, 0.11f, 0.16f, 1};
        Color text{0.90f, 0.92f, 0.96f, 1};
        Color mutedText{0.62f, 0.67f, 0.76f, 1};
        Color border{0.24f, 0.28f, 0.36f, 1};
        Color accent{0.34f, 0.52f, 0.92f, 1};
        Color selection{0.18f, 0.28f, 0.48f, 1};
        Color hover{0.16f, 0.20f, 0.29f, 1};
        Color active{0.22f, 0.30f, 0.45f, 1};
        Color disabledText{0.43f, 0.47f, 0.55f, 1};
        Color disabledSurface{0.11f, 0.13f, 0.18f, 1};
        bool operator==(const ThemePalette&) const = default;
    };

    struct Style
    {
        Color foreground{1, 1, 1, 1};
        Color background{0.2f, 0.2f, 0.2f, 1};
        Color hovered{0.3f, 0.3f, 0.3f, 1};
        Color active{0.4f, 0.4f, 0.4f, 1};
        Color selected{0.3f, 0.4f, 0.6f, 1};
        Color disabledForeground{0.55f, 0.55f, 0.55f, 1};
        Color disabledBackground{0.25f, 0.25f, 0.25f, 1};
        Color borderColor{0, 0, 0, 0};
        float borderWidth = 0;
        std::optional<Color> containerBackground;
        Padding framePadding{4, 3};
        float rounding = 0;
    };

    struct StyleOverride
    {
        std::optional<Color> foreground, background, hovered, active, selected;
        std::optional<Color> disabledForeground, disabledBackground;
        std::optional<Color> borderColor, containerBackground;
        std::optional<float> borderWidth;
        std::optional<Padding> framePadding;
        std::optional<float> rounding;
    };

    enum class WidgetType { Container, GroupBox, Label, Button, TextInput, ComboBox, SpinBox, DoubleSpinBox, Slider, ProgressBar, Checkbox, Spacer, Row, Column, MenuBar, Menu, StatusBar };

    struct Theme
    {
        std::string name = "default";
        ThemePalette palette;
        Style defaults;
        std::unordered_map<WidgetType, StyleOverride> types;
        std::unordered_map<std::string, StyleOverride> classes;

        static Theme light();
        static Theme dark();

        // Unknown classes have no effect; later classes override earlier ones.
        Style resolve(WidgetType type, const std::vector<std::string>& classNames = {},
                      const StyleOverride& widgetOverride = {}) const;
    };
}
