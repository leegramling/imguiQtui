#include <ui/Qt5Import.hpp>

#include <filesystem>
#include <string>

int main(int argc, char** argv)
{
    if (argc != 3) return 1;
    const auto good = ui::importQt5Form(argv[1]);
    const auto imageOnlyId = good.form.find("imageOnlyButton");
    const auto textImageId = good.form.find("textImageButton");
    const auto toolButtonId = good.form.find("toolButton");
    if (!imageOnlyId || !textImageId || !toolButtonId || !good.diagnostics.empty()) return 2;
    const auto& imageOnly = std::get<ui::Button>(good.form.widget(*imageOnlyId).value);
    const auto& textImage = std::get<ui::Button>(good.form.widget(*textImageId).value);
    const auto& toolButton = std::get<ui::Button>(good.form.widget(*toolButtonId).value);
    if (imageOnly.text.size() || imageOnly.iconWidth != 28 || imageOnly.iconHeight != 28 ||
        !std::filesystem::path(imageOnly.iconPath).is_absolute() || !std::filesystem::is_regular_file(imageOnly.iconPath) ||
        textImage.text != "Save" || textImage.content != ui::ButtonContent::TextAndIcon ||
        toolButton.content != ui::ButtonContent::TextUnderIcon || toolButton.iconWidth != 28) return 3;

    const auto invalid = ui::importQt5Form(argv[2]);
    const auto missingId = invalid.form.find("missingIcon");
    const auto resourceId = invalid.form.find("resourceIcon");
    if (!missingId || !resourceId || !std::get<ui::Button>(invalid.form.widget(*missingId).value).iconPath.empty() ||
        !std::get<ui::Button>(invalid.form.widget(*resourceId).value).iconPath.empty()) return 4;
    bool reportedMissing = false, reportedResource = false;
    for (const auto& diagnostic : invalid.diagnostics)
    {
        reportedMissing |= diagnostic.object == "missingIcon" && diagnostic.property == "missing icon asset";
        reportedResource |= diagnostic.object == "resourceIcon" && diagnostic.property == "Qt resource icon path";
    }
    return reportedMissing && reportedResource ? 0 : 5;
}
