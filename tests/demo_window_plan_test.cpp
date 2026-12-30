// Runs a JSON plan on the C++ Demo window without a window or GPU.
#include "DemoWindow.hpp"

#include <ui/ImGuiTesting.hpp>

#include <vsgImGui/imgui.h>

#include <cstdlib>
#include <iostream>

int main(int argc, char** argv)
{
    if (argc != 2) return EXIT_FAILURE;
    ImGui::CreateContext();
    auto& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = {900, 800};
    unsigned char* pixels = nullptr;
    int width = 0, height = 0;
    io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);

    DemoWindow demo;
    ui::TestHarness harness;
    const auto report = ui::runHeadlessPlan(ui::loadTestPlan(argv[1]), harness,
                                            [&] { demo.draw(&harness); }, [&] { demo.dispatch(); });
    ImGui::DestroyContext();
    if (!report.passed)
        std::cerr << "failed at step " << report.failedStep.value_or(0) << ": " << report.message << '\n';
    return report.passed ? EXIT_SUCCESS : EXIT_FAILURE;
}
