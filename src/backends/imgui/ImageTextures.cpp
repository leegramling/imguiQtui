#include <ui/ImageTextures.hpp>

#include <vsg/core/Array2D.h>
#include <vsg/io/read.h>

#include <cctype>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <string>

namespace
{
    std::string ppmToken(std::istream& input)
    {
        std::string token;
        char character = 0;
        while (input.get(character))
        {
            if (character == '#') { input.ignore(std::numeric_limits<std::streamsize>::max(), '\n'); continue; }
            if (!std::isspace(static_cast<unsigned char>(character))) { token.push_back(character); break; }
        }
        while (input.get(character))
        {
            if (std::isspace(static_cast<unsigned char>(character))) break;
            token.push_back(character);
        }
        return token;
    }

    unsigned int ppmInteger(const std::string& token, const std::string& path)
    {
        if (token.empty()) throw std::runtime_error("invalid PPM icon: " + path);
        std::size_t parsed = 0;
        const auto value = std::stoul(token, &parsed);
        if (parsed != token.size() || value > 65535) throw std::runtime_error("invalid PPM icon: " + path);
        return static_cast<unsigned int>(value);
    }

    vsg::ref_ptr<vsg::Data> readAsciiPpm(const std::string& path)
    {
        std::ifstream input(path);
        if (!input) return {};
        if (ppmToken(input) != "P3") return {};
        const auto width = ppmInteger(ppmToken(input), path);
        const auto height = ppmInteger(ppmToken(input), path);
        const auto maximum = ppmInteger(ppmToken(input), path);
        if (!width || !height || width > 4096 || height > 4096 || !maximum || width > 16777216 / height)
            throw std::runtime_error("unsupported PPM icon dimensions or range: " + path);
        auto pixels = vsg::ubvec4Array2D::create(width, height, vsg::Data::Properties{VK_FORMAT_R8G8B8A8_UNORM});
        for (uint32_t y = 0; y < height; ++y)
            for (uint32_t x = 0; x < width; ++x)
            {
                const auto channel = [&]() {
                    const auto component = ppmInteger(ppmToken(input), path);
                    if (component > maximum) throw std::runtime_error("PPM icon channel exceeds range: " + path);
                    return static_cast<uint8_t>((component * 255u + maximum / 2u) / maximum);
                };
                (*pixels)(x, y) = vsg::ubvec4(channel(), channel(), channel(), 255);
            }
        return pixels;
    }
}

namespace ui
{
    ImageTextures::ImageTextures(const Form& form, vsg::ref_ptr<vsg::Options> options)
    {
        for (WidgetId id = 0; id < form.widgetCount(); ++id)
        {
            const auto* button = std::get_if<Button>(&form.widget(id).value);
            if (!button || button->iconPath.empty() || textures_.contains(button->iconPath)) continue;
            auto data = readAsciiPpm(button->iconPath);
            if (!data) data = vsg::read_cast<vsg::Data>(button->iconPath, options);
            if (!data) throw std::runtime_error("could not load button icon: " + button->iconPath);
            textures_.emplace(button->iconPath, vsgImGui::Texture::create(data));
        }
    }

    void ImageTextures::compile(vsg::Context& context)
    {
        for (auto& [path, texture] : textures_) texture->compile(context);
    }

    ImTextureID ImageTextures::id(std::string_view path, uint32_t deviceID) const
    {
        const auto it = textures_.find(std::string(path));
        return it == textures_.end() ? ImTextureID{} : it->second->id(deviceID);
    }
}
