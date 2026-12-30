#include <ui/ImGuiTesting.hpp>

#include <vsgImGui/imgui.h>

namespace ui
{
    void applyTestInput(const std::vector<TestInput>& input)
    {
        auto& io = ImGui::GetIO();
        for (const auto& event : input)
        {
            if (event.kind == TestInput::Kind::Text) io.AddInputCharactersUTF8(event.text.c_str());
            else if (event.kind == TestInput::Kind::MouseMove) io.AddMousePosEvent(event.x, event.y);
            else
            {
                io.AddMousePosEvent(event.x, event.y);
                io.AddMouseButtonEvent(0, event.kind == TestInput::Kind::MouseDown);
            }
        }
    }

    TestReport runHeadlessPlan(TestPlan plan, TestHarness& harness, const std::function<void()>& draw,
                               const std::function<void()>& dispatch)
    {
        auto& io = ImGui::GetIO();
        if (plan.windowSize)
            io.DisplaySize = {static_cast<float>(plan.windowSize->first), static_cast<float>(plan.windowSize->second)};
        TestPlanRunner runner(std::move(plan));
        while (true)
        {
            auto advance = runner.advance(harness);
            if (advance.kind == TestPlanRunner::Advance::Kind::Done) return runner.report();
            if (advance.kind == TestPlanRunner::Advance::Kind::Capture)
            {
                runner.skipCapture(std::move(advance.capture));
                continue;
            }
            io.DeltaTime = 1.0f / 60.0f;
            applyTestInput(advance.input);
            harness.beginFrame();
            ImGui::NewFrame();
            draw();
            ImGui::Render();
            runner.frameDone(harness.finishFrame());
            dispatch();
        }
    }
}
