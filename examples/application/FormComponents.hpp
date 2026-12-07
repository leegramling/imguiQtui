#pragma once

#include <ui/FormBuilder.hpp>

#include <string>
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
}
