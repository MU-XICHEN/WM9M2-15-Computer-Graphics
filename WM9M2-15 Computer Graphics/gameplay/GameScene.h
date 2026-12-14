#pragma once

#include <memory>

class GameSceneImpl;

class GameScene
{
public:
    GameScene();
    ~GameScene();

    bool init(int width, int height);
    // update the scene with the time since the last frame and the total time.
    void update(float dt, double totalTime);
    void draw() const;

private:
    std::unique_ptr<GameSceneImpl> impl_ = nullptr;
};
