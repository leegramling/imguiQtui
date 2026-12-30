#include <ui/TestPlan.hpp>

#include <nlohmann/json.hpp>

#include <cstdint>
#include <fstream>
#include <limits>
#include <set>
#include <stdexcept>

namespace
{
    using Json = nlohmann::json;

    void onlyKeys(const Json& object, const std::set<std::string>& allowed)
    {
        for (const auto& [key, value] : object.items())
            if (!allowed.contains(key)) throw std::runtime_error("unknown field: " + key);
    }

    std::int64_t unsignedValue(const Json& value)
    {
        if (!value.is_number_unsigned() || value.get<std::uint64_t>() > std::numeric_limits<std::uint32_t>::max())
            throw std::runtime_error("expected an unsigned 32-bit number, got " + value.dump());
        return value.get<std::int64_t>();
    }

    ui::TestStep step(const Json& json)
    {
        ui::TestStep result;
        result.event = json.at("event").get<std::string>();
        const auto& event = result.event;
        const auto target = [&] { result.target = json.at("target").get<std::string>(); };
        const auto with = [&](const std::set<std::string>& keys) { onlyKeys(json, keys); };
        if (event == "click" || event == "pointer_click" || event == "assert_exists" || event == "assert_missing")
        {
            with({"event", "target"});
            target();
        }
        else if (event == "type_text") { with({"event", "text"}); result.target = json.at("text").get<std::string>(); }
        else if (event == "capture") { with({"event", "name"}); result.target = json.at("name").get<std::string>(); }
        else if (event == "wait_frames")
        {
            with({"event", "count"});
            result.count = static_cast<unsigned int>(unsignedValue(json.at("count")));
        }
        else
        {
            with({"event", "target", "value"});
            target();
            const auto& value = json.at("value");
            if (event == "set_bool" || event == "assert_bool") result.value = value.get<bool>();
            else if (event == "set_u32" || event == "assert_u32") result.value = unsignedValue(value);
            else if (event == "set_f32" || event == "assert_f32")
            {
                if (!value.is_number()) throw std::runtime_error("expected a number, got " + value.dump());
                result.value = value.get<double>();
            }
            else if (event == "set_text" || event == "assert_text") result.value = value.get<std::string>();
            else throw std::runtime_error("unsupported event: " + event);
        }
        return result;
    }
}

namespace ui
{
    TestPlan loadTestPlan(const std::filesystem::path& path)
    {
        std::ifstream input(path);
        if (!input) throw std::runtime_error("could not open test plan: " + path.string());
        try
        {
            const auto json = Json::parse(input);
            onlyKeys(json, {"name", "window_size", "output_dir", "steps"});
            TestPlan plan;
            plan.name = json.at("name").get<std::string>();
            if (json.contains("window_size"))
            {
                const auto size = json.at("window_size").get<std::vector<int>>();
                if (size.size() != 2 || size[0] <= 0 || size[1] <= 0) throw std::runtime_error("bad window_size");
                plan.windowSize = {size[0], size[1]};
            }
            plan.outputDir = json.contains("output_dir")
                ? std::filesystem::path(json.at("output_dir").get<std::string>())
                : std::filesystem::path("test-results") / plan.name;
            for (const auto& item : json.at("steps")) plan.steps.push_back(step(item));
            return plan;
        }
        catch (const std::exception& error)
        {
            throw std::runtime_error(path.string() + ": " + error.what());
        }
    }

    void TestReport::write(const std::filesystem::path& folder) const
    {
        std::filesystem::create_directories(folder);
        nlohmann::ordered_json json;
        json["name"] = name;
        json["passed"] = passed;
        if (failedStep) json["failed_step"] = *failedStep;
        else json["failed_step"] = nullptr;
        if (passed) json["message"] = nullptr;
        else json["message"] = message;
        json["captures"] = captures;
        json["skipped_captures"] = skippedCaptures;
        std::ofstream output(folder / "result.json");
        output << json.dump(2) << '\n';
        if (!output) throw std::runtime_error("could not write result.json in " + folder.string());
    }

    TestPlanRunner::TestPlanRunner(TestPlan plan) : plan_(std::move(plan))
    {
        report_.name = plan_.name;
        frames_.emplace_back(); // One frame first, so that there are widgets to look at.
    }

    TestPlanRunner::Advance TestPlanRunner::advance(TestHarness& harness)
    {
        while (report_.passed)
        {
            if (!frames_.empty())
            {
                auto input = std::move(frames_.front());
                frames_.pop_front();
                return {Advance::Kind::Frame, std::move(input), {}};
            }
            if (next_ == plan_.steps.size()) break;
            const auto& step = plan_.steps[next_++];
            if (step.event == "capture") return {Advance::Kind::Capture, {}, step.target};
            if (auto error = start(step, harness)) fail(std::move(*error));
        }
        return {Advance::Kind::Done, {}, {}};
    }

    void TestPlanRunner::frameDone(const std::optional<std::string>& error)
    {
        if (error) fail(*error);
    }

    void TestPlanRunner::fail(std::string message)
    {
        if (!report_.passed) return;
        report_.passed = false;
        report_.failedStep = next_;
        report_.message = std::move(message);
    }

    std::optional<std::string> TestPlanRunner::start(const TestStep& step, TestHarness& harness)
    {
        using Action = TestAction::Kind;
        const auto& event = step.event;
        const auto act = [&](Action kind) -> std::optional<std::string>
        {
            harness.push({kind, step.target, step.value});
            // The frame of the action, then one that shows what it did.
            frames_.emplace_back();
            frames_.emplace_back();
            return std::nullopt;
        };
        if (event == "click") return act(Action::Click);
        if (event == "set_bool") return act(Action::SetBool);
        if (event == "set_u32") return act(Action::SetU32);
        if (event == "set_f32") return act(Action::SetF32);
        if (event == "set_text") return act(Action::SetText);
        if (event == "wait_frames")
        {
            for (unsigned int i = 0; i < step.count; ++i) frames_.emplace_back();
        }
        else if (event == "type_text")
        {
            frames_.push_back({{TestInput::Kind::Text, 0, 0, step.target}});
            frames_.emplace_back();
        }
        else if (event == "pointer_click")
        {
            const auto* widget = harness.find(step.target);
            if (!widget) return "no widget on screen is named " + step.target;
            if (!widget->enabled) return "widget " + step.target + " is disabled";
            const auto [left, top, width, height] = widget->rect;
            if (width <= 0 || height <= 0) return "widget " + step.target + " is not drawn";
            const float x = left + width / 2, y = top + height / 2;
            frames_.push_back({{TestInput::Kind::MouseMove, x, y, {}}});
            frames_.push_back({{TestInput::Kind::MouseDown, x, y, {}}});
            frames_.push_back({{TestInput::Kind::MouseUp, x, y, {}}});
            frames_.emplace_back();
        }
        else if (event == "assert_exists" || event == "assert_missing")
        {
            const bool shown = harness.find(step.target) != nullptr;
            if (shown != (event == "assert_exists"))
                return step.target + (shown ? " is shown" : " is not on screen");
        }
        else return harness.assertValue(step.target, step.value); // assert_*
        return std::nullopt;
    }
}
