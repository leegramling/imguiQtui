#include <ui/Qt5Export.hpp>

#include <tinyxml2.h>

#include <cmath>
#include <algorithm>
#include <string>
#include <variant>

namespace ui
{
    namespace
    {
        using namespace tinyxml2;

        XMLElement* property(XMLDocument& doc, XMLElement* parent, const char* name, const char* valueTag, const char* value)
        {
            auto* entry = doc.NewElement("property");
            entry->SetAttribute("name", name);
            auto* valueElement = doc.NewElement(valueTag);
            valueElement->SetText(value);
            entry->InsertEndChild(valueElement);
            parent->InsertEndChild(entry);
            return entry;
        }

        void integerProperty(XMLDocument& doc, XMLElement* parent, const char* name, const char* valueTag, int value)
        {
            const auto text = std::to_string(value);
            property(doc, parent, name, valueTag, text.c_str());
        }

        void doubleProperty(XMLDocument& doc, XMLElement* parent, const char* name, double value)
        {
            auto* entry = doc.NewElement("property");
            entry->SetAttribute("name", name);
            auto* number = doc.NewElement("double");
            number->SetText(value);
            entry->InsertEndChild(number);
            parent->InsertEndChild(entry);
        }

        void sizeProperty(XMLDocument& doc, XMLElement* parent, const char* name, int width, int height)
        {
            auto* entry = doc.NewElement("property");
            entry->SetAttribute("name", name);
            auto* size = doc.NewElement("size");
            auto* widthElement = doc.NewElement("width"); widthElement->SetText(width); size->InsertEndChild(widthElement);
            auto* heightElement = doc.NewElement("height"); heightElement->SetText(height); size->InsertEndChild(heightElement);
            entry->InsertEndChild(size);
            parent->InsertEndChild(entry);
        }

        void sizePolicy(XMLDocument& doc, XMLElement* parent, const WidgetSizing& sizing)
        {
            const auto policyName = [](SizePolicy policy) {
                switch (policy)
                {
                    case SizePolicy::Fixed: return "Fixed";
                    case SizePolicy::Preferred: return "Preferred";
                    case SizePolicy::Expanding: return "Expanding";
                }
                return "Preferred";
            };
            const auto& h = sizing.horizontal;
            const auto& v = sizing.vertical;
            if (h.policy == SizePolicy::Preferred && v.policy == SizePolicy::Preferred && h.stretch == 0 && v.stretch == 0) return;
            auto* entry = doc.NewElement("property");
            entry->SetAttribute("name", "sizePolicy");
            auto* size = doc.NewElement("sizepolicy");
            size->SetAttribute("hsizetype", policyName(h.policy));
            size->SetAttribute("vsizetype", policyName(v.policy));
            if (h.stretch > 0) { auto* child = doc.NewElement("horstretch"); child->SetText(h.stretch); size->InsertEndChild(child); }
            if (v.stretch > 0) { auto* child = doc.NewElement("verstretch"); child->SetText(v.stretch); size->InsertEndChild(child); }
            entry->InsertEndChild(size);
            parent->InsertEndChild(entry);
        }

        bool emptyStyle(const Widget& widget)
        {
            const auto& s = widget.styleOverride;
            return widget.styleClasses.empty() && !s.foreground && !s.background && !s.hovered && !s.active && !s.selected &&
                   !s.disabledForeground && !s.disabledBackground && !s.borderColor && !s.containerBackground &&
                   !s.borderWidth && !s.framePadding && !s.rounding;
        }

        bool integerConstraint(const std::optional<float>& value)
        {
            return !value || (std::isfinite(*value) && *value >= 0 && std::floor(*value) == *value && *value <= 16777215.0f);
        }

        bool defaultSizing(const WidgetSizing& sizing)
        {
            const auto empty = [](const AxisSizing& axis) {
                return !axis.minimum && !axis.preferred && !axis.maximum && axis.policy == SizePolicy::Preferred && axis.stretch == 0;
            };
            return empty(sizing.horizontal) && empty(sizing.vertical);
        }

        void writeSizing(XMLDocument& doc, XMLElement* element, const Widget& widget,
                         const std::string& object, std::vector<ExportDiagnostic>& diagnostics)
        {
            const auto& h = widget.sizing.horizontal;
            const auto& v = widget.sizing.vertical;
            if (h.preferred || v.preferred)
                diagnostics.push_back({object, "preferred sizes are not representable in the supported Qt .ui subset"});
            if (!integerConstraint(h.minimum) || !integerConstraint(v.minimum) ||
                !integerConstraint(h.maximum) || !integerConstraint(v.maximum))
                diagnostics.push_back({object, "size bounds must be nonnegative integer pixels for Qt .ui export"});
            if (h.minimum.has_value() != v.minimum.has_value())
                diagnostics.push_back({object, "minimum width and height must both be set for Qt .ui export"});
            else if (h.minimum && v.minimum)
                sizeProperty(doc, element, "minimumSize", static_cast<int>(*h.minimum), static_cast<int>(*v.minimum));
            if (h.maximum.has_value() != v.maximum.has_value())
                diagnostics.push_back({object, "maximum width and height must both be set for Qt .ui export"});
            else if (h.maximum && v.maximum)
                sizeProperty(doc, element, "maximumSize", static_cast<int>(*h.maximum), static_cast<int>(*v.maximum));
            sizePolicy(doc, element, widget.sizing);
        }

        bool writeNode(const Form& form, WidgetId id, XMLElement* parent, XMLDocument& doc,
                       std::vector<ExportDiagnostic>& diagnostics)
        {
            const auto& widget = form.widget(id);
            const auto& name = widget.name;
            if (!emptyStyle(widget)) diagnostics.push_back({name, "style classes and widget style overrides are not representable in the supported Qt .ui subset"});
            if (std::holds_alternative<VerticalLayout>(widget.value) || std::holds_alternative<HorizontalLayout>(widget.value))
            {
                const bool vertical = std::holds_alternative<VerticalLayout>(widget.value);
                const auto& children = vertical ? std::get<VerticalLayout>(widget.value).children : std::get<HorizontalLayout>(widget.value).children;
                const auto& margins = vertical ? std::get<VerticalLayout>(widget.value).margins : std::get<HorizontalLayout>(widget.value).margins;
                const int spacing = vertical ? std::get<VerticalLayout>(widget.value).spacing : std::get<HorizontalLayout>(widget.value).spacing;
                auto* layout = doc.NewElement("layout");
                layout->SetAttribute("class", vertical ? "QVBoxLayout" : "QHBoxLayout");
                layout->SetAttribute("name", name.c_str());
                parent->InsertEndChild(layout);
                integerProperty(doc, layout, "leftMargin", "number", margins.left);
                integerProperty(doc, layout, "topMargin", "number", margins.top);
                integerProperty(doc, layout, "rightMargin", "number", margins.right);
                integerProperty(doc, layout, "bottomMargin", "number", margins.bottom);
                integerProperty(doc, layout, "spacing", "number", spacing);
                for (const auto childId : children)
                {
                    auto* item = doc.NewElement("item");
                    layout->InsertEndChild(item);
                    if (!writeNode(form, childId, item, doc, diagnostics)) return false;
                }
                return true;
            }

            if (const auto* spacer = std::get_if<Spacer>(&widget.value))
            {
                if (!integerConstraint(spacer->width) || !integerConstraint(spacer->height))
                { diagnostics.push_back({name, "spacer dimensions must be integer pixels for Qt .ui export"}); return false; }
                auto* element = doc.NewElement("spacer");
                element->SetAttribute("name", name.c_str());
                property(doc, element, "orientation", "enum", spacer->orientation == Orientation::Horizontal ? "Qt::Horizontal" : "Qt::Vertical");
                property(doc, element, "sizeType", "enum", spacer->policy == SizePolicy::Fixed ? "QSizePolicy::Fixed" : "QSizePolicy::Expanding");
                auto* size = doc.NewElement("property"); size->SetAttribute("name", "sizeHint");
                auto* hint = doc.NewElement("size");
                auto* width = doc.NewElement("width"); width->SetText(static_cast<int>(spacer->width)); hint->InsertEndChild(width);
                auto* height = doc.NewElement("height"); height->SetText(static_cast<int>(spacer->height)); hint->InsertEndChild(height);
                size->InsertEndChild(hint); element->InsertEndChild(size);
                parent->InsertEndChild(element);
                return true;
            }

            const char* className = nullptr;
            if (std::holds_alternative<Container>(widget.value)) className = "QWidget";
            else if (std::holds_alternative<GroupBox>(widget.value)) className = "QGroupBox";
            else if (std::holds_alternative<Label>(widget.value)) className = "QLabel";
            else if (std::holds_alternative<Button>(widget.value)) className = "QPushButton";
            else if (std::holds_alternative<TextInput>(widget.value)) className = "QLineEdit";
            else if (std::holds_alternative<Checkbox>(widget.value)) className = "QCheckBox";
            else if (std::holds_alternative<ComboBox>(widget.value)) className = "QComboBox";
            else if (std::holds_alternative<SpinBox>(widget.value)) className = "QSpinBox";
            else if (std::holds_alternative<DoubleSpinBox>(widget.value)) className = "QDoubleSpinBox";
            else if (std::holds_alternative<Slider>(widget.value)) className = "QSlider";
            else if (std::holds_alternative<ProgressBar>(widget.value)) className = "QProgressBar";
            else
            {
                diagnostics.push_back({name, "widget type is not supported by Qt .ui export"});
                return false;
            }
            auto* element = doc.NewElement("widget");
            element->SetAttribute("class", className);
            element->SetAttribute("name", name.c_str());
            parent->InsertEndChild(element);
            if (!widget.enabled) property(doc, element, "enabled", "bool", "false");
            if (const auto* group = std::get_if<GroupBox>(&widget.value)) property(doc, element, "title", "string", group->title.c_str());
            if (const auto* label = std::get_if<Label>(&widget.value)) property(doc, element, "text", "string", label->text.c_str());
            if (const auto* input = std::get_if<TextInput>(&widget.value)) property(doc, element, "text", "string", input->text.c_str());
            if (const auto* button = std::get_if<Button>(&widget.value))
            {
                if (button->content != ButtonContent::TextAndIcon)
                {
                    element->SetAttribute("class", "QToolButton");
                    if (button->content == ButtonContent::TextUnderIcon)
                        property(doc, element, "toolButtonStyle", "enum", "Qt::ToolButtonTextUnderIcon");
                    else if (button->content == ButtonContent::TextOnly)
                        property(doc, element, "toolButtonStyle", "enum", "Qt::ToolButtonTextOnly");
                    else if (button->content == ButtonContent::TextAndIcon)
                        property(doc, element, "toolButtonStyle", "enum", "Qt::ToolButtonTextBesideIcon");
                }
                property(doc, element, "text", "string", button->text.c_str());
                if (!button->iconPath.empty())
                {
                    auto* icon = doc.NewElement("property"); icon->SetAttribute("name", "icon");
                    auto* iconset = doc.NewElement("iconset");
                    auto* normal = doc.NewElement("normaloff"); normal->SetText(button->iconPath.c_str());
                    iconset->InsertEndChild(normal); icon->InsertEndChild(iconset); element->InsertEndChild(icon);
                    sizeProperty(doc, element, "iconSize", button->iconWidth, button->iconHeight);
                }
                if (button->checkable) property(doc, element, "checkable", "bool", "true");
                if (button->checked) property(doc, element, "checked", "bool", "true");
            }
            if (const auto* checkbox = std::get_if<Checkbox>(&widget.value))
            {
                property(doc, element, "text", "string", checkbox->text.c_str());
                if (checkbox->checked) property(doc, element, "checked", "bool", "true");
            }
            if (const auto* combo = std::get_if<ComboBox>(&widget.value))
            {
                for (const auto& text : combo->items)
                {
                    auto* item = doc.NewElement("item");
                    property(doc, item, "text", "string", text.c_str());
                    element->InsertEndChild(item);
                }
                if (combo->currentIndex >= 0) integerProperty(doc, element, "currentIndex", "number", combo->currentIndex);
            }
            if (const auto* spin = std::get_if<SpinBox>(&widget.value))
            {
                integerProperty(doc, element, "minimum", "number", spin->minimum);
                integerProperty(doc, element, "maximum", "number", spin->maximum);
                integerProperty(doc, element, "singleStep", "number", spin->step);
                integerProperty(doc, element, "value", "number", spin->value);
            }
            if (const auto* spin = std::get_if<DoubleSpinBox>(&widget.value))
            {
                doubleProperty(doc, element, "minimum", spin->minimum);
                doubleProperty(doc, element, "maximum", spin->maximum);
                doubleProperty(doc, element, "singleStep", spin->step);
                integerProperty(doc, element, "decimals", "number", spin->decimals);
                doubleProperty(doc, element, "value", spin->value);
            }
            if (const auto* slider = std::get_if<Slider>(&widget.value))
            {
                integerProperty(doc, element, "minimum", "number", slider->minimum);
                integerProperty(doc, element, "maximum", "number", slider->maximum);
                integerProperty(doc, element, "singleStep", "number", slider->step);
                integerProperty(doc, element, "value", "number", slider->value);
                property(doc, element, "orientation", "enum", slider->orientation == Orientation::Horizontal ? "Qt::Horizontal" : "Qt::Vertical");
            }
            if (const auto* progress = std::get_if<ProgressBar>(&widget.value))
            {
                integerProperty(doc, element, "minimum", "number", progress->minimum);
                integerProperty(doc, element, "maximum", "number", progress->maximum);
                integerProperty(doc, element, "value", "number", progress->value);
                property(doc, element, "orientation", "enum", progress->orientation == Orientation::Horizontal ? "Qt::Horizontal" : "Qt::Vertical");
            }
            writeSizing(doc, element, widget, name, diagnostics);
            if (const auto* group = std::get_if<GroupBox>(&widget.value))
            {
                if (group->children.size() > 1)
                { diagnostics.push_back({name, "group box with multiple direct children is not representable in Qt .ui export"}); return false; }
                if (!group->children.empty()) return writeNode(form, group->children.front(), element, doc, diagnostics);
            }
            if (const auto* container = std::get_if<Container>(&widget.value))
            {
                if (container->children.size() > 1)
                { diagnostics.push_back({name, "container with multiple direct children is not representable in Qt .ui export"}); return false; }
                if (!container->children.empty()) return writeNode(form, container->children.front(), element, doc, diagnostics);
            }
            return true;
        }

        void writeMenuBar(const Form& form, WidgetId id, XMLElement* mainWindow, XMLDocument& doc,
                          std::vector<ExportDiagnostic>& diagnostics)
        {
            const auto& barWidget = form.widget(id);
            if (!emptyStyle(barWidget)) diagnostics.push_back({barWidget.name, "menu bar styles are not representable in Qt .ui"});
            if (!defaultSizing(barWidget.sizing)) diagnostics.push_back({barWidget.name, "menu bar sizing is not representable in the supported Qt .ui subset"});
            auto* bar = doc.NewElement("widget");
            bar->SetAttribute("class", "QMenuBar"); bar->SetAttribute("name", barWidget.name.c_str());
            if (!barWidget.enabled) property(doc, bar, "enabled", "bool", "false");
            mainWindow->InsertEndChild(bar);
            for (const auto menuId : std::get<MenuBar>(barWidget.value).menus)
            {
                const auto& menuWidget = form.widget(menuId);
                const auto& menu = std::get<Menu>(menuWidget.value);
                if (!emptyStyle(menuWidget)) diagnostics.push_back({menuWidget.name, "menu styles are not representable in Qt .ui"});
                if (!defaultSizing(menuWidget.sizing)) diagnostics.push_back({menuWidget.name, "menu sizing is not representable in the supported Qt .ui subset"});
                auto* menuElement = doc.NewElement("widget");
                menuElement->SetAttribute("class", "QMenu"); menuElement->SetAttribute("name", menuWidget.name.c_str());
                property(doc, menuElement, "title", "string", menu.text.c_str());
                if (!menuWidget.enabled) property(doc, menuElement, "enabled", "bool", "false");
                for (const auto actionId : menu.actions)
                {
                    const auto& actionWidget = form.widget(actionId);
                    const auto& action = std::get<MenuAction>(actionWidget.value);
                    if (!emptyStyle(actionWidget)) diagnostics.push_back({actionWidget.name, "menu action styles are not representable in Qt .ui"});
                    if (!defaultSizing(actionWidget.sizing)) diagnostics.push_back({actionWidget.name, "menu action sizing is not representable in the supported Qt .ui subset"});
                    auto* reference = doc.NewElement("addaction");
                    reference->SetAttribute("name", action.separator ? "separator" : actionWidget.name.c_str());
                    menuElement->InsertEndChild(reference);
                    if (!action.separator)
                    {
                        auto* actionElement = doc.NewElement("action");
                        actionElement->SetAttribute("name", actionWidget.name.c_str());
                        property(doc, actionElement, "text", "string", action.text.c_str());
                        if (!actionWidget.enabled) property(doc, actionElement, "enabled", "bool", "false");
                        mainWindow->InsertEndChild(actionElement);
                    }
                }
                bar->InsertEndChild(menuElement);
            }
            if (!std::get<MenuBar>(barWidget.value).menus.empty())
            {
                auto* order = doc.NewElement("addaction");
                order->SetAttribute("name", form.widget(std::get<MenuBar>(barWidget.value).menus.front()).name.c_str());
                bar->InsertEndChild(order);
            }
            // Emit the full menu bar order after its menu declarations.
            auto* firstOrder = bar->LastChildElement("addaction");
            if (firstOrder && std::get<MenuBar>(barWidget.value).menus.size() > 1)
            {
                // The first reference added above is followed by one reference per remaining menu.
                for (std::size_t index = 1; index < std::get<MenuBar>(barWidget.value).menus.size(); ++index)
                {
                    auto* order = doc.NewElement("addaction");
                    order->SetAttribute("name", form.widget(std::get<MenuBar>(barWidget.value).menus[index]).name.c_str());
                    bar->InsertEndChild(order);
                }
            }
        }
    }

    ExportResult exportQt5Form(const Form& form)
    {
        ExportResult result;
        const auto& root = form.widget(form.root());
        if (!emptyStyle(root)) result.diagnostics.push_back({root.name, "style classes and widget style overrides are not representable in the supported Qt .ui subset"});
        if (!std::holds_alternative<Container>(root.value))
        {
            result.diagnostics.push_back({root.name, "form root must be a container"});
            return result;
        }
        const auto& rootContainer = std::get<Container>(root.value);
        const auto menuBar = std::find_if(rootContainer.children.begin(), rootContainer.children.end(), [&](WidgetId id) {
            return std::holds_alternative<MenuBar>(form.widget(id).value);
        });
        const bool mainWindow = menuBar != rootContainer.children.end();
        WidgetId central = 0;
        WidgetId statusBar = 0;
        if (!mainWindow && rootContainer.children.size() != 1)
        { result.diagnostics.push_back({root.name, "Qt .ui root requires exactly one child widget or layout"}); return result; }
        if (mainWindow)
        {
            int centralCount = 0, menuCount = 0, statusCount = 0;
            for (const auto child : rootContainer.children)
            {
                const auto& value = form.widget(child).value;
                if (std::holds_alternative<MenuBar>(value)) ++menuCount;
                else if (std::holds_alternative<StatusBar>(value)) { ++statusCount; statusBar = child; }
                else if (std::holds_alternative<Container>(value)) { ++centralCount; central = child; }
                else result.diagnostics.push_back({form.widget(child).name, "QMainWindow supports only a central container, menu bar, and status bar"});
            }
            if (menuCount != 1 || centralCount != 1 || statusCount > 1)
                result.diagnostics.push_back({root.name, "QMainWindow export requires one menu bar, one central container, and at most one status bar"});
            if (!result.diagnostics.empty()) return result;
        }
        XMLDocument doc;
        doc.InsertEndChild(doc.NewDeclaration());
        auto* ui = doc.NewElement("ui"); ui->SetAttribute("version", "4.0"); doc.InsertEndChild(ui);
        auto* classElement = doc.NewElement("class"); classElement->SetText(root.name.c_str()); ui->InsertEndChild(classElement);
        auto* defaults = doc.NewElement("layoutdefault"); defaults->SetAttribute("spacing", 0); defaults->SetAttribute("margin", 0); ui->InsertEndChild(defaults);
        auto* widget = doc.NewElement("widget"); widget->SetAttribute("class", mainWindow ? "QMainWindow" : "QWidget"); widget->SetAttribute("name", root.name.c_str()); ui->InsertEndChild(widget);
        if (!root.enabled) property(doc, widget, "enabled", "bool", "false");
        if (const auto size = form.initialSize())
        {
            auto* entry = doc.NewElement("property"); entry->SetAttribute("name", "geometry");
            auto* rect = doc.NewElement("rect");
            for (const auto& [name, value] : {std::pair{"x", 0}, {"y", 0}, {"width", size->width}, {"height", size->height}})
            { auto* part = doc.NewElement(name); part->SetText(value); rect->InsertEndChild(part); }
            entry->InsertEndChild(rect); widget->InsertEndChild(entry);
        }
        writeSizing(doc, widget, root, root.name, result.diagnostics);
        if (mainWindow)
        {
            writeMenuBar(form, *menuBar, widget, doc, result.diagnostics);
            if (!writeNode(form, central, widget, doc, result.diagnostics)) return result;
            if (statusBar)
            {
                const auto& status = form.widget(statusBar);
                if (!emptyStyle(status)) result.diagnostics.push_back({status.name, "status bar styles are not representable in Qt .ui"});
                if (!defaultSizing(status.sizing)) result.diagnostics.push_back({status.name, "status bar sizing is not representable in the supported Qt .ui subset"});
                auto* element = doc.NewElement("widget");
                element->SetAttribute("class", "QStatusBar"); element->SetAttribute("name", status.name.c_str());
                if (!status.enabled) property(doc, element, "enabled", "bool", "false");
                widget->InsertEndChild(element);
            }
        }
        else writeNode(form, rootContainer.children.front(), widget, doc, result.diagnostics);
        if (!result.diagnostics.empty()) return result;
        XMLPrinter printer;
        doc.Print(&printer);
        result.xml.assign(printer.CStr(), printer.CStrSize() - 1);
        return result;
    }
}
