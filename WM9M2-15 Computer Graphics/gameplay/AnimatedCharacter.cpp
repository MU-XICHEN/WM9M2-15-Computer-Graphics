#include "AnimatedCharacter.h"

namespace
{
    constexpr float kRoarDistance = 10.0f;
    const std::string kIdleClip = "Idle";
    const std::string kRoarClip = "roar";
}

void AnimationController::update(float dt, bool playerNear, float roarDuration)
{
    // return to idle after the roar clip finishes.
    time_ += dt;
    if (state_ == State::Roar && time_ >= roarDuration)
    {
        state_ = State::Idle;
        time_ = 0.0f;
    }

    // entering the radius starts one roar, even if the player stays nearby.
    if (state_ == State::Idle && playerNear && !playerWasNear_)
    {
        state_ = State::Roar;
        time_ = 0.0f;
    }
    playerWasNear_ = playerNear;
}

const std::string &AnimationController::clip() const
{
    return state_ == State::Idle ? kIdleClip : kRoarClip;
}

bool AnimatedCharacter::init(const std::string &modelPath, const std::string &texturePath, const Matrix &world)
{
    // load model and verify required animation clips exist.
    if (!model_.load(modelPath, texturePath))
        return false;

    roarDuration_ = model_.duration(kRoarClip);
    if (roarDuration_ == 0.0f || model_.duration(kIdleClip) == 0.0f)
        return false;

    // save world transform and sample the starting pose.
    world_ = world;
    pos_ = world.mulPoint(Vec3());
    animation_ = AnimationController{};
    model_.samplePose(animation_.clip(), animation_.time());
    return true;
}

void AnimatedCharacter::update(float dt, const Vec3 &playerPos)
{
    // trigger roar when player is close, then update pose.
    const bool playerNear = (playerPos - pos_).lengthSquared() < kRoarDistance * kRoarDistance;
    animation_.update(dt, playerNear, roarDuration_);
    model_.samplePose(animation_.clip(), animation_.time());
}
