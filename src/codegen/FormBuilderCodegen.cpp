#include <ui/FormBuilderCodegen.hpp>

#include <cmath>
#include <cctype>
#include <iomanip>
#include <sstream>
#include <type_traits>
#include <utility>
#include <variant>

namespace ui
{
    namespace
    {
        std::string cppString(const std::string& value)
        {
            std::ostringstream out;
            out << '"';
            for (const unsigned char c : value)
            {
                switch (c)
                {
                    case '"': out << "\\\""; break;
                    case '\\': out << "\\\\"; break;
                    case '\n': out << "\\n"; break;
                    case '\r': out << "\\r"; break;
                    case '\t': out << "\\t"; break;
                    default:
                        if (c < 0x20 || c == 0x7f)
                            out << '\\' << static_cast<char>('0' + ((c >> 6) & 7))
                                << static_cast<char>('0' + ((c >> 3) & 7))
                                << static_cast<char>('0' + (c & 7));
                        else out << static_cast<char>(c);
                }
            }
            out << '"';
            return out.str();
        }

        std::string floatLiteral(float value)
        {
            std::ostringstream out;
            out << std::setprecision(9) << value;
            auto text = out.str();
            if (text.find_first_of(".eE") == std::string::npos) text += ".0";
            return text + "f";
        }

        bool identifier(const std::string& text)
        {
            if (text.empty() || !(std::isalpha(static_cast<unsigned char>(text[0])) || text[0] == '_')) return false;
            for (const unsigned char c : text)
                if (!(std::isalnum(c) || c == '_')) return false;
            return true;
        }

        bool defaultAxis(const AxisSizing& axis)
        {
            return !axis.minimum && !axis.preferred && !axis.maximum && axis.policy == SizePolicy::Preferred;
        }

        class Generator
        {
        public:
            explicit Generator(const Form& form) : form_(form) {}

            FormBuilderCode generate(std::string functionName)
            {
                FormBuilderCode result;
                if (!identifier(functionName))
                {
                    result.diagnostics.push_back({{}, "function name must be a valid C++ identifier"});
                    return result;
                }
                const auto& root = form_.widget(form_.root());
                const auto* container = std::get_if<Container>(&root.value);
                if (!container || container->children.size() != 1)
                {
                    result.diagnostics.push_back({root.name, "generated builder code requires a container root with exactly one child"});
                    return result;
                }
                if (!root.enabled || !root.styleClasses.empty() || !emptyStyle(root) || !defaultAxis(root.sizing.horizontal) ||
                    !defaultAxis(root.sizing.vertical) || root.sizing.horizontal.stretch || root.sizing.vertical.stretch)
                    result.diagnostics.push_back({root.name, "root enabled, style, or sizing settings are outside the builder generator subset"});
                if (!result.diagnostics.empty()) return result;

                out_ << "#include <ui/FormBuilder.hpp>\n\n"
                     << "ui::Form " << functionName << "()\n{\n"
                     << "    ui::FormBuilder builder(" << cppString(root.name) << ");\n";
                if (const auto size = form_.initialSize())
                    out_ << "    builder.initialSize({" << size->width << ", " << size->height << "});\n";
                const auto child = container->children.front();
                emitNode(child, "builder.root()", "    ", std::nullopt);
                out_ << "    return builder.build();\n}\n";
                if (!diagnostics_.empty())
                {
                    result.diagnostics = diagnostics_;
                    return result;
                }
                result.source = out_.str();
                return result;
            }

            const std::vector<CppGenerationDiagnostic>& diagnostics() const { return diagnostics_; }

        private:
            bool emptyStyle(const Widget& widget) const
            {
                const auto& s = widget.styleOverride;
                return !s.foreground && !s.background && !s.hovered && !s.active && !s.selected &&
                       !s.disabledForeground && !s.disabledBackground && !s.borderColor && !s.containerBackground &&
                       !s.borderWidth && !s.framePadding && !s.rounding;
            }

            void line(const std::string& indent, const std::string& text)
            {
                out_ << indent << text << '\n';
            }

            void emitNode(WidgetId id, const std::string& parent, const std::string& indent,
                          std::optional<Orientation> parentOrientation)
            {
                const auto& widget = form_.widget(id);
                const auto& name = widget.name;
                if (!widget.enabled || !widget.styleClasses.empty() || !emptyStyle(widget))
                    diagnostics_.push_back({name, "enabled state or style settings are outside the builder generator subset"});

                bool isLayout = false;
                bool vertical = false;
                const std::vector<WidgetId>* children = nullptr;
                Margins margins{};
                int spacing = 0;
                if (const auto* layout = std::get_if<VerticalLayout>(&widget.value))
                { isLayout = true; vertical = true; children = &layout->children; margins = layout->margins; spacing = layout->spacing; }
                else if (const auto* layout = std::get_if<HorizontalLayout>(&widget.value))
                { isLayout = true; children = &layout->children; margins = layout->margins; spacing = layout->spacing; }
                else if (std::holds_alternative<Container>(widget.value))
                    diagnostics_.push_back({name, "nested containers are outside the builder generator subset"});

                int stretch = 0;
                if (!defaultAxis(widget.sizing.horizontal) || !defaultAxis(widget.sizing.vertical))
                {
                    if (parentOrientation && defaultAxis(*parentOrientation == Orientation::Vertical ? widget.sizing.horizontal : widget.sizing.vertical))
                        stretch = parentOrientation == Orientation::Vertical ? widget.sizing.vertical.stretch : widget.sizing.horizontal.stretch;
                    else diagnostics_.push_back({name, "size bounds, policies, or cross-axis stretch are outside the builder generator subset"});
                }
                // Non-default axis data can only be represented as a stretch factor along its parent layout.
                if (parentOrientation)
                {
                    const auto& primary = *parentOrientation == Orientation::Vertical ? widget.sizing.vertical : widget.sizing.horizontal;
                    const auto& cross = *parentOrientation == Orientation::Vertical ? widget.sizing.horizontal : widget.sizing.vertical;
                    if (cross.stretch > 0)
                        diagnostics_.push_back({name, "cross-axis stretch cannot be emitted by the builder generator"});
                    if (defaultAxis(cross) && !primary.minimum && !primary.preferred && !primary.maximum && primary.policy == SizePolicy::Preferred)
                        stretch = primary.stretch;
                    else if (!defaultAxis(primary) || !defaultAxis(cross))
                        diagnostics_.push_back({name, "only primary-axis stretch can be emitted by the builder generator"});
                }
                else if (!defaultAxis(widget.sizing.horizontal) || !defaultAxis(widget.sizing.vertical) ||
                         widget.sizing.horizontal.stretch || widget.sizing.vertical.stretch)
                    diagnostics_.push_back({name, "sizing outside a parent layout cannot be emitted by the builder generator"});

                const std::string variable = "item_" + std::to_string(id);
                if (isLayout)
                {
                    const std::string layoutVariable = "layout_" + std::to_string(id);
                    std::ostringstream start;
                    start << "const auto " << variable << " = " << parent << (vertical ? ".vertical(" : ".horizontal(")
                          << cppString(name) << ", [&](ui::LayoutBuilder& " << layoutVariable << ") {";
                    line(indent, start.str());
                    for (const auto child : *children)
                        emitNode(child, layoutVariable, indent + "    ", vertical ? Orientation::Vertical : Orientation::Horizontal);
                    std::ostringstream finish;
                    finish << "}, ui::Margins{" << margins.left << ", " << margins.top << ", " << margins.right << ", "
                           << margins.bottom << "}, " << spacing << ");";
                    line(indent, finish.str());
                }
                else if (const auto* label = std::get_if<Label>(&widget.value))
                    line(indent, "const auto " + variable + " = " + parent + ".label(" + cppString(name) + ", " + cppString(label->text) + ");");
                else if (const auto* input = std::get_if<TextInput>(&widget.value))
                    line(indent, "const auto " + variable + " = " + parent + ".textInput(" + cppString(name) + ", " + cppString(input->text) + ");");
                else if (const auto* button = std::get_if<Button>(&widget.value))
                {
                    if (!button->iconPath.empty() || button->checkable || button->checked || button->content != ButtonContent::TextAndIcon)
                        diagnostics_.push_back({name, "button icon or mode is outside the builder generator subset"});
                    line(indent, "const auto " + variable + " = " + parent + ".button(" + cppString(name) + ", " + cppString(button->text) + ");");
                }
                else if (const auto* checkbox = std::get_if<Checkbox>(&widget.value))
                    line(indent, "const auto " + variable + " = " + parent + ".checkbox(" + cppString(name) + ", " + cppString(checkbox->text) + ", " + (checkbox->checked ? "true" : "false") + ");");
                else if (const auto* spacer = std::get_if<Spacer>(&widget.value))
                {
                    line(indent, "const auto " + variable + " = " + parent + ".spacer(" + cppString(name) + ", {ui::Orientation::" +
                        std::string(spacer->orientation == Orientation::Vertical ? "Vertical" : "Horizontal") + ", " +
                        floatLiteral(spacer->width) + ", " + floatLiteral(spacer->height) + ", ui::SizePolicy::" +
                        (spacer->policy == SizePolicy::Expanding ? "Expanding" : "Fixed") + "});");
                }
                else diagnostics_.push_back({name, "widget type is outside the builder generator subset"});

                if (stretch > 0 && parentOrientation)
                    line(indent, parent + ".stretch(" + variable + ", " + std::to_string(stretch) + ");");
            }

            const Form& form_;
            std::ostringstream out_;
            std::vector<CppGenerationDiagnostic> diagnostics_;
        };
    }

    FormBuilderCode generateFormBuilderCpp(const Form& form, std::string functionName)
    {
        Generator generator(form);
        auto result = generator.generate(std::move(functionName));
        if (!generator.diagnostics().empty()) result.diagnostics = generator.diagnostics();
        return result;
    }
}
