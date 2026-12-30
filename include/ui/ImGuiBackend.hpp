#pragma once

#include <ui/Event.hpp>

namespace ui
{
    class ImageTextures;
    class TestHarness;

    // Draws the form during the caller's active ImGui frame. The application
    // owns the ImGui context, frame lifecycle and window, and dispatches events
    // after drawing. All references must remain valid for the duration of the call.
    void drawForm(const Form& form, const Theme& theme, ClickEvents& clicks, TextEvents& edits,
                  CheckboxEvents& toggles, ComboBoxEvents& combos, SpinBoxEvents& spins, SliderEvents& sliders);

    void drawForm(const Form& form, const Theme& theme, ClickEvents& clicks, TextEvents& edits,
                  CheckboxEvents& toggles, ComboBoxEvents& combos, SpinBoxEvents& spins, SliderEvents& sliders,
                  const ImageTextures* images);

    // The same, reporting every widget to the harness by name and taking its
    // scripted input. See ui/Testing.hpp.
    void drawForm(const Form& form, const Theme& theme, ClickEvents& clicks, TextEvents& edits,
                  CheckboxEvents& toggles, ComboBoxEvents& combos, SpinBoxEvents& spins, SliderEvents& sliders,
                  const ImageTextures* images, TestHarness* harness);
}
