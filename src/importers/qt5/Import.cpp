#include <ui/Qt5Import.hpp>

#include <tinyxml2.h>

#include <stdexcept>
#include <string_view>
#include <utility>

namespace
{
    using tinyxml2::XMLElement;

    [[noreturn]] void fail(const std::string& file, const std::string& detail)
    {
        throw std::runtime_error(file + ": error: " + detail);
    }

    bool is(const char* value, std::string_view expected)
    {
        return value && value == expected;
    }

    int nonnegative(const XMLElement& element, const std::string& file, const std::string& context)
    {
        int value = 0;
        if (element.QueryIntText(&value) != tinyxml2::XML_SUCCESS || value < 0)
            fail(file, context + ": expected a nonnegative integer");
        return value;
    }

    void addTextWidget(ui::Form& form, ui::WidgetId parent, const XMLElement& element, const std::string& file)
    {
        const bool label = is(element.Attribute("class"), "QLabel");
        const bool input = is(element.Attribute("class"), "QLineEdit");
        const bool checkbox = is(element.Attribute("class"), "QCheckBox");
        if (!is(element.Name(), "widget") || (!label && !input && !checkbox && !is(element.Attribute("class"), "QPushButton")) || !element.Attribute("name"))
            fail(file, std::string("unsupported or unnamed widget: ") + (element.Attribute("class") ? element.Attribute("class") : "<missing class>"));
        const char* name = element.Attribute("name");
        if (checkbox)
        {
            std::string text;
            bool checked = false, seenText = false, seenChecked = false;
            for (auto* property = element.FirstChildElement(); property; property = property->NextSiblingElement())
            {
                const char* propertyName = property->Attribute("name");
                const auto* value = property->FirstChildElement();
                const std::string context = std::string("widget ") + name + ": property " + (propertyName ? propertyName : "<unnamed>");
                if (!is(property->Name(), "property") || !value || value->NextSiblingElement()) fail(file, context + ": invalid value");
                if (is(propertyName, "text") && !seenText && is(value->Name(), "string"))
                {
                    text = value->GetText() ? value->GetText() : "";
                    seenText = true;
                }
                else if (is(propertyName, "checked") && !seenChecked && is(value->Name(), "bool") &&
                         (is(value->GetText(), "true") || is(value->GetText(), "false")))
                {
                    checked = is(value->GetText(), "true");
                    seenChecked = true;
                }
                else fail(file, context + ": unsupported, duplicate or invalid value");
            }
            try { form.addCheckbox(parent, name, std::move(text), checked); }
            catch (const std::invalid_argument& error) { fail(file, std::string("widget ") + name + ": " + error.what()); }
            return;
        }
        const auto* property = element.FirstChildElement();
        if ((!property && !input) || (property && (!is(property->Name(), "property") || !is(property->Attribute("name"), "text") || property->NextSiblingElement())))
            fail(file, std::string("widget ") + name + ": expected a single text property");
        const auto* text = property ? property->FirstChildElement() : nullptr;
        if (property && (!text || !is(text->Name(), "string") || text->NextSiblingElement()))
            fail(file, std::string("widget ") + name + ": invalid text property");
        const char* value = text && text->GetText() ? text->GetText() : "";
        try
        {
            if (label) form.addLabel(parent, name, value);
            else if (input) form.addTextInput(parent, name, value);
            else form.addButton(parent, name, value);
        }
        catch (const std::invalid_argument& error) { fail(file, std::string("widget ") + name + ": " + error.what()); }
    }

    void addLayout(ui::Form& form, ui::WidgetId parent, const XMLElement& layout, const std::string& file, int defaultMargin, int defaultSpacing)
    {
        const bool vertical = is(layout.Attribute("class"), "QVBoxLayout");
        if ((!vertical && !is(layout.Attribute("class"), "QHBoxLayout")) || !layout.Attribute("name"))
            fail(file, std::string("unsupported or unnamed layout: ") + (layout.Attribute("class") ? layout.Attribute("class") : "<missing class>"));
        const std::string context = std::string("layout ") + layout.Attribute("name");
        ui::Margins margins{defaultMargin, defaultMargin, defaultMargin, defaultMargin};
        int spacing = defaultSpacing;
        for (auto* child = layout.FirstChildElement(); child; child = child->NextSiblingElement())
        {
            if (!is(child->Name(), "property")) continue;
            const char* name = child->Attribute("name");
            const auto* number = child->FirstChildElement();
            if (!name || !number || !is(number->Name(), "number") || number->NextSiblingElement())
                fail(file, context + ": invalid layout property");
            int value = nonnegative(*number, file, context + ": property " + name);
            if (is(name, "leftMargin")) margins.left = value;
            else if (is(name, "topMargin")) margins.top = value;
            else if (is(name, "rightMargin")) margins.right = value;
            else if (is(name, "bottomMargin")) margins.bottom = value;
            else if (is(name, "spacing")) spacing = value;
            else fail(file, context + ": unsupported property " + name);
        }
        ui::WidgetId id;
        try
        {
            id = vertical ? form.addVerticalLayout(parent, layout.Attribute("name"), margins, spacing)
                          : form.addHorizontalLayout(parent, layout.Attribute("name"), margins, spacing);
        }
        catch (const std::invalid_argument& error) { fail(file, context + ": " + error.what()); }
        for (auto* item = layout.FirstChildElement(); item; item = item->NextSiblingElement())
        {
            if (is(item->Name(), "property")) continue;
            const auto* child = item->FirstChildElement();
            if (!is(item->Name(), "item") || !child || child->NextSiblingElement())
                fail(file, context + ": expected item containing one widget or layout");
            if (is(child->Name(), "layout")) addLayout(form, id, *child, file, defaultMargin, defaultSpacing);
            else addTextWidget(form, id, *child, file);
        }
    }
}

namespace ui
{
    Form loadQt5Form(const std::string& filename)
    {
        tinyxml2::XMLDocument xml;
        if (xml.LoadFile(filename.c_str()) != tinyxml2::XML_SUCCESS)
            fail(filename, std::string("XML: ") + xml.ErrorStr());
        const auto* ui = xml.RootElement();
        if (!ui || !is(ui->Name(), "ui")) fail(filename, "expected <ui> root");
        int defaultMargin = 0, defaultSpacing = 0;
        bool haveDefaults = false;
        for (auto* element = ui->FirstChildElement(); element; element = element->NextSiblingElement())
        {
            if (is(element->Name(), "widget"))
            {
                if (element != ui->FirstChildElement("widget")) fail(filename, "multiple root widgets");
            }
            else if (is(element->Name(), "layoutdefault"))
            {
                if (haveDefaults || element->FirstChildElement()) fail(filename, "invalid layoutdefault");
                haveDefaults = true;
                for (auto* attr = element->FirstAttribute(); attr; attr = attr->Next())
                {
                    int value = 0;
                    if (attr->QueryIntValue(&value) != tinyxml2::XML_SUCCESS || value < 0)
                        fail(filename, std::string("layoutdefault ") + attr->Name() + ": expected a nonnegative integer");
                    if (is(attr->Name(), "margin")) defaultMargin = value;
                    else if (is(attr->Name(), "spacing")) defaultSpacing = value;
                    else fail(filename, std::string("unsupported layoutdefault attribute: ") + attr->Name());
                }
            }
            else if (is(element->Name(), "class")) {}
            else if ((is(element->Name(), "resources") || is(element->Name(), "connections")) && !element->FirstChildElement()) {}
            else fail(filename, std::string("unsupported ui element: ") + element->Name());
        }
        const auto* root = ui->FirstChildElement("widget");
        if (!root || !is(root->Attribute("class"), "QWidget") || !root->Attribute("name"))
            fail(filename, "expected named QWidget root");
        Form form(root->Attribute("name"));
        const auto* child = root->FirstChildElement();
        if (!child || child->NextSiblingElement()) fail(filename, "root must contain one widget or layout");
        if (is(child->Name(), "layout")) addLayout(form, form.root(), *child, filename, defaultMargin, defaultSpacing);
        else addTextWidget(form, form.root(), *child, filename);
        return form;
    }
}
