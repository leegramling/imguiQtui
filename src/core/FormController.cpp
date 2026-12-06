#include <ui/FormController.hpp>

#include <utility>

namespace ui
{
    FormController::FormController(Form& form)
        : form_(form), clicks_(form), textEdits_(form), checkboxes_(form), comboBoxes_(form), spinBoxes_(form), sliders_(form)
    {
    }

    void FormController::dispatchEvents()
    {
        if (dispatching_ || clicks_.dispatching_ || textEdits_.dispatching_ || checkboxes_.dispatching_ ||
            comboBoxes_.dispatching_ || spinBoxes_.dispatching_ || sliders_.dispatching_)
            return;

        dispatching_ = true;
        auto clickBatch = std::exchange(clicks_.pending_, {});
        auto buttonToggleBatch = std::exchange(clicks_.pendingToggles_, {});
        auto textBatch = std::exchange(textEdits_.pending_, {});
        auto checkboxBatch = std::exchange(checkboxes_.pending_, {});
        auto comboBatch = std::exchange(comboBoxes_.pending_, {});
        auto spinBatch = std::exchange(spinBoxes_.pending_, {});
        auto sliderBatch = std::exchange(sliders_.pending_, {});
        clicks_.dispatching_ = textEdits_.dispatching_ = checkboxes_.dispatching_ = true;
        comboBoxes_.dispatching_ = spinBoxes_.dispatching_ = sliders_.dispatching_ = true;
        try
        {
            clicks_.dispatchBatch(clickBatch, buttonToggleBatch);
            textEdits_.dispatchBatch(textBatch);
            checkboxes_.dispatchBatch(checkboxBatch);
            comboBoxes_.dispatchBatch(comboBatch);
            spinBoxes_.dispatchBatch(spinBatch);
            sliders_.dispatchBatch(sliderBatch);
        }
        catch (...)
        {
            clicks_.dispatching_ = textEdits_.dispatching_ = checkboxes_.dispatching_ = false;
            comboBoxes_.dispatching_ = spinBoxes_.dispatching_ = sliders_.dispatching_ = false;
            dispatching_ = false;
            throw;
        }
        clicks_.dispatching_ = textEdits_.dispatching_ = checkboxes_.dispatching_ = false;
        comboBoxes_.dispatching_ = spinBoxes_.dispatching_ = sliders_.dispatching_ = false;
        dispatching_ = false;
    }
}
