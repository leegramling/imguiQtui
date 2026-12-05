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
}
