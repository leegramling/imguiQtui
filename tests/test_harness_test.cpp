// The harness and plan loading, without ImGui.
#include <ui/TestPlan.hpp>

#include <cstdlib>
#include <fstream>
#include <iostream>

#define CHECK(condition) \
    do { if (!(condition)) { std::cerr << "failed at line " << __LINE__ << ": " #condition "\n"; return EXIT_FAILURE; } } while (false)

int main()
{
    using Type = ui::TestWidgetType;
    using Kind = ui::TestAction::Kind;
    ui::TestHarness harness;
    const auto frame = [&harness](bool enabled = true, int copies = 1) {
        harness.beginFrame();
        std::optional<ui::TestValue> given;
        for (int i = 0; i < copies; ++i) given = harness.widget("box", Type::Checkbox, true, enabled, {});
        return std::pair{given, harness.finishFrame()};
    };

    harness.push({Kind::SetBool, "box", false});
    auto [given, error] = frame();
    CHECK(!error && given && !std::get<bool>(*given));
    CHECK(!harness.assertValue("box", ui::TestValue{false}));
    CHECK(harness.assertValue("box", ui::TestValue{true}));
    CHECK(harness.assertValue("gone", ui::TestValue{true}));

    harness.push({Kind::SetBool, "missing", false});
    CHECK(frame().second);
    harness.push({Kind::Click, "box", {}});
    CHECK(frame().second); // Not a button.
    harness.push({Kind::SetBool, "box", false});
    CHECK(frame(false).second); // Disabled.
    CHECK(frame(true, 2).second); // Two of one name.
    CHECK(!frame().second);

    const std::filesystem::path path = "bad_plan.json";
    for (const char* text : {R"({"name": "a", "steps": [{"event": "set_color", "target": "x", "value": [0, 0, 0]}]})",
                             R"({"name": "a", "steps": [{"event": "set_u32", "target": "x", "value": -1}]})",
                             R"({"name": "a", "steps": [{"event": "click", "target": "x", "extra": 1}]})",
                             R"({"name": "a"})"})
    {
        std::ofstream(path) << text;
        bool refused = false;
        try { ui::loadTestPlan(path); }
        catch (const std::runtime_error&) { refused = true; }
        CHECK(refused);
    }
    return EXIT_SUCCESS;
}
