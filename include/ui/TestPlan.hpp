#pragma once

#include <ui/Testing.hpp>

#include <filesystem>
#include <utility>
#include <vector>

// The JSON test plans of rust/docs/test-plans.md.
namespace ui
{
    struct TestStep
    {
        std::string event;
        std::string target; // Also the name of a capture, or the text to type.
        TestValue value;
        unsigned int count = 0;
    };

    struct TestPlan
    {
        std::string name;
        std::optional<std::pair<int, int>> windowSize;
        std::filesystem::path outputDir;
        std::vector<TestStep> steps;
    };

    // Throws std::runtime_error for a file that cannot be read or is not a plan.
    // set_color steps are refused, since there is no color widget yet.
    TestPlan loadTestPlan(const std::filesystem::path& path);

    struct TestReport
    {
        std::string name;
        bool passed = true;
        std::optional<std::size_t> failedStep; // Counted from 1.
        std::string message;
        std::vector<std::string> captures;
        std::vector<std::string> skippedCaptures;

        // Writes result.json.
        void write(const std::filesystem::path& folder) const;
    };

    // Input for the frame that the runner asks for.
    struct TestInput
    {
        enum class Kind { MouseMove, MouseDown, MouseUp, Text };
        Kind kind;
        float x = 0;
        float y = 0;
        std::string text;
    };

    // Steps through a plan without owning the frames, so that a window's event
    // loop can drive it.
    class TestPlanRunner
    {
    public:
        struct Advance
        {
            enum class Kind { Frame, Capture, Done };
            Kind kind;
            std::vector<TestInput> input; // Frame
            std::string capture;          // Capture
        };

        explicit TestPlanRunner(TestPlan plan);
        const TestPlan& plan() const noexcept { return plan_; }
        const TestReport& report() const noexcept { return report_; }

        Advance advance(TestHarness& harness);
        void frameDone(const std::optional<std::string>& error);
        // Without a way to save the window.
        void skipCapture(std::string name) { report_.skippedCaptures.push_back(std::move(name)); }

    private:
        void fail(std::string message);
        std::optional<std::string> start(const TestStep& step, TestHarness& harness);

        TestPlan plan_;
        std::size_t next_ = 0;
        std::deque<std::vector<TestInput>> frames_;
        TestReport report_;
    };
}
