#pragma once

#include <ui/FormBuilder.hpp>

#include <string>
#include <utility>
#include <vector>

namespace ui::components
{
    inline WidgetId labeledTextInput(LayoutBuilder& parent, std::string prefix,
                                     std::string labelText, std::string value, int spacing = 8)
    {
        WidgetId input = 0;
        parent.horizontal(prefix + "Row", [&](LayoutBuilder& row) {
            row.label(prefix + "Label", std::move(labelText));
            input = row.textInput(prefix + "Edit", std::move(value));
            row.stretch(input, 1);
        }, {}, spacing);
        return input;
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
