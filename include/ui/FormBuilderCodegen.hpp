#pragma once

#include <ui/Form.hpp>

#include <string>
#include <vector>

namespace ui
{
    struct CppGenerationDiagnostic
    {
        std::string object;
        std::string message;
    };

    struct FormBuilderCode
    {
        std::string source;
        std::vector<CppGenerationDiagnostic> diagnostics;
        bool ok() const { return diagnostics.empty() && !source.empty(); }
    };

    FormBuilderCode generateFormBuilderCpp(const Form& form, std::string functionName = "buildGeneratedForm");
}
