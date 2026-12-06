#include <ui/FormBuilderCodegen.hpp>
#include <ui/Qt5Import.hpp>

#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>

int main(int argc, char** argv)
{
    if (argc != 3 && argc != 4)
    {
        std::cerr << "Usage: uiToBuilder <input.ui> <output.cpp> [functionName]\n";
        return 1;
    }
    try
    {
        const auto imported = ui::importQt5Form(argv[1]);
        for (const auto& warning : imported.diagnostics)
            std::cerr << warning.file << ": warning: " << warning.object << ": " << warning.property << ": " << warning.message << '\n';
        const auto generated = ui::generateFormBuilderCpp(imported.form, argc == 4 ? argv[3] : "buildGeneratedForm");
        if (!generated.ok())
        {
            for (const auto& diagnostic : generated.diagnostics)
                std::cerr << diagnostic.object << ": " << diagnostic.message << '\n';
            return 1;
        }
        std::ofstream output(argv[2], std::ios::binary);
        if (!output || !(output << generated.source)) throw std::runtime_error("Could not write output file");
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
