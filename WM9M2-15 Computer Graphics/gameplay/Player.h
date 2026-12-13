#pragma once

#include <vector>

#include "model/OBB.h"

struct CelestialBody;

class Player
{
public:
    // initialize before updating; surfaceUp must be nonzero and the planet must outlive the player.
    void init(const CelestialBody &planet, const Vec3 &surfaceUp = kWorldUp,
              const Vec3 &forward = kWorldForward, float eyeHeight = 1.7f);
    void update(float dt, const std::vector<Alder::OBB> &obstacles = {});

    const Vec3 &eyePosition() const { return position_; }
    Vec3 viewForward() const;
    const Vec3 &up() const { return up_; }
    bool isGrounded() const { return isGrounded_; }

private:
    void updateLook();
    void updateJump();
    void moveOnSurface(float dt, const std::vector<Alder::OBB> &obstacles);
    void alignTangentFrame();
    void applyGravity(float dt, const std::vector<Alder::OBB> &obstacles);
    bool isBlocked(const Vec3 &eyePos, const std::vector<Alder::OBB> &obstacles) const;

    const CelestialBody *planet_ = nullptr;
    float eyeHeight_ = 1.7f;

    // world-space eye position and local tangent frame.
    Vec3 position_;
    Vec3 up_ = kWorldUp;
    Vec3 forward_ = kWorldForward;
    Vec3 bodyRight_ = kWorldRight; // tangent axis for the collider, independent of camera yaw.
    // look pitch in radians relative to the tangent plane.
    float pitch_ = 0.0f;

    // jump and gravity speed along local up_.
    float radialVelocity_ = 0.0f;
    bool isGrounded_ = false;
    // previous space-key state for edge-triggered jumping.
    bool jumpWasDown_ = false;
};
