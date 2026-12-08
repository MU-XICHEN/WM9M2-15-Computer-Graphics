#pragma once

#include <memory>
#include <string>
#include <unordered_map>

#include "base/Singleton.h"
#include "texture/Texture.h"

class TextureManager : public Singleton
{
public:
    void startUp() override;
    void shutDown() override;

    // upload new textures during scene initialization or between frames with the GPU idle
    const Texture *load(const std::string &filename);
    const Texture *find(const std::string &filename) const;

private:
    std::unique_ptr<std::unordered_map<std::string, Texture>> textures_;
};

extern TextureManager g_texture_manager;
