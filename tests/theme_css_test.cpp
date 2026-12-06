#include <ui/ThemeCss.hpp>

int main()
{
    const auto parsed = ui::parseThemeCss(R"CSS(
:root[theme="light"] { --text: #112233; --border: #445566; }
:root[theme="dark"] { --accent: #abcdef; }
button { border-width: 2px; border-radius: 3px; --selected: #123456; }
.primary { color: #fedcba; padding: 5px; }
)CSS");
    if (!parsed.ok()) return 1;
    const auto& light = parsed.variants.at("light");
    const auto& dark = parsed.variants.at("dark");
    if (light.palette.text.r < 0.06f || light.palette.text.r > 0.07f ||
        dark.palette.accent.g < 0.80f || dark.types.at(ui::WidgetType::Button).borderWidth != 2.0f ||
        dark.classes.at("primary").framePadding != ui::Padding{5.0f, 5.0f}) return 2;
    const auto serialized = ui::serializeThemeCss(parsed.variants);
    const auto roundTrip = ui::parseThemeCss(serialized);
    if (!roundTrip.ok() || !(roundTrip.variants.at("light").palette.text == light.palette.text) ||
        roundTrip.variants.at("dark").types.at(ui::WidgetType::Button).borderWidth != 2.0f ||
        !(roundTrip.variants.at("dark").classes.at("primary").foreground == dark.classes.at("primary").foreground)) return 3;
    const auto invalid = ui::parseThemeCss("button { border-width: -2px; color: nope; mystery: 1px; }");
    if (invalid.diagnostics.size() != 3) return 4;
    return 0;
}
