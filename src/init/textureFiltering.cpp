#include "textureFiltering.h"

#include <algorithm>

#include <graphics/opengl.h>

#include "i18n.h"
#include "logging.h"
#include "preferenceManager.h"
#include "textureManager.h"

namespace {

constexpr size_t bilinear_index = 1;

size_t textureFilteringModeCount()
{
    size_t count = 0;
    for (const auto& mode : textureFilteringModes())
    {
        if (mode.anisotropy > sp::gl::maxTextureAnisotropy)
            break;
        count++;
    }
    return count;
}

}

const std::vector<TextureFilteringMode>& textureFilteringModes()
{
    static const std::vector<TextureFilteringMode> modes{
        {"off", sp::MipmapFilter::None, 1.0f},
        {"bilinear", sp::MipmapFilter::Nearest, 1.0f},
        {"trilinear", sp::MipmapFilter::Linear, 1.0f},
        {"anisotropic_2x", sp::MipmapFilter::Linear, 2.0f},
        {"anisotropic_4x", sp::MipmapFilter::Linear, 4.0f},
        {"anisotropic_8x", sp::MipmapFilter::Linear, 8.0f},
        {"anisotropic_16x", sp::MipmapFilter::Linear, 16.0f},
    };
    return modes;
}

size_t savedTextureFilteringIndex()
{
    const auto key = PreferencesManager::get("texture_filtering", "bilinear");
    const auto& modes = textureFilteringModes();
    for (size_t index = 0; index < modes.size(); index++)
        if (modes[index].key == key)
            return index;
    return bilinear_index;
}

const TextureFilteringMode& textureFilteringAppliedMode()
{
    const auto& modes = textureFilteringModes();
    return modes[std::min(savedTextureFilteringIndex(), textureFilteringModeCount() - 1)];
}

string textureFilteringModeLabel(const TextureFilteringMode& mode)
{
    if (mode.anisotropy > 1.0f)
        return tr("{amount}x anisotropic").format({{"amount", string(int(mode.anisotropy))}});
    switch (mode.mipmaps)
    {
    case sp::MipmapFilter::None: return tr("no mipmaps");
    case sp::MipmapFilter::Nearest: return tr("bilinear");
    case sp::MipmapFilter::Linear: break;
    }
    return tr("trilinear");
}

bool textureFilteringReduced()
{
    return savedTextureFilteringIndex() >= textureFilteringModeCount();
}

void applyTextureFilteringPreference()
{
    const auto& mode = textureFilteringAppliedMode();
    textureManager.setDefaultMipmapFilter(mode.mipmaps);
    textureManager.setDefaultAnisotropy(mode.anisotropy);
    LOG(INFO) << "Texture filtering: " << mode.key;
}
