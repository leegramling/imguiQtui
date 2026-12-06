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

    struct Style
    {
        Color foreground{1, 1, 1, 1};
        Color background{0.2f, 0.2f, 0.2f, 1};
        Color hovered{0.3f, 0.3f, 0.3f, 1};
        Color active{0.4f, 0.4f, 0.4f, 1};
        Color borderColor{0, 0, 0, 0};
        float borderWidth = 0;
        std::optional<Color> containerBackground;
        Padding framePadding{4, 3};
        float rounding = 0;
    };

    struct StyleOverride
    {
        std::optional<Color> foreground, background, hovered, active;
        std::optional<Color> borderColor, containerBackground;
        std::optional<float> borderWidth;
        std::optional<Padding> framePadding;
        std::optional<float> rounding;
    };

    enum class WidgetType { Container, Label, Button, TextInput, ComboBox, SpinBox, DoubleSpinBox, Slider, Checkbox, Spacer, Row, Column };

    struct Theme
    {
        Style defaults;
        std::unordered_map<WidgetType, StyleOverride> types;
        std::unordered_map<std::string, StyleOverride> classes;

        // Unknown classes have no effect; later classes override earlier ones.
        Style resolve(WidgetType type, const std::vector<std::string>& classNames = {},
                      const StyleOverride& widgetOverride = {}) const;
    };
}
