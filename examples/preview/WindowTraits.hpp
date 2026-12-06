#pragma once

#include <ui/Form.hpp>
#include <vsg/app/WindowTraits.h>

inline vsg::ref_ptr<vsg::WindowTraits> previewWindowTraits(const ui::Form& form)
{
    auto traits = vsg::WindowTraits::create();
    traits->windowTitle = "imguiUi";
    if (const auto size = form.initialSize())
    {
        traits->width = static_cast<uint32_t>(size->width);
        traits->height = static_cast<uint32_t>(size->height);
    }
    return traits;
}
