#include <ui/FormBuilderCodegen.hpp>
#include <ui/Form.hpp>
#include <ui/Qt5Import.hpp>

#include <string>

int main(int argc, char** argv)
{
    if (argc != 2) return 1;
    const auto imported = ui::importQt5Form(argv[1]);
    const auto first = ui::generateFormBuilderCpp(imported.form);
    const auto second = ui::generateFormBuilderCpp(imported.form);
    if (!first.ok() || first.source != second.source ||
        first.source.find("builder.initialSize({480, 240})") == std::string::npos ||
        first.source.find("layout_3.textInput") == std::string::npos ||
        first.source.find("nameEdit") == std::string::npos) return 2;
    if (ui::generateFormBuilderCpp(imported.form, "bad-name").ok()) return 3;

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
