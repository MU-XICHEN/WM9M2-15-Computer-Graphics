#include "render/ImageLoader.h"

#define STBI_WINDOWS_UTF8
#define STB_IMAGE_IMPLEMENTATION
#include <stb/stb_image.h>

namespace Alder
{
    void ImageData::PixelDeleter::operator()(unsigned char *pixels) const noexcept
    {
        stbi_image_free(pixels);
    }

    void ImageData::loadImage(const std::string &filename)
    {
        int sourceChannels = 0;
        // request RGBA so stb adds opaque alpha to RGB images
        pixels.reset(stbi_load(filename.c_str(), &width, &height, &sourceChannels, STBI_rgb_alpha));
        if (!pixels)
        {
            return;
        }
        channels = STBI_rgb_alpha;
    }
}
