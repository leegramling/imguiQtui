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

    struct SizeMeasurement
    {
        Size minimum;
        Size preferred;
    };

    using LeafMetrics = std::function<Size(WidgetId)>;

    struct Rect
    {
        float x = 0;
        float y = 0;
        float width = 0;
        float height = 0;
    };

    struct PositionedWidget
    {
        WidgetId id;
        Rect rect;
    };

    struct LayoutResult
    {
        std::vector<PositionedWidget> children;
        bool overflow = false;
    };

    // Measures a vertical layout of labels; metrics must be finite and nonnegative.
    Size measureVerticalLayout(const Form& form, WidgetId layout, const LeafMetrics& metrics);

    // Measures nested horizontal/vertical layouts and single-child containers bottom-up.
    Size measureLayout(const Form& form, WidgetId layout, const LeafMetrics& metrics);

    // Measures constrained minimum and preferred dimensions bottom-up.
    SizeMeasurement measureConstrainedLayout(const Form& form, WidgetId layout, const LeafMetrics& metrics);

    // Child rectangles are clipped to the content area; negative bounds are clamped to zero.
    LayoutResult arrangeVerticalLayout(const Form& form, WidgetId layout, Rect bounds, const LeafMetrics& metrics);

    // Returns descendants in traversal order, including nested layout and container rectangles.
    LayoutResult arrangeLayout(const Form& form, WidgetId layout, Rect bounds, const LeafMetrics& metrics);
}
