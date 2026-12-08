#include "render/ImageLoader.h"

#define STBI_WINDOWS_UTF8
#define STB_IMAGE_IMPLEMENTATION
#include <stb/stb_image.h>

namespace GE
{
    void ImageData::PixelDeleter::operator()(unsigned char *pixels) const noexcept
    {
        stbi_image_free(pixels);
    }

    ImageData loadImage(const std::string &filename)
    {
        ImageData image;
        int sourceChannels = 0;

        // request RGBA so stb adds opaque alpha to RGB images
        image.pixels.reset(stbi_load(filename.c_str(), &image.width, &image.height, &sourceChannels, STBI_rgb_alpha));
        if (!image.pixels)
        {
            return {};
        }

        image.channels = STBI_rgb_alpha;
        return image;
    }
}
