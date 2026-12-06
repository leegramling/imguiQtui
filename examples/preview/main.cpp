#include <vsg/all.h>
#include <vsgImGui/RenderImGui.h>
#include <vsgImGui/SendEventsToImGui.h>
#include <ui/Qt5Import.hpp>

#include "Draw.hpp"

#include <iostream>
#include <exception>
#include <stdexcept>
#include <string_view>

namespace
{
    void registerButtons(const ui::Form& form, ui::ClickEvents& events, ui::WidgetId id)
    {
        const auto& widget = form.widget(id);
        if (std::holds_alternative<ui::TextInput>(widget.value))
            throw std::runtime_error("Rendering text inputs is not supported yet (see T14d).");
        if (std::holds_alternative<ui::Button>(widget.value))
        {
            const auto name = widget.name;
            events.onClick(name, [name] { std::cout << "Clicked: " << name << std::endl; });
        }
        else if (const auto* container = std::get_if<ui::Container>(&widget.value))
            for (auto child : container->children) registerButtons(form, events, child);
        else if (const auto* vertical = std::get_if<ui::VerticalLayout>(&widget.value))
            for (auto child : vertical->children) registerButtons(form, events, child);
        else if (const auto* horizontal = std::get_if<ui::HorizontalLayout>(&widget.value))
            for (auto child : horizontal->children) registerButtons(form, events, child);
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
        ui::ClickEvents events(form);
        registerButtons(form, events, form.root());
        std::exception_ptr renderError;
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
        renderImGui->add([&form, &events, &renderError]() {
            ImGui::SetNextWindowPos({0, 0});
            ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
            ImGui::Begin("Form preview", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings);
            try
            {
                if (!renderError) ui::drawForm(form, events);
            }
            catch (...) { renderError = std::current_exception(); }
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
            if (renderError) std::rethrow_exception(renderError);
            events.dispatch();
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
    catch (...)
    {
        std::cerr << "Unexpected error in preview or callback.\n";
        return 1;
    }

    return 0;
}
