#pragma once

#include <memory>
#include <string>

#include "base/Singleton.h"
#include "texture/Texture.h"

namespace Alder
{
    struct TextureManagerImpl;

    class TextureManager : public Singleton
    {
    public:
        TextureManager() noexcept;
        ~TextureManager();

        void startUp() override;
        void shutDown() override;

        // upload new textures during scene initialization or between frames with the GPU idle
        const Texture *load(const std::string &filename);
        const Texture *find(const std::string &filename) const;

    private:
        std::unique_ptr<TextureManagerImpl> impl_ = nullptr;
    };

    extern TextureManager g_texture_manager;
}
