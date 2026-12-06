#include <ui/FormController.hpp>
#include <ui/Qt5Import.hpp>

#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

int main(int argc, char** argv)
{
    if (argc != 2) return 1;
    auto form = ui::loadQt5Form(argv[1]);
    ui::FormController controller(form);
    if (&controller.form() != &form || form.getText("nameEdit") != "Example" || !form.getChecked("visibleCheckBox")) return 2;

    std::vector<std::string> order;
    const auto nameId = *form.find("nameEdit");
    const auto visibleId = *form.find("visibleCheckBox");
    const auto applyId = *form.find("applyButton");
    int oldBindingCalls = 0;
    controller.clicks().onClick("applyButton", [&] { ++oldBindingCalls; });
    controller.clicks().onClick("applyButton", [&] {
        order.emplace_back("click");
        controller.textEdits().userEdit(nameId, "from-click");
        controller.checkboxes().userToggle(visibleId, true);
        controller.dispatchEvents();
    });
    controller.textEdits().onChanged("nameEdit", [&](const std::string& value) { order.push_back("text:" + value); });
    controller.checkboxes().onChanged("visibleCheckBox", [&](bool value) { order.push_back(value ? "check:true" : "check:false"); });

    form.setText("nameEdit", "programmatic");
    form.setChecked("visibleCheckBox", true);
    controller.dispatchEvents();
    if (!order.empty()) return 3;
    form.setText("nameEdit", "Example");
    controller.textEdits().userEdit(nameId, "typed");
    controller.checkboxes().userToggle(visibleId, false);
    controller.clicks().queueClick(applyId);
    controller.dispatchEvents();
    if (order != std::vector<std::string>{"click", "text:typed", "check:false"} ||
        form.getText("nameEdit") != "from-click" || !form.getChecked("visibleCheckBox") || oldBindingCalls != 0) return 4;
    controller.dispatchEvents();
    if (order != std::vector<std::string>{"click", "text:typed", "check:false", "text:from-click", "check:true"}) return 5;

    controller.textEdits().removeChanged("nameEdit");
    controller.textEdits().userEdit(nameId, "unobserved");
    controller.dispatchEvents();
    if (order.size() != 5 || form.getText("nameEdit") != "unobserved") return 6;
    controller.clicks().removeClick("applyButton");
    controller.clicks().queueClick(applyId);
    controller.dispatchEvents();
    if (order.size() != 5) return 7;

    auto captured = std::make_shared<int>(7);
    std::weak_ptr<int> weakCapture = captured;
    controller.clicks().onClick("applyButton", [captured] {});
    captured.reset();
    if (weakCapture.expired()) return 8;
    controller.clicks().removeClick("applyButton");
    if (!weakCapture.expired()) return 9;

    try { controller.clicks().onClick("missing", [] {}); return 10; }
    catch (const std::invalid_argument&) {}
    try { controller.textEdits().onChanged("applyButton", [](const std::string&) {}); return 11; }
    catch (const std::invalid_argument&) {}
    try { controller.form().getDoubleValue("nameEdit"); return 12; }
    catch (const std::invalid_argument&) {}
    try { controller.sliders().onChanged("applyButton", [](int) {}); return 13; }
    catch (const std::invalid_argument&) {}
    const auto resetId = *form.find("resetButton");
    controller.clicks().onClick("resetButton", [] { throw std::runtime_error("callback failed"); });
    controller.clicks().queueClick(resetId);
    try { controller.dispatchEvents(); return 14; }
    catch (const std::runtime_error&) {}
    int recoveredCalls = 0;
    controller.clicks().onClick("resetButton", [&] { ++recoveredCalls; });
    controller.clicks().queueClick(resetId);
    controller.dispatchEvents();
    if (recoveredCalls != 1) return 15;
    return 0;
}
