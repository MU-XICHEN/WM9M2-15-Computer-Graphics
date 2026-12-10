#include <algorithm>
#include <cmath>
#include <numbers>

#include "Player.h"
#include "CelestialBody.h"
#include "window/Window.h"

namespace
{
    const float mouseSensitivity = 0.002f;
    const float walkSpeed = 6.0f;
    const float jumpSpeed = 6.0f;
    const float gravity = 9.8f;
    const float pitchLimit = 85.0f * std::numbers::pi_v<float> / 180.0f;
}

void Player::init(const CelestialBody &planet, const Vec3 &surfaceUp, const Vec3 &forward, float eyeHeight)
{
    planet_ = &planet;
    eyeHeight_ = eyeHeight;

    // place the eye along the outward surface normal above the planet radius.
    up_ = surfaceUp.normalize();
    position_ = planet.position + up_ * (planet.radius + eyeHeight_);
    forward_ = (forward - up_ * Dot(forward, up_)).normalize(); // make sure Dot(forward_, up_) == 0

    isGrounded_ = true;
    jumpWasDown_ = false;
}

void Player::update(float dt)
{
    // This step ensures that the player's forward and up vectors are based on the spherical surface space of the planet,
    // with up pointing along the surface normal and forward lying in the tangent plane.
    updateLook();

    // update jumping state.
    updateJump();

    // make sure the player moves along the surface of the planet and not through it, or fly off into space.
    moveOnSurface(dt);

    alignTangentFrame();

    applyGravity(dt);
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

void Player::moveOnSurface(float dt)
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
        const Vec3 previousOffsetDir = position_ - planet_->position;
        // currentOffsetDir is the result of moving the previous offset in the tangent plane by the movement direction.
        const Vec3 currentOffsetDir = previousOffsetDir + movementOffset;

        // restore the length of the offset to previousOffsetDir's length.
        position_ = planet_->position + currentOffsetDir.normalize() * previousOffsetDir.length();
    }
}

void Player::alignTangentFrame()
{
    // after moveOnSurface, up_ and forward_ might changed, so synchronize them.
    up_ = (position_ - planet_->position).normalize();            // make sure up_ points away from the planet's center
    forward_ = (forward_ - up_ * Dot(forward_, up_)).normalize(); // make sure forward is tangent to the surface
}

void Player::applyGravity(float dt)
{
    // the start distance from the planet's surface at eye height.
    const float surfaceDistance = planet_->radius + eyeHeight_;

    const float currentDistance = (position_ - planet_->position).length();

    float distance = surfaceDistance;

    // handle jumping and falling.
    if (!isGrounded_)
    {

        radialVelocity_ -= gravity * dt; // radialVelocity_ is set to jumpSpeed in `updateJump`.

        // if radialVelocity_ is greater than zero, the player is moving away from the planet's surface.
        // of less than zero, the player is falling.
        distance = currentDistance + radialVelocity_ * dt;
    }

    // not allowed to go below the surface distance for now.
    if (distance <= surfaceDistance)
    {
        distance = surfaceDistance;
        radialVelocity_ = 0.0f;
        isGrounded_ = true;
    }

    position_ = planet_->position + up_ * distance;
}
