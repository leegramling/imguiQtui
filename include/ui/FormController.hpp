#pragma once

#include <ui/Event.hpp>

#include <utility>

namespace ui
{
    // Coordinates application-owned callbacks for one loaded form. The Form must
    // outlive this controller; callback captures must remain valid until removed.
    class FormController
    {
    public:
        explicit FormController(Form& form);
        FormController(const FormController&) = delete;
        FormController& operator=(const FormController&) = delete;
        FormController(FormController&&) = delete;
        FormController& operator=(FormController&&) = delete;

        Form& form() noexcept { return form_; }
        const Form& form() const noexcept { return form_; }
        ClickEvents& clicks() noexcept { return clicks_; }
        TextEvents& textEdits() noexcept { return textEdits_; }
        CheckboxEvents& checkboxes() noexcept { return checkboxes_; }
        ComboBoxEvents& comboBoxes() noexcept { return comboBoxes_; }
        SpinBoxEvents& spinBoxes() noexcept { return spinBoxes_; }
        SliderEvents& sliders() noexcept { return sliders_; }
        const std::string& statusMessage(std::string_view name) const { return form_.getStatusMessage(name); }
        void setStatusMessage(std::string_view name, std::string message) { form_.setStatusMessage(name, std::move(message)); }

        // Dispatches one snapshot in the fixed order: clicks, text, checkboxes,
        // combo boxes, spin boxes, sliders. Callback-triggered edits wait for the
        // next call. Recursive dispatch is ignored.
        void dispatchEvents();

    private:
        Form& form_;
        ClickEvents clicks_;
        TextEvents textEdits_;
        CheckboxEvents checkboxes_;
        ComboBoxEvents comboBoxes_;
        SpinBoxEvents spinBoxes_;
        SliderEvents sliders_;
        bool dispatching_ = false;
    };
}
