#include "render/Camera.h"
#include "window/Window.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace Alder
{
    void Camera::update(const Window &window, float dt)
    {
        constexpr float sensitivity = 0.003f;
        constexpr float moveSpeed = 2.5f; // units per second

        // client-space y increases downward.
        rotate(window.mouseDeltaX() * sensitivity, -window.mouseDeltaY() * sensitivity);

        // move the camera.
        const float right = static_cast<float>(window.isKeyDown('D') - window.isKeyDown('A'));
        const float forward = static_cast<float>(window.isKeyDown('W') - window.isKeyDown('S'));
        if (right != 0.0f || forward != 0.0f)
        {
            const float moveStep = moveSpeed * dt;
            // normalize movement so diagonals use the same speed.
            const Vec3 movement = Vec3(right, 0.0f, forward).normalize() * moveStep;
            move(movement.x, movement.y, movement.z);
        }
    }

    void Camera::setPosition(const Vec3 &position)
    {
        position_ = position;
    }

    void Camera::lookAt(const Vec3 &target)
    {
        const Vec3 direction = target - position_;

        // std::hypot equals sqrt(x*x + z*z).
        const float yawAngle = std::atan2(direction.x, direction.z);
        const float pitchAngle = std::atan2(direction.y, std::hypot(direction.x, direction.z));
        setOrientation(yawAngle, pitchAngle);
    }

    void Camera::setOrientation(float yaw, float pitch)
    {
        // keep the view direction away from the world up axis.
        const float pitchLimit = 89.0f * std::numbers::pi_v<float> / 180.0f;

        yaw_ = yaw;
        pitch_ = std::clamp(pitch, -pitchLimit, pitchLimit);
    }

    void Camera::rotate(float yawDelta, float pitchDelta)
    {
        setOrientation(yaw_ + yawDelta, pitch_ + pitchDelta);
    }

    void Camera::setProjection(float fovY, float aspect, float nearPlane, float farPlane)
    {
        projection_ = Matrix::createProjectiveMatrix(fovY, aspect, nearPlane, farPlane);
    }

    Vec3 Camera::forwardDirection() const
    {
        const float yComponent = std::sin(pitch_); // vertical component of the identity direction vector.
        const float horizontal = std::cos(pitch_); // horizontal component of the identity direction vector.

        // θ grows from +z axis toward +x axis in the horizontal plane.
        const float xComponent = horizontal * std::sin(yaw_);
        const float zComponent = horizontal * std::cos(yaw_);

        return Vec3(xComponent, yComponent, zComponent);
    }

    void Camera::move(float right, float up, float forward)
    {
        const Vec3 direction = forwardDirection();
        // use the same axes as lookAt for camera-space movement.
        const Vec3 cameraRight = Cross(kWorldUp, direction).normalize();
        const Vec3 cameraUp = Cross(direction, cameraRight);
        position_ += cameraRight * right + cameraUp * up + direction * forward;
    }

    Matrix Camera::viewMatrix() const
    {
        return Matrix::lookAt(Vec4(position_), Vec4(position_ + forwardDirection()), Vec4(kWorldUp, 0.0f));
    }

    Matrix Camera::viewProjMatrix() const
    {
        return projection_ * viewMatrix();
    }
}
