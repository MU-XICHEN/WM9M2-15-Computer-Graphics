#pragma once

#include <GEHeader/GE_Math.h>

namespace Alder
{
    class Camera
    {
    public:
        void update(float dt);

        void setPosition(const Vec3 &position);
        const Vec3 &position() const { return position_; }
        void setPose(const Vec3 &position, const Vec3 &forward, const Vec3 &up);
        void lookAt(const Vec3 &target);

        // yaw, pitch, and vertical fov are in radians.
        void setOrientation(float yaw, float pitch);
        void rotate(float yawDelta, float pitchDelta);
        void setProjection(float fovY, float aspect, float nearPlane, float farPlane);

        void move(float right, float up, float forward);
        Matrix viewMatrix() const;
        const Matrix &projectionMatrix() const { return projection_; }
        Matrix viewProjMatrix() const;
        Matrix skyViewProjMatrix() const;

    private:
        Vec3 position_;
        Vec3 forward_ = kWorldForward;
        Vec3 up_ = kWorldUp;
        float yaw_ = 0.0f;
        float pitch_ = 0.0f;
        Matrix projection_;
    };
}
