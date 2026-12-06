#pragma once

#include <ui/Theme.hpp>

#include <map>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace ui
{
    struct ThemeDiagnostic
    {
        std::size_t line = 1;
        std::string message;
    };

    struct ThemeCssResult
    {
        std::map<std::string, Theme> variants;
        std::vector<ThemeDiagnostic> diagnostics;
        bool ok() const { return diagnostics.empty() && !variants.empty(); }
    };

    // Supported selectors: :root, :root[theme="light|dark"], widget type names,
    // and .class names. This is a deliberately small CSS-like theme format.
    ThemeCssResult parseThemeCss(std::string_view source);
    std::string serializeThemeCss(const std::map<std::string, Theme>& variants);
}
