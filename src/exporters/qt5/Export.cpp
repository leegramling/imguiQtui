#include <ui/Qt5Export.hpp>

#include <tinyxml2.h>

#include <cmath>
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
            else if (std::holds_alternative<Label>(widget.value)) className = "QLabel";
            else if (std::holds_alternative<Button>(widget.value)) className = "QPushButton";
            else if (std::holds_alternative<TextInput>(widget.value)) className = "QLineEdit";
            else if (std::holds_alternative<Checkbox>(widget.value)) className = "QCheckBox";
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
            if (const auto* label = std::get_if<Label>(&widget.value)) property(doc, element, "text", "string", label->text.c_str());
            if (const auto* input = std::get_if<TextInput>(&widget.value)) property(doc, element, "text", "string", input->text.c_str());
            if (const auto* button = std::get_if<Button>(&widget.value))
            {
                if (!button->iconPath.empty()) { diagnostics.push_back({name, "button icons are not supported by Qt .ui export yet"}); return false; }
                if (button->content != ButtonContent::TextAndIcon)
                { diagnostics.push_back({name, "button content mode is not supported by Qt .ui export without an icon"}); return false; }
                property(doc, element, "text", "string", button->text.c_str());
                if (button->checkable) property(doc, element, "checkable", "bool", "true");
                if (button->checked) property(doc, element, "checked", "bool", "true");
            }
            if (const auto* checkbox = std::get_if<Checkbox>(&widget.value))
            {
                property(doc, element, "text", "string", checkbox->text.c_str());
                if (checkbox->checked) property(doc, element, "checked", "bool", "true");
            }
            writeSizing(doc, element, widget, name, diagnostics);
            if (const auto* container = std::get_if<Container>(&widget.value))
            {
                if (container->children.size() > 1)
                { diagnostics.push_back({name, "container with multiple direct children is not representable in Qt .ui export"}); return false; }
                if (!container->children.empty()) return writeNode(form, container->children.front(), element, doc, diagnostics);
            }
            return true;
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
        if (rootContainer.children.size() != 1)
        {
            result.diagnostics.push_back({root.name, "Qt .ui root requires exactly one child widget or layout"});
            return result;
        }
        XMLDocument doc;
        doc.InsertEndChild(doc.NewDeclaration());
        auto* ui = doc.NewElement("ui"); ui->SetAttribute("version", "4.0"); doc.InsertEndChild(ui);
        auto* classElement = doc.NewElement("class"); classElement->SetText(root.name.c_str()); ui->InsertEndChild(classElement);
        auto* defaults = doc.NewElement("layoutdefault"); defaults->SetAttribute("spacing", 0); defaults->SetAttribute("margin", 0); ui->InsertEndChild(defaults);
        auto* widget = doc.NewElement("widget"); widget->SetAttribute("class", "QWidget"); widget->SetAttribute("name", root.name.c_str()); ui->InsertEndChild(widget);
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
        writeNode(form, rootContainer.children.front(), widget, doc, result.diagnostics);
        if (!result.diagnostics.empty()) return result;
        XMLPrinter printer;
        doc.Print(&printer);
        result.xml.assign(printer.CStr(), printer.CStrSize() - 1);
        return result;
    }
}
