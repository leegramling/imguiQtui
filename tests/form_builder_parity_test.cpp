#include "PropertiesBuilderForm.hpp"

#include <ui/Qt5Import.hpp>

#include <cmath>
#include <variant>

namespace
{
    bool sameMargins(const ui::Margins& a, const ui::Margins& b)
    {
        return a.left == b.left && a.top == b.top && a.right == b.right && a.bottom == b.bottom;
    }

    bool sameAxis(const ui::AxisSizing& a, const ui::AxisSizing& b)
    {
        return a.minimum == b.minimum && a.preferred == b.preferred && a.maximum == b.maximum &&
               a.policy == b.policy && a.stretch == b.stretch;
    }

    bool sameValue(const ui::Widget& a, const ui::Widget& b)
    {
        if (a.value.index() != b.value.index()) return false;
        return std::visit([&](const auto& left) {
            using T = std::decay_t<decltype(left)>;
            const auto* right = std::get_if<T>(&b.value);
            if (!right) return false;
            if constexpr (std::is_same_v<T, ui::Container>) return left.children == right->children;
            else if constexpr (std::is_same_v<T, ui::VerticalLayout> || std::is_same_v<T, ui::HorizontalLayout>)
                return left.children == right->children && sameMargins(left.margins, right->margins) && left.spacing == right->spacing;
            else if constexpr (std::is_same_v<T, ui::Label>) return left.text == right->text;
            else if constexpr (std::is_same_v<T, ui::TextInput>) return left.text == right->text;
            else if constexpr (std::is_same_v<T, ui::Checkbox>) return left.text == right->text && left.checked == right->checked;
            else if constexpr (std::is_same_v<T, ui::Button>)
                return left.text == right->text && left.iconPath == right->iconPath && left.iconWidth == right->iconWidth &&
                       left.iconHeight == right->iconHeight && left.content == right->content &&
                       left.checkable == right->checkable && left.checked == right->checked;
            else if constexpr (std::is_same_v<T, ui::Spacer>)
                return left.orientation == right->orientation && left.width == right->width && left.height == right->height && left.policy == right->policy;
            else return false;
        }, a.value);
    }

    bool sameForm(const ui::Form& a, const ui::Form& b)
    {
        if (a.widgetCount() != b.widgetCount() || a.initialSize().has_value() != b.initialSize().has_value()) return false;
        if (a.initialSize() && (a.initialSize()->width != b.initialSize()->width || a.initialSize()->height != b.initialSize()->height)) return false;
        for (ui::WidgetId id = 0; id < a.widgetCount(); ++id)
        {
            const auto& left = a.widget(id);
            const auto& right = b.widget(id);
            if (left.name != right.name || left.parent != right.parent || left.enabled != right.enabled ||
                !sameAxis(left.sizing.horizontal, right.sizing.horizontal) ||
                !sameAxis(left.sizing.vertical, right.sizing.vertical) || !sameValue(left, right)) return false;
        }
        return true;
    }
}

int main(int argc, char** argv)
{
    if (argc != 2) return 1;
    auto codeBuilt = makePropertiesBuilderForm();
    const auto imported = ui::importQt5Form(argv[1]);
    if (!imported.diagnostics.empty() || !sameForm(codeBuilt, imported.form)) return 2;
    return 0;
}
