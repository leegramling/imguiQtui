#include <ui/Qt5Import.hpp>

#include <tinyxml2.h>

#include <charconv>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string_view>
#include <unordered_map>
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

    void warn(std::vector<ui::ImportDiagnostic>& diagnostics, const std::string& file,
              const std::string& object, const char* property)
    {
        diagnostics.push_back({ui::ImportDiagnostic::Severity::Warning, file, object, property, "unsupported property ignored"});
    }

    bool booleanProperty(const XMLElement& property, const std::string& file, const std::string& context);

    std::string stringProperty(const XMLElement& property, const std::string& file, const std::string& context)
    {
        const auto* value = property.FirstChildElement();
        if (!value || !is(value->Name(), "string") || value->NextSiblingElement())
            fail(file, context + ": expected a string");
        return value->GetText() ? value->GetText() : "";
    }

    std::string qtDisplayText(std::string text)
    {
        std::string display;
        display.reserve(text.size());
        for (std::size_t index = 0; index < text.size(); ++index)
        {
            if (text[index] != '&') { display.push_back(text[index]); continue; }
            if (index + 1 < text.size() && text[index + 1] == '&')
            {
                display.push_back('&');
                ++index;
            }
            else if (index + 1 == text.size()) display.push_back('&');
        }
        return display;
    }

    std::string resolveButtonIcon(const XMLElement& property, const std::string& file, const std::string& object,
                                  std::vector<ui::ImportDiagnostic>& diagnostics)
    {
        const auto* iconSet = property.FirstChildElement();
        if (!iconSet || !is(iconSet->Name(), "iconset") || iconSet->NextSiblingElement())
            fail(file, std::string("widget ") + object + ": expected iconset property");
        for (auto* attribute = iconSet->FirstAttribute(); attribute; attribute = attribute->Next())
            warn(diagnostics, file, object, attribute->Name());
        const XMLElement* normal = nullptr;
        for (auto* variant = iconSet->FirstChildElement(); variant; variant = variant->NextSiblingElement())
        {
            if (is(variant->Name(), "normaloff"))
            {
                if (normal) fail(file, std::string("widget ") + object + ": duplicate normaloff icon");
                normal = variant;
            }
            else warn(diagnostics, file, object, variant->Name());
        }
        if (!normal || !normal->GetText() || !*normal->GetText()) return {};
        std::filesystem::path source(normal->GetText());
        if (normal->GetText()[0] == ':')
        {
            warn(diagnostics, file, object, "Qt resource icon path");
            return {};
        }
        if (source.is_relative()) source = std::filesystem::path(file).parent_path() / source;
        source = std::filesystem::absolute(source).lexically_normal();
        std::error_code error;
        if (!std::filesystem::is_regular_file(source, error))
        {
            warn(diagnostics, file, object, "missing icon asset");
            return {};
        }
        return source.string();
    }

    struct ActionInfo { std::string text; bool enabled = true; };

    ui::WidgetId addMenuBar(ui::Form& form, const XMLElement& menuBar, const XMLElement& root,
                            const std::string& file, std::vector<ui::ImportDiagnostic>& diagnostics)
    {
        const char* name = menuBar.Attribute("name");
        if (!name || !*name) fail(file, "unnamed QMenuBar");
        bool menuBarEnabled = true, seenMenuBarEnabled = false;
        std::unordered_map<std::string, ActionInfo> actions;
        for (auto* element = root.FirstChildElement("action"); element; element = element->NextSiblingElement("action"))
        {
            const char* actionName = element->Attribute("name");
            if (!actionName || !*actionName) fail(file, "unnamed QAction");
            ActionInfo info;
            bool seenText = false, seenEnabled = false;
            for (auto* property = element->FirstChildElement(); property; property = property->NextSiblingElement())
            {
                const char* propertyName = property->Attribute("name");
                if (!is(property->Name(), "property") || !propertyName) fail(file, std::string("QAction ") + actionName + ": expected named property");
                if (is(propertyName, "text"))
                {
                    if (seenText) fail(file, std::string("QAction ") + actionName + ": duplicate text");
                    info.text = qtDisplayText(stringProperty(*property, file, std::string("QAction ") + actionName + ": text"));
                    seenText = true;
                }
                else if (is(propertyName, "enabled"))
                {
                    if (seenEnabled) fail(file, std::string("QAction ") + actionName + ": duplicate enabled");
                    info.enabled = booleanProperty(*property, file, std::string("QAction ") + actionName + ": enabled");
                    seenEnabled = true;
                }
                else warn(diagnostics, file, actionName, propertyName);
            }
            if (!seenText) fail(file, std::string("QAction ") + actionName + ": missing text");
            if (!actions.emplace(actionName, std::move(info)).second) fail(file, std::string("duplicate QAction ") + actionName);
        }

        const auto barId = form.addMenuBar(name);
        for (auto* property = menuBar.FirstChildElement("property"); property; property = property->NextSiblingElement("property"))
        {
            const char* propertyName = property->Attribute("name");
            if (is(propertyName, "enabled"))
            {
                if (seenMenuBarEnabled) fail(file, "QMenuBar: duplicate enabled");
                menuBarEnabled = booleanProperty(*property, file, "QMenuBar: enabled");
                seenMenuBarEnabled = true;
            }
            else if (propertyName) warn(diagnostics, file, name, propertyName);
            else fail(file, "QMenuBar: property missing name");
        }
        form.setEnabled(barId, menuBarEnabled);
        std::size_t separatorIndex = 0;
        std::unordered_map<std::string, ui::WidgetId> menuIds;
        std::vector<std::string> menuReferences;
        std::vector<ui::WidgetId> xmlMenuOrder;
        for (auto* item = menuBar.FirstChildElement(); item; item = item->NextSiblingElement())
        {
            if (is(item->Name(), "property")) continue;
            if (is(item->Name(), "addaction"))
            {
                const char* reference = item->Attribute("name");
                if (!reference || !*reference) fail(file, "QMenuBar: unnamed menu reference");
                menuReferences.emplace_back(reference);
                continue;
            }
            if (!is(item->Name(), "widget") || !is(item->Attribute("class"), "QMenu"))
                fail(file, "QMenuBar supports only QMenu children");
            const char* menuName = item->Attribute("name");
            if (!menuName || !*menuName) fail(file, "unnamed QMenu");
            std::string title;
            bool seenTitle = false, enabled = true, seenEnabled = false;
            std::vector<std::string> references;
            for (auto* entry = item->FirstChildElement(); entry; entry = entry->NextSiblingElement())
            {
                if (is(entry->Name(), "property"))
                {
                    const char* propertyName = entry->Attribute("name");
                    if (is(propertyName, "title"))
                    {
                        if (seenTitle) fail(file, std::string("QMenu ") + menuName + ": duplicate title");
                        title = qtDisplayText(stringProperty(*entry, file, std::string("QMenu ") + menuName + ": title"));
                        seenTitle = true;
                    }
                    else if (is(propertyName, "enabled"))
                    {
                        if (seenEnabled) fail(file, std::string("QMenu ") + menuName + ": duplicate enabled");
                        enabled = booleanProperty(*entry, file, std::string("QMenu ") + menuName + ": enabled");
                        seenEnabled = true;
                    }
                    else warn(diagnostics, file, menuName, propertyName ? propertyName : "<unnamed>");
                }
                else if (is(entry->Name(), "addaction"))
                {
                    const char* reference = entry->Attribute("name");
                    if (!reference || !*reference) fail(file, std::string("QMenu ") + menuName + ": unnamed action reference");
                    references.emplace_back(reference);
                }
                else fail(file, std::string("QMenu ") + menuName + ": unsupported element " + entry->Name());
            }
            if (!seenTitle) fail(file, std::string("QMenu ") + menuName + ": missing title");
            const auto menuId = form.addMenu(barId, menuName, std::move(title));
            if (!menuIds.emplace(menuName, menuId).second) fail(file, std::string("duplicate QMenu ") + menuName);
            xmlMenuOrder.push_back(menuId);
            form.setEnabled(menuId, enabled);
            for (const auto& reference : references)
            {
                if (reference == "separator")
                {
                    form.addMenuSeparator(menuId, std::string(menuName) + "_separator_" + std::to_string(++separatorIndex));
                    continue;
                }
                const auto action = actions.find(reference);
                if (action == actions.end()) fail(file, std::string("QMenu ") + menuName + ": unresolved QAction " + reference);
                form.addMenuAction(menuId, reference, action->second.text, action->second.enabled);
            }
        }
        if (!menuReferences.empty())
        {
            std::vector<ui::WidgetId> menuOrder;
            for (const auto& reference : menuReferences)
            {
                const auto menu = menuIds.find(reference);
                if (menu == menuIds.end()) fail(file, std::string("QMenuBar: unresolved QMenu ") + reference);
                menuOrder.push_back(menu->second);
            }
            if (menuOrder.size() != xmlMenuOrder.size()) fail(file, "QMenuBar addaction references do not include every menu exactly once");
            try { form.setMenuOrder(barId, std::move(menuOrder)); }
            catch (const std::invalid_argument& error) { fail(file, std::string("QMenuBar: ") + error.what()); }
        }
        return barId;
    }

    ui::WidgetId addStatusBar(ui::Form& form, const XMLElement& element, const std::string& file,
                              std::vector<ui::ImportDiagnostic>& diagnostics)
    {
        const char* name = element.Attribute("name");
        if (!name || !*name) fail(file, "unnamed QStatusBar");
        const auto id = form.addStatusBar(name);
        bool enabled = true, seenEnabled = false;
        for (auto* property = element.FirstChildElement("property"); property; property = property->NextSiblingElement("property"))
        {
            const char* propertyName = property->Attribute("name");
            if (is(propertyName, "enabled"))
            {
                if (seenEnabled) fail(file, "QStatusBar: duplicate enabled");
                enabled = booleanProperty(*property, file, "QStatusBar: enabled");
                seenEnabled = true;
            }
            else if (propertyName) warn(diagnostics, file, name, propertyName);
            else fail(file, "QStatusBar: property missing name");
        }
        form.setEnabled(id, enabled);
        return id;
    }

    int nonnegative(const XMLElement& element, const std::string& file, const std::string& context)
    {
        int value = 0;
        if (element.QueryIntText(&value) != tinyxml2::XML_SUCCESS || value < 0)
            fail(file, context + ": expected a nonnegative integer");
        return value;
    }

    bool booleanProperty(const XMLElement& property, const std::string& file, const std::string& context)
    {
        const auto* value = property.FirstChildElement();
        if (!value || !is(value->Name(), "bool") || value->NextSiblingElement() ||
            (!is(value->GetText(), "true") && !is(value->GetText(), "false")))
            fail(file, context + ": expected <bool>true</bool> or <bool>false</bool>");
        return is(value->GetText(), "true");
    }

    bool sizeBoundProperty(const XMLElement& property, ui::WidgetSizing& sizing, bool& seenMin, bool& seenMax,
                           const std::string& file, const std::string& context)
    {
        const bool minimum = is(property.Attribute("name"), "minimumSize");
        const bool maximum = is(property.Attribute("name"), "maximumSize");
        if (!minimum && !maximum) return false;
        bool& seen = minimum ? seenMin : seenMax;
        if (seen) fail(file, context + ": duplicate size bound");
        const auto* size = property.FirstChildElement();
        const auto* width = size ? size->FirstChildElement("width") : nullptr;
        const auto* height = size ? size->FirstChildElement("height") : nullptr;
        if (!size || !is(size->Name(), "size") || size->NextSiblingElement() || !width || !height ||
            width == height || size->FirstChildElement() != width || width->NextSiblingElement() != height || height->NextSiblingElement())
            fail(file, context + ": expected size with width and height");
        const float w = static_cast<float>(nonnegative(*width, file, context));
        const float h = static_cast<float>(nonnegative(*height, file, context));
        if (minimum) { sizing.horizontal.minimum = w; sizing.vertical.minimum = h; }
        else { sizing.horizontal.maximum = w; sizing.vertical.maximum = h; }
        seen = true;
        return true;
    }

    bool sizePolicyProperty(const XMLElement& property, ui::WidgetSizing& sizing, bool& seen,
                            const std::string& file, const std::string& context)
    {
        if (!is(property.Attribute("name"), "sizePolicy")) return false;
        if (seen) fail(file, context + ": duplicate size policy");
        const auto* policy = property.FirstChildElement();
        if (!policy || !is(policy->Name(), "sizepolicy") || policy->NextSiblingElement())
            fail(file, context + ": expected sizepolicy");
        const auto readPolicy = [&](const char* value) {
            if (is(value, "Fixed")) return ui::SizePolicy::Fixed;
            if (is(value, "Preferred")) return ui::SizePolicy::Preferred;
            if (is(value, "Expanding")) return ui::SizePolicy::Expanding;
            fail(file, context + ": unsupported size policy " + (value ? value : "<missing>"));
        };
        sizing.horizontal.policy = readPolicy(policy->Attribute("hsizetype"));
        sizing.vertical.policy = readPolicy(policy->Attribute("vsizetype"));
        for (auto* attr = policy->FirstAttribute(); attr; attr = attr->Next())
            if (!is(attr->Name(), "hsizetype") && !is(attr->Name(), "vsizetype"))
                fail(file, context + ": unsupported sizepolicy attribute " + attr->Name());
        bool horizontal = false, vertical = false;
        for (auto* child = policy->FirstChildElement(); child; child = child->NextSiblingElement())
        {
            if (is(child->Name(), "horstretch") && !horizontal)
            {
                sizing.horizontal.stretch = nonnegative(*child, file, context + ": horstretch");
                horizontal = true;
            }
            else if (is(child->Name(), "verstretch") && !vertical)
            {
                sizing.vertical.stretch = nonnegative(*child, file, context + ": verstretch");
                vertical = true;
            }
            else fail(file, context + ": unsupported or duplicate sizepolicy element " + child->Name());
        }
        seen = true;
        return true;
    }

    ui::WidgetId addComboBox(ui::Form& form, ui::WidgetId parent, const XMLElement& element, const std::string& file,
                             std::vector<ui::ImportDiagnostic>& diagnostics)
    {
        const char* name = element.Attribute("name");
        if (!name || !*name) fail(file, "unnamed QComboBox");
        std::vector<std::string> items;
        ui::WidgetSizing sizing;
        std::optional<int> currentIndex;
        bool enabled = true, seenEnabled = false, seenIndex = false;
        bool seenMin = false, seenMax = false, seenPolicy = false;
        for (auto* child = element.FirstChildElement(); child; child = child->NextSiblingElement())
        {
            if (is(child->Name(), "item"))
            {
                if (child->FirstAttribute()) fail(file, std::string("combo box ") + name + ": unsupported item attribute");
                bool seenText = false;
                std::string text;
                for (auto* property = child->FirstChildElement(); property; property = property->NextSiblingElement())
                {
                    const char* propName = property->Attribute("name");
                    if (!is(property->Name(), "property") || !propName)
                        fail(file, std::string("combo box ") + name + ": expected item property");
                    if (!is(propName, "text"))
                    {
                        warn(diagnostics, file, name, propName);
                        continue;
                    }
                    const auto* value = property->FirstChildElement();
                    if (seenText || !value || !is(value->Name(), "string") || value->NextSiblingElement())
                        fail(file, std::string("combo box ") + name + ": invalid or duplicate item text");
                    text = value->GetText() ? value->GetText() : "";
                    seenText = true;
                }
                if (!seenText) fail(file, std::string("combo box ") + name + ": expected item text");
                items.push_back(std::move(text));
                continue;
            }

            const char* propName = child->Attribute("name");
            const std::string context = std::string("combo box ") + name + ": property " + (propName ? propName : "<unnamed>");
            if (!is(child->Name(), "property")) fail(file, context + ": unsupported element");
            if (propName && !is(propName, "enabled") && !is(propName, "currentIndex") &&
                !is(propName, "minimumSize") && !is(propName, "maximumSize") && !is(propName, "sizePolicy"))
            {
                warn(diagnostics, file, name, propName);
                continue;
            }
            const auto* value = child->FirstChildElement();
            if (!value || value->NextSiblingElement()) fail(file, context + ": invalid value");
            if (sizeBoundProperty(*child, sizing, seenMin, seenMax, file, context)) {}
            else if (sizePolicyProperty(*child, sizing, seenPolicy, file, context)) {}
            else if (is(propName, "enabled") && !seenEnabled)
            {
                enabled = booleanProperty(*child, file, context);
                seenEnabled = true;
            }
            else if (is(propName, "currentIndex") && !seenIndex && is(value->Name(), "number"))
            {
                int index = 0;
                if (value->QueryIntText(&index) != tinyxml2::XML_SUCCESS) fail(file, context + ": expected an integer");
                currentIndex = index;
                seenIndex = true;
            }
            else fail(file, context + ": unsupported, duplicate or invalid value");
        }
        try
        {
            const auto id = form.addComboBox(parent, name, std::move(items), currentIndex);
            form.setEnabled(id, enabled);
            form.setSizing(id, sizing);
            return id;
        }
        catch (const std::exception& error) { fail(file, std::string("combo box ") + name + ": " + error.what()); }
    }

    ui::WidgetId addSpinBox(ui::Form& form, ui::WidgetId parent, const XMLElement& element, const std::string& file,
                            std::vector<ui::ImportDiagnostic>& diagnostics, bool floatingPoint)
    {
        const char* name = element.Attribute("name");
        if (!name || !*name) fail(file, "unnamed numeric spin box");
        int intValue = 0, intMinimum = 0, intMaximum = 99, intStep = 1, decimals = 2;
        double doubleValue = 0, doubleMinimum = 0, doubleMaximum = 99, doubleStep = 1;
        bool enabled = true, seenEnabled = false, seenValue = false, seenMinimum = false;
        bool seenMaximum = false, seenStep = false, seenDecimals = false;
        for (auto* property = element.FirstChildElement(); property; property = property->NextSiblingElement())
        {
            const char* propName = property->Attribute("name");
            const std::string context = std::string("spin box ") + name + ": property " + (propName ? propName : "<unnamed>");
            if (!is(property->Name(), "property") || !propName) fail(file, context + ": expected named property");
            const bool recognized = is(propName, "enabled") || is(propName, "value") || is(propName, "minimum") ||
                is(propName, "maximum") || is(propName, "singleStep") || (floatingPoint && is(propName, "decimals"));
            if (!recognized) { warn(diagnostics, file, name, propName); continue; }
            const auto* value = property->FirstChildElement();
            if (!value || value->NextSiblingElement()) fail(file, context + ": invalid value");
            if (is(propName, "enabled"))
            {
                if (seenEnabled) fail(file, context + ": duplicate property");
                enabled = booleanProperty(*property, file, context);
                seenEnabled = true;
            }
            else if (is(propName, "decimals"))
            {
                if (seenDecimals || !is(value->Name(), "number") || value->QueryIntText(&decimals) != tinyxml2::XML_SUCCESS || decimals < 0 || decimals > 9)
                    fail(file, context + ": expected an integer from 0 through 9");
                seenDecimals = true;
            }
            else
            {
                bool* seen = is(propName, "value") ? &seenValue : is(propName, "minimum") ? &seenMinimum :
                             is(propName, "maximum") ? &seenMaximum : &seenStep;
                if (*seen) fail(file, context + ": duplicate property");
                if (floatingPoint)
                {
                    double parsed = 0;
                    if (!is(value->Name(), "double") || value->QueryDoubleText(&parsed) != tinyxml2::XML_SUCCESS || !std::isfinite(parsed))
                        fail(file, context + ": expected a finite double");
                    if (is(propName, "value")) doubleValue = parsed;
                    else if (is(propName, "minimum")) doubleMinimum = parsed;
                    else if (is(propName, "maximum")) doubleMaximum = parsed;
                    else doubleStep = parsed;
                }
                else
                {
                    int parsed = 0;
                    if (!is(value->Name(), "number") || value->QueryIntText(&parsed) != tinyxml2::XML_SUCCESS)
                        fail(file, context + ": expected an integer");
                    if (is(propName, "value")) intValue = parsed;
                    else if (is(propName, "minimum")) intMinimum = parsed;
                    else if (is(propName, "maximum")) intMaximum = parsed;
                    else intStep = parsed;
                }
                *seen = true;
            }
        }
        try
        {
            const auto id = floatingPoint
                ? form.addDoubleSpinBox(parent, name, doubleValue, doubleMinimum, doubleMaximum, doubleStep, decimals)
                : form.addSpinBox(parent, name, intValue, intMinimum, intMaximum, intStep);
            form.setEnabled(id, enabled);
            return id;
        }
        catch (const std::exception& error) { fail(file, std::string("spin box ") + name + ": " + error.what()); }
    }

    ui::WidgetId addSlider(ui::Form& form, ui::WidgetId parent, const XMLElement& element, const std::string& file,
                           std::vector<ui::ImportDiagnostic>& diagnostics)
    {
        const char* name = element.Attribute("name");
        if (!name || !*name) fail(file, "unnamed QSlider");
        int value = 0, minimum = 0, maximum = 99, step = 1;
        bool enabled = true, seenEnabled = false, seenValue = false, seenMinimum = false, seenMaximum = false;
        bool seenStep = false, seenOrientation = false;
        ui::Orientation orientation = ui::Orientation::Horizontal;
        for (auto* property = element.FirstChildElement(); property; property = property->NextSiblingElement())
        {
            const char* propName = property->Attribute("name");
            const std::string context = std::string("slider ") + name + ": property " + (propName ? propName : "<unnamed>");
            if (!is(property->Name(), "property") || !propName) fail(file, context + ": expected named property");
            const bool recognized = is(propName, "enabled") || is(propName, "value") || is(propName, "minimum") ||
                                    is(propName, "maximum") || is(propName, "singleStep") || is(propName, "orientation");
            if (!recognized) { warn(diagnostics, file, name, propName); continue; }
            const auto* typedValue = property->FirstChildElement();
            if (!typedValue || typedValue->NextSiblingElement()) fail(file, context + ": invalid value");
            if (is(propName, "enabled"))
            {
                if (seenEnabled) fail(file, context + ": duplicate property");
                enabled = booleanProperty(*property, file, context);
                seenEnabled = true;
            }
            else if (is(propName, "orientation"))
            {
                if (seenOrientation || !is(typedValue->Name(), "enum")) fail(file, context + ": expected orientation enum");
                if (is(typedValue->GetText(), "Qt::Horizontal")) orientation = ui::Orientation::Horizontal;
                else if (is(typedValue->GetText(), "Qt::Vertical")) orientation = ui::Orientation::Vertical;
                else fail(file, context + ": unsupported orientation");
                seenOrientation = true;
            }
            else
            {
                bool* seen = is(propName, "value") ? &seenValue : is(propName, "minimum") ? &seenMinimum :
                             is(propName, "maximum") ? &seenMaximum : &seenStep;
                int parsed = 0;
                if (*seen || !is(typedValue->Name(), "number") || typedValue->QueryIntText(&parsed) != tinyxml2::XML_SUCCESS)
                    fail(file, context + ": expected an integer value");
                if (is(propName, "value")) value = parsed;
                else if (is(propName, "minimum")) minimum = parsed;
                else if (is(propName, "maximum")) maximum = parsed;
                else step = parsed;
                *seen = true;
            }
        }
        try
        {
            const auto id = form.addSlider(parent, name, value, minimum, maximum, step, orientation);
            form.setEnabled(id, enabled);
            return id;
        }
        catch (const std::exception& error) { fail(file, std::string("slider ") + name + ": " + error.what()); }
    }

    ui::WidgetId addProgressBar(ui::Form& form, ui::WidgetId parent, const XMLElement& element, const std::string& file,
                                std::vector<ui::ImportDiagnostic>& diagnostics)
    {
        const char* name = element.Attribute("name");
        if (!name || !*name) fail(file, "unnamed QProgressBar");
        int value = 0, minimum = 0, maximum = 100;
        bool enabled = true, seenEnabled = false, seenValue = false, seenMinimum = false;
        bool seenMaximum = false, seenOrientation = false;
        ui::Orientation orientation = ui::Orientation::Horizontal;
        for (auto* property = element.FirstChildElement(); property; property = property->NextSiblingElement())
        {
            const char* propName = property->Attribute("name");
            const std::string context = std::string("progress bar ") + name + ": property " + (propName ? propName : "<unnamed>");
            if (!is(property->Name(), "property") || !propName) fail(file, context + ": expected named property");
            const bool recognized = is(propName, "enabled") || is(propName, "value") || is(propName, "minimum") ||
                                    is(propName, "maximum") || is(propName, "orientation");
            if (!recognized) { warn(diagnostics, file, name, propName); continue; }
            const auto* typedValue = property->FirstChildElement();
            if (!typedValue || typedValue->NextSiblingElement()) fail(file, context + ": invalid value");
            if (is(propName, "enabled"))
            {
                if (seenEnabled) fail(file, context + ": duplicate property");
                enabled = booleanProperty(*property, file, context);
                seenEnabled = true;
            }
            else if (is(propName, "orientation"))
            {
                if (seenOrientation || !is(typedValue->Name(), "enum")) fail(file, context + ": expected orientation enum");
                if (is(typedValue->GetText(), "Qt::Horizontal")) orientation = ui::Orientation::Horizontal;
                else if (is(typedValue->GetText(), "Qt::Vertical")) orientation = ui::Orientation::Vertical;
                else fail(file, context + ": unsupported orientation");
                seenOrientation = true;
            }
            else
            {
                bool* seen = is(propName, "value") ? &seenValue : is(propName, "minimum") ? &seenMinimum : &seenMaximum;
                int parsed = 0;
                if (*seen || !is(typedValue->Name(), "number") || typedValue->QueryIntText(&parsed) != tinyxml2::XML_SUCCESS)
                    fail(file, context + ": expected an integer value");
                if (is(propName, "value")) value = parsed;
                else if (is(propName, "minimum")) minimum = parsed;
                else maximum = parsed;
                *seen = true;
            }
        }
        try
        {
            const auto id = form.addProgressBar(parent, name, value, minimum, maximum, orientation);
            form.setEnabled(id, enabled);
            return id;
        }
        catch (const std::exception& error) { fail(file, std::string("progress bar ") + name + ": " + error.what()); }
    }

    ui::WidgetId addTextWidget(ui::Form& form, ui::WidgetId parent, const XMLElement& element, const std::string& file,
                               std::vector<ui::ImportDiagnostic>& diagnostics)
    {
        const bool label = is(element.Attribute("class"), "QLabel");
        const bool input = is(element.Attribute("class"), "QLineEdit");
        const bool checkbox = is(element.Attribute("class"), "QCheckBox");
        const bool comboBox = is(element.Attribute("class"), "QComboBox");
        const bool spinBox = is(element.Attribute("class"), "QSpinBox");
        const bool doubleSpinBox = is(element.Attribute("class"), "QDoubleSpinBox");
        const bool slider = is(element.Attribute("class"), "QSlider");
        const bool progressBar = is(element.Attribute("class"), "QProgressBar");
        const bool pushButton = is(element.Attribute("class"), "QPushButton");
        const bool toolButton = is(element.Attribute("class"), "QToolButton");
        if (!is(element.Name(), "widget") || (!label && !input && !checkbox && !comboBox && !spinBox && !doubleSpinBox && !slider && !progressBar && !pushButton && !toolButton) || !element.Attribute("name"))
            fail(file, std::string("unsupported or unnamed widget ") + (element.Attribute("name") ? element.Attribute("name") : "<missing name>") +
                       ": class " + (element.Attribute("class") ? element.Attribute("class") : "<missing class>"));
        if (comboBox) return addComboBox(form, parent, element, file, diagnostics);
        if (spinBox || doubleSpinBox) return addSpinBox(form, parent, element, file, diagnostics, doubleSpinBox);
        if (slider) return addSlider(form, parent, element, file, diagnostics);
        if (progressBar) return addProgressBar(form, parent, element, file, diagnostics);
        const char* name = element.Attribute("name");
        ui::WidgetSizing sizing;
        bool seenMin = false, seenMax = false, seenPolicy = false;
        if (checkbox)
        {
            std::string text;
            bool checked = false, enabled = true, seenText = false, seenChecked = false, seenEnabled = false;
            for (auto* property = element.FirstChildElement(); property; property = property->NextSiblingElement())
            {
                const char* propertyName = property->Attribute("name");
                const auto* value = property->FirstChildElement();
                const std::string context = std::string("widget ") + name + ": property " + (propertyName ? propertyName : "<unnamed>");
                if (is(property->Name(), "property") && propertyName && !is(propertyName, "enabled") &&
                    !is(propertyName, "text") && !is(propertyName, "checked") && !is(propertyName, "minimumSize") &&
                    !is(propertyName, "maximumSize") && !is(propertyName, "sizePolicy"))
                { warn(diagnostics, file, name, propertyName); continue; }
                if (!is(property->Name(), "property") || !value || value->NextSiblingElement()) fail(file, context + ": invalid value");
                if (sizeBoundProperty(*property, sizing, seenMin, seenMax, file, context)) {}
                else if (sizePolicyProperty(*property, sizing, seenPolicy, file, context)) {}
                else if (is(propertyName, "enabled") && !seenEnabled)
                {
                    enabled = booleanProperty(*property, file, context);
                    seenEnabled = true;
                }
                else if (is(propertyName, "text") && !seenText && is(value->Name(), "string"))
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
            try { const auto id = form.addCheckbox(parent, name, std::move(text), checked); form.setEnabled(id, enabled); form.setSizing(id, sizing); return id; }
            catch (const std::invalid_argument& error) { fail(file, std::string("widget ") + name + ": " + error.what()); }
        }
        const XMLElement* text = nullptr;
        bool enabled = true, seenEnabled = false, seenText = false, seenIcon = false, seenIconSize = false, seenToolButtonStyle = false;
        bool checkable = false, checked = false, seenCheckable = false, seenChecked = false;
        std::string iconPath;
        int iconWidth = 16, iconHeight = 16;
        ui::ButtonContent content = pushButton ? ui::ButtonContent::TextAndIcon : ui::ButtonContent::IconOnly;
        for (auto* property = element.FirstChildElement(); property; property = property->NextSiblingElement())
        {
            const char* propName = property->Attribute("name");
            const std::string context = std::string("widget ") + name + ": property " + (propName ? propName : "<unnamed>");
            if (!is(property->Name(), "property")) fail(file, context + ": unsupported element");
            if ((is(propName, "icon") || is(propName, "iconSize")) && !pushButton && !toolButton)
            { warn(diagnostics, file, name, propName); continue; }
            if (is(propName, "toolButtonStyle") && !toolButton)
            { warn(diagnostics, file, name, propName); continue; }
            if (is(propName, "autoExclusive"))
            {
                if (booleanProperty(*property, file, context)) warn(diagnostics, file, name, "exclusive button groups");
                continue;
            }
            if (propName && !is(propName, "enabled") && !is(propName, "text") && !is(propName, "checkable") &&
                !is(propName, "checked") && !is(propName, "icon") &&
                !is(propName, "iconSize") && !is(propName, "toolButtonStyle") && !is(propName, "minimumSize") &&
                !is(propName, "maximumSize") && !is(propName, "sizePolicy"))
            { warn(diagnostics, file, name, propName); continue; }
            if (sizeBoundProperty(*property, sizing, seenMin, seenMax, file, context)) {}
            else if (sizePolicyProperty(*property, sizing, seenPolicy, file, context)) {}
            else if (is(propName, "icon") && !seenIcon)
            {
                iconPath = resolveButtonIcon(*property, file, name, diagnostics);
                seenIcon = true;
            }
            else if (is(propName, "iconSize") && !seenIconSize)
            {
                const auto* size = property->FirstChildElement();
                const auto* width = size ? size->FirstChildElement("width") : nullptr;
                const auto* height = size ? size->FirstChildElement("height") : nullptr;
                if (!size || !is(size->Name(), "size") || size->NextSiblingElement() || !width || !height ||
                    size->FirstChildElement() != width || width->NextSiblingElement() != height || height->NextSiblingElement() ||
                    width->QueryIntText(&iconWidth) != tinyxml2::XML_SUCCESS || height->QueryIntText(&iconHeight) != tinyxml2::XML_SUCCESS ||
                    iconWidth <= 0 || iconHeight <= 0 || iconWidth > 512 || iconHeight > 512)
                    fail(file, context + ": expected positive icon size up to 512x512");
                seenIconSize = true;
            }
            else if (is(propName, "toolButtonStyle") && !seenToolButtonStyle)
            {
                const auto* value = property->FirstChildElement();
                if (!value || !is(value->Name(), "enum") || value->NextSiblingElement()) fail(file, context + ": expected tool button style enum");
                if (is(value->GetText(), "Qt::ToolButtonIconOnly")) content = ui::ButtonContent::IconOnly;
                else if (is(value->GetText(), "Qt::ToolButtonTextOnly")) content = ui::ButtonContent::TextOnly;
                else if (is(value->GetText(), "Qt::ToolButtonTextBesideIcon")) content = ui::ButtonContent::TextAndIcon;
                else if (is(value->GetText(), "Qt::ToolButtonTextUnderIcon")) content = ui::ButtonContent::TextUnderIcon;
                else fail(file, context + ": unsupported tool button style");
                seenToolButtonStyle = true;
            }
            else if (is(propName, "checkable") && !seenCheckable)
            {
                checkable = booleanProperty(*property, file, context);
                seenCheckable = true;
            }
            else if (is(propName, "checked") && !seenChecked)
            {
                checked = booleanProperty(*property, file, context);
                seenChecked = true;
            }
            else if (is(propName, "enabled") && !seenEnabled)
            {
                enabled = booleanProperty(*property, file, context);
                seenEnabled = true;
            }
            else if (is(propName, "text") && !seenText)
            {
                text = property->FirstChildElement();
                if (!text || !is(text->Name(), "string") || text->NextSiblingElement())
                    fail(file, std::string("widget ") + name + ": invalid text property");
                seenText = true;
            }
            else fail(file, context + ": unsupported or duplicate property");
        }
        if (!seenText && !input && !toolButton && iconPath.empty()) fail(file, std::string("widget ") + name + ": expected text or an icon");
        if (toolButton && !seenToolButtonStyle) content = iconPath.empty() ? ui::ButtonContent::TextOnly : ui::ButtonContent::IconOnly;
        const char* value = text && text->GetText() ? text->GetText() : "";
        try
        {
            ui::WidgetId id;
            if (label) id = form.addLabel(parent, name, value);
            else if (input) id = form.addTextInput(parent, name, value);
            else id = form.addButton(parent, name, value, std::move(iconPath), iconWidth, iconHeight, content, checkable, checked);
            form.setEnabled(id, enabled);
            form.setSizing(id, sizing);
            return id;
        }
        catch (const std::invalid_argument& error) { fail(file, std::string("widget ") + name + ": " + error.what()); }
    }

    ui::WidgetId addSpacer(ui::Form& form, ui::WidgetId parent, const XMLElement& element, const std::string& file,
                           std::vector<ui::ImportDiagnostic>& diagnostics)
    {
        const char* name = element.Attribute("name");
        if (!name || !*name) fail(file, "unnamed spacer");
        ui::Spacer spacer;
        bool seenOrientation = false, seenSize = false, seenPolicy = false;
        for (auto* property = element.FirstChildElement(); property; property = property->NextSiblingElement())
        {
            const char* propName = property->Attribute("name");
            const std::string context = std::string("spacer ") + name + ": property " + (propName ? propName : "<unnamed>");
            if (is(property->Name(), "property") && propName && !is(propName, "orientation") &&
                !is(propName, "sizeType") && !is(propName, "sizeHint"))
            { warn(diagnostics, file, name, propName); continue; }
            const auto* value = property->FirstChildElement();
            if (!is(property->Name(), "property") || !value || value->NextSiblingElement()) fail(file, context + ": invalid value");
            if (is(propName, "orientation") && !seenOrientation && is(value->Name(), "enum"))
            {
                if (is(value->GetText(), "Qt::Horizontal")) spacer.orientation = ui::Orientation::Horizontal;
                else if (is(value->GetText(), "Qt::Vertical")) spacer.orientation = ui::Orientation::Vertical;
                else fail(file, context + ": unsupported orientation");
                seenOrientation = true;
            }
            else if (is(propName, "sizeType") && !seenPolicy && is(value->Name(), "enum"))
            {
                if (is(value->GetText(), "QSizePolicy::Fixed")) spacer.policy = ui::SizePolicy::Fixed;
                else if (is(value->GetText(), "QSizePolicy::Expanding")) spacer.policy = ui::SizePolicy::Expanding;
                else fail(file, context + ": unsupported size policy");
                seenPolicy = true;
            }
            else if (is(propName, "sizeHint") && !seenSize && is(value->Name(), "size"))
            {
                const auto* width = value->FirstChildElement("width");
                const auto* height = value->FirstChildElement("height");
                if (!width || !height || value->FirstChildElement() != width || width->NextSiblingElement() != height || height->NextSiblingElement())
                    fail(file, context + ": expected width and height");
                spacer.width = static_cast<float>(nonnegative(*width, file, context));
                spacer.height = static_cast<float>(nonnegative(*height, file, context));
                seenSize = true;
            }
            else fail(file, context + ": unsupported, duplicate or invalid property");
        }
        try { return form.addSpacer(parent, name, spacer); }
        catch (const std::invalid_argument& error) { fail(file, std::string("spacer ") + name + ": " + error.what()); }
    }

    ui::WidgetId addLayout(ui::Form& form, ui::WidgetId parent, const XMLElement& layout, const std::string& file, int defaultMargin, int defaultSpacing,
                           std::vector<ui::ImportDiagnostic>& diagnostics);

    ui::WidgetId addContainerWidget(ui::Form& form, ui::WidgetId parent, const XMLElement& element, const std::string& file,
                                    int defaultMargin, int defaultSpacing, std::vector<ui::ImportDiagnostic>& diagnostics)
    {
        const char* name = element.Attribute("name");
        const bool groupBox = is(element.Attribute("class"), "QGroupBox");
        if (!name || !*name) fail(file, groupBox ? "unnamed QGroupBox" : "unnamed QWidget container");
        ui::WidgetSizing sizing;
        bool enabled = true, seenEnabled = false, seenMin = false, seenMax = false, seenPolicy = false;
        bool seenTitle = false, seenCheckable = false;
        std::string title;
        const XMLElement* child = nullptr;
        for (auto* entry = element.FirstChildElement(); entry; entry = entry->NextSiblingElement())
        {
            if (is(entry->Name(), "buttongroup"))
            {
                warn(diagnostics, file, entry->Attribute("name") ? entry->Attribute("name") : name, "exclusive button groups");
                continue;
            }
            if (is(entry->Name(), "property"))
            {
                const char* property = entry->Attribute("name");
                const std::string context = std::string("widget ") + name + ": property " + (property ? property : "<unnamed>");
                if (sizeBoundProperty(*entry, sizing, seenMin, seenMax, file, context)) continue;
                if (sizePolicyProperty(*entry, sizing, seenPolicy, file, context)) continue;
                if (groupBox && is(property, "title"))
                {
                    if (seenTitle) fail(file, context + ": duplicate property");
                    title = qtDisplayText(stringProperty(*entry, file, context));
                    seenTitle = true;
                }
                else if (groupBox && is(property, "checkable"))
                {
                    if (seenCheckable) fail(file, context + ": duplicate property");
                    const bool checkable = booleanProperty(*entry, file, context);
                    if (checkable) warn(diagnostics, file, name, "checkable QGroupBox");
                    seenCheckable = true;
                }
                else if (is(property, "enabled"))
                {
                    if (seenEnabled) fail(file, context + ": duplicate property");
                    enabled = booleanProperty(*entry, file, context);
                    seenEnabled = true;
                }
                else if (property) warn(diagnostics, file, name, property);
                else fail(file, context + ": missing name");
            }
            else
            {
                if (child) fail(file, std::string("widget ") + name + ": expected at most one child widget or layout");
                child = entry;
            }
        }
        ui::WidgetId id;
        try
        {
            id = groupBox ? form.addGroupBox(parent, name, std::move(title)) : form.addContainer(parent, name);
            form.setEnabled(id, enabled);
            form.setSizing(id, sizing);
        }
        catch (const std::invalid_argument& error) { fail(file, std::string("widget ") + name + ": " + error.what()); }
        if (child)
        {
            if (is(child->Name(), "layout")) addLayout(form, id, *child, file, defaultMargin, defaultSpacing, diagnostics);
            else if (is(child->Name(), "widget") && is(child->Attribute("class"), "QWidget"))
                addContainerWidget(form, id, *child, file, defaultMargin, defaultSpacing, diagnostics);
            else if (is(child->Name(), "widget") && is(child->Attribute("class"), "QGroupBox"))
                addContainerWidget(form, id, *child, file, defaultMargin, defaultSpacing, diagnostics);
            else addTextWidget(form, id, *child, file, diagnostics);
        }
        return id;
    }

    ui::WidgetId addLayout(ui::Form& form, ui::WidgetId parent, const XMLElement& layout, const std::string& file, int defaultMargin, int defaultSpacing,
                           std::vector<ui::ImportDiagnostic>& diagnostics)
    {
        const bool vertical = is(layout.Attribute("class"), "QVBoxLayout");
        if ((!vertical && !is(layout.Attribute("class"), "QHBoxLayout")) || !layout.Attribute("name"))
            fail(file, std::string("unsupported or unnamed layout ") + (layout.Attribute("name") ? layout.Attribute("name") : "<missing name>") +
                       ": class " + (layout.Attribute("class") ? layout.Attribute("class") : "<missing class>"));
        const std::string context = std::string("layout ") + layout.Attribute("name");
        ui::Margins margins{defaultMargin, defaultMargin, defaultMargin, defaultMargin};
        int spacing = defaultSpacing;
        for (auto* child = layout.FirstChildElement(); child; child = child->NextSiblingElement())
        {
            if (!is(child->Name(), "property")) continue;
            const char* name = child->Attribute("name");
            if (name && !is(name, "leftMargin") && !is(name, "topMargin") && !is(name, "rightMargin") &&
                !is(name, "bottomMargin") && !is(name, "spacing"))
            { warn(diagnostics, file, layout.Attribute("name"), name); continue; }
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
        std::vector<ui::WidgetId> items;
        for (auto* item = layout.FirstChildElement(); item; item = item->NextSiblingElement())
        {
            if (is(item->Name(), "property")) continue;
            const auto* child = item->FirstChildElement();
            if (!is(item->Name(), "item") || !child || child->NextSiblingElement())
                fail(file, context + ": expected item containing one widget or layout");
            if (const auto* attr = item->FirstAttribute())
                fail(file, context + ": unsupported item attribute " + attr->Name());
            if (is(child->Name(), "layout")) items.push_back(addLayout(form, id, *child, file, defaultMargin, defaultSpacing, diagnostics));
            else if (is(child->Name(), "spacer")) items.push_back(addSpacer(form, id, *child, file, diagnostics));
            else if (is(child->Name(), "widget") && is(child->Attribute("class"), "QWidget"))
                items.push_back(addContainerWidget(form, id, *child, file, defaultMargin, defaultSpacing, diagnostics));
            else if (is(child->Name(), "widget") && is(child->Attribute("class"), "QGroupBox"))
                items.push_back(addContainerWidget(form, id, *child, file, defaultMargin, defaultSpacing, diagnostics));
            else items.push_back(addTextWidget(form, id, *child, file, diagnostics));
        }
        if (const char* stretch = layout.Attribute("stretch"))
        {
            std::string_view remaining(stretch);
            std::size_t index = 0;
            while (true)
            {
                const auto comma = remaining.find(',');
                auto token = remaining.substr(0, comma);
                while (!token.empty() && std::isspace(static_cast<unsigned char>(token.front()))) token.remove_prefix(1);
                while (!token.empty() && std::isspace(static_cast<unsigned char>(token.back()))) token.remove_suffix(1);
                int factor = 0;
                const auto result = std::from_chars(token.data(), token.data() + token.size(), factor);
                if (token.empty() || result.ec != std::errc{} || result.ptr != token.data() + token.size() || factor < 0)
                    fail(file, context + ": invalid stretch factor");
                if (index >= items.size()) fail(file, context + ": stretch count does not match item count");
                if (factor > 0)
                {
                    auto sizing = form.widget(items[index]).sizing;
                    (vertical ? sizing.vertical : sizing.horizontal).stretch = factor;
                    form.setSizing(items[index], sizing);
                }
                ++index;
                if (comma == std::string_view::npos) break;
                remaining.remove_prefix(comma + 1);
            }
            if (index != items.size()) fail(file, context + ": stretch count does not match item count");
        }
        return id;
    }
}

namespace ui
{
    ImportResult importQt5Form(const std::string& filename)
    {
        std::vector<ImportDiagnostic> diagnostics;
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
            else if (is(element->Name(), "resources"))
            {
                for (auto* include = element->FirstChildElement(); include; include = include->NextSiblingElement())
                {
                    if (!is(include->Name(), "include")) fail(filename, std::string("unsupported resources element: ") + include->Name());
                    warn(diagnostics, filename, include->Attribute("location") ? include->Attribute("location") : "resources", "Qt resource collection");
                }
            }
            else if (is(element->Name(), "buttongroups"))
            {
                for (auto* group = element->FirstChildElement(); group; group = group->NextSiblingElement())
                {
                    if (!is(group->Name(), "buttongroup")) fail(filename, std::string("unsupported button groups element: ") + group->Name());
                    warn(diagnostics, filename, group->Attribute("name") ? group->Attribute("name") : "<unnamed>", "exclusive button groups");
                }
            }
            else if (is(element->Name(), "connections") && !element->FirstChildElement()) {}
            else if (is(element->Name(), "connections"))
            {
                const auto* connection = element->FirstChildElement("connection");
                const auto* sender = connection ? connection->FirstChildElement("sender") : nullptr;
                fail(filename, std::string("unsupported connections for sender ") + (sender && sender->GetText() ? sender->GetText() : "<unknown>"));
            }
            else fail(filename, std::string("unsupported ui element: ") + element->Name());
        }
        const auto* root = ui->FirstChildElement("widget");
        const bool mainWindow = root && is(root->Attribute("class"), "QMainWindow");
        if (!root || (!mainWindow && !is(root->Attribute("class"), "QWidget")) || !root->Attribute("name"))
            fail(filename, "expected named QWidget or QMainWindow root");
        Form form(root->Attribute("name"));
        WidgetSizing rootSizing;
        bool seenMin = false, seenMax = false, seenPolicy = false;
        const XMLElement* child = nullptr;
        const XMLElement* centralWidget = nullptr;
        const XMLElement* menuBar = nullptr;
        const XMLElement* statusBar = nullptr;
        bool seenEnabled = false, seenGeometry = false;
        for (auto* element = root->FirstChildElement(); element; element = element->NextSiblingElement())
        {
            if (is(element->Name(), "property"))
            {
                const char* name = element->Attribute("name");
                const std::string context = std::string("widget ") + root->Attribute("name") + ": property " + (name ? name : "<unnamed>");
                if (sizeBoundProperty(*element, rootSizing, seenMin, seenMax, filename, context)) continue;
                if (sizePolicyProperty(*element, rootSizing, seenPolicy, filename, context)) continue;
                if (is(name, "geometry") && !seenGeometry)
                {
                    const auto* rect = element->FirstChildElement();
                    const auto* x = rect ? rect->FirstChildElement("x") : nullptr;
                    const auto* y = rect ? rect->FirstChildElement("y") : nullptr;
                    const auto* width = rect ? rect->FirstChildElement("width") : nullptr;
                    const auto* height = rect ? rect->FirstChildElement("height") : nullptr;
                    int xValue = 0, yValue = 0, widthValue = 0, heightValue = 0;
                    if (!rect || !is(rect->Name(), "rect") || rect->NextSiblingElement() || !x || !y || !width || !height ||
                        rect->FirstChildElement() != x || x->NextSiblingElement() != y || y->NextSiblingElement() != width ||
                        width->NextSiblingElement() != height || height->NextSiblingElement() ||
                        x->QueryIntText(&xValue) != tinyxml2::XML_SUCCESS || y->QueryIntText(&yValue) != tinyxml2::XML_SUCCESS ||
                        width->QueryIntText(&widthValue) != tinyxml2::XML_SUCCESS || height->QueryIntText(&heightValue) != tinyxml2::XML_SUCCESS ||
                        widthValue <= 0 || heightValue <= 0)
                        fail(filename, context + ": expected rectangle with positive width and height");
                    form.setInitialSize({widthValue, heightValue});
                    seenGeometry = true;
                    continue;
                }
                if (is(name, "geometry")) fail(filename, context + ": duplicate geometry");
                if (name && !is(name, "enabled")) { warn(diagnostics, filename, root->Attribute("name"), name); continue; }
                if (!is(element->Attribute("name"), "enabled") || seenEnabled)
                    fail(filename, std::string("widget ") + root->Attribute("name") + ": unsupported or duplicate property");
                form.setEnabled(form.root(), booleanProperty(*element, filename, std::string("widget ") + root->Attribute("name") + ": property enabled"));
                seenEnabled = true;
            }
            else
            {
                if (is(element->Name(), "buttongroup"))
                {
                    warn(diagnostics, filename, element->Attribute("name") ? element->Attribute("name") : root->Attribute("name"), "exclusive button groups");
                    continue;
                }
                if (!mainWindow)
                {
                    if (child) fail(filename, "root must contain one widget or layout");
                    child = element;
                    continue;
                }
                if (is(element->Name(), "action")) continue;
                if (is(element->Name(), "widget") && is(element->Attribute("class"), "QWidget"))
                {
                    if (centralWidget) fail(filename, "QMainWindow has multiple central widgets");
                    centralWidget = element;
                }
                else if (is(element->Name(), "widget") && is(element->Attribute("class"), "QMenuBar"))
                {
                    if (menuBar) fail(filename, "QMainWindow has multiple menu bars");
                    menuBar = element;
                }
                else if (is(element->Name(), "widget") && is(element->Attribute("class"), "QStatusBar"))
                {
                    if (statusBar) fail(filename, "QMainWindow has multiple status bars");
                    statusBar = element;
                }
                else fail(filename, std::string("QMainWindow: unsupported child ") + element->Name());
            }
        }
        try { form.setSizing(form.root(), rootSizing); }
        catch (const std::invalid_argument& error) { fail(filename, std::string("widget ") + root->Attribute("name") + ": " + error.what()); }
        if (mainWindow)
        {
            if (!centralWidget) fail(filename, "QMainWindow requires a central QWidget");
            if (!menuBar) fail(filename, "QMainWindow requires a QMenuBar");
            addMenuBar(form, *menuBar, *root, filename, diagnostics);
            addContainerWidget(form, form.root(), *centralWidget, filename, defaultMargin, defaultSpacing, diagnostics);
            if (statusBar) addStatusBar(form, *statusBar, filename, diagnostics);
        }
        else
        {
            if (!child) fail(filename, "root must contain one widget or layout");
            if (is(child->Name(), "layout")) addLayout(form, form.root(), *child, filename, defaultMargin, defaultSpacing, diagnostics);
            else if (is(child->Name(), "widget") && is(child->Attribute("class"), "QWidget"))
                addContainerWidget(form, form.root(), *child, filename, defaultMargin, defaultSpacing, diagnostics);
            else if (is(child->Name(), "widget") && is(child->Attribute("class"), "QGroupBox"))
                addContainerWidget(form, form.root(), *child, filename, defaultMargin, defaultSpacing, diagnostics);
            else addTextWidget(form, form.root(), *child, filename, diagnostics);
        }
        return {std::move(form), std::move(diagnostics)};
    }

    Form loadQt5Form(const std::string& filename)
    {
        auto result = importQt5Form(filename);
        for (const auto& diagnostic : result.diagnostics)
            std::cerr << diagnostic.file << ": warning: " << diagnostic.object << ": property " << diagnostic.property << ": " << diagnostic.message << '\n';
        return std::move(result.form);
    }
}
