#pragma once

#include <ui/Event.hpp>

namespace ui
{
    void drawForm(const Form& form, const Theme& theme, ClickEvents& clicks, TextEvents& edits, CheckboxEvents& toggles);
}
