#pragma once

#include <ui/FormController.hpp>
#include <ui/Testing.hpp>

// The Demo window of rust/examples/demo_window, with the same widget names, so
// that both run rust/tests/plans/demo_window.json.
class DemoWindow
{
public:
    DemoWindow();
    DemoWindow(const DemoWindow&) = delete;
    DemoWindow& operator=(const DemoWindow&) = delete;

    // Draws during the caller's ImGui frame.
    void draw(ui::TestHarness* harness);
    // Applies the edits of the last frame.
    void dispatch();

private:
    ui::Form form_;
    ui::Theme theme_;
    ui::FormController controller_;
    bool open_ = true;
    bool collapsed_ = false;
};
