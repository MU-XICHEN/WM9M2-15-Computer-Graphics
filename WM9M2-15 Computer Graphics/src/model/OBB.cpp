#include <cmath>

#include "model/OBB.h"

namespace Alder
{
    OBB OBB::fromBounds(const AABB &localBounds, const Matrix &world)
    {
        // compute the local center and half-size of the bounding box.
        const Vec3 localCenter = (localBounds.min + localBounds.max) * 0.5f;
        const Vec3 localHalf = (localBounds.max - localBounds.min) * 0.5f;

        // use the world matrix to find how the box axes turn and scale.
        const Vec3 x = world.mulVec(kWorldRight);
        const Vec3 y = world.mulVec(kWorldUp);
        const Vec3 z = world.mulVec(kWorldForward);

        // extract the scale of each transformed axis.
        const Vec3 scale(x.length(), y.length(), z.length());

        // build the world-space box with unit axes and scaled half-sizes.
        return {world.mulPoint(localCenter), localHalf * scale, {x / scale.x, y / scale.y, z / scale.z}};
    }

    float OBB::projectionRadius(const Vec3 &axis) const
    {
        return halfSize.x * std::abs(Dot(axes[0], axis)) +
               halfSize.y * std::abs(Dot(axes[1], axis)) +
               halfSize.z * std::abs(Dot(axes[2], axis));
    }

    bool OBB::overlaps(const OBB &other) const
    {
        const Vec3 offset = other.center - center;
        const auto separates = [&](const Vec3 &axis)
        {
            const float distance = std::abs(Dot(offset, axis));
            return distance >= projectionRadius(axis) + other.projectionRadius(axis);
        };

        // test each box's three axes, then the cross products of pairs of axes.
        for (int i = 0; i < 3; ++i)
        {
            if (separates(axes[i]) || separates(other.axes[i]))
                return false;
        }

        for (const Vec3 &a : axes)
        {
            for (const Vec3 &b : other.axes)
            {
                const Vec3 axis = Cross(a, b);
                // skip parallel edges because their cross product is zero.
                if (axis.lengthSquared() > 1e-8f && separates(axis))
                    return false;
            }
        }
        return true;
    }

    Matrix OBB::cubeTransform() const
    {
        return Matrix::fromBasis(axes[0] * (halfSize.x * 2.0f),
                                 axes[1] * (halfSize.y * 2.0f),
                                 axes[2] * (halfSize.z * 2.0f), center);
    }
}
