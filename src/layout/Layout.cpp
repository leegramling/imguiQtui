#include <ui/Layout.hpp>

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace ui
{
    Size measureVerticalLayout(const Form& form, WidgetId id, const LeafMetrics& metrics)
    {
        const auto* layout = std::get_if<VerticalLayout>(&form.widget(id).value);
        if (!layout) throw std::invalid_argument("widget is not a vertical layout");
        if (!metrics) throw std::invalid_argument("leaf metrics are required");

        Size result{static_cast<float>(layout->margins.left) + layout->margins.right,
                    static_cast<float>(layout->margins.top) + layout->margins.bottom};
        float widest = 0;
        bool first = true;
        for (const WidgetId child : layout->children)
        {
            if (!std::holds_alternative<Label>(form.widget(child).value))
                throw std::invalid_argument("vertical measurement supports label children only");
            const Size size = metrics(child);
            if (!std::isfinite(size.width) || !std::isfinite(size.height) || size.width < 0 || size.height < 0)
                throw std::invalid_argument("leaf metrics must be finite and nonnegative");
            widest = std::max(widest, size.width);
            if (!first) result.height += layout->spacing;
            result.height += size.height;
            first = false;
        }
        result.width += widest;
        if (!std::isfinite(result.width) || !std::isfinite(result.height))
            throw std::overflow_error("layout measurement overflow");
        return result;
    }

    LayoutResult arrangeVerticalLayout(const Form& form, WidgetId id, Rect bounds, const LeafMetrics& metrics)
    {
        if (!std::isfinite(bounds.x) || !std::isfinite(bounds.y) ||
            !std::isfinite(bounds.width) || !std::isfinite(bounds.height))
            throw std::invalid_argument("layout bounds must be finite");
        bounds.width = std::max(0.0f, bounds.width);
        bounds.height = std::max(0.0f, bounds.height);
        if (!metrics) throw std::invalid_argument("leaf metrics are required");
        std::vector<Size> sizes;
        const auto measured = measureVerticalLayout(form, id, [&](WidgetId child) {
            const Size size = metrics(child);
            sizes.push_back(size);
            return size;
        });
        const auto& layout = std::get<VerticalLayout>(form.widget(id).value);

        LayoutResult result;
        result.overflow = measured.width > bounds.width || measured.height > bounds.height;
        const float left = std::min(bounds.width, static_cast<float>(layout.margins.left));
        const float top = std::min(bounds.height, static_cast<float>(layout.margins.top));
        const float right = std::max(left, bounds.width - static_cast<float>(layout.margins.right));
        const float bottom = std::max(top, bounds.height - static_cast<float>(layout.margins.bottom));
        float y = top;
        for (std::size_t index = 0; index < layout.children.size(); ++index)
        {
            const float clippedY = std::min(y, bottom);
            const float height = std::min(sizes[index].height, bottom - clippedY);
            result.children.push_back({layout.children[index], {bounds.x + left, bounds.y + clippedY, right - left, height}});
            y = clippedY + height;
            if (index + 1 < layout.children.size()) y = std::min(bottom, y + static_cast<float>(layout.spacing));
        }
        return result;
    }
}
