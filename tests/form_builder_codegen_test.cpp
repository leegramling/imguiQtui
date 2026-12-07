#include <ui/FormBuilderCodegen.hpp>
#include <ui/Form.hpp>
#include <ui/Qt5Import.hpp>

#include <string>

int main(int argc, char** argv)
{
    if (argc != 4) return 1;
    const auto imported = ui::importQt5Form(argv[1]);
    const auto first = ui::generateFormBuilderCpp(imported.form);
    const auto second = ui::generateFormBuilderCpp(imported.form);
    if (!first.ok() || first.source != second.source ||
        first.source.find("builder.initialSize({480, 240})") == std::string::npos ||
        first.source.find("layout_3.textInput") == std::string::npos ||
        first.source.find("nameEdit") == std::string::npos) return 2;
    if (ui::generateFormBuilderCpp(imported.form, "bad-name").ok()) return 3;
    const auto progressImport = ui::importQt5Form(argv[2]);
    const auto progressCode = ui::generateFormBuilderCpp(progressImport.form, "buildProgressForm");
    if (!progressCode.ok() || progressCode.source.find(".progressBar(\"horizontalProgress\", 45, -10, 90, ui::Orientation::Horizontal)") == std::string::npos ||
        progressCode.source.find(".progressBar(\"verticalProgress\", 10, 0, 10, ui::Orientation::Vertical)") == std::string::npos ||
        progressCode.source.find("setEnabled(item_4, false)") == std::string::npos) return 6;

    const auto groups = ui::loadQt5Form(argv[3]);
    const auto groupCode = ui::generateFormBuilderCpp(groups);
    if (!groupCode.ok() || groupCode.source != ui::generateFormBuilderCpp(groups).source ||
        groupCode.source.find(".groupBox(\"accountGroup\", \"Account\",") == std::string::npos ||
        groupCode.source.find(".groupBox(\"lockedGroup\", \"Locked\",") == std::string::npos) return 7;

    ui::Form unsupported("unsupported");
    unsupported.addVerticalLayout(unsupported.root(), "layout");
    unsupported.addVerticalLayout(unsupported.root(), "secondLayout");
    if (ui::generateFormBuilderCpp(unsupported).ok()) return 4;

    ui::Form styled("styled");
    styled.setEnabled(styled.root(), false);
    ui::WidgetSizing rootSizing;
    rootSizing.horizontal.minimum = 320;
    rootSizing.vertical.minimum = 200;
    styled.setSizing(styled.root(), rootSizing);
    styled.addStyleClass(styled.root(), "application");
    const auto styleLayout = styled.addVerticalLayout(styled.root(), "layout");
    const auto label = styled.addLabel(styleLayout, "label", "Styled");
    ui::WidgetSizing labelSizing;
    labelSizing.horizontal.stretch = 2;
    styled.setSizing(label, labelSizing);
    styled.addStyleClass(label, "accent");
    ui::StyleOverride overrideStyle;
    overrideStyle.borderWidth = 1.5f;
    overrideStyle.borderColor = ui::Color{0.1f, 0.2f, 0.3f, 1};
    styled.setStyleOverride(label, overrideStyle);
    const auto styledCode = ui::generateFormBuilderCpp(styled, "buildStyled");
    if (!styledCode.ok() || styledCode.source.find("builder.setRootEnabled(false)") == std::string::npos ||
        styledCode.source.find("builder.addRootStyleClass(\"application\")") == std::string::npos ||
        styledCode.source.find("layout_1.setSizing(item_2") == std::string::npos ||
        styledCode.source.find("style_item_2.borderWidth = 1.5f") == std::string::npos) return 5;
    return 0;
}
