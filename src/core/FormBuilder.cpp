#include <ui/FormBuilder.hpp>

#include <stdexcept>
#include <utility>

namespace ui
{
    WidgetId MenuBuilder::action(std::string name, std::string text, bool enabled)
    {
        return form_.addMenuAction(menu_, std::move(name), std::move(text), enabled);
    }

    WidgetId MenuBuilder::separator(std::string name)
    {
        return form_.addMenuSeparator(menu_, std::move(name));
    }

    WidgetId MenuBarBuilder::menu(std::string name, std::string title,
                                  const std::function<void(MenuBuilder&)>& content)
    {
        const auto id = form_.addMenu(menuBar_, std::move(name), std::move(title));
        MenuBuilder child(form_, id);
        if (content) content(child);
        return id;
    }

    WidgetId LayoutBuilder::label(std::string name, std::string text)
    {
        return form_.addLabel(parent_, std::move(name), std::move(text));
    }

    WidgetId LayoutBuilder::button(std::string name, std::string text, std::string iconPath,
                                   int iconWidth, int iconHeight, ButtonContent content,
                                   bool checkable, bool checked)
    {
        return form_.addButton(parent_, std::move(name), std::move(text), std::move(iconPath),
                               iconWidth, iconHeight, content, checkable, checked);
    }

    WidgetId LayoutBuilder::textInput(std::string name, std::string text)
    {
        return form_.addTextInput(parent_, std::move(name), std::move(text));
    }

    WidgetId LayoutBuilder::comboBox(std::string name, std::vector<std::string> items,
                                     std::optional<int> currentIndex)
    {
        return form_.addComboBox(parent_, std::move(name), std::move(items), currentIndex);
    }

    WidgetId LayoutBuilder::spinBox(std::string name, int value, int minimum, int maximum, int step)
    {
        return form_.addSpinBox(parent_, std::move(name), value, minimum, maximum, step);
    }

    WidgetId LayoutBuilder::doubleSpinBox(std::string name, double value, double minimum,
                                          double maximum, double step, int decimals)
    {
        return form_.addDoubleSpinBox(parent_, std::move(name), value, minimum, maximum, step, decimals);
    }

    WidgetId LayoutBuilder::slider(std::string name, int value, int minimum, int maximum,
                                   int step, Orientation orientation)
    {
        return form_.addSlider(parent_, std::move(name), value, minimum, maximum, step, orientation);
    }

    WidgetId LayoutBuilder::progressBar(std::string name, int value, int minimum, int maximum,
                                        Orientation orientation)
    {
        return form_.addProgressBar(parent_, std::move(name), value, minimum, maximum, orientation);
    }

    WidgetId LayoutBuilder::checkbox(std::string name, std::string text, bool checked)
    {
        return form_.addCheckbox(parent_, std::move(name), std::move(text), checked);
    }

    WidgetId LayoutBuilder::spacer(std::string name, Spacer spacerValue)
    {
        return form_.addSpacer(parent_, std::move(name), spacerValue);
    }

    WidgetId LayoutBuilder::container(std::string name, const std::function<void(LayoutBuilder&)>& content)
    {
        const auto id = form_.addContainer(parent_, std::move(name));
        LayoutBuilder child(form_, id);
        if (content) content(child);
        return id;
    }

    WidgetId LayoutBuilder::groupBox(std::string name, std::string title,
                                     const std::function<void(LayoutBuilder&)>& content)
    {
        const auto id = form_.addGroupBox(parent_, std::move(name), std::move(title));
        LayoutBuilder child(form_, id);
        if (content) content(child);
        return id;
    }

    namespace
    {
        void requireDirectChild(const Form& form, WidgetId parent, WidgetId child)
        {
            if (form.widget(child).parent != parent)
                throw std::invalid_argument("configured widget must be a direct child of this layout");
        }
    }

    LayoutBuilder& LayoutBuilder::setEnabled(WidgetId child, bool enabled)
    {
        requireDirectChild(form_, parent_, child);
        form_.setEnabled(child, enabled);
        return *this;
    }

    LayoutBuilder& LayoutBuilder::setSizing(WidgetId child, WidgetSizing sizing)
    {
        requireDirectChild(form_, parent_, child);
        form_.setSizing(child, std::move(sizing));
        return *this;
    }

    LayoutBuilder& LayoutBuilder::addStyleClass(WidgetId child, std::string name)
    {
        requireDirectChild(form_, parent_, child);
        form_.addStyleClass(child, std::move(name));
        return *this;
    }

    LayoutBuilder& LayoutBuilder::setStyleOverride(WidgetId child, StyleOverride style)
    {
        requireDirectChild(form_, parent_, child);
        form_.setStyleOverride(child, std::move(style));
        return *this;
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

    FormBuilder& FormBuilder::setWidgetEnabled(WidgetId widget, bool enabled)
    {
        form_.setEnabled(widget, enabled);
        return *this;
    }

    FormBuilder& FormBuilder::setWidgetSizing(WidgetId widget, WidgetSizing sizing)
    {
        form_.setSizing(widget, std::move(sizing));
        return *this;
    }

    FormBuilder& FormBuilder::addWidgetStyleClass(WidgetId widget, std::string name)
    {
        form_.addStyleClass(widget, std::move(name));
        return *this;
    }

    FormBuilder& FormBuilder::setWidgetStyleOverride(WidgetId widget, StyleOverride style)
    {
        form_.setStyleOverride(widget, std::move(style));
        return *this;
    }

    WidgetId FormBuilder::menuBar(std::string name, const std::function<void(MenuBarBuilder&)>& content)
    {
        const auto id = form_.addMenuBar(std::move(name));
        MenuBarBuilder builder(form_, id);
        if (content) content(builder);
        return id;
    }

    WidgetId FormBuilder::statusBar(std::string name)
    {
        return form_.addStatusBar(std::move(name));
    }

    FormBuilder& FormBuilder::setRootEnabled(bool enabled)
    {
        form_.setEnabled(form_.root(), enabled);
        return *this;
    }

    FormBuilder& FormBuilder::setRootSizing(WidgetSizing sizing)
    {
        form_.setSizing(form_.root(), std::move(sizing));
        return *this;
    }

    FormBuilder& FormBuilder::addRootStyleClass(std::string name)
    {
        form_.addStyleClass(form_.root(), std::move(name));
        return *this;
    }

    FormBuilder& FormBuilder::setRootStyleOverride(StyleOverride style)
    {
        form_.setStyleOverride(form_.root(), std::move(style));
        return *this;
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
