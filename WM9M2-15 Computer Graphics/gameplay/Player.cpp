#include <algorithm>
#include <cmath>
#include <numbers>

#include "Player.h"
#include "window/Window.h"

namespace
{
    const float mouseSensitivity = 0.002f;
    const float walkSpeed = 6.0f;
    const float jumpSpeed = 6.0f;
    const float gravity = 9.8f;
    const float playerRadius = 0.3f;
    const float pitchLimit = 85.0f * std::numbers::pi_v<float> / 180.0f;
}

void Player::init(const Vec3 &surfaceCenter, float surfaceRadius, const Vec3 &surfaceUp,
                  const Vec3 &forward, float eyeHeight)
{
    surfaceCenter_ = surfaceCenter;
    surfaceRadius_ = surfaceRadius;
    eyeHeight_ = eyeHeight;

    // place the eye along the outward surface normal above the planet radius.
    up_ = surfaceUp.normalize();
    position_ = surfaceCenter_ + up_ * (surfaceRadius_ + eyeHeight_);
    forward_ = (forward - up_ * Dot(forward, up_)).normalize(); // make sure Dot(forward_, up_) == 0
    bodyRight_ = Cross(up_, forward_).normalize();

    isGrounded_ = true;
    jumpWasDown_ = false;
}

void Player::update(float dt, const std::vector<Alder::OBB> &obstacles)
{
    // This step ensures that the player's forward and up vectors are based on the spherical surface space of the planet,
    // with up pointing along the surface normal and forward lying in the tangent plane.
    updateLook();

    // update jumping state.
    updateJump();

    // make sure the player moves along the surface of the planet and not through it, or fly off into space.
    moveOnSurface(dt, obstacles);

    alignTangentFrame();

    applyGravity(dt, obstacles);
}

Vec3 Player::viewForward() const
{
    // tilt the walking heading toward local up_ by the look pitch.
    return forward_ * std::cos(pitch_) + up_ * std::sin(pitch_);
}

void Player::updateLook()
{
    // rotate the tangent heading around local up_ with quaternion yaw.
    const Quaternion yaw = Quaternion::fromAxisAngle(up_, Alder::g_window.mouseDeltaX() * mouseSensitivity);
    forward_ = yaw.rotate(forward_);

    // client-space y increases downward; keep pitch away from the vertical limits.
    pitch_ = std::clamp(pitch_ - Alder::g_window.mouseDeltaY() * mouseSensitivity, -pitchLimit, pitchLimit);
}

void Player::updateJump()
{
    const bool jumpDown = Alder::g_window.isKeyDown(VK_SPACE);
    if (jumpDown && !jumpWasDown_ && isGrounded_)
    {
        radialVelocity_ = jumpSpeed;
        isGrounded_ = false;
    }
    jumpWasDown_ = jumpDown;
}

void Player::moveOnSurface(float dt, const std::vector<Alder::OBB> &obstacles)
{
    // build the tangent-plane movement basis with the same handedness as Matrix::lookAt.
    const Vec3 right = Cross(up_, forward_).normalize();

    const float rightInput = static_cast<float>(Alder::g_window.isKeyDown('D') - Alder::g_window.isKeyDown('A'));
    const float forwardInput = static_cast<float>(Alder::g_window.isKeyDown('W') - Alder::g_window.isKeyDown('S'));

    if (rightInput != 0.0f || forwardInput != 0.0f)
    {
        // calculate the movement direction in the tangent plane.
        const Vec3 movementDir = (forward_ * forwardInput + right * rightInput).normalize();
        const Vec3 movementOffset = movementDir * (walkSpeed * dt);

        // previousOffsetDir points from the planet's center to the player's current position
        const Vec3 previousOffsetDir = position_ - surfaceCenter_;
        // currentOffsetDir is the result of moving the previous offset in the tangent plane by the movement direction.
        const Vec3 currentOffsetDir = previousOffsetDir + movementOffset;

        // restore the length of the offset to previousOffsetDir's length.
        const Vec3 nextPos = surfaceCenter_ + currentOffsetDir.normalize() * previousOffsetDir.length();
        if (!isBlocked(nextPos, obstacles))
            position_ = nextPos;
    }
}

void Player::alignTangentFrame()
{
    // after moveOnSurface, up_ and forward_ might changed, so synchronize them.
    up_ = (position_ - surfaceCenter_).normalize();               // make sure up_ points away from the planet's center
    forward_ = (forward_ - up_ * Dot(forward_, up_)).normalize(); // make sure forward is tangent to the surface
    bodyRight_ = (bodyRight_ - up_ * Dot(bodyRight_, up_)).normalize();
}

void Player::applyGravity(float dt, const std::vector<Alder::OBB> &obstacles)
{
    // the start distance from the planet's surface at eye height.
    const float surfaceDistance = surfaceRadius_ + eyeHeight_;
    const float currentDistance = (position_ - surfaceCenter_).length();

    // check for support each frame so stepping off a mesh starts a fall.
    radialVelocity_ -= gravity * dt;
    float nextDistance = currentDistance + radialVelocity_ * dt;
    const bool onSurface = nextDistance <= surfaceDistance;
    if (onSurface)
        nextDistance = surfaceDistance;

    // test the new vertical position against obstacles.
    const Vec3 nextPos = surfaceCenter_ + up_ * nextDistance;
    if (isBlocked(nextPos, obstacles))
    {
        // an obstacle below acts as a floor, while one above stops the jump.
        isGrounded_ = radialVelocity_ <= 0.0f;
        radialVelocity_ = 0.0f;
        return;
    }

    position_ = nextPos;
    isGrounded_ = onSurface;
    if (isGrounded_)
        radialVelocity_ = 0.0f;
}

bool Player::isBlocked(const Vec3 &eyePos, const std::vector<Alder::OBB> &obstacles) const
{
    // place the box between the feet and just above the eye, along the local up.
    const Vec3 up = (eyePos - surfaceCenter_).normalize();
    const Vec3 right = (bodyRight_ - up * Dot(bodyRight_, up)).normalize();
    const Vec3 forward = Cross(right, up);
    const float halfHeight = (eyeHeight_ + playerRadius) * 0.5f;
    const Vec3 center = eyePos - up * (halfHeight - playerRadius);

    // generate the OBB BOX for the player at the new position.
    const Alder::OBB bounds{center, {playerRadius, halfHeight, playerRadius}, {right, up, forward}};

    // check overlap with all obstacles.
    for (const auto &obstacle : obstacles)
    {
        if (bounds.overlaps(obstacle))
            return true;
    }
    return false;
}
