#include <ui/Qt5Import.hpp>

#include <tinyxml2.h>

#include <stdexcept>
#include <string_view>

namespace
{
    [[noreturn]] void fail(const std::string& file, const std::string& detail)
    {
        throw std::runtime_error(file + ": error: " + detail);
    }

    bool is(const char* value, std::string_view expected)
    {
        return value && value == expected;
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
        for (auto* element = ui->FirstChildElement(); element; element = element->NextSiblingElement())
        {
            if (is(element->Name(), "widget"))
            {
                if (element != ui->FirstChildElement("widget")) fail(filename, "multiple root widgets");
            }
            else if (is(element->Name(), "class")) {}
            else if ((is(element->Name(), "resources") || is(element->Name(), "connections")) && !element->FirstChildElement()) {}
            else fail(filename, std::string("unsupported ui element: ") + element->Name());
        }
        const auto* root = ui->FirstChildElement("widget");
        if (!root || !is(root->Attribute("class"), "QWidget") || !root->Attribute("name"))
            fail(filename, "expected named QWidget root");
        Form form(root->Attribute("name"));
        unsigned labels = 0;
        for (auto* child = root->FirstChildElement(); child; child = child->NextSiblingElement())
        {
            if (!is(child->Name(), "widget") || !is(child->Attribute("class"), "QLabel") || !child->Attribute("name"))
                fail(filename, std::string("unsupported element in root widget: ") + child->Name());
            const char* name = child->Attribute("name");
            const auto* property = child->FirstChildElement();
            if (!property || !is(property->Name(), "property") || !is(property->Attribute("name"), "text") ||
                !property->FirstChildElement("string") || property->NextSiblingElement())
                fail(filename, std::string("widget ") + name + ": expected a single text property");
            const auto* string = property->FirstChildElement("string");
            if (string != property->FirstChildElement() || string->NextSiblingElement())
                fail(filename, std::string("widget ") + name + ": invalid text property");
            try { form.addLabel(form.root(), name, string->GetText() ? string->GetText() : ""); }
            catch (const std::invalid_argument& error) { fail(filename, std::string("widget ") + name + ": " + error.what()); }
            ++labels;
        }
        if (labels != 1) fail(filename, "expected exactly one QLabel");
        return form;
    }
}
