#pragma once

#include <cfloat>
#include <GEHeader/GE_Math.h>

namespace Alder
{
    struct AABB
    {
        Vec3 min = {FLT_MAX, FLT_MAX, FLT_MAX};
        Vec3 max = {-FLT_MAX, -FLT_MAX, -FLT_MAX};

        void expand(const Vec3 &point)
        {
            min = Min(min, point);
            max = Max(max, point);
        }
    };
}
