#include "render/Camera.h"

namespace Alder
{
    void Camera::setPose(const Vec3 &position, const Vec3 &forward, const Vec3 &up)
    {
        position_ = position;
        forward_ = forward.normalize();
        up_ = up;
    }

    void Camera::setProjection(float fovY, float aspect, float nearPlane, float farPlane)
    {
        projection_ = Matrix::createProjectiveMatrix(fovY, aspect, nearPlane, farPlane);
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
