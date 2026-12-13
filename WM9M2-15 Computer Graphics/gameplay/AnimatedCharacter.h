#pragma once

#include "model/AnimatedModel.h"

class AnimationController
{
public:
    void update(float dt, bool playerNear, float roarDuration);
    const std::string &clip() const;
    float time() const { return time_; }

private:
    enum class State
    {
        Idle,
        Roar
    };

    State state_ = State::Idle;
    float time_ = 0.0f;
    bool playerWasNear_ = false;
};

class AnimatedCharacter
{
public:
    bool init(const std::string &modelPath, const std::string &texturePath, const Matrix &world);
    void update(float dt, const Vec3 &playerPos);
    const Matrix &world() const { return world_; }
    const Matrix *boneMatrices() const { return model_.boneMatrices(); }
    const Alder::AABB &localBounds() const { return model_.localBounds(); }
    void draw(const Alder::Shader &ps) const { model_.draw(ps); }

private:
    Alder::AnimatedModel model_;
    AnimationController animation_;
    Matrix world_;
    Vec3 pos_;
    float roarDuration_ = 0.0f;
};
