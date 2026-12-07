#include <vsg/all.h>
#include <vsg/utils/CoordinateSpace.h>
#include <vsgImGui/RenderImGui.h>
#include <vsgImGui/SendEventsToImGui.h>
#include <ui/ImageTextures.hpp>
#ifndef DESIGNERUI_CODE_BUILT_FORM
#include <ui/Qt5Import.hpp>
#else
#include "PropertiesBuilderForm.hpp"
#endif
#include <ui/FormController.hpp>
#include <ui/ThemeCss.hpp>

#include "PropertiesCallbacks.hpp"
#include "WindowTraits.hpp"
#include <ui/ImGuiBackend.hpp>
#ifdef DESIGNERUI_HAS_VSGXCHANGE
#include <vsgXchange/all.h>
#endif
#ifdef DESIGNERUI_XCB_CLIPBOARD
#include "XcbClipboard.hpp"
#endif

#include <iostream>
#include <exception>
#include <fstream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace
{
    void registerCallbacks(const ui::Form& form, ui::ClickEvents& events, ui::TextEvents& edits,
                          ui::CheckboxEvents& toggles, ui::ComboBoxEvents& combos, ui::SpinBoxEvents& spins,
                          ui::SliderEvents& sliders,
                          ui::WidgetId id)
    {
        const auto& widget = form.widget(id);
        if (std::holds_alternative<ui::Checkbox>(widget.value))
        {
            const auto name = widget.name;
            toggles.onChanged(name, [name](bool value) { std::cout << "Changed: " << name << " = " << (value ? "true" : "false") << std::endl; });
        }
        else if (std::holds_alternative<ui::ComboBox>(widget.value))
        {
            const auto name = widget.name;
            combos.onChanged(name, [name](int index) { std::cout << "Changed: " << name << " = " << index << std::endl; });
        }
        else if (std::holds_alternative<ui::TextInput>(widget.value))
        {
            const auto name = widget.name;
            edits.onChanged(name, [name](const std::string& value) { std::cout << "Changed: " << name << " = " << value << std::endl; });
        }
        else if (std::holds_alternative<ui::SpinBox>(widget.value))
        {
            const auto name = widget.name;
            spins.onIntChanged(name, [name](int value) { std::cout << "Changed: " << name << " = " << value << std::endl; });
        }
        else if (std::holds_alternative<ui::DoubleSpinBox>(widget.value))
        {
            const auto name = widget.name;
            spins.onDoubleChanged(name, [name](double value) { std::cout << "Changed: " << name << " = " << value << std::endl; });
        }
        else if (std::holds_alternative<ui::Slider>(widget.value))
        {
            const auto name = widget.name;
            sliders.onChanged(name, [name](int value) { std::cout << "Changed: " << name << " = " << value << std::endl; });
        }
        else if (std::holds_alternative<ui::Button>(widget.value))
        {
            const auto name = widget.name;
            events.onClick(name, [name] { std::cout << "Clicked: " << name << std::endl; });
            if (std::get<ui::Button>(widget.value).checkable)
                events.onToggled(name, [name](bool checked) {
                    std::cout << "Toggled: " << name << " = " << (checked ? "true" : "false") << std::endl;
                });
        }
        else if (const auto* menuBar = std::get_if<ui::MenuBar>(&widget.value))
        {
            for (const auto menuId : menuBar->menus)
            {
                const auto& menu = std::get<ui::Menu>(form.widget(menuId).value);
                for (const auto actionId : menu.actions)
                {
                    const auto& action = std::get<ui::MenuAction>(form.widget(actionId).value);
                    if (!action.separator)
                    {
                        const auto name = form.widget(actionId).name;
                        events.onClick(name, [name] { std::cout << "Clicked: " << name << std::endl; });
                    }
                }
            }
        }
        else if (const auto* container = std::get_if<ui::Container>(&widget.value))
            for (auto child : container->children) registerCallbacks(form, events, edits, toggles, combos, spins, sliders, child);
        else if (const auto* vertical = std::get_if<ui::VerticalLayout>(&widget.value))
            for (auto child : vertical->children) registerCallbacks(form, events, edits, toggles, combos, spins, sliders, child);
        else if (const auto* horizontal = std::get_if<ui::HorizontalLayout>(&widget.value))
            for (auto child : horizontal->children) registerCallbacks(form, events, edits, toggles, combos, spins, sliders, child);
    }
}

int main(int argc, char** argv)
{
#ifdef DESIGNERUI_CODE_BUILT_FORM
    if (argc < 1)
    {
        std::cerr << "Usage: imguiUiBuilder [--light] [--theme <file> --variant light|dark] [--primary <widget-name>]\n";
        return 1;
    }
#else
    if (argc < 3 || std::string_view(argv[1]) != "--ui")
    {
        std::cerr << "Usage: imguiUi --ui <path> [--light] [--theme <file> --variant light|dark] [--primary <widget-name>]\n";
        return 1;
    }
#endif

    try
    {
        bool light = DESIGNERUI_DEFAULT_LIGHT;
        std::string primary;
        std::string themePath;
        std::string variant;
#ifdef DESIGNERUI_CODE_BUILT_FORM
        constexpr int firstOption = 1;
#else
        constexpr int firstOption = 3;
#endif
        for (int i = firstOption; i < argc; ++i)
        {
            const std::string_view arg(argv[i]);
            if (arg == "--light") light = true;
            else if (arg == "--primary" && i + 1 < argc) primary = argv[++i];
            else if (arg == "--theme" && i + 1 < argc) themePath = argv[++i];
            else if (arg == "--variant" && i + 1 < argc) variant = argv[++i];
            else throw std::invalid_argument("Unknown or incomplete preview option: " + std::string(arg));
        }
        if (!variant.empty() && variant != "light" && variant != "dark")
            throw std::invalid_argument("Theme variant must be 'light' or 'dark'");
        if (!variant.empty()) light = variant == "light";
#ifdef DESIGNERUI_CODE_BUILT_FORM
        auto form = makePropertiesBuilderForm();
#else
        auto form = ui::loadQt5Form(argv[2]);
#endif
        auto imageOptions = vsg::Options::create();
#ifdef DESIGNERUI_HAS_VSGXCHANGE
        imageOptions->add(vsgXchange::all::create());
#endif
        auto imageTextures = ui::ImageTextures::create(form, imageOptions);
        ui::Theme theme = light ? ui::Theme::light() : ui::Theme::dark();
        if (!themePath.empty())
        {
            std::ifstream input(themePath);
            if (!input) throw std::runtime_error("Could not open theme file: " + themePath);
            const std::string css((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
            const auto parsed = ui::parseThemeCss(css);
            for (const auto& diagnostic : parsed.diagnostics)
                std::cerr << themePath << ':' << diagnostic.line << ": " << diagnostic.message << '\n';
            if (!parsed.ok()) throw std::runtime_error("Theme file contains errors: " + themePath);
            const auto selectedVariant = variant.empty() ? (light ? "light" : "dark") : variant;
            const auto selected = parsed.variants.find(selectedVariant);
            if (selected == parsed.variants.end()) throw std::runtime_error("Theme does not define variant: " + selectedVariant);
            theme = selected->second;
        }
        if (const auto palette = form.find("widgetPalette"))
        {
            ui::StyleOverride style;
            style.containerBackground = light ? ui::Color{0.88f, 0.92f, 0.98f, 1} : ui::Color{0.12f, 0.15f, 0.23f, 1};
            form.setStyleOverride(*palette, style);
        }
        if (const auto inspector = form.find("propertyInspector"))
        {
            ui::StyleOverride style;
            style.containerBackground = light ? ui::Color{0.91f, 0.95f, 0.90f, 1} : ui::Color{0.12f, 0.20f, 0.17f, 1};
            form.setStyleOverride(*inspector, style);
        }
        if (!primary.empty())
        {
            const auto id = form.find(primary);
            if (!id) throw std::invalid_argument("Unknown primary widget: " + primary);
            ui::StyleOverride style;
            style.foreground = ui::Color{1, 1, 1, 1};
            style.background = ui::Color{0.10f, 0.30f, 0.75f, 1};
            style.hovered = ui::Color{0.15f, 0.42f, 0.90f, 1};
            style.active = ui::Color{0.08f, 0.22f, 0.60f, 1};
            theme.classes.emplace("primary", style);
            form.addStyleClass(*id, "primary");
        }
        ui::FormController controller(form);
        registerCallbacks(form, controller.clicks(), controller.textEdits(), controller.checkboxes(),
                          controller.comboBoxes(), controller.spinBoxes(), controller.sliders(), form.root());
        bindPropertiesCallbacks(form, controller.clicks(), controller.checkboxes(), std::cout);
        if (form.find("statusbar"))
        {
            controller.clicks().onClick("actionOpen", [&controller] {
                controller.setStatusMessage("statusbar", "Open selected");
                std::cout << "Status: Open selected" << std::endl;
            });
            controller.clicks().onClick("actionAbout", [&controller] {
                controller.setStatusMessage("statusbar", "imguiUi menu bar example");
                std::cout << "Status: imguiUi menu bar example" << std::endl;
            });
            controller.clicks().onClick("actionExit", [&controller] {
                controller.setStatusMessage("statusbar", {});
                std::cout << "Status: cleared" << std::endl;
            });
        }
        std::exception_ptr renderError;
#ifdef DESIGNERUI_XCB_CLIPBOARD
        XcbClipboard clipboard;
#endif
        auto traits = previewWindowTraits(form);

        auto window = vsg::Window::create(traits);
        if (!window)
        {
            std::cerr << "Could not create the VSG window.\n";
            return 1;
        }

        auto viewer = vsg::Viewer::create();
        viewer->addWindow(window);

        auto renderImGui = vsgImGui::RenderImGui::create(window);
        renderImGui->add(imageTextures);
        if (light) ImGui::StyleColorsLight();
        else ImGui::StyleColorsDark();
#ifdef DESIGNERUI_XCB_CLIPBOARD
        clipboard.install();
#endif
        renderImGui->add([&form, &theme, &controller, &imageTextures, &renderError]() {
            ImGui::SetNextWindowPos({0, 0});
            ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
            // WindowBg is pushed directly, so convert the sRGB theme color for VSG's linear render path.
            ImGui::PushStyleColor(ImGuiCol_WindowBg,
                                  vsg::sRGB_to_linear<float>(ImVec4(theme.palette.windowBackground.r,
                                                                    theme.palette.windowBackground.g,
                                                                    theme.palette.windowBackground.b,
                                                                    theme.palette.windowBackground.a)));
            ImGui::Begin("Form preview", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                                                       ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_MenuBar);
            try
            {
                if (!renderError) ui::drawForm(form, theme, controller.clicks(), controller.textEdits(),
                                              controller.checkboxes(), controller.comboBoxes(),
                                              controller.spinBoxes(), controller.sliders(), imageTextures.get());
            }
            catch (...) { renderError = std::current_exception(); }
            ImGui::End();
            ImGui::PopStyleColor();
            ImGui::PopStyleVar();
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
#ifdef DESIGNERUI_XCB_CLIPBOARD
            clipboard.poll();
#endif
            viewer->handleEvents();
            viewer->update();
            viewer->recordAndSubmit();
            viewer->present();
            if (renderError) std::rethrow_exception(renderError);
            controller.dispatchEvents();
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
