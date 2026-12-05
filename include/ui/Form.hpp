#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace ui
{
    using WidgetId = std::size_t;

    struct Container
    {
        std::vector<WidgetId> children;
    };

    struct Label
    {
        std::string text;
    };

    struct Widget
    {
        std::string name;
        std::variant<Container, Label> value;
    };

    class Form
    {
    public:
        explicit Form(std::string rootName);

        WidgetId root() const noexcept { return 0; }
        const Widget& widget(WidgetId id) const;
        std::optional<WidgetId> find(std::string_view name) const noexcept;
        WidgetId addContainer(WidgetId parent, std::string name);
        WidgetId addLabel(WidgetId parent, std::string name, std::string text);

    private:
        WidgetId add(WidgetId parent, Widget widget);
        std::vector<Widget> widgets_;
    };
}
