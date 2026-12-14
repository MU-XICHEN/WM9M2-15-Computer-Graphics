#pragma once

#include <vector>

#include "model/OBB.h"

class Player
{
public:
    // initialize before updating; surfaceUp must be nonzero.
    void init(const Vec3 &surfaceCenter, float surfaceRadius, const Vec3 &surfaceUp = kWorldUp,
              const Vec3 &forward = kWorldForward, float eyeHeight = 1.7f);
    void update(float dt, const std::vector<Alder::OBB> &obstacles = {});

    const Vec3 &eyePosition() const { return position_; }
    Vec3 viewForward() const;
    const Vec3 &up() const { return up_; }

private:
    void updateLook();
    void updateJump();
    void moveOnSurface(float dt, const std::vector<Alder::OBB> &obstacles);
    void alignTangentFrame();
    void applyGravity(float dt, const std::vector<Alder::OBB> &obstacles);
    bool isBlocked(const Vec3 &eyePos, const std::vector<Alder::OBB> &obstacles) const;

    Vec3 surfaceCenter_;
    float surfaceRadius_ = 0.0f;
    float eyeHeight_ = 1.7f;

    // world-space eye position and local tangent frame.
    Vec3 position_;
    Vec3 up_ = kWorldUp;
    Vec3 forward_ = kWorldForward;
    Vec3 bodyRight_ = kWorldRight; // right direction for the collision box. Looking around does not rotate it.
    // look pitch in radians relative to the tangent plane.
    float pitch_ = 0.0f;

    // jump and gravity speed along local up_.
    float radialVelocity_ = 0.0f;
    bool isGrounded_ = false;
    // remember the previous Space key state to detect a new press.
    bool jumpWasDown_ = false;
};
