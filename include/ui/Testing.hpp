#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <variant>

// Scripted input and observation of named widgets, one action per frame.
// The rules are those of rust/docs/test-plans.md. No ImGui types appear here.
namespace ui
{
    enum class TestWidgetType { Label, Button, Checkbox, U32, F32, Text, Choice };

    using TestValue = std::variant<std::monostate, bool, std::int64_t, double, std::string>;

    struct TestWidgetState
    {
        TestWidgetType type;
        TestValue value;
        bool enabled = true;
        // Left, top, width and height in ImGui screen coordinates. All zero for
        // a widget that is not drawn, such as an action in a closed menu.
        std::array<float, 4> rect{};
    };

    struct TestAction
    {
        enum class Kind { Click, SetBool, SetU32, SetF32, SetText, Wait };
        Kind kind = Kind::Wait;
        std::string target;
        TestValue value;
    };

    class TestHarness
    {
    public:
        void push(TestAction action) { actions_.push_back(std::move(action)); }
        std::size_t pendingActions() const noexcept { return actions_.size(); }

        void beginFrame();
        // The error of the frame, if any.
        std::optional<std::string> finishFrame();
        // Fails the current frame.
        void reject(std::string message);

        // Registers a widget that is being drawn. Returns the value of the
        // active action when it is for this widget and fits it; a click gives
        // std::monostate.
        std::optional<TestValue> widget(const std::string& name, TestWidgetType type, TestValue value,
                                        bool enabled, std::array<float, 4> rect);

        // A widget of the last frame, or nullptr.
        const TestWidgetState* find(std::string_view name) const;

        // Each returns the reason for failing, or nothing.
        std::optional<std::string> assertValue(const std::string& name, const TestValue& expected) const;

    private:
        std::unordered_map<std::string, TestWidgetState> widgets_;
        std::deque<TestAction> actions_;
        std::optional<TestAction> active_;
        std::optional<std::string> error_;
    };
}
