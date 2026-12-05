#include <vsg/all.h>
#include <vsgImGui/RenderImGui.h>
#include <vsgImGui/SendEventsToImGui.h>

#include <iostream>

int main()
{
    try
    {
        int counter = 0;
        char input[128] = {};
        auto traits = vsg::WindowTraits::create();
        traits->windowTitle = "imguiUi";

        auto window = vsg::Window::create(traits);
        if (!window)
        {
            std::cerr << "Could not create the VSG window.\n";
            return 1;
        }

        auto viewer = vsg::Viewer::create();
        viewer->addWindow(window);

        auto renderImGui = vsgImGui::RenderImGui::create(window);
        renderImGui->add([&counter, &input]() {
            ImGui::Begin("imguiUi test");
            if (ImGui::Button("Increment")) ++counter;
            ImGui::SameLine();
            ImGui::Text("Count: %d", counter);
            ImGui::InputText("Keyboard test", input, sizeof(input));
            ImGui::End();
            return true;
        });
        viewer->addEventHandler(vsgImGui::SendEventsToImGui::create());
        viewer->addEventHandler(vsg::CloseHandler::create(viewer));

        auto commandGraph = vsg::CommandGraph::create(window);
        auto renderGraph = vsg::RenderGraph::create(window);
        renderGraph->addChild(renderImGui);
        commandGraph->addChild(renderGraph);
        viewer->assignRecordAndSubmitTaskAndPresentation({commandGraph});
        viewer->compile();

        while (viewer->advanceToNextFrame())
        {
            viewer->handleEvents();
            viewer->update();
            viewer->recordAndSubmit();
            viewer->present();
        }
    }
    catch (const vsg::Exception& error)
    {
        std::cerr << "VSG error: " << error.message << '\n';
        return 1;
    }

    return 0;
}
