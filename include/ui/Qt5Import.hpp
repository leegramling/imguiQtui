#pragma once

#include <ui/Form.hpp>

#include <string>
#include <vector>

namespace ui
{
    struct ImportDiagnostic
    {
        enum class Severity { Warning };
        Severity severity = Severity::Warning;
        std::string file;
        std::string object;
        std::string property;
        std::string message;
    };

    struct ImportResult
    {
        Form form;
        std::vector<ImportDiagnostic> diagnostics;
    };

    // Structural and malformed supported values throw std::runtime_error.
    ImportResult importQt5Form(const std::string& filename);
    // Convenience API prints warnings to stderr instead of dropping them.
    Form loadQt5Form(const std::string& filename);
}
