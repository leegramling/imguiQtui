#pragma once

#include "FormComponents.hpp"

#include <utility>

inline ui::Form makePropertiesBuilderForm()
{
    ui::FormBuilder builder("PropertiesForm");
    builder.initialSize({480, 240});
    builder.root().vertical("mainLayout", [](ui::LayoutBuilder& column) {
        column.label("titleLabel", "Properties");
        ui::components::labeledTextInput(column, "name", "Name", "Example");
        column.checkbox("visibleCheckBox", "Visible", true);
        ui::components::actionRow(column, "buttonRow", {{"applyButton", "Apply"}, {"resetButton", "Reset"}}, "buttonSpacer");
        column.spacer("bottomSpacer", {ui::Orientation::Vertical, 0, 0, ui::SizePolicy::Expanding});
    }, {12, 12, 12, 12}, 8);
    return builder.build();
}
