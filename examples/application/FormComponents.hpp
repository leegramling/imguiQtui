#pragma once

#include <ui/FormBuilder.hpp>

#include <string>
#include <stdexcept>
#include <utility>
#include <vector>

namespace ui::components
{
    struct LabeledTextInput
    {
        WidgetId row = 0;
        WidgetId label = 0;
        WidgetId input = 0;
    };

    inline LabeledTextInput labeledTextInput(LayoutBuilder& parent, std::string prefix,
                                             std::string labelText, std::string value, int spacing = 8)
    {
        LabeledTextInput field;
        const std::string rowName = prefix + "Row";
        const std::string labelName = prefix + "Label";
        const std::string inputName = prefix + "Edit";
        field.row = parent.horizontal(rowName, [&](LayoutBuilder& row) {
            field.label = row.label(labelName, std::move(labelText));
            field.input = row.textInput(inputName, std::move(value));
            row.addStyleClass(field.label, "form-label");
            row.addStyleClass(field.input, "form-control");
            row.stretch(field.input, 1);
        }, {}, spacing);
        parent.addStyleClass(field.row, "form-field");
        return field;
    }

    inline void actionRow(LayoutBuilder& parent, std::string rowName,
                          std::vector<std::pair<std::string, std::string>> actions,
                          std::string spacerName, int spacing = 8)
    {
        parent.horizontal(std::move(rowName), [&](LayoutBuilder& row) {
            for (auto& [name, text] : actions) row.button(std::move(name), std::move(text));
            row.spacer(std::move(spacerName), {Orientation::Horizontal, 0, 0, SizePolicy::Expanding});
        }, {}, spacing);
    }

    struct NamedValue
    {
        std::string key;
        std::string label;
        std::string value;
    };

    inline WidgetId namedValueRows(LayoutBuilder& parent, std::string listName,
                                   const std::vector<NamedValue>& records, int spacing = 4)
    {
        const std::string rowPrefix = listName + ".record.";
        return parent.vertical(std::move(listName), [&](LayoutBuilder& list) {
            for (const auto& record : records)
            {
                if (record.key.empty()) throw std::invalid_argument("record key must not be empty");
                const std::string prefix = rowPrefix + record.key;
                list.horizontal(prefix + ".row", [&](LayoutBuilder& row) {
                    const auto label = row.label(prefix + ".label", record.label);
                    const auto value = row.label(prefix + ".value", record.value);
                    const auto action = row.button(prefix + ".action", "Open");
                    row.addStyleClass(label, "record-label");
                    row.addStyleClass(value, "record-value");
                    row.addStyleClass(action, "record-action");
                    row.stretch(value, 1);
                }, {}, spacing);
            }
        }, {}, spacing);
    }
}
