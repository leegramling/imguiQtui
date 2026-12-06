#include <ui/ThemeCss.hpp>

#include <algorithm>
#include <charconv>
#include <cctype>
#include <cmath>
#include <iomanip>
#include <sstream>

namespace ui
{
    namespace
    {
        std::string trim(std::string value)
        {
            const auto first = value.find_first_not_of(" \t\r\n");
            if (first == std::string::npos) return {};
            return value.substr(first, value.find_last_not_of(" \t\r\n") - first + 1);
        }

        bool colorValue(std::string value, Color& color)
        {
            if (value.size() != 7 || value[0] != '#') return false;
            unsigned int rgb = 0;
            const auto result = std::from_chars(value.data() + 1, value.data() + value.size(), rgb, 16);
            if (result.ec != std::errc{} || result.ptr != value.data() + value.size()) return false;
            color = {((rgb >> 16) & 255) / 255.0f, ((rgb >> 8) & 255) / 255.0f, (rgb & 255) / 255.0f, 1};
            return true;
        }

        bool number(std::string value, float& result)
        {
            value = trim(value);
            if (value.ends_with("px")) value.resize(value.size() - 2);
            try
            {
                std::size_t used = 0;
                result = std::stof(value, &used);
                return used == value.size() && std::isfinite(result) && result >= 0 && result <= 128;
            }
            catch (...) { return false; }
        }

        void paletteColor(Theme& theme, const std::string& key, Color c)
        {
            if (key == "--window-background") theme.palette.windowBackground = c;
            else if (key == "--surface-background") theme.palette.surfaceBackground = c;
            else if (key == "--text") theme.palette.text = c;
            else if (key == "--muted-text") theme.palette.mutedText = c;
            else if (key == "--border") theme.palette.border = c;
            else if (key == "--accent") theme.palette.accent = c;
            else if (key == "--selection") theme.palette.selection = c;
            else if (key == "--hover") theme.palette.hover = c;
            else if (key == "--active") theme.palette.active = c;
            else if (key == "--disabled-text") theme.palette.disabledText = c;
            else if (key == "--disabled-surface") theme.palette.disabledSurface = c;
        }

        void syncPalette(Theme& theme)
        {
            const auto& p = theme.palette;
            theme.defaults.foreground = p.text; theme.defaults.background = p.surfaceBackground;
            theme.defaults.hovered = p.hover; theme.defaults.active = p.active; theme.defaults.selected = p.selection;
            theme.defaults.disabledForeground = p.disabledText; theme.defaults.disabledBackground = p.disabledSurface;
            theme.defaults.borderColor = p.border; theme.defaults.containerBackground = p.windowBackground;
            for (auto& [type, style] : theme.types)
            {
                if (type == WidgetType::Label || type == WidgetType::Menu) style.foreground = p.text;
                if (type == WidgetType::Container) style.containerBackground = p.windowBackground;
                if (type == WidgetType::MenuBar || type == WidgetType::StatusBar) style.background = p.surfaceBackground;
                if (type == WidgetType::MenuBar || type == WidgetType::Menu) style.active = p.selection;
                if (type == WidgetType::StatusBar) style.foreground = p.mutedText;
                if (type == WidgetType::Button || type == WidgetType::TextInput || type == WidgetType::ComboBox || type == WidgetType::SpinBox || type == WidgetType::DoubleSpinBox || type == WidgetType::Slider || type == WidgetType::Checkbox)
                {
                    style.foreground = p.text; style.background = p.surfaceBackground; style.hovered = p.hover;
                    style.active = p.active; style.selected = p.selection; style.disabledForeground = p.disabledText;
                    style.disabledBackground = p.disabledSurface; style.borderColor = p.border;
                }
            }
        }

        bool knownRole(const std::string& key)
        {
            static const std::vector<std::string> roles{"--window-background", "--surface-background", "--text", "--muted-text", "--border", "--accent", "--selection", "--hover", "--active", "--disabled-text", "--disabled-surface"};
            return std::find(roles.begin(), roles.end(), key) != roles.end();
        }

        bool widgetType(const std::string& name, WidgetType& type)
        {
            static const std::map<std::string, WidgetType> names{
                {"container", WidgetType::Container}, {"label", WidgetType::Label}, {"button", WidgetType::Button},
                {"text-input", WidgetType::TextInput}, {"combo-box", WidgetType::ComboBox}, {"spin-box", WidgetType::SpinBox},
                {"double-spin-box", WidgetType::DoubleSpinBox}, {"slider", WidgetType::Slider}, {"checkbox", WidgetType::Checkbox},
                {"menu-bar", WidgetType::MenuBar}, {"menu", WidgetType::Menu}, {"status-bar", WidgetType::StatusBar}};
            const auto it = names.find(name);
            if (it == names.end()) return false;
            type = it->second;
            return true;
        }

        std::string hex(Color c)
        {
            auto channel = [](float v) { return static_cast<unsigned int>(std::clamp(v, 0.0f, 1.0f) * 255.0f + 0.5f); };
            std::ostringstream out;
            out << '#' << std::hex << std::setfill('0') << std::setw(2) << channel(c.r)
                << std::setw(2) << channel(c.g) << std::setw(2) << channel(c.b);
            return out.str();
        }
    }

    ThemeCssResult parseThemeCss(std::string_view source)
    {
        ThemeCssResult result;
        result.variants.emplace("light", Theme::light());
        result.variants.emplace("dark", Theme::dark());
        struct Rule { std::string selector; std::string body; std::size_t line; };
        std::vector<Rule> rules;
        std::string text(source);
        for (std::size_t pos = 0; (pos = text.find("/*", pos)) != std::string::npos;)
        {
            const auto end = text.find("*/", pos + 2);
            if (end == std::string::npos) { result.diagnostics.push_back({1, "unterminated comment"}); return result; }
            text.erase(pos, end + 2 - pos);
        }
        for (std::size_t pos = 0; pos < text.size();)
        {
            const auto open = text.find('{', pos);
            if (open == std::string::npos) { if (!trim(text.substr(pos)).empty()) result.diagnostics.push_back({1, "expected selector block"}); break; }
            const auto close = text.find('}', open + 1);
            if (close == std::string::npos) { result.diagnostics.push_back({1, "unterminated selector block"}); break; }
            const auto line = static_cast<std::size_t>(1 + std::count(text.begin(), text.begin() + static_cast<std::ptrdiff_t>(pos), '\n'));
            rules.push_back({trim(text.substr(pos, open - pos)), text.substr(open + 1, close - open - 1), line});
            pos = close + 1;
        }
        for (const auto& rule : rules)
        {
            const bool root = rule.selector == ":root";
            std::string variant;
            if (rule.selector == ":root[theme=\"light\"]" || rule.selector == ":root[theme='light']") variant = "light";
            else if (rule.selector == ":root[theme=\"dark\"]" || rule.selector == ":root[theme='dark']") variant = "dark";
            else if (!root && !rule.selector.starts_with('.') && rule.selector.find('[') == std::string::npos) {}
            else if (!root && rule.selector.starts_with('.')) {}
            else if (!root) { result.diagnostics.push_back({rule.line, "unsupported selector: " + rule.selector}); continue; }

            for (const auto& [variantName, _] : result.variants)
            {
                if (!variant.empty() && variant != variantName) continue;
                auto& theme = result.variants.at(variantName);
                auto declarations = rule.body;
                std::istringstream stream(declarations);
                std::string item;
                while (std::getline(stream, item, ';'))
                {
                    item = trim(item);
                    if (item.empty()) continue;
                    const auto colon = item.find(':');
                    if (colon == std::string::npos) { result.diagnostics.push_back({rule.line, "declaration must contain ':'"}); continue; }
                    auto key = trim(item.substr(0, colon));
                    auto value = trim(item.substr(colon + 1));
                    Color c{};
                    if (root || !variant.empty())
                    {
                        if (!knownRole(key)) { result.diagnostics.push_back({rule.line, "unknown palette role: " + key}); continue; }
                        if (!colorValue(value, c)) { result.diagnostics.push_back({rule.line, "invalid color for " + key}); continue; }
                        paletteColor(theme, key, c);
                        syncPalette(theme);
                        continue;
                    }
                    StyleOverride* style = nullptr;
                    WidgetType type{};
                    if (widgetType(rule.selector, type)) style = &theme.types[type];
                    else if (rule.selector.starts_with('.')) style = &theme.classes[rule.selector.substr(1)];
                    else { result.diagnostics.push_back({rule.line, "unknown selector: " + rule.selector}); break; }
                    if (key == "color" || key == "background-color" || key == "border-color" || key == "--selected")
                    {
                        if (!colorValue(value, c)) { result.diagnostics.push_back({rule.line, "invalid color for " + key}); continue; }
                        if (key == "color") style->foreground = c;
                        else if (key == "background-color") style->background = c;
                        else if (key == "border-color") style->borderColor = c;
                        else style->selected = c;
                    }
                    else
                    {
                        float n = 0;
                        if (!number(value, n)) { result.diagnostics.push_back({rule.line, "invalid nonnegative pixel value for " + key}); continue; }
                        if (key == "border-width") style->borderWidth = n;
                        else if (key == "border-radius") style->rounding = n;
                        else if (key == "padding") style->framePadding = Padding{n, n};
                        else result.diagnostics.push_back({rule.line, "unsupported declaration: " + key});
                    }
                }
            }
        }
        std::sort(result.diagnostics.begin(), result.diagnostics.end(), [](const auto& a, const auto& b) {
            return a.line < b.line || (a.line == b.line && a.message < b.message);
        });
        result.diagnostics.erase(std::unique(result.diagnostics.begin(), result.diagnostics.end(), [](const auto& a, const auto& b) {
            return a.line == b.line && a.message == b.message;
        }), result.diagnostics.end());
        return result;
    }

    std::string serializeThemeCss(const std::map<std::string, Theme>& variants)
    {
        std::ostringstream out;
        const std::map<WidgetType, std::string> typeNames{{WidgetType::Container,"container"},{WidgetType::Label,"label"},{WidgetType::Button,"button"},{WidgetType::TextInput,"text-input"},{WidgetType::ComboBox,"combo-box"},{WidgetType::SpinBox,"spin-box"},{WidgetType::DoubleSpinBox,"double-spin-box"},{WidgetType::Slider,"slider"},{WidgetType::Checkbox,"checkbox"},{WidgetType::MenuBar,"menu-bar"},{WidgetType::Menu,"menu"},{WidgetType::StatusBar,"status-bar"}};
        for (const auto& [name, theme] : variants)
        {
            out << ":root[theme=\"" << name << "\"] {\n"
                << "  --window-background: " << hex(theme.palette.windowBackground) << ";\n"
                << "  --surface-background: " << hex(theme.palette.surfaceBackground) << ";\n"
                << "  --text: " << hex(theme.palette.text) << ";\n"
                << "  --muted-text: " << hex(theme.palette.mutedText) << ";\n"
                << "  --border: " << hex(theme.palette.border) << ";\n"
                << "  --accent: " << hex(theme.palette.accent) << ";\n"
                << "  --selection: " << hex(theme.palette.selection) << ";\n"
                << "  --hover: " << hex(theme.palette.hover) << ";\n"
                << "  --active: " << hex(theme.palette.active) << ";\n"
                << "  --disabled-text: " << hex(theme.palette.disabledText) << ";\n"
                << "  --disabled-surface: " << hex(theme.palette.disabledSurface) << ";\n}\n\n";
            auto writeStyle = [&](const std::string& selector, const StyleOverride& style)
            {
                out << selector << " {\n";
                if (style.foreground) out << "  color: " << hex(*style.foreground) << ";\n";
                if (style.background) out << "  background-color: " << hex(*style.background) << ";\n";
                if (style.borderColor) out << "  border-color: " << hex(*style.borderColor) << ";\n";
                if (style.selected) out << "  --selected: " << hex(*style.selected) << ";\n";
                if (style.borderWidth) out << "  border-width: " << *style.borderWidth << "px;\n";
                if (style.rounding) out << "  border-radius: " << *style.rounding << "px;\n";
                if (style.framePadding && style.framePadding->x == style.framePadding->y) out << "  padding: " << style.framePadding->x << "px;\n";
                out << "}\n\n";
            };
            for (const auto& [type, style] : theme.types)
                if (const auto it = typeNames.find(type); it != typeNames.end()) writeStyle(it->second, style);
            std::vector<std::string> classNames;
            for (const auto& [className, _] : theme.classes) classNames.push_back(className);
            std::sort(classNames.begin(), classNames.end());
            for (const auto& className : classNames) writeStyle("." + className, theme.classes.at(className));
        }
        return out.str();
    }
}
