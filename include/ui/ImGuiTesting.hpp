#pragma once

#include <ui/TestPlan.hpp>

#include <functional>

namespace ui
{
    // Queues a plan's input for the next ImGui frame.
    void applyTestInput(const std::vector<TestInput>& input);

    // Runs a plan without a window. draw is called inside a new ImGui frame and
    // dispatch after it. Needs a current ImGui context with a built font atlas.
    TestReport runHeadlessPlan(TestPlan plan, TestHarness& harness, const std::function<void()>& draw,
                               const std::function<void()>& dispatch);
}
