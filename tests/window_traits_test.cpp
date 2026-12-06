#include "WindowTraits.hpp"

int main()
{
    ui::Form form("root");
    const auto defaults = previewWindowTraits(form);
    if (defaults->width != 1280 || defaults->height != 1024) return 1;
    form.setInitialSize({480, 240});
    const auto traits = previewWindowTraits(form);
    if (traits->width != 480 || traits->height != 240) return 2;
    return 0;
}
