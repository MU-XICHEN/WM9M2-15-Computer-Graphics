#pragma once

#include "model/AABB.h"

namespace Alder
{
    struct OBB
    {
        Vec3 center;
        Vec3 halfSize;
        Vec3 axes[3] = {kWorldRight, kWorldUp, kWorldForward}; // unit directions in world space.

        static OBB fromBounds(const AABB &localBounds, const Matrix &world);

        bool overlaps(const OBB &other) const;
        Matrix cubeTransform() const;

    private:
        float projectionRadius(const Vec3 &axis) const;
    };
}
