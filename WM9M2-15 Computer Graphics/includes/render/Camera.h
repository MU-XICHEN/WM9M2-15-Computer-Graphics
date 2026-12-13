#pragma once

#include <GEHeader/GE_Math.h>

namespace Alder
{
    class Camera
    {
    public:
        void setPose(const Vec3 &position, const Vec3 &forward, const Vec3 &up);
        // vertical fov is in radians.
        void setProjection(float fovY, float aspect, float nearPlane, float farPlane);

        Matrix viewProjMatrix() const;
        Matrix skyViewProjMatrix() const;

    private:
        Matrix viewMatrix() const;

        Vec3 position_;
        Vec3 forward_ = kWorldForward;
        Vec3 up_ = kWorldUp;
        Matrix projection_;
    };
}
