#pragma once

#include <ui/Theme.hpp>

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

    struct GroupBox
    {
        std::string title;
        std::vector<WidgetId> children;
    };

    struct Label
    {
        std::string text;
    };

    enum class ButtonContent { TextAndIcon, IconOnly, TextOnly, TextUnderIcon };

    struct Button
    {
        std::string text;
        std::string iconPath;
        int iconWidth = 16;
        int iconHeight = 16;
        ButtonContent content = ButtonContent::TextAndIcon;
        bool checkable = false;
        bool checked = false;
    };

    struct MenuBar
    {
        std::vector<WidgetId> menus;
    };

    struct Menu
    {
        std::string text;
        std::vector<WidgetId> actions;
    };

    struct MenuAction
    {
        std::string text;
        bool separator = false;
    };

    struct StatusBar
    {
        std::string message;
    };

    struct TextInput
    {
        std::string text;
    };

    struct ComboBox
    {
        std::vector<std::string> items;
        int currentIndex = -1;
    };

    struct SpinBox
    {
        int value = 0;
        int minimum = 0;
        int maximum = 99;
        int step = 1;
    };

    struct DoubleSpinBox
    {
        double value = 0;
        double minimum = 0;
        double maximum = 99;
        double step = 1;
        int decimals = 2;
    };

    enum class Orientation { Horizontal, Vertical };

    struct Slider
    {
        int value = 0;
        int minimum = 0;
        int maximum = 99;
        int step = 1;
        Orientation orientation = Orientation::Horizontal;
    };

    struct ProgressBar
    {
        int value = 0;
        int minimum = 0;
        int maximum = 100;
        Orientation orientation = Orientation::Horizontal;
    };

    struct Checkbox
    {
        std::string text;
        bool checked = false;
    };

    struct Margins
    {
        int left = 0;
        int top = 0;
        int right = 0;
        int bottom = 0;
    };

    enum class SizePolicy { Fixed, Preferred, Expanding };
    struct Spacer
    {
        Orientation orientation = Orientation::Horizontal;
        float width = 0;
        float height = 0;
        SizePolicy policy = SizePolicy::Expanding;
    };

    struct AxisSizing
    {
        std::optional<float> minimum;
        std::optional<float> preferred;
        std::optional<float> maximum;
        SizePolicy policy = SizePolicy::Preferred;
        int stretch = 0;
    };

    struct WidgetSizing
    {
        AxisSizing horizontal;
        AxisSizing vertical;
    };

    struct ContentSize
    {
        int width;
        int height;
    };

    struct VerticalLayout
    {
        std::vector<WidgetId> children;
        Margins margins;
        int spacing = 0;
    };

    struct HorizontalLayout
    {
        std::vector<WidgetId> children;
        Margins margins;
        int spacing = 0;
    };

    struct Widget
    {
        std::string name;
        std::variant<Container, GroupBox, Label, Button, MenuBar, Menu, MenuAction, StatusBar, TextInput, ComboBox, SpinBox, DoubleSpinBox, Slider, ProgressBar, Checkbox, Spacer, VerticalLayout, HorizontalLayout> value;
        std::optional<WidgetId> parent;
        bool enabled = true;
        WidgetSizing sizing;
        std::vector<std::string> styleClasses;
        StyleOverride styleOverride;
    };

    class Form
    {
    public:
        explicit Form(std::string rootName);

        WidgetId root() const noexcept { return 0; }
        std::size_t widgetCount() const noexcept { return widgets_.size(); }
        void setInitialSize(ContentSize size);
        std::optional<ContentSize> initialSize() const noexcept { return initialSize_; }
        const Widget& widget(WidgetId id) const;
        std::optional<WidgetId> find(std::string_view name) const noexcept;
        void setEnabled(WidgetId id, bool enabled);
        bool isEnabled(WidgetId id) const;
        void setSizing(WidgetId id, WidgetSizing sizing);
        void addStyleClass(WidgetId id, std::string name);
        void setStyleOverride(WidgetId id, StyleOverride style);
        Style resolveStyle(WidgetId id, const Theme& theme) const;
        WidgetId addContainer(WidgetId parent, std::string name);
        WidgetId addGroupBox(WidgetId parent, std::string name, std::string title);
        WidgetId addLabel(WidgetId parent, std::string name, std::string text);
        WidgetId addButton(WidgetId parent, std::string name, std::string text, std::string iconPath = {},
                           int iconWidth = 16, int iconHeight = 16, ButtonContent content = ButtonContent::TextAndIcon,
                           bool checkable = false, bool checked = false);
        bool getButtonChecked(std::string_view name) const;
        void setButtonChecked(std::string_view name, bool checked);
        WidgetId addMenuBar(std::string name);
        WidgetId addMenu(WidgetId menuBar, std::string name, std::string text);
        WidgetId addMenuAction(WidgetId menu, std::string name, std::string text, bool enabled = true);
        WidgetId addMenuSeparator(WidgetId menu, std::string name);
        void setMenuOrder(WidgetId menuBar, std::vector<WidgetId> menus);
        WidgetId addStatusBar(std::string name);
        const std::string& getStatusMessage(std::string_view name) const;
        void setStatusMessage(std::string_view name, std::string message);
        WidgetId addTextInput(WidgetId parent, std::string name, std::string text = {});
        WidgetId addComboBox(WidgetId parent, std::string name, std::vector<std::string> items,
                             std::optional<int> currentIndex = std::nullopt);
        WidgetId addSpinBox(WidgetId parent, std::string name, int value = 0, int minimum = 0, int maximum = 99, int step = 1);
        WidgetId addDoubleSpinBox(WidgetId parent, std::string name, double value = 0, double minimum = 0,
                                  double maximum = 99, double step = 1, int decimals = 2);
        int getIntValue(std::string_view name) const;
        void setIntValue(std::string_view name, int value);
        double getDoubleValue(std::string_view name) const;
        void setDoubleValue(std::string_view name, double value);
        WidgetId addSlider(WidgetId parent, std::string name, int value = 0, int minimum = 0, int maximum = 99,
                           int step = 1, Orientation orientation = Orientation::Horizontal);
        int getSliderValue(std::string_view name) const;
        void setSliderValue(std::string_view name, int value);
        WidgetId addProgressBar(WidgetId parent, std::string name, int value = 0, int minimum = 0, int maximum = 100,
                                Orientation orientation = Orientation::Horizontal);
        int getProgressValue(std::string_view name) const;
        void setProgressValue(std::string_view name, int value);
        int getCurrentIndex(std::string_view name) const;
        void setCurrentIndex(std::string_view name, int currentIndex);
        // References may be invalidated by adding widgets or updating this value.
        const std::string& getText(std::string_view name) const;
        void setText(std::string_view name, std::string text);
        WidgetId addCheckbox(WidgetId parent, std::string name, std::string text, bool checked = false);
        WidgetId addSpacer(WidgetId parent, std::string name, Spacer spacer = {});
        bool getChecked(std::string_view name) const;
        void setChecked(std::string_view name, bool checked);
        WidgetId addVerticalLayout(WidgetId parent, std::string name, Margins margins = {}, int spacing = 0);
        WidgetId addHorizontalLayout(WidgetId parent, std::string name, Margins margins = {}, int spacing = 0);

    private:
        WidgetId add(WidgetId parent, Widget widget);
        std::vector<Widget> widgets_;
        std::optional<ContentSize> initialSize_;
    };
}
