#pragma once
#include <GEHeader/GE_Math.h>

// class Screen
class Screen
{
public:
    int width;
    int height;

    Screen() : width(0), height(0) {}
    Screen(int w, int h) : width(w), height(h) {}
    Vec4 ndcToScreen(const Vec4 &p) const
    {
        // map [-1, 1] to [0, 1], then scale to screen dimensions
        float vx = (p.x + 1) / 2 * width;
        float vy = (1 - (p.y + 1) / 2) * height;
        return Vec4(vx, vy, p.z, p.w);
    }

    void findBounds(const Vec4 &v0, const Vec4 &v1, const Vec4 &v2, Vec4 &tr, Vec4 &bl) const
    {
        tr.x = std::min(std::max(std::max(v0.x, v1.x), v2.x), static_cast<float>(width - 1));
        tr.y = std::min(std::max(std::max(v0.y, v1.y), v2.y), static_cast<float>(height - 1));
        bl.x = std::max(std::min(std::min(v0.x, v1.x), v2.x), static_cast<float>(0));
        bl.y = std::max(std::min(std::min(v0.y, v1.y), v2.y), static_cast<float>(0));
    }
};
