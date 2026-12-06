#pragma once

#include <ui/Form.hpp>

#include <functional>
#include <string>

namespace ui
{
    class LayoutBuilder
    {
    public:
        WidgetId label(std::string name, std::string text);
        WidgetId button(std::string name, std::string text, std::string iconPath = {},
                        int iconWidth = 16, int iconHeight = 16,
                        ButtonContent content = ButtonContent::TextAndIcon,
                        bool checkable = false, bool checked = false);
        WidgetId textInput(std::string name, std::string text = {});
        WidgetId comboBox(std::string name, std::vector<std::string> items,
                          std::optional<int> currentIndex = std::nullopt);
        WidgetId spinBox(std::string name, int value = 0, int minimum = 0, int maximum = 99, int step = 1);
        WidgetId doubleSpinBox(std::string name, double value = 0, double minimum = 0,
                               double maximum = 99, double step = 1, int decimals = 2);
        WidgetId slider(std::string name, int value = 0, int minimum = 0, int maximum = 99,
                        int step = 1, Orientation orientation = Orientation::Horizontal);
        WidgetId checkbox(std::string name, std::string text, bool checked = false);
        WidgetId spacer(std::string name, Spacer spacer = {});
        WidgetId container(std::string name, const std::function<void(LayoutBuilder&)>& content);
        LayoutBuilder& setEnabled(WidgetId child, bool enabled);
        LayoutBuilder& setSizing(WidgetId child, WidgetSizing sizing);
        LayoutBuilder& addStyleClass(WidgetId child, std::string name);
        LayoutBuilder& setStyleOverride(WidgetId child, StyleOverride style);
        void stretch(WidgetId child, int factor);
        WidgetId vertical(std::string name, const std::function<void(LayoutBuilder&)>& content,
                          Margins margins = {}, int spacing = 0);
        WidgetId horizontal(std::string name, const std::function<void(LayoutBuilder&)>& content,
                            Margins margins = {}, int spacing = 0);

    private:
        friend class FormBuilder;
        LayoutBuilder(Form& form, WidgetId parent) : form_(form), parent_(parent) {}
        Form& form_;
        WidgetId parent_;
    };

    class FormBuilder
    {
    public:
        explicit FormBuilder(std::string rootName);
        FormBuilder(const FormBuilder&) = delete;
        FormBuilder& operator=(const FormBuilder&) = delete;

        void initialSize(ContentSize size);
        FormBuilder& setRootEnabled(bool enabled);
        FormBuilder& setRootSizing(WidgetSizing sizing);
        FormBuilder& addRootStyleClass(std::string name);
        FormBuilder& setRootStyleOverride(StyleOverride style);
        LayoutBuilder root();
        Form build();

    private:
        Form form_;
    };
}
