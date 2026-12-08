#include <utility>

#include "texture/TextureManager.h"

void TextureManager::startUp()
{
    textures_ = std::make_unique<std::unordered_map<std::string, Texture>>();
}

void TextureManager::shutDown()
{
    textures_.reset();
}

const Texture *TextureManager::load(const std::string &filename)
{
    if (const Texture *texture = find(filename))
    {
        return texture;
    }

    Texture texture;
    if (!texture.load(filename))
    {
        return nullptr;
    }

    auto result = textures_->emplace(filename, std::move(texture));
    return &result.first->second;
}

const Texture *TextureManager::find(const std::string &filename) const
{
    auto it = textures_->find(filename);
    return it != textures_->end() ? &it->second : nullptr;
}
