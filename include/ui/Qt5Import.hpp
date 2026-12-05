#pragma once

#include <ui/Form.hpp>

#include <string>

namespace ui
{
    // Throws std::runtime_error with a filename and diagnostic on failure.
    Form loadQt5Form(const std::string& filename);
}
