#pragma once

#include <memory>

class GameSceneImpl;

class GameScene
{
public:
    GameScene();
    ~GameScene();

    bool init(int width, int height);
    void update(float dt);
    void draw() const;

private:
    std::unique_ptr<GameSceneImpl> impl_ = nullptr;
};
