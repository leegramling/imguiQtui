#include <ui/Qt5Import.hpp>
#include <ui/Layout.hpp>

#include <iostream>
#include <stdexcept>
#include <string>

int main(int argc, char** argv)
{
    if (argc != 6) return 1;
    const auto form = ui::loadQt5Form(argv[1]);
    const auto label = form.find("greetingLabel");
    if (form.widget(form.root()).name != "LabelForm" || !label ||
        std::get<ui::Container>(form.widget(form.root()).value).children != std::vector<ui::WidgetId>{*label} ||
        std::get<ui::Label>(form.widget(*label).value).text != "Hello from Designer") return 2;

    for (const std::string filename : {std::string(argv[2]), std::string(argv[2]) + ".missing"})
    {
        try { ui::loadQt5Form(filename); return 3; }
        catch (const std::runtime_error& error)
        {
            const std::string message = error.what();
            if (message.find(filename) == std::string::npos || message.find("error: XML:") == std::string::npos)
            {
                std::cerr << message << '\n';
                return 4;
            }
        }
    }
    const std::string dir = std::string(argv[3]) + "/";
    const auto explicitForm = ui::loadQt5Form(dir + "vertical_explicit.ui");
    const auto layoutId = explicitForm.find("column");
    const auto first = explicitForm.find("first"), second = explicitForm.find("second");
    if (!layoutId || !first || !second) return 5;
    const auto& layout = std::get<ui::VerticalLayout>(explicitForm.widget(*layoutId).value);
    if (layout.children != std::vector<ui::WidgetId>{*first, *second} ||
        std::get<ui::Label>(explicitForm.widget(*first).value).text != "First" ||
        layout.margins.left != 1 || layout.margins.top != 2 || layout.margins.right != 3 ||
        layout.margins.bottom != 4 || layout.spacing != 5) return 6;
    const auto defaults = ui::loadQt5Form(dir + "vertical_default.ui");
    const auto& defaultLayout = std::get<ui::VerticalLayout>(defaults.widget(*defaults.find("column")).value);
    if (defaultLayout.margins.left != 9 || defaultLayout.margins.top != 3 ||
        defaultLayout.margins.right != 9 || defaultLayout.margins.bottom != 9 || defaultLayout.spacing != 6) return 7;
    const auto fallback = ui::loadQt5Form(dir + "vertical_fallback.ui");
    const auto& fallbackLayout = std::get<ui::VerticalLayout>(fallback.widget(*fallback.find("column")).value);
    if (fallbackLayout.margins.left || fallbackLayout.margins.top || fallbackLayout.margins.right ||
        fallbackLayout.margins.bottom || fallbackLayout.spacing) return 8;
    try { ui::loadQt5Form(dir + "vertical_invalid.ui"); return 9; }
    catch (const std::runtime_error& error)
    {
        const std::string message = error.what();
        if (message.find("vertical_invalid.ui") == std::string::npos ||
            message.find("layout column: property spacing") == std::string::npos) return 10;
    }
    const auto nested = ui::loadQt5Form(dir + "nested_layout.ui");
    const auto column = nested.find("column"), row = nested.find("row"), top = nested.find("top");
    const auto left = nested.find("left"), right = nested.find("right");
    if (!column || !row || !top || !left || !right) return 11;
    const auto& colValue = std::get<ui::VerticalLayout>(nested.widget(*column).value);
    const auto& rowValue = std::get<ui::HorizontalLayout>(nested.widget(*row).value);
    if (colValue.children != std::vector<ui::WidgetId>{*top, *row} ||
        rowValue.children != std::vector<ui::WidgetId>{*left, *right} ||
        rowValue.spacing != 8 || rowValue.margins.left != 2 || colValue.spacing != 3) return 12;
    try { ui::loadQt5Form(dir + "nested_invalid.ui"); return 13; }
    catch (const std::runtime_error& error)
    {
        const std::string message = error.what();
        if (message.find("nested_invalid.ui") == std::string::npos ||
            message.find("layout column: expected item") == std::string::npos) return 14;
    }
    const auto buttons = ui::loadQt5Form(dir + "buttons.ui");
    const auto firstButton = buttons.find("firstButton"), secondButton = buttons.find("secondButton");
    if (!firstButton || !secondButton || firstButton == secondButton ||
        std::get<ui::Button>(buttons.widget(*firstButton).value).text != "Apply" ||
        std::get<ui::Button>(buttons.widget(*secondButton).value).text != "Apply") return 15;
    try { ui::loadQt5Form(dir + "button_invalid.ui"); return 16; }
    catch (const std::runtime_error& error)
    {
        const std::string message = error.what();
        if (message.find("button_invalid.ui") == std::string::npos ||
            message.find("widget badButton: invalid text property") == std::string::npos) return 17;
    }
    const auto inputs = ui::loadQt5Form(dir + "text_inputs.ui");
    if (inputs.getText("initial") != "Café 世界" || !inputs.getText("empty").empty() ||
        !inputs.getText("omitted").empty()) return 18;
    try { ui::loadQt5Form(dir + "text_input_invalid.ui"); return 19; }
    catch (const std::runtime_error& error)
    {
        const std::string message = error.what();
        if (message.find("text_input_invalid.ui") == std::string::npos ||
            message.find("widget input: invalid text property") == std::string::npos) return 20;
    }
    const auto combos = ui::loadQt5Form(dir + "comboboxes.ui");
    const auto mode = combos.find("mode"), defaultMode = combos.find("defaultMode"), emptyMode = combos.find("emptyMode");
    if (!mode || !defaultMode || !emptyMode || combos.getCurrentIndex("mode") != 2 ||
        combos.getCurrentIndex("defaultMode") != 0 || combos.getCurrentIndex("emptyMode") != -1 ||
        std::get<ui::ComboBox>(combos.widget(*mode).value).items != std::vector<std::string>{"Automatic", "Manual", "Custom"}) return 51;
    try { ui::loadQt5Form(dir + "combobox_invalid.ui"); return 52; }
    catch (const std::runtime_error& error)
    {
        if (std::string(error.what()).find("current index is outside its item list") == std::string::npos) return 53;
    }
    const auto spinImport = ui::importQt5Form(dir + "spinboxes.ui");
    const auto& spins = spinImport.form;
    const auto count = spins.find("count"), ratio = spins.find("ratio"), defaultCount = spins.find("defaultCount"), disabledRatio = spins.find("disabledRatio");
    if (!count || !ratio || !defaultCount || !disabledRatio || spins.getIntValue("count") != 7 ||
        spins.getDoubleValue("ratio") != 1.25 || spins.getIntValue("defaultCount") != 0 ||
        spins.isEnabled(*disabledRatio)) return 54;
    if (!spinImport.diagnostics.empty()) return 58;
    const auto& countModel = std::get<ui::SpinBox>(spins.widget(*count).value);
    const auto& ratioModel = std::get<ui::DoubleSpinBox>(spins.widget(*ratio).value);
    if (countModel.minimum != -5 || countModel.maximum != 15 || countModel.step != 2 ||
        ratioModel.minimum != -1.5 || ratioModel.maximum != 2.5 || ratioModel.step != 0.25 || ratioModel.decimals != 2) return 55;
    try { ui::loadQt5Form(dir + "spinbox_invalid_range.ui"); return 56; }
    catch (const std::runtime_error& error)
    {
        const std::string message = error.what();
        if (message.find("spinbox_invalid_range.ui") == std::string::npos ||
            message.find("range must be ordered") == std::string::npos) return 57;
    }
    const auto unsupportedSpin = ui::importQt5Form(dir + "spinbox_unsupported.ui");
    if (unsupportedSpin.diagnostics.size() != 1 || unsupportedSpin.diagnostics.front().object != "count" ||
        unsupportedSpin.diagnostics.front().property != "wrapping") return 59;
    const auto sliderImport = ui::importQt5Form(dir + "sliders.ui");
    const auto& sliders = sliderImport.form;
    const auto horizontalSlider = sliders.find("horizontal"), verticalSlider = sliders.find("vertical");
    if (!horizontalSlider || !verticalSlider || !sliderImport.diagnostics.empty() ||
        sliders.getSliderValue("horizontal") != 15 || sliders.getSliderValue("vertical") != 4) return 60;
    const auto& horizontalModel = std::get<ui::Slider>(sliders.widget(*horizontalSlider).value);
    const auto& verticalModel = std::get<ui::Slider>(sliders.widget(*verticalSlider).value);
    if (horizontalModel.minimum != -20 || horizontalModel.maximum != 80 || horizontalModel.step != 5 ||
        horizontalModel.orientation != ui::Orientation::Horizontal || verticalModel.minimum != 0 ||
        verticalModel.maximum != 10 || verticalModel.step != 2 || verticalModel.orientation != ui::Orientation::Vertical) return 61;
    try { ui::loadQt5Form(dir + "slider_invalid_range.ui"); return 62; }
    catch (const std::runtime_error& error)
    {
        if (std::string(error.what()).find("slider range must be ordered") == std::string::npos) return 63;
    }
    const auto unsupportedSlider = ui::importQt5Form(dir + "slider_unsupported.ui");
    if (unsupportedSlider.diagnostics.size() != 1 || unsupportedSlider.diagnostics.front().object != "slider" ||
        unsupportedSlider.diagnostics.front().property != "pageStep") return 64;
    const auto progressImport = ui::importQt5Form(dir + "progress_bars.ui");
    const auto& progressForm = progressImport.form;
    const auto defaultProgress = progressForm.find("defaultProgress");
    const auto horizontalProgress = progressForm.find("horizontalProgress");
    const auto verticalProgress = progressForm.find("verticalProgress");
    if (!defaultProgress || !horizontalProgress || !verticalProgress || !progressImport.diagnostics.empty() ||
        progressForm.getProgressValue("defaultProgress") != 0 ||
        progressForm.getProgressValue("horizontalProgress") != 45 ||
        progressForm.getProgressValue("verticalProgress") != 10 || progressForm.isEnabled(*verticalProgress)) return 70;
    const auto& defaultProgressModel = std::get<ui::ProgressBar>(progressForm.widget(*defaultProgress).value);
    const auto& horizontalProgressModel = std::get<ui::ProgressBar>(progressForm.widget(*horizontalProgress).value);
    const auto& verticalProgressModel = std::get<ui::ProgressBar>(progressForm.widget(*verticalProgress).value);
    if (defaultProgressModel.minimum != 0 || defaultProgressModel.maximum != 100 ||
        defaultProgressModel.orientation != ui::Orientation::Horizontal ||
        horizontalProgressModel.minimum != -10 || horizontalProgressModel.maximum != 90 ||
        horizontalProgressModel.orientation != ui::Orientation::Horizontal ||
        verticalProgressModel.minimum != 0 || verticalProgressModel.maximum != 10 ||
        verticalProgressModel.orientation != ui::Orientation::Vertical) return 71;
    try { ui::loadQt5Form(dir + "progress_invalid_range.ui"); return 72; }
    catch (const std::runtime_error& error)
    {
        if (std::string(error.what()).find("progress bar range must be ordered") == std::string::npos) return 73;
    }
    try { ui::loadQt5Form(dir + "progress_invalid_orientation.ui"); return 74; }
    catch (const std::runtime_error& error)
    {
        if (std::string(error.what()).find("unsupported orientation") == std::string::npos) return 75;
    }
    const auto unsupportedProgress = ui::importQt5Form(dir + "progress_unsupported.ui");
    if (unsupportedProgress.diagnostics.size() != 1 || unsupportedProgress.diagnostics.front().object != "progress" ||
        unsupportedProgress.diagnostics.front().property != "textVisible") return 76;
    const auto checks = ui::loadQt5Form(dir + "checkboxes.ui");
    const auto visible = checks.find("visible"), hidden = checks.find("hidden"), defaultCheck = checks.find("defaultCheck");
    if (!visible || !hidden || !defaultCheck || !checks.getChecked("visible") || checks.getChecked("hidden") ||
        checks.getChecked("defaultCheck") || std::get<ui::Checkbox>(checks.widget(*visible).value).text != "Visible") return 21;
    try { ui::loadQt5Form(dir + "checkbox_invalid.ui"); return 22; }
    catch (const std::runtime_error& error)
    {
        const std::string message = error.what();
        if (message.find("checkbox_invalid.ui") == std::string::npos ||
            message.find("widget badCheck: property checked") == std::string::npos) return 23;
    }
    const auto enabled = ui::loadQt5Form(dir + "enabled.ui");
    const auto labelId = enabled.find("label"), buttonId = enabled.find("button"), inputId = enabled.find("input");
    const auto checkId = enabled.find("check"), defaultId = enabled.find("defaultInput");
    if (!labelId || !buttonId || !inputId || !checkId || !defaultId || enabled.isEnabled(*labelId) ||
        enabled.isEnabled(*buttonId) || !enabled.isEnabled(*inputId) || enabled.isEnabled(*checkId) ||
        !enabled.isEnabled(*defaultId) || !enabled.getChecked("check") || enabled.getText("input") != "Enabled input") return 24;
    const auto disabledRoot = ui::loadQt5Form(dir + "enabled_root_disabled.ui");
    const auto childId = disabledRoot.find("child");
    if (!childId || disabledRoot.isEnabled(disabledRoot.root()) || disabledRoot.isEnabled(*childId) ||
        !disabledRoot.widget(*childId).enabled || disabledRoot.getText("child") != "Disabled by root") return 25;
    try { ui::loadQt5Form(dir + "enabled_invalid.ui"); return 26; }
    catch (const std::runtime_error& error)
    {
        const std::string message = error.what();
        if (message.find("enabled_invalid.ui") == std::string::npos ||
            message.find("widget input: property enabled") == std::string::npos) return 27;
    }
    const auto sized = ui::loadQt5Form(dir + "size_bounds.ui");
    const auto bounded = sized.find("bounded"), sizedCheck = sized.find("check");
    if (!bounded || !sizedCheck) return 28;
    const auto& bounds = sized.widget(*bounded).sizing;
    const auto& checkBounds = sized.widget(*sizedCheck).sizing;
    if (bounds.horizontal.minimum != 20 || bounds.vertical.minimum != 10 ||
        bounds.horizontal.maximum != 200 || bounds.vertical.maximum != 100 ||
        checkBounds.horizontal.minimum || checkBounds.vertical.maximum != 80 ||
        sized.widget(sized.root()).sizing.horizontal.minimum != 100) return 29;
    for (const auto& filename : {std::string("size_bounds_invalid.ui"), std::string("size_bounds_conflict.ui")})
    {
        try { ui::loadQt5Form(dir + filename); return 30; }
        catch (const std::runtime_error& error)
        {
            const std::string message = error.what();
            if (message.find(filename) == std::string::npos || message.find("widget input") == std::string::npos) return 31;
        }
    }
    const auto policies = ui::loadQt5Form(dir + "size_policy.ui");
    const auto policyInput = policies.find("input"), policyCheck = policies.find("check");
    if (!policyInput || !policyCheck) return 32;
    const auto& inputSizing = policies.widget(*policyInput).sizing;
    const auto& checkSizing = policies.widget(*policyCheck).sizing;
    if (inputSizing.horizontal.policy != ui::SizePolicy::Expanding || inputSizing.horizontal.stretch != 3 ||
        inputSizing.vertical.policy != ui::SizePolicy::Fixed || checkSizing.horizontal.policy != ui::SizePolicy::Fixed ||
        checkSizing.vertical.policy != ui::SizePolicy::Preferred ||
        policies.widget(policies.root()).sizing.vertical.policy != ui::SizePolicy::Expanding ||
        policies.widget(policies.root()).sizing.vertical.stretch != 2) return 33;
    for (const auto& filename : {std::string("size_policy_invalid.ui"), std::string("size_policy_stretch_invalid.ui")})
    {
        try { ui::loadQt5Form(dir + filename); return 34; }
        catch (const std::runtime_error& error)
        {
            const std::string message = error.what();
            if (message.find(filename) == std::string::npos || message.find("widget input: property sizePolicy") == std::string::npos) return 35;
        }
    }
    const auto stretchForm = ui::loadQt5Form(argv[4]);
    const auto stretchRow = stretchForm.find("row"), one = stretchForm.find("one"), two = stretchForm.find("two");
    if (!stretchRow || !one || !two || stretchForm.widget(*one).sizing.horizontal.stretch != 1 ||
        stretchForm.widget(*two).sizing.horizontal.stretch != 2) return 36;
    const auto arranged = ui::arrangeLayout(stretchForm, *stretchRow, {0, 0, 300, 20}, [](ui::WidgetId) { return ui::Size{30, 20}; });
    if (arranged.overflow || arranged.children.size() != 2 || arranged.children[0].rect.width != 110 ||
        arranged.children[1].rect.width != 190) return 37;
    for (const auto& filename : {std::string("stretch_invalid.ui"), std::string("stretch_count_invalid.ui")})
    {
        try { ui::loadQt5Form(dir + filename); return 38; }
        catch (const std::runtime_error& error)
        {
            const std::string message = error.what();
            if (message.find(filename) == std::string::npos || message.find("layout row:") == std::string::npos ||
                message.find("stretch") == std::string::npos) return 39;
        }
    }
    const auto spacers = ui::loadQt5Form(dir + "spacers.ui");
    const auto horizontal = spacers.find("horizontalGap"), vertical = spacers.find("verticalGap"), defaultGap = spacers.find("defaultGap");
    const auto spacerRow = spacers.find("row");
    if (!horizontal || !vertical || !defaultGap || !spacerRow) return 40;
    const auto& hGap = std::get<ui::Spacer>(spacers.widget(*horizontal).value);
    const auto& vGap = std::get<ui::Spacer>(spacers.widget(*vertical).value);
    const auto& dGap = std::get<ui::Spacer>(spacers.widget(*defaultGap).value);
    if (hGap.orientation != ui::Orientation::Horizontal || hGap.width != 40 || hGap.height != 20 ||
        hGap.policy != ui::SizePolicy::Expanding || vGap.orientation != ui::Orientation::Vertical ||
        vGap.width != 4 || vGap.height != 8 || vGap.policy != ui::SizePolicy::Fixed ||
        dGap.orientation != ui::Orientation::Horizontal || dGap.width != 0 || dGap.policy != ui::SizePolicy::Expanding ||
        std::get<ui::HorizontalLayout>(spacers.widget(*spacerRow).value).children != std::vector<ui::WidgetId>{*horizontal, *vertical, *defaultGap}) return 41;
    try { ui::loadQt5Form(dir + "spacer_invalid.ui"); return 42; }
    catch (const std::runtime_error& error)
    {
        const std::string message = error.what();
        if (message.find("spacer_invalid.ui") == std::string::npos ||
            message.find("spacer badGap: property sizeType") == std::string::npos) return 43;
    }
    const auto spacerPreview = ui::loadQt5Form(argv[5]);
    const auto rowId = spacerPreview.find("row"), leftButton = spacerPreview.find("leftButton"),
               gapId = spacerPreview.find("gap"), rightButton = spacerPreview.find("rightButton");
    if (!rowId || !leftButton || !gapId || !rightButton) return 44;
    const auto previewLayout = ui::arrangeLayout(spacerPreview, *rowId, {0, 0, 200, 20}, [](ui::WidgetId) { return ui::Size{30, 20}; });
    if (previewLayout.overflow || previewLayout.children.size() != 3 || previewLayout.children[0].id != *leftButton ||
        previewLayout.children[1].id != *gapId || previewLayout.children[1].rect.width != 140 ||
        previewLayout.children[2].id != *rightButton || previewLayout.children[2].rect.x != 170) return 45;
    struct ExpectedError { const char* filename; const char* detail; };
    const ExpectedError errors[] = {
        {"unsupported_grid.ui", "layout grid: class QGridLayout"},
        {"unsupported_widget.ui", "widget custom: class FancyWidget"},
        {"unsupported_connections.ui", "connections for sender input"},
        {"duplicate_names.ui", "widget duplicate: duplicate widget name"},
        {"unsupported_item_attribute.ui", "layout row: unsupported item attribute alignment"}
    };
    for (const auto& expected : errors)
    {
        try { ui::loadQt5Form(dir + expected.filename); return 46; }
        catch (const std::runtime_error& error)
        {
            const std::string message = error.what();
            if (message.find(expected.filename) == std::string::npos || message.find("error:") == std::string::npos ||
                message.find(expected.detail) == std::string::npos) return 47;
        }
    }
    const auto warnings = ui::importQt5Form(dir + "unsupported_properties.ui");
    if (warnings.diagnostics.size() != 3 || !warnings.form.find("input")) return 48;
    const std::string objects[] = {"root", "column", "input"};
    const std::string properties[] = {"styleSheet", "sizeConstraint", "toolTip"};
    for (std::size_t i = 0; i < warnings.diagnostics.size(); ++i)
    {
        const auto& warning = warnings.diagnostics[i];
        if (warning.severity != ui::ImportDiagnostic::Severity::Warning ||
            warning.file != dir + "unsupported_properties.ui" || warning.object != objects[i] ||
            warning.property != properties[i] || warning.message.empty()) return 49;
    }
    if (!ui::importQt5Form(argv[1]).diagnostics.empty()) return 50;
    const auto geometry = ui::importQt5Form(dir + "root_geometry.ui");
    const auto size = geometry.form.initialSize();
    if (!size || size->width != 480 || size->height != 240 || !geometry.diagnostics.empty() || form.initialSize()) return 51;
    try { ui::loadQt5Form(dir + "root_geometry_invalid.ui"); return 52; }
    catch (const std::runtime_error& error)
    {
        const std::string message = error.what();
        if (message.find("root_geometry_invalid.ui") == std::string::npos || message.find("widget root: property geometry") == std::string::npos) return 53;
    }
    const auto nestedContainer = ui::importQt5Form(dir + "nested_container.ui");
    const auto& nestedForm = nestedContainer.form;
    const auto outer = nestedForm.find("outer"), panel = nestedForm.find("panel"), inner = nestedForm.find("inner");
    const auto disabledInput = nestedForm.find("disabledInput"), enabledInput = nestedForm.find("enabledInput"), bottomGap = nestedForm.find("bottomGap");
    if (!nestedContainer.diagnostics.empty() || !outer || !panel || !inner || !disabledInput || !enabledInput || !bottomGap) return 54;
    if (std::get<ui::VerticalLayout>(nestedForm.widget(*outer).value).children != std::vector<ui::WidgetId>{*panel, *enabledInput, *bottomGap} ||
        std::get<ui::Container>(nestedForm.widget(*panel).value).children != std::vector<ui::WidgetId>{*inner} ||
        std::get<ui::HorizontalLayout>(nestedForm.widget(*inner).value).children != std::vector<ui::WidgetId>{*disabledInput} ||
        nestedForm.isEnabled(*disabledInput) || !nestedForm.isEnabled(*enabledInput) ||
        nestedForm.widget(*panel).sizing.horizontal.minimum != 30) return 55;
    try { ui::loadQt5Form(dir + "nested_container_invalid.ui"); return 56; }
    catch (const std::runtime_error& error)
    {
        const std::string message = error.what();
        if (message.find("nested_container_invalid.ui") == std::string::npos ||
            message.find("widget panel: expected at most one child") == std::string::npos) return 57;
    }
    return 0;
}
