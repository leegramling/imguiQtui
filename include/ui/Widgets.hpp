#pragma once

#include <ui/Layout.hpp>
#include <ui/Testing.hpp>

#include <vector>

// Wrappers around Dear ImGui widgets. Each draws one widget in the current
// frame, reports it to the test harness by name and takes the value a test
// gives it, so the same code runs in the application and in tests. Without a
// harness they only draw.
//
// A size or width of zero leaves ImGui's default. Editors return whether the
// value changed, and leave their label to the caller.
namespace ui
{
    class Widgets
    {
    public:
        explicit Widgets(TestHarness* harness = nullptr) noexcept : harness_(harness) {}
        TestHarness* harness() const noexcept { return harness_; }

        void label(const std::string& name, const std::string& text, bool enabled = true);
        void separator(const std::string& name, float width = 0);

        // A plain button. Returns whether it was clicked, as do those below.
        bool button(const std::string& name, const std::string& text, bool enabled = true);
        // A form button, with its icon, content mode and checked state.
        bool button(const std::string& name, const Button& model, Size size, const Style& style,
                    std::uint64_t texture, bool enabled);
        bool menuItem(const std::string& name, const std::string& text, bool enabled);
        // For an action of a closed menu, which tests can still click.
        bool hiddenAction(const std::string& name, bool enabled);

        bool checkbox(const std::string& name, const std::string& text, bool& value, bool enabled = true);
        bool textInput(const std::string& name, std::string& value, bool enabled = true, float width = 0);
        bool combo(const std::string& name, const std::vector<std::string>& items, int& index,
                   bool enabled = true, float width = 0);
        bool spinBox(const std::string& name, const SpinBox& model, int& value, bool enabled = true,
                     float width = 0);
        bool doubleSpinBox(const std::string& name, const DoubleSpinBox& model, double& value,
                           bool enabled = true, float width = 0);
        bool doubleSlider(const std::string& name, const DoubleSpinBox& model, double& value,
                          bool enabled = true, float width = 0);
        bool slider(const std::string& name, const Slider& model, int& value, bool enabled = true,
                    Size size = {0, 0});
        // Tests read it as the text of its percentage, such as "80%".
        void progressBar(const std::string& name, const ProgressBar& model, const Style& style, bool enabled,
                         Size size, bool showPercent = false);

    private:
        // Reports the item just drawn.
        std::optional<TestValue> report(const std::string& name, TestWidgetType type, TestValue value, bool enabled);
        TestHarness* harness_;
    };
}
