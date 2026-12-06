#include <ui/FormBuilder.hpp>

#include <stdexcept>
#include <utility>

namespace ui
{
    WidgetId LayoutBuilder::label(std::string name, std::string text)
    {
        return form_.addLabel(parent_, std::move(name), std::move(text));
    }

    WidgetId LayoutBuilder::button(std::string name, std::string text)
    {
        return form_.addButton(parent_, std::move(name), std::move(text));
    }

    WidgetId LayoutBuilder::textInput(std::string name, std::string text)
    {
        return form_.addTextInput(parent_, std::move(name), std::move(text));
    }

    WidgetId LayoutBuilder::checkbox(std::string name, std::string text, bool checked)
    {
        return form_.addCheckbox(parent_, std::move(name), std::move(text), checked);
    }

    WidgetId LayoutBuilder::spacer(std::string name, Spacer spacerValue)
    {
        return form_.addSpacer(parent_, std::move(name), spacerValue);
    }

    void LayoutBuilder::stretch(WidgetId child, int factor)
    {
        if (factor < 0) throw std::invalid_argument("layout stretch must be nonnegative");
        const auto& childWidget = form_.widget(child);
        if (childWidget.parent != parent_) throw std::invalid_argument("stretched widget must be a direct child of this layout");
        auto sizing = childWidget.sizing;
        if (std::holds_alternative<VerticalLayout>(form_.widget(parent_).value))
            sizing.vertical.stretch = factor;
        else if (std::holds_alternative<HorizontalLayout>(form_.widget(parent_).value))
            sizing.horizontal.stretch = factor;
        else throw std::logic_error("stretch can only be set on a layout child");
        form_.setSizing(child, sizing);
    }

    WidgetId LayoutBuilder::vertical(std::string name, const std::function<void(LayoutBuilder&)>& content,
                                     Margins margins, int spacing)
    {
        const auto id = form_.addVerticalLayout(parent_, std::move(name), margins, spacing);
        LayoutBuilder child(form_, id);
        if (content) content(child);
        return id;
    }

    WidgetId LayoutBuilder::horizontal(std::string name, const std::function<void(LayoutBuilder&)>& content,
                                       Margins margins, int spacing)
    {
        const auto id = form_.addHorizontalLayout(parent_, std::move(name), margins, spacing);
        LayoutBuilder child(form_, id);
        if (content) content(child);
        return id;
    }

    FormBuilder::FormBuilder(std::string rootName) : form_(std::move(rootName)) {}

    void FormBuilder::initialSize(ContentSize size)
    {
        form_.setInitialSize(size);
    }

    LayoutBuilder FormBuilder::root()
    {
        return LayoutBuilder(form_, form_.root());
    }

    Form FormBuilder::build()
    {
        return std::move(form_);
    }
}
