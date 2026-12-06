#pragma once

#include <ui/Event.hpp>

#include <iosfwd>

// Returns false for forms other than the properties demo. References must outlive callbacks.
bool bindPropertiesCallbacks(ui::Form& form, ui::ClickEvents& clicks, ui::CheckboxEvents& toggles, std::ostream& output);
