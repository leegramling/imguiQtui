#pragma once

#include <ui/FormBuilder.hpp>

inline ui::Form makePropertiesBuilderForm()
{
    ui::FormBuilder builder("PropertiesForm");
    builder.initialSize({480, 240});
    builder.root().vertical("mainLayout", [](ui::LayoutBuilder& column) {
        column.label("titleLabel", "Properties");
        column.horizontal("nameRow", [](ui::LayoutBuilder& row) {
            row.label("nameLabel", "Name");
            const auto input = row.textInput("nameEdit", "Example");
            row.stretch(input, 1);
        }, {}, 8);
        column.checkbox("visibleCheckBox", "Visible", true);
        column.horizontal("buttonRow", [](ui::LayoutBuilder& row) {
            row.button("applyButton", "Apply");
            row.button("resetButton", "Reset");
            row.spacer("buttonSpacer", {ui::Orientation::Horizontal, 0, 0, ui::SizePolicy::Expanding});
        }, {}, 8);
        column.spacer("bottomSpacer", {ui::Orientation::Vertical, 0, 0, ui::SizePolicy::Expanding});
    }, {12, 12, 12, 12}, 8);
    return builder.build();
}
