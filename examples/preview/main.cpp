#include <vsg/all.h>
#include <vsgImGui/RenderImGui.h>
#include <vsgImGui/SendEventsToImGui.h>
#include <ui/Qt5Import.hpp>

#include "Draw.hpp"

#include <iostream>
#include <stdexcept>
#include <string_view>

namespace
{
    void checkRenderable(const ui::Form& form, ui::WidgetId id)
    {
        const auto& value = form.widget(id).value;
        if (std::holds_alternative<ui::Button>(value))
            throw std::runtime_error("Rendering buttons is not supported yet (see T12c).");
        if (const auto* container = std::get_if<ui::Container>(&value))
            for (auto child : container->children) checkRenderable(form, child);
        if (const auto* vertical = std::get_if<ui::VerticalLayout>(&value))
            for (auto child : vertical->children) checkRenderable(form, child);
        if (const auto* horizontal = std::get_if<ui::HorizontalLayout>(&value))
            for (auto child : horizontal->children) checkRenderable(form, child);
    }
}

int main(int argc, char** argv)
{
    if (argc != 3 || std::string_view(argv[1]) != "--ui")
    {
        std::cerr << "Usage: imguiUi --ui <path>\n";
        return 1;
    }

    try
    {
        auto form = ui::loadQt5Form(argv[2]);
        checkRenderable(form, form.root());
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
        renderImGui->add([&form]() {
            ImGui::SetNextWindowPos({0, 0});
            ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
            ImGui::Begin("Form preview", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings);
            ui::drawForm(form);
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
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }

    return 0;
}
