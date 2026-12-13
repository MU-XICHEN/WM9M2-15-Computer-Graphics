#include <unordered_map>
#include <utility>

#include "texture/TextureManager.h"

namespace Alder
{
    struct TextureManagerImpl
    {
        std::unordered_map<std::string, Texture> textures_;
    };

    TextureManager::TextureManager() noexcept = default;
    TextureManager::~TextureManager() = default;

    void TextureManager::startUp()
    {
        impl_ = std::make_unique<TextureManagerImpl>();
    }

    void TextureManager::shutDown()
    {
        impl_.reset();
    }

    const Texture *TextureManager::load(const std::string &filename)
    {
        // return cached texture if already loaded.
        if (const Texture *texture = find(filename))
        {
            return texture;
        }

        // load from disk and store in cache.
        Texture texture;
        if (!texture.load(filename))
        {
            return nullptr;
        }

        auto result = impl_->textures_.emplace(filename, std::move(texture));
        return &result.first->second;
    }

    const Texture *TextureManager::find(const std::string &filename) const
    {
        auto it = impl_->textures_.find(filename);
        return it != impl_->textures_.end() ? &it->second : nullptr;
    }
}
