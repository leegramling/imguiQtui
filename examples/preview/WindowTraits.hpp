#pragma once

#include <ui/Form.hpp>
#include <vsg/app/WindowTraits.h>

#ifndef DESIGNERUI_WINDOW_TITLE
#define DESIGNERUI_WINDOW_TITLE "imguiUi"
#endif

inline vsg::ref_ptr<vsg::WindowTraits> previewWindowTraits(const ui::Form& form)
{
    auto traits = vsg::WindowTraits::create();
    traits->windowTitle = DESIGNERUI_WINDOW_TITLE;
    if (const auto size = form.initialSize())
    {
        traits->width = static_cast<uint32_t>(size->width);
        traits->height = static_cast<uint32_t>(size->height);
    }
    return traits;
}
