#include <ui/Testing.hpp>

#include <cmath>

namespace
{
    bool fits(ui::TestAction::Kind action, ui::TestWidgetType widget)
    {
        using Action = ui::TestAction::Kind;
        using Widget = ui::TestWidgetType;
        switch (action)
        {
        case Action::Click: return widget == Widget::Button;
        case Action::SetBool: return widget == Widget::Checkbox;
        case Action::SetU32: return widget == Widget::U32;
        case Action::SetF32: return widget == Widget::F32;
        case Action::SetText: return widget == Widget::Text || widget == Widget::Choice;
        case Action::Wait: return false;
        }
        return false;
    }

    std::string describe(const ui::TestValue& value)
    {
        if (const auto* flag = std::get_if<bool>(&value)) return *flag ? "true" : "false";
        if (const auto* number = std::get_if<std::int64_t>(&value)) return std::to_string(*number);
        if (const auto* real = std::get_if<double>(&value)) return std::to_string(*real);
        if (const auto* text = std::get_if<std::string>(&value)) return '"' + *text + '"';
        return "no value";
    }
}

namespace ui
{
    void TestHarness::beginFrame()
    {
        widgets_.clear();
        error_.reset();
        active_.reset();
        if (!actions_.empty())
        {
            active_ = std::move(actions_.front());
            actions_.pop_front();
        }
    }

    std::optional<std::string> TestHarness::finishFrame()
    {
        if (!error_ && active_ && active_->kind != TestAction::Kind::Wait)
            error_ = "no widget on screen took the action for " + active_->target;
        active_.reset();
        auto error = std::move(error_);
        error_.reset();
        return error;
    }

    void TestHarness::reject(std::string message)
    {
        if (!error_) error_ = std::move(message);
    }

    std::optional<TestValue> TestHarness::widget(const std::string& name, TestWidgetType type, TestValue value,
                                                 bool enabled, std::array<float, 4> rect)
    {
        auto [state, added] = widgets_.insert_or_assign(name, TestWidgetState{type, std::move(value), enabled, rect});
        if (!added) reject("two widgets are named " + name);
        if (!active_ || active_->kind == TestAction::Kind::Wait || active_->target != name) return std::nullopt;

        const TestAction action = std::move(*active_);
        active_.reset();
        if (!enabled)
        {
            reject("widget " + name + " is disabled");
            return std::nullopt;
        }
        const auto* real = std::get_if<double>(&action.value);
        if (!fits(action.kind, type) || (real && !std::isfinite(*real)))
        {
            reject("the action does not fit the type of widget " + name);
            return std::nullopt;
        }
        if (action.kind != TestAction::Kind::Click) state->second.value = action.value;
        return action.value;
    }

    const TestWidgetState* TestHarness::find(std::string_view name) const
    {
        const auto state = widgets_.find(std::string(name));
        return state == widgets_.end() ? nullptr : &state->second;
    }

    std::optional<std::string> TestHarness::assertValue(const std::string& name, const TestValue& expected) const
    {
        const auto* state = find(name);
        if (!state) return "no widget on screen is named " + name;
        const auto* actualReal = std::get_if<double>(&state->value);
        const auto* expectedReal = std::get_if<double>(&expected);
        const bool equal = actualReal && expectedReal ? std::abs(*actualReal - *expectedReal) <= 1e-4
                                                      : state->value == expected;
        if (equal) return std::nullopt;
        return name + " is " + describe(state->value) + ", expected " + describe(expected);
    }
}
