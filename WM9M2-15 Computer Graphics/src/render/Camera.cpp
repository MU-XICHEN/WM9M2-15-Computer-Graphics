#include "render/Camera.h"
#include "window/Window.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace Alder
{
    void Camera::update(float dt)
    {
        constexpr float sensitivity = 0.002f;
        constexpr float moveSpeed = 2.5f;

        // client-space y increases downward.
        rotate(g_window.mouseDeltaX() * sensitivity, -g_window.mouseDeltaY() * sensitivity);

        // move the camera.
        const float right = static_cast<float>(g_window.isKeyDown('D') - g_window.isKeyDown('A'));
        const float forward = static_cast<float>(g_window.isKeyDown('W') - g_window.isKeyDown('S'));
        if (right != 0.0f || forward != 0.0f)
        {
            const float moveStep = moveSpeed * dt;
            // normalize movement so diagonals use the same speed.
            const Vec3 movement = Vec3(right, 0.0f, forward).normalize() * moveStep;
            move(movement.x, movement.y, movement.z);
        }
    }

    void Camera::lookAt(const Vec3 &target)
    {
        const Vec3 direction = target - position_;

        // std::hypot equals sqrt(x*x + z*z).
        const float yawAngle = std::atan2(direction.x, direction.z);
        const float pitchAngle = std::atan2(direction.y, std::hypot(direction.x, direction.z));
        setOrientation(yawAngle, pitchAngle);
    }

    void Camera::setPosition(const Vec3 &position)
    {
        position_ = position;
    }

    void Camera::setPose(const Vec3 &position, const Vec3 &forward, const Vec3 &up)
    {
        position_ = position;
        forward_ = forward.normalize();
        up_ = up;

        // sync free-camera angles without resetting the local up direction.
        yaw_ = std::atan2(forward_.x, forward_.z);
        pitch_ = std::atan2(forward_.y, std::hypot(forward_.x, forward_.z));
    }

    void Camera::setOrientation(float yaw, float pitch)
    {
        // keep the view direction away from the world up axis.
        const float pitchLimit = 89.0f * std::numbers::pi_v<float> / 180.0f;

        yaw_ = yaw;
        pitch_ = std::clamp(pitch, -pitchLimit, pitchLimit);

        const float yComponent = std::sin(pitch_); // vertical component of the identity direction vector.
        const float horizontal = std::cos(pitch_); // horizontal component of the identity direction vector.

        // θ grows from +z axis toward +x axis in the horizontal plane.
        const float xComponent = horizontal * std::sin(yaw_);
        const float zComponent = horizontal * std::cos(yaw_);

        forward_ = Vec3(xComponent, yComponent, zComponent);
        up_ = kWorldUp;
    }

    void Camera::rotate(float yawDelta, float pitchDelta)
    {
        setOrientation(yaw_ + yawDelta, pitch_ + pitchDelta);
    }

    void Camera::setProjection(float fovY, float aspect, float nearPlane, float farPlane)
    {
        projection_ = Matrix::createProjectiveMatrix(fovY, aspect, nearPlane, farPlane);
    }

    void Camera::move(float right, float up, float forward)
    {
        // use the same axes as lookAt for camera-space movement.
        const Vec3 cameraRight = Cross(up_, forward_).normalize();
        const Vec3 cameraUp = Cross(forward_, cameraRight);
        position_ += cameraRight * right + cameraUp * up + forward_ * forward;
    }

    Matrix Camera::viewMatrix() const
    {
        // build the view from the stored local forward and up directions.
        return Matrix::lookAt(Vec4(position_), Vec4(position_ + forward_), Vec4(up_, 0.0f));
    }

    Matrix Camera::viewProjMatrix() const
    {
        return projection_ * viewMatrix();
    }

    Matrix Camera::skyViewProjMatrix() const
    {
        // build the same view orientation with the eye at the origin.
        const Matrix skyView = Matrix::lookAt(Vec4(Vec3()), Vec4(forward_), Vec4(up_, 0.0f));
        return projection_ * skyView;
    }
}
