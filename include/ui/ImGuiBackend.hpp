#pragma once

#include <ui/Event.hpp>

namespace ui
{
    class ImageTextures;

    // Draws the form during the caller's active ImGui frame. The application
    // owns the ImGui context, frame lifecycle and window, and dispatches events
    // after drawing. All references must remain valid for the duration of the call.
    void drawForm(const Form& form, const Theme& theme, ClickEvents& clicks, TextEvents& edits,
                  CheckboxEvents& toggles, ComboBoxEvents& combos, SpinBoxEvents& spins, SliderEvents& sliders);

    void drawForm(const Form& form, const Theme& theme, ClickEvents& clicks, TextEvents& edits,
                  CheckboxEvents& toggles, ComboBoxEvents& combos, SpinBoxEvents& spins, SliderEvents& sliders,
                  const ImageTextures* images);
}
