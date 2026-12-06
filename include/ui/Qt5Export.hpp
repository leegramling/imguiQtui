#pragma once

#include <ui/Form.hpp>

#include <string>
#include <vector>

namespace ui
{
    struct ExportDiagnostic
    {
        std::string object;
        std::string message;
    };

    struct ExportResult
    {
        std::string xml;
        std::vector<ExportDiagnostic> diagnostics;
        bool ok() const { return diagnostics.empty() && !xml.empty(); }
    };

    // Exports the supported QWidget/layout and basic-control subset. Unsupported
    // model data is reported instead of silently omitted.
    ExportResult exportQt5Form(const Form& form);
}
