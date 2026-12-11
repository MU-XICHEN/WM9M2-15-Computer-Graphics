#pragma once

#include <memory>

class GameSceneImpl;

class GameScene
{
public:
    GameScene();
    ~GameScene();

    bool init(int width, int height);
    // advance the scene clock by dt when no absolute time is supplied.
    void update(float dt);
    void update(float dt, double totalTime);
    void draw() const;

private:
    std::unique_ptr<GameSceneImpl> impl_ = nullptr;
};
