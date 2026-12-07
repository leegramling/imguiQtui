#include "FormComponents.hpp"

#include <string>
#include <vector>

namespace
{
    ui::Form build(const std::vector<ui::components::NamedValue>& records)
    {
        ui::FormBuilder builder("rowsForm");
        auto root = builder.root();
        ui::components::namedValueRows(root, "records", records);
        return builder.build();
    }

}

int main()
{
    const auto empty = build({});
    const auto emptyList = empty.find("records");
    if (!emptyList || !std::get<ui::VerticalLayout>(empty.widget(*emptyList).value).children.empty()) return 1;

    const auto single = build({{"user-7", "Ada", "Online"}});
    const auto singleList = single.find("records");
    const auto singleRow = single.find("records.record.user-7.row");
    const auto singleLabel = single.find("records.record.user-7.label");
    const auto singleValue = single.find("records.record.user-7.value");
    if (!singleList || !singleRow || !singleLabel || !singleValue ||
        std::get<ui::VerticalLayout>(single.widget(*singleList).value).children != std::vector<ui::WidgetId>{*singleRow} ||
        std::get<ui::Label>(single.widget(*singleLabel).value).text != "Ada" ||
        std::get<ui::Label>(single.widget(*singleValue).value).text != "Online") return 2;

    const std::vector<ui::components::NamedValue> firstOrder{
        {"user-7", "Ada", "Online"}, {"user-9", "Lin", "Away"}, {"user-4", "Sam", "Busy"}};
    const std::vector<ui::components::NamedValue> reordered{
        {"user-4", "Sam", "Busy"}, {"user-7", "Ada", "Online"}, {"user-9", "Lin", "Away"}};
    const auto multiple = build(firstOrder);
    const auto reorderedForm = build(reordered);
    const auto multipleList = multiple.find("records");
    if (!multipleList) return 3;
    const auto& rows = std::get<ui::VerticalLayout>(multiple.widget(*multipleList).value).children;
    if (rows.size() != 3 || multiple.widget(rows[0]).name != "records.record.user-7.row" ||
        multiple.widget(rows[1]).name != "records.record.user-9.row" ||
        multiple.widget(rows[2]).name != "records.record.user-4.row") return 4;
    const auto reorderedList = reorderedForm.find("records");
    if (!reorderedList) return 5;
    const auto& reorderedRows = std::get<ui::VerticalLayout>(reorderedForm.widget(*reorderedList).value).children;
    if (reorderedRows.size() != 3 || reorderedForm.widget(reorderedRows[0]).name != "records.record.user-4.row" ||
        reorderedForm.widget(reorderedRows[1]).name != "records.record.user-7.row" ||
        reorderedForm.widget(reorderedRows[2]).name != "records.record.user-9.row") return 6;
    for (const auto& record : firstOrder)
    {
        const std::string prefix = "records.record." + record.key;
        const auto row = multiple.find(prefix + ".row");
        const auto label = multiple.find(prefix + ".label");
        const auto value = multiple.find(prefix + ".value");
        const auto reorderedRow = reorderedForm.find(prefix + ".row");
        const auto reorderedLabel = reorderedForm.find(prefix + ".label");
        const auto reorderedValue = reorderedForm.find(prefix + ".value");
        if (!row || !label || !value || !reorderedRow || !reorderedLabel || !reorderedValue ||
            multiple.widget(*label).parent != row || multiple.widget(*value).parent != row ||
            multiple.widget(*label).name != reorderedForm.widget(*reorderedLabel).name ||
            multiple.widget(*value).name != reorderedForm.widget(*reorderedValue).name) return 7;
        const auto& labelClasses = multiple.widget(*label).styleClasses;
        const auto& valueClasses = multiple.widget(*value).styleClasses;
        if (labelClasses != std::vector<std::string>{"record-label"} ||
            valueClasses != std::vector<std::string>{"record-value"}) return 8;
    }
    return 0;
}
