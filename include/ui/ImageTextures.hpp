#pragma once

#include <ui/Form.hpp>

#include <vsg/commands/Command.h>
#include <vsg/io/Options.h>
#include <vsgImGui/Texture.h>

#include <cstddef>
#include <string>
#include <string_view>
#include <unordered_map>

namespace ui
{
    // Owns VSG textures used by form buttons. Compile it with the ImGui render
    // traversal and keep it alive as long as drawForm can reference its IDs.
    class ImageTextures : public vsg::Inherit<vsg::Command, ImageTextures>
    {
    public:
        explicit ImageTextures(const Form& form, vsg::ref_ptr<vsg::Options> options = {});
        void compile(vsg::Context& context) override;
        void record(vsg::CommandBuffer&) const override {}
        ImTextureID id(std::string_view path, uint32_t deviceID = 0) const;
        std::size_t size() const noexcept { return textures_.size(); }

    private:
        std::unordered_map<std::string, vsg::ref_ptr<vsgImGui::Texture>> textures_;
    };
}
