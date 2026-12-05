#include <ui/Form.hpp>

#include <stdexcept>
#include <utility>

namespace ui
{
    Form::Form(std::string rootName)
    {
        widgets_.push_back({std::move(rootName), Container{}});
    }

    const Widget& Form::widget(WidgetId id) const
    {
        return widgets_.at(id);
    }

    std::optional<WidgetId> Form::find(std::string_view name) const noexcept
    {
        for (WidgetId id = 0; id < widgets_.size(); ++id)
            if (widgets_[id].name == name) return id;
        return std::nullopt;
    }

    WidgetId Form::addContainer(WidgetId parent, std::string name)
    {
        return add(parent, {std::move(name), Container{}});
    }

    WidgetId Form::addLabel(WidgetId parent, std::string name, std::string text)
    {
        return add(parent, {std::move(name), Label{std::move(text)}});
    }

    WidgetId Form::add(WidgetId parent, Widget child)
    {
        if (!std::holds_alternative<Container>(widgets_.at(parent).value))
            throw std::invalid_argument("parent is not a container");
        if (find(child.name)) throw std::invalid_argument("duplicate widget name: " + child.name);

        const WidgetId id = widgets_.size();
        widgets_.push_back(std::move(child));
        try
        {
            std::get<Container>(widgets_[parent].value).children.push_back(id);
        }
        catch (...)
        {
            widgets_.pop_back();
            throw;
        }
        return id;
    }
}
