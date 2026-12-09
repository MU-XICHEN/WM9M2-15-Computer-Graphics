#pragma once

#include <memory>
#include <string>

namespace Alder
{
    struct ImageData
    {
        struct PixelDeleter
        {
            void operator()(unsigned char *pixels) const noexcept;
        };

        explicit ImageData(const std::string &filename)
        {
            loadImage(filename);
        }

        int width = 0;
        int height = 0;
        int channels = 0;
        // tightly packed RGBA bytes, starting at the top-left pixel
        std::unique_ptr<unsigned char[], PixelDeleter> pixels;

    private:
        void loadImage(const std::string &filename);
    };
}
