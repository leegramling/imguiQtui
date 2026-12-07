#include <ui/Layout.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <unordered_map>

namespace ui
{
    namespace
    {
        AxisSizing effectiveAxis(const Widget& widget, bool horizontal)
        {
            AxisSizing axis = horizontal ? widget.sizing.horizontal : widget.sizing.vertical;
            if (const auto* spacer = std::get_if<Spacer>(&widget.value))
            {
                const bool primary = (spacer->orientation == Orientation::Horizontal) == horizontal;
                axis.policy = primary ? spacer->policy : SizePolicy::Fixed;
                if (axis.policy == SizePolicy::Fixed) axis.stretch = 0;
            }
            return axis;
        }

        void constrainAxis(float& minimum, float& preferred, const AxisSizing& sizing)
        {
            const float maximum = sizing.maximum.value_or(std::numeric_limits<float>::infinity());
            minimum = std::min(sizing.minimum.value_or(minimum), maximum);
            preferred = std::clamp(sizing.preferred.value_or(preferred), minimum, maximum);
            if (sizing.policy == SizePolicy::Fixed) minimum = preferred;
        }

        SizeMeasurement measureConstrainedNode(const Form& form, WidgetId id, const LeafMetrics& metrics,
                                               std::unordered_map<WidgetId, SizeMeasurement>* cache = nullptr)
        {
            const auto& widget = form.widget(id);
            SizeMeasurement result;
            if (const auto* spacer = std::get_if<Spacer>(&widget.value))
            {
                const Size size{spacer->width, spacer->height};
                result = {size, size};
            }
            else if (const auto* container = std::get_if<Container>(&widget.value))
            {
                if (container->children.size() > 1)
                    throw std::invalid_argument("container requires at most one child layout or widget");
                if (!container->children.empty()) result = measureConstrainedNode(form, container->children.front(), metrics, cache);
            }
            else if (const auto* group = std::get_if<GroupBox>(&widget.value))
            {
                if (group->children.size() > 1)
                    throw std::invalid_argument("group box requires at most one child layout or widget");
                if (!group->children.empty()) result = measureConstrainedNode(form, group->children.front(), metrics, cache);
            }
            else if (std::holds_alternative<Label>(widget.value) || std::holds_alternative<Button>(widget.value) ||
                std::holds_alternative<TextInput>(widget.value) || std::holds_alternative<ComboBox>(widget.value) ||
                std::holds_alternative<SpinBox>(widget.value) || std::holds_alternative<DoubleSpinBox>(widget.value) ||
                std::holds_alternative<Slider>(widget.value) ||
                std::holds_alternative<ProgressBar>(widget.value) ||
                std::holds_alternative<Checkbox>(widget.value))
            {
                const Size size = metrics(id);
                if (!std::isfinite(size.width) || !std::isfinite(size.height) || size.width < 0 || size.height < 0)
                    throw std::invalid_argument("leaf metrics must be finite and nonnegative");
                result = {size, size};
            }
            else
            {
                const auto* vertical = std::get_if<VerticalLayout>(&widget.value);
                const auto* horizontal = std::get_if<HorizontalLayout>(&widget.value);
                if (!vertical && !horizontal) throw std::invalid_argument("expected a layout or supported leaf");
                const auto& children = vertical ? vertical->children : horizontal->children;
                const auto& margins = vertical ? vertical->margins : horizontal->margins;
                const int spacing = vertical ? vertical->spacing : horizontal->spacing;
                Size minContent{}, prefContent{};
                bool first = true;
                for (const auto child : children)
                {
                    const auto childSize = measureConstrainedNode(form, child, metrics, cache);
                    const float gap = first ? 0 : static_cast<float>(spacing);
                    if (vertical)
                    {
                        minContent.width = std::max(minContent.width, childSize.minimum.width);
                        minContent.height += gap + childSize.minimum.height;
                        prefContent.width = std::max(prefContent.width, childSize.preferred.width);
                        prefContent.height += gap + childSize.preferred.height;
                    }
                    else
                    {
                        minContent.width += gap + childSize.minimum.width;
                        minContent.height = std::max(minContent.height, childSize.minimum.height);
                        prefContent.width += gap + childSize.preferred.width;
                        prefContent.height = std::max(prefContent.height, childSize.preferred.height);
                    }
                    first = false;
                }
                const float widthMargins = static_cast<float>(margins.left) + margins.right;
                const float heightMargins = static_cast<float>(margins.top) + margins.bottom;
                result = {{minContent.width + widthMargins, minContent.height + heightMargins},
                          {prefContent.width + widthMargins, prefContent.height + heightMargins}};
            }
            if (!std::isfinite(result.minimum.width) || !std::isfinite(result.minimum.height) ||
                !std::isfinite(result.preferred.width) || !std::isfinite(result.preferred.height))
                throw std::overflow_error("layout measurement overflow");
            constrainAxis(result.minimum.width, result.preferred.width, effectiveAxis(widget, true));
            constrainAxis(result.minimum.height, result.preferred.height, effectiveAxis(widget, false));
            if (cache) cache->emplace(id, result);
            return result;
        }

        Size measureNode(const Form& form, WidgetId id, const LeafMetrics& metrics, std::unordered_map<WidgetId, Size>* cache = nullptr)
        {
            const auto& value = form.widget(id).value;
            if (const auto* container = std::get_if<Container>(&value))
            {
                if (container->children.size() > 1)
                    throw std::invalid_argument("container requires at most one child layout or widget");
                const Size size = container->children.empty() ? Size{} : measureNode(form, container->children.front(), metrics, cache);
                if (cache) cache->emplace(id, size);
                return size;
            }
            if (const auto* group = std::get_if<GroupBox>(&value))
            {
                if (group->children.size() > 1)
                    throw std::invalid_argument("group box requires at most one child layout or widget");
                const Size size = group->children.empty() ? Size{} : measureNode(form, group->children.front(), metrics, cache);
                if (cache) cache->emplace(id, size);
                return size;
            }
            if (const auto* spacer = std::get_if<Spacer>(&value))
            {
                const Size size{spacer->width, spacer->height};
                if (cache) cache->emplace(id, size);
                return size;
            }
            if (std::holds_alternative<Label>(value) || std::holds_alternative<Button>(value) ||
                std::holds_alternative<TextInput>(value) || std::holds_alternative<ComboBox>(value) ||
                std::holds_alternative<SpinBox>(value) || std::holds_alternative<DoubleSpinBox>(value) ||
                std::holds_alternative<Slider>(value) ||
                std::holds_alternative<ProgressBar>(value) ||
                std::holds_alternative<Checkbox>(value))
            {
                const Size size = metrics(id);
                if (!std::isfinite(size.width) || !std::isfinite(size.height) || size.width < 0 || size.height < 0)
                    throw std::invalid_argument("leaf metrics must be finite and nonnegative");
                if (cache) cache->emplace(id, size);
                return size;
            }
            const auto* vertical = std::get_if<VerticalLayout>(&value);
            const auto* horizontal = std::get_if<HorizontalLayout>(&value);
            if (!vertical && !horizontal) throw std::invalid_argument("expected a layout or supported leaf");
            const auto& children = vertical ? vertical->children : horizontal->children;
            const auto& margins = vertical ? vertical->margins : horizontal->margins;
            const int spacing = vertical ? vertical->spacing : horizontal->spacing;
            Size result{static_cast<float>(margins.left) + margins.right,
                        static_cast<float>(margins.top) + margins.bottom};
            float primary = 0, cross = 0;
            bool first = true;
            for (const auto child : children)
            {
                const auto size = measureNode(form, child, metrics, cache);
                if (!first) primary += spacing;
                primary += vertical ? size.height : size.width;
                cross = std::max(cross, vertical ? size.width : size.height);
                first = false;
            }
            result.width += vertical ? cross : primary;
            result.height += vertical ? primary : cross;
            if (!std::isfinite(result.width) || !std::isfinite(result.height))
                throw std::overflow_error("layout measurement overflow");
            if (cache) cache->emplace(id, result);
            return result;
        }

        void arrangeNode(const Form& form, WidgetId id, Rect bounds,
                         const std::unordered_map<WidgetId, SizeMeasurement>& sizes, LayoutResult& result)
        {
            const auto& value = form.widget(id).value;
            if (const auto* container = std::get_if<Container>(&value))
            {
                if (container->children.empty()) return;
                if (container->children.size() > 1)
                    throw std::invalid_argument("container requires at most one child layout or widget");
                const auto child = container->children.front();
                const auto& size = sizes.at(child);
                const auto& childWidget = form.widget(child);
                const auto horizontal = effectiveAxis(childWidget, true);
                const auto verticalAxis = effectiveAxis(childWidget, false);
                const float widthLimit = horizontal.policy == SizePolicy::Fixed ? size.preferred.width :
                                         horizontal.maximum.value_or(std::numeric_limits<float>::infinity());
                const float heightLimit = verticalAxis.policy == SizePolicy::Fixed ? size.preferred.height :
                                          verticalAxis.maximum.value_or(std::numeric_limits<float>::infinity());
                const Rect rect{bounds.x, bounds.y, std::min(bounds.width, widthLimit), std::min(bounds.height, heightLimit)};
                result.children.push_back({child, rect});
                if (rect.width < size.minimum.width || rect.height < size.minimum.height) result.overflow = true;
                arrangeNode(form, child, rect, sizes, result);
                return;
            }
            if (const auto* group = std::get_if<GroupBox>(&value))
            {
                if (group->children.empty()) return;
                if (group->children.size() > 1)
                    throw std::invalid_argument("group box requires at most one child layout or widget");
                const auto child = group->children.front();
                const auto& size = sizes.at(child);
                const auto& childWidget = form.widget(child);
                const auto horizontal = effectiveAxis(childWidget, true);
                const auto verticalAxis = effectiveAxis(childWidget, false);
                const float widthLimit = horizontal.policy == SizePolicy::Fixed ? size.preferred.width :
                                         horizontal.maximum.value_or(std::numeric_limits<float>::infinity());
                const float heightLimit = verticalAxis.policy == SizePolicy::Fixed ? size.preferred.height :
                                          verticalAxis.maximum.value_or(std::numeric_limits<float>::infinity());
                const Rect rect{bounds.x, bounds.y, std::min(bounds.width, widthLimit), std::min(bounds.height, heightLimit)};
                result.children.push_back({child, rect});
                if (rect.width < size.minimum.width || rect.height < size.minimum.height) result.overflow = true;
                arrangeNode(form, child, rect, sizes, result);
                return;
            }
            const auto* vertical = std::get_if<VerticalLayout>(&value);
            const auto* horizontal = std::get_if<HorizontalLayout>(&value);
            if (!vertical && !horizontal) return;
            const auto& children = vertical ? vertical->children : horizontal->children;
            const auto& margins = vertical ? vertical->margins : horizontal->margins;
            const int spacing = vertical ? vertical->spacing : horizontal->spacing;
            const float left = std::min(bounds.width, static_cast<float>(margins.left));
            const float top = std::min(bounds.height, static_cast<float>(margins.top));
            const float right = std::max(left, bounds.width - static_cast<float>(margins.right));
            const float bottom = std::max(top, bounds.height - static_cast<float>(margins.bottom));
            const float available = vertical ? bottom - top : right - left;
            const float gaps = children.empty() ? 0.0f : static_cast<float>(spacing) * (children.size() - 1);
            const float usable = std::max(0.0f, available - gaps);
            std::vector<float> allocated;
            float preferredTotal = 0, minimumTotal = 0;
            for (auto child : children)
            {
                const auto& size = sizes.at(child);
                const float preferred = vertical ? size.preferred.height : size.preferred.width;
                const float minimum = vertical ? size.minimum.height : size.minimum.width;
                allocated.push_back(preferred);
                preferredTotal += preferred;
                minimumTotal += minimum;
            }
            if (usable < preferredTotal && preferredTotal > minimumTotal)
            {
                const float factor = std::clamp((usable - minimumTotal) / (preferredTotal - minimumTotal), 0.0f, 1.0f);
                for (std::size_t i = 0; i < children.size(); ++i)
                {
                    const auto& size = sizes.at(children[i]);
                    const float minimum = vertical ? size.minimum.height : size.minimum.width;
                    allocated[i] = minimum + (allocated[i] - minimum) * factor;
                }
            }
            else if (usable > preferredTotal)
            {
                float extra = usable - preferredTotal;
                std::vector<bool> active(children.size(), false);
                for (std::size_t i = 0; i < children.size(); ++i)
                {
                    const auto axis = effectiveAxis(form.widget(children[i]), !vertical);
                    active[i] = axis.policy != SizePolicy::Fixed && (axis.policy == SizePolicy::Expanding || axis.stretch > 0) &&
                                allocated[i] < axis.maximum.value_or(std::numeric_limits<float>::infinity());
                }
                while (extra > 0.0001f)
                {
                    float weight = 0;
                    for (std::size_t i = 0; i < children.size(); ++i)
                    {
                        const auto axis = effectiveAxis(form.widget(children[i]), !vertical);
                        if (active[i]) weight += static_cast<float>(axis.stretch > 0 ? axis.stretch : 1);
                    }
                    if (weight == 0) break;
                    float distributed = 0;
                    for (std::size_t i = 0; i < children.size(); ++i)
                    {
                        if (!active[i]) continue;
                        const auto axis = effectiveAxis(form.widget(children[i]), !vertical);
                        const float share = extra * (static_cast<float>(axis.stretch > 0 ? axis.stretch : 1) / weight);
                        const float room = axis.maximum.value_or(std::numeric_limits<float>::infinity()) - allocated[i];
                        const float increase = std::min(share, room);
                        allocated[i] += increase;
                        distributed += increase;
                        if (room <= share) active[i] = false;
                    }
                    if (distributed <= 0.0001f) break;
                    extra = std::max(0.0f, extra - distributed);
                }
            }
            float cursor = vertical ? top : left;
            const float end = vertical ? bottom : right;
            for (std::size_t i = 0; i < children.size(); ++i)
            {
                const auto child = children[i];
                const auto size = sizes.at(child);
                cursor = std::min(cursor, end);
                const float extent = std::min(allocated[i], end - cursor);
                const auto crossAxis = effectiveAxis(form.widget(child), vertical);
                const float crossAvailable = vertical ? right - left : bottom - top;
                const float crossPreferred = vertical ? size.preferred.width : size.preferred.height;
                const float crossExtent = std::min(crossAvailable, crossAxis.policy == SizePolicy::Fixed ? crossPreferred :
                                                   crossAxis.maximum.value_or(std::numeric_limits<float>::infinity()));
                const Rect rect = vertical ? Rect{bounds.x + left, bounds.y + cursor, crossExtent, extent}
                                           : Rect{bounds.x + cursor, bounds.y + top, extent, crossExtent};
                result.children.push_back({child, rect});
                if (rect.width < size.minimum.width || rect.height < size.minimum.height) result.overflow = true;
                arrangeNode(form, child, rect, sizes, result);
                cursor += extent;
                if (i + 1 < children.size()) cursor = std::min(end, cursor + static_cast<float>(spacing));
            }
        }
    }

    Size measureLayout(const Form& form, WidgetId id, const LeafMetrics& metrics)
    {
        const auto& value = form.widget(id).value;
        if (!std::holds_alternative<VerticalLayout>(value) && !std::holds_alternative<HorizontalLayout>(value) &&
            !std::holds_alternative<Container>(value) && !std::holds_alternative<GroupBox>(value))
            throw std::invalid_argument("widget is not a layout or container");
        if (!metrics) throw std::invalid_argument("leaf metrics are required");
        return measureNode(form, id, metrics);
    }

    SizeMeasurement measureConstrainedLayout(const Form& form, WidgetId id, const LeafMetrics& metrics)
    {
        const auto& value = form.widget(id).value;
        if (!std::holds_alternative<VerticalLayout>(value) && !std::holds_alternative<HorizontalLayout>(value) &&
            !std::holds_alternative<Container>(value) && !std::holds_alternative<GroupBox>(value))
            throw std::invalid_argument("widget is not a layout or container");
        if (!metrics) throw std::invalid_argument("leaf metrics are required");
        return measureConstrainedNode(form, id, metrics);
    }

    LayoutResult arrangeLayout(const Form& form, WidgetId id, Rect bounds, const LeafMetrics& metrics)
    {
        if (!std::isfinite(bounds.x) || !std::isfinite(bounds.y) ||
            !std::isfinite(bounds.width) || !std::isfinite(bounds.height))
            throw std::invalid_argument("layout bounds must be finite");
        const auto& value = form.widget(id).value;
        if (!std::holds_alternative<VerticalLayout>(value) && !std::holds_alternative<HorizontalLayout>(value) &&
            !std::holds_alternative<Container>(value) && !std::holds_alternative<GroupBox>(value))
            throw std::invalid_argument("widget is not a layout or container");
        if (!metrics) throw std::invalid_argument("leaf metrics are required");
        bounds.width = std::max(0.0f, bounds.width);
        bounds.height = std::max(0.0f, bounds.height);
        std::unordered_map<WidgetId, SizeMeasurement> sizes;
        const auto measured = measureConstrainedNode(form, id, metrics, &sizes);
        LayoutResult result;
        result.overflow = measured.minimum.width > bounds.width || measured.minimum.height > bounds.height;
        arrangeNode(form, id, bounds, sizes, result);
        return result;
    }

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
