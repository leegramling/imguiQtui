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
                if (!container || container->children.empty())
                {
                    result.diagnostics.push_back({root.name, "generated builder code requires a container root with child widgets"});
                    return result;
                }
                out_ << "#include <ui/FormBuilder.hpp>\n\n"
                     << "ui::Form " << functionName << "()\n{\n"
                     << "    ui::FormBuilder builder(" << cppString(root.name) << ");\n";
                if (const auto size = form_.initialSize())
                    out_ << "    builder.initialSize({" << size->width << ", " << size->height << "});\n";
                emitConfiguration(form_.root(), "builder", "    ", true);
                std::vector<WidgetId> mainChildren;
                std::vector<WidgetId> statusChildren;
                for (const auto child : container->children)
                {
                    if (std::holds_alternative<MenuBar>(form_.widget(child).value)) emitMenuBar(child, "    ");
                    else if (std::holds_alternative<StatusBar>(form_.widget(child).value)) statusChildren.push_back(child);
                    else mainChildren.push_back(child);
                }
                if (mainChildren.size() != 1)
                    diagnostics_.push_back({root.name, "builder generator requires exactly one central child besides menu and status bars"});
                if (!diagnostics_.empty()) { result.diagnostics = diagnostics_; return result; }
                emitNode(mainChildren.front(), "builder.root()", "    ");
                for (const auto child : statusChildren)
                {
                    const auto variable = "node_" + std::to_string(child);
                    line("    ", "const auto " + variable + " = builder.statusBar(" + cppString(form_.widget(child).name) + ");");
                    emitConfiguration(child, "builder", "    ", false, true);
                }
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

            std::string axisSizing(const AxisSizing& axis) const
            {
                const auto optional = [](const std::optional<float>& value) { return value ? floatLiteral(*value) : "std::nullopt"; };
                const char* policy = axis.policy == SizePolicy::Fixed ? "Fixed" : axis.policy == SizePolicy::Expanding ? "Expanding" : "Preferred";
                return "ui::AxisSizing{" + optional(axis.minimum) + ", " + optional(axis.preferred) + ", " +
                       optional(axis.maximum) + ", ui::SizePolicy::" + policy + ", " + std::to_string(axis.stretch) + "}";
            }

            std::string sizing(const Widget& widget) const
            {
                return "ui::WidgetSizing{" + axisSizing(widget.sizing.horizontal) + ", " + axisSizing(widget.sizing.vertical) + "}";
            }

            std::string color(const Color& value) const
            {
                return "ui::Color{" + floatLiteral(value.r) + ", " + floatLiteral(value.g) + ", " +
                       floatLiteral(value.b) + ", " + floatLiteral(value.a) + "}";
            }

            void emitConfiguration(WidgetId id, const std::string& parent, const std::string& indent,
                                   bool root = false, bool generic = false)
            {
                const auto& widget = form_.widget(id);
                const auto object = root ? std::string("Root") : generic ? "node_" + std::to_string(id) : "item_" + std::to_string(id);
                const auto call = [&](const std::string& name, const std::string& args) {
                    if (root) return parent + "." + name + "(" + args + ")";
                    if (generic) return parent + "." + (name == "setEnabled" ? "setWidgetEnabled" : name == "setSizing" ? "setWidgetSizing" :
                                                           name == "addStyleClass" ? "addWidgetStyleClass" : "setWidgetStyleOverride") +
                                        "(" + object + (args.empty() ? "" : ", " + args) + ")";
                    return parent + "." + name + "(" + object + (args.empty() ? "" : ", " + args) + ")";
                };
                if (!widget.enabled) line(indent, call(root ? "setRootEnabled" : "setEnabled", "false") + ";");
                if (!defaultAxis(widget.sizing.horizontal) || !defaultAxis(widget.sizing.vertical) ||
                    widget.sizing.horizontal.stretch || widget.sizing.vertical.stretch)
                    line(indent, call(root ? "setRootSizing" : "setSizing", sizing(widget)) + ";");
                for (const auto& styleClass : widget.styleClasses)
                    line(indent, call(root ? "addRootStyleClass" : "addStyleClass", cppString(styleClass)) + ";");
                const auto& style = widget.styleOverride;
                const auto emitColor = [&](const char* field, const std::optional<Color>& value) {
                    if (value) line(indent, "style_" + object + "." + field + " = " + color(*value) + ";");
                };
                if (!emptyStyle(widget))
                {
                    const std::string styleName = "style_" + object;
                    line(indent, "ui::StyleOverride " + styleName + ";");
                    emitColor("foreground", style.foreground); emitColor("background", style.background);
                    emitColor("hovered", style.hovered); emitColor("active", style.active); emitColor("selected", style.selected);
                    emitColor("disabledForeground", style.disabledForeground); emitColor("disabledBackground", style.disabledBackground);
                    emitColor("borderColor", style.borderColor); emitColor("containerBackground", style.containerBackground);
                    if (style.borderWidth) line(indent, styleName + ".borderWidth = " + floatLiteral(*style.borderWidth) + ";");
                    if (style.framePadding) line(indent, styleName + ".framePadding = ui::Padding{" + floatLiteral(style.framePadding->x) + ", " + floatLiteral(style.framePadding->y) + "};");
                    if (style.rounding) line(indent, styleName + ".rounding = " + floatLiteral(*style.rounding) + ";");
                    line(indent, call(root ? "setRootStyleOverride" : "setStyleOverride", styleName) + ";");
                }
            }

            void emitMenuBar(WidgetId id, const std::string& indent)
            {
                const auto& bar = std::get<MenuBar>(form_.widget(id).value);
                const auto variable = "menubar_" + std::to_string(id);
                const auto barNode = "node_" + std::to_string(id);
                line(indent, "const auto " + barNode + " = builder.menuBar(" + cppString(form_.widget(id).name) + ", [&](ui::MenuBarBuilder& " + variable + ") {");
                for (const auto menuId : bar.menus)
                {
                    const auto& menu = std::get<Menu>(form_.widget(menuId).value);
                    const auto menuVariable = "menu_" + std::to_string(menuId);
                    const auto menuNode = "node_" + std::to_string(menuId);
                    line(indent + "    ", "const auto " + menuNode + " = " + variable + ".menu(" + cppString(form_.widget(menuId).name) + ", " + cppString(menu.text) + ", [&](ui::MenuBuilder& " + menuVariable + ") {");
                    for (const auto actionId : menu.actions)
                    {
                        const auto& action = std::get<MenuAction>(form_.widget(actionId).value);
                        const auto actionNode = "node_" + std::to_string(actionId);
                        if (action.separator) line(indent + "        ", "const auto " + actionNode + " = " + menuVariable + ".separator(" + cppString(form_.widget(actionId).name) + ");");
                        else line(indent + "        ", "const auto " + actionNode + " = " + menuVariable + ".action(" + cppString(form_.widget(actionId).name) + ", " + cppString(action.text) +
                                  (form_.widget(actionId).enabled ? ");" : ", false);"));
                        emitConfiguration(actionId, "builder", indent + "        ", false, true);
                    }
                    line(indent + "    ", "});");
                    emitConfiguration(menuId, "builder", indent + "    ", false, true);
                }
                line(indent, "});");
                emitConfiguration(id, "builder", indent, false, true);
            }

            void emitNode(WidgetId id, const std::string& parent, const std::string& indent)
            {
                const auto& widget = form_.widget(id);
                const auto& name = widget.name;
                const std::string variable = "item_" + std::to_string(id);
                const auto configure = [&] { emitConfiguration(id, parent, indent); };
                if (const auto* layout = std::get_if<VerticalLayout>(&widget.value))
                {
                    const std::string layoutVariable = "layout_" + std::to_string(id);
                    std::ostringstream start;
                    start << "const auto " << variable << " = " << parent << ".vertical("
                          << cppString(name) << ", [&](ui::LayoutBuilder& " << layoutVariable << ") {";
                    line(indent, start.str());
                    for (const auto child : layout->children)
                        emitNode(child, layoutVariable, indent + "    ");
                    std::ostringstream finish;
                    finish << "}, ui::Margins{" << layout->margins.left << ", " << layout->margins.top << ", " << layout->margins.right << ", "
                           << layout->margins.bottom << "}, " << layout->spacing << ");";
                    line(indent, finish.str());
                    configure();
                }
                else if (const auto* layout = std::get_if<HorizontalLayout>(&widget.value))
                {
                    const std::string layoutVariable = "layout_" + std::to_string(id);
                    line(indent, "const auto " + variable + " = " + parent + ".horizontal(" + cppString(name) +
                         ", [&](ui::LayoutBuilder& " + layoutVariable + ") {");
                    for (const auto child : layout->children) emitNode(child, layoutVariable, indent + "    ");
                    line(indent, "}, ui::Margins{" + std::to_string(layout->margins.left) + ", " + std::to_string(layout->margins.top) + ", " +
                         std::to_string(layout->margins.right) + ", " + std::to_string(layout->margins.bottom) + "}, " + std::to_string(layout->spacing) + ");");
                    configure();
                }
                else if (const auto* container = std::get_if<Container>(&widget.value))
                {
                    const std::string nested = "container_" + std::to_string(id);
                    line(indent, "const auto " + variable + " = " + parent + ".container(" + cppString(name) + ", [&](ui::LayoutBuilder& " + nested + ") {");
                    for (const auto child : container->children) emitNode(child, nested, indent + "    ");
                    line(indent, "});");
                    configure();
                }
                else if (const auto* group = std::get_if<GroupBox>(&widget.value))
                {
                    const std::string nested = "group_" + std::to_string(id);
                    line(indent, "const auto " + variable + " = " + parent + ".groupBox(" + cppString(name) + ", " + cppString(group->title) + ", [&](ui::LayoutBuilder& " + nested + ") {");
                    for (const auto child : group->children) emitNode(child, nested, indent + "    ");
                    line(indent, "});");
                    configure();
                }
                else if (const auto* label = std::get_if<Label>(&widget.value))
                {
                    line(indent, "const auto " + variable + " = " + parent + ".label(" + cppString(name) + ", " + cppString(label->text) + ");");
                    configure();
                }
                else if (const auto* input = std::get_if<TextInput>(&widget.value))
                {
                    line(indent, "const auto " + variable + " = " + parent + ".textInput(" + cppString(name) + ", " + cppString(input->text) + ");");
                    configure();
                }
                else if (const auto* button = std::get_if<Button>(&widget.value))
                {
                    const char* content = button->content == ButtonContent::IconOnly ? "IconOnly" : button->content == ButtonContent::TextOnly ? "TextOnly" :
                                          button->content == ButtonContent::TextUnderIcon ? "TextUnderIcon" : "TextAndIcon";
                    line(indent, "const auto " + variable + " = " + parent + ".button(" + cppString(name) + ", " + cppString(button->text) + ", " +
                         cppString(button->iconPath) + ", " + std::to_string(button->iconWidth) + ", " + std::to_string(button->iconHeight) +
                         ", ui::ButtonContent::" + content + ", " + (button->checkable ? "true" : "false") + ", " + (button->checked ? "true" : "false") + ");");
                    configure();
                }
                else if (const auto* checkbox = std::get_if<Checkbox>(&widget.value))
                {
                    line(indent, "const auto " + variable + " = " + parent + ".checkbox(" + cppString(name) + ", " + cppString(checkbox->text) + ", " + (checkbox->checked ? "true" : "false") + ");");
                    configure();
                }
                else if (const auto* spacer = std::get_if<Spacer>(&widget.value))
                {
                    line(indent, "const auto " + variable + " = " + parent + ".spacer(" + cppString(name) + ", {ui::Orientation::" +
                        std::string(spacer->orientation == Orientation::Vertical ? "Vertical" : "Horizontal") + ", " +
                        floatLiteral(spacer->width) + ", " + floatLiteral(spacer->height) + ", ui::SizePolicy::" +
                        (spacer->policy == SizePolicy::Expanding ? "Expanding" : "Fixed") + "});");
                    configure();
                }
                else if (const auto* combo = std::get_if<ComboBox>(&widget.value))
                {
                    std::string values = "{";
                    for (std::size_t index = 0; index < combo->items.size(); ++index)
                        values += (index ? ", " : "") + cppString(combo->items[index]);
                    values += "}";
                    const auto selected = combo->currentIndex >= 0 ? std::to_string(combo->currentIndex) : "std::nullopt";
                    line(indent, "const auto " + variable + " = " + parent + ".comboBox(" + cppString(name) + ", " + values + ", " + selected + ");");
                    configure();
                }
                else if (const auto* spin = std::get_if<SpinBox>(&widget.value))
                {
                    line(indent, "const auto " + variable + " = " + parent + ".spinBox(" + cppString(name) + ", " + std::to_string(spin->value) + ", " +
                         std::to_string(spin->minimum) + ", " + std::to_string(spin->maximum) + ", " + std::to_string(spin->step) + ");");
                    configure();
                }
                else if (const auto* spin = std::get_if<DoubleSpinBox>(&widget.value))
                {
                    std::ostringstream values;
                    values << std::setprecision(17) << spin->value << ", " << spin->minimum << ", " << spin->maximum << ", " << spin->step;
                    line(indent, "const auto " + variable + " = " + parent + ".doubleSpinBox(" + cppString(name) + ", " + values.str() + ", " + std::to_string(spin->decimals) + ");");
                    configure();
                }
                else if (const auto* slider = std::get_if<Slider>(&widget.value))
                {
                    line(indent, "const auto " + variable + " = " + parent + ".slider(" + cppString(name) + ", " + std::to_string(slider->value) + ", " +
                         std::to_string(slider->minimum) + ", " + std::to_string(slider->maximum) + ", " + std::to_string(slider->step) +
                         ", ui::Orientation::" + (slider->orientation == Orientation::Horizontal ? "Horizontal" : "Vertical") + ");");
                    configure();
                }
                else if (const auto* progress = std::get_if<ProgressBar>(&widget.value))
                {
                    line(indent, "const auto " + variable + " = " + parent + ".progressBar(" + cppString(name) + ", " +
                         std::to_string(progress->value) + ", " + std::to_string(progress->minimum) + ", " +
                         std::to_string(progress->maximum) + ", ui::Orientation::" +
                         (progress->orientation == Orientation::Horizontal ? "Horizontal" : "Vertical") + ");");
                    configure();
                }
                else diagnostics_.push_back({name, "widget type is outside the builder generator subset"});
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
