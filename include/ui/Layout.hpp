#pragma once

#include <ui/Form.hpp>

#include <functional>

namespace ui
{
    struct Size
    {
        float width = 0;
        float height = 0;
    };

    using LeafMetrics = std::function<Size(WidgetId)>;

    // Measures a vertical layout of labels; metrics must be finite and nonnegative.
    Size measureVerticalLayout(const Form& form, WidgetId layout, const LeafMetrics& metrics);
}
