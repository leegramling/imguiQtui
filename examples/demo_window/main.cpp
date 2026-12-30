// The C++ Demo window.
//
//   ./build/demoWindow
//   ./build/demoWindow --test-plan rust/tests/plans/demo_window.json [--keep-open]

#include "DemoWindow.hpp"

#include <ui/ImGuiTesting.hpp>

#include <vsg/all.h>
#include <vsgImGui/RenderImGui.h>
#include <vsgImGui/SendEventsToImGui.h>
#include <vsgImGui/imgui.h>

#include <iostream>
#include <optional>
#include <string_view>

int main(int argc, char** argv)
{
    try
    {
        std::optional<ui::TestPlan> plan;
        bool keepOpen = false;
        for (int i = 1; i < argc; ++i)
        {
            const std::string_view arg(argv[i]);
            if (arg == "--test-plan" && i + 1 < argc) plan = ui::loadTestPlan(argv[++i]);
            else if (arg == "--keep-open") keepOpen = true;
            else throw std::invalid_argument("Unknown or incomplete option: " + std::string(arg));
        }

        auto traits = vsg::WindowTraits::create();
        traits->windowTitle = "imguiQtui demo window";
        traits->width = plan && plan->windowSize ? plan->windowSize->first : 900;
        traits->height = plan && plan->windowSize ? plan->windowSize->second : 800;
        auto window = vsg::Window::create(traits);
        if (!window) throw std::runtime_error("Could not create the VSG window.");

        auto viewer = vsg::Viewer::create();
        viewer->addWindow(window);
        auto renderImGui = vsgImGui::RenderImGui::create(window);
        ImGui::GetIO().IniFilename = nullptr;

        DemoWindow demo;
        ui::TestHarness harness;
        renderImGui->add([&demo, &harness]() {
            demo.draw(&harness);
            return true;
        });

        std::optional<ui::TestPlanRunner> runner;
        if (plan) runner.emplace(std::move(*plan));
        // While a test runs, the user's pointer and keys do not reach ImGui.
        if (!runner) viewer->addEventHandler(vsgImGui::SendEventsToImGui::create());
        viewer->addEventHandler(vsg::CloseHandler::create(viewer));

        auto commandGraph = vsg::CommandGraph::create(window);
        auto renderGraph = vsg::RenderGraph::create(window);
        renderGraph->addChild(renderImGui);
        commandGraph->addChild(renderGraph);
        viewer->assignRecordAndSubmitTaskAndPresentation({commandGraph});
        viewer->compile();

        std::optional<ui::TestReport> report;
        while (viewer->advanceToNextFrame())
        {
            while (runner)
            {
                auto advance = runner->advance(harness);
                using Kind = ui::TestPlanRunner::Advance::Kind;
                if (advance.kind == Kind::Frame)
                {
                    ui::applyTestInput(advance.input);
                    break;
                }
                if (advance.kind == Kind::Capture)
                {
                    runner->skipCapture(std::move(advance.capture));
                    continue;
                }
                report = runner->report();
                const auto folder = runner->plan().outputDir;
                report->write(folder);
                std::cout << "test " << report->name << ": " << (report->passed ? "passed" : "FAILED") << " ("
                          << (folder / "result.json").string() << ")" << std::endl;
                runner.reset();
                if (keepOpen) viewer->addEventHandler(vsgImGui::SendEventsToImGui::create());
                else viewer->close();
            }
            if (report && !keepOpen) break;

            viewer->handleEvents();
            viewer->update();
            harness.beginFrame();
            viewer->recordAndSubmit();
            const auto error = harness.finishFrame();
            if (runner) runner->frameDone(error);
            viewer->present();
            demo.dispatch();
        }

        if (runner)
        {
            std::cerr << "Closed before the test plan ended.\n";
            return 1;
        }
        if (report && !report->passed)
        {
            std::cerr << "Failed at step " << report->failedStep.value_or(0) << ": " << report->message << '\n';
            return 1;
        }
    }
    catch (const vsg::Exception& error)
    {
        std::cerr << "VSG error: " << error.message << '\n';
        return 1;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
