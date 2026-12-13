#include <numbers>
#include <utility>
#include <vector>

#include "GameScene.h"
#include "CelestialBody.h"
#include "LevelLoader.h"
#include "Player.h"
#include "SceneRenderer.h"
#include "pipeline/Pipeline.h"
#include "render/Camera.h"

class GameSceneImpl
{
    friend class GameScene;

public:
    bool init(int width, int height)
    {
        LevelLoader::LevelDesc level;

        if (!LevelLoader::load("resources/levels/solar_system.lvl", level))
            return false;

        // celestial bodies
        bodies_.reserve(level.bodies.size());
        for (const auto &desc : level.bodies)
        {
            auto &body = bodies_.emplace_back(desc.name, desc.radius, desc.position, desc.emissive);
            if (!renderer_.addBody(body, desc))
                return false;
            if (body.emissive)
                sun_ = &body;
        }

        // player and camera initialization
        const CelestialBody *home = findBody(level.homeBody);
        if (!home)
            return false;
        initPlayerAndCamera(*home, width, height);

        // level objects
        using Type = LevelLoader::LevelObjectType;
        for (const auto &desc : level.objects)
        {
            const CelestialBody *body = nullptr;
            if (!desc.bodyName.empty())
            {
                body = findBody(desc.bodyName);
                if (!body)
                    return false;
            }
            const bool solid = desc.type == Type::StaticMesh || desc.type == Type::Character;
            Alder::OBB bounds;
            if (!renderer_.addObject(desc, body, solid ? &bounds : nullptr))
                return false;
            if (solid)
                obstacles_.push_back(bounds);
        }

        // skybox
        if (!initSkyBox(level))
            return false;

        if (!renderer_.addCollisionBoxes(obstacles_))
            return false;

        Alder::g_pipeline.setClearColor(0.01f, 0.01f, 0.02f, 1.0f);
        return renderer_.init();
    }

    void update(float dt, double totalTime)
    {
        time_ = totalTime;
        player_.update(dt, obstacles_);
        renderer_.updateCharacters(dt, player_.eyePosition());
        camera_.setPose(player_.eyePosition(), player_.viewForward(), player_.up());
        viewProj_ = camera_.viewProjMatrix();
    }

    void draw() const
    {
        renderer_.draw({viewProj_, sun_->position, player_.eyePosition(), static_cast<float>(time_),
                        camera_.skyViewProjMatrix()});
    }

private:
    const CelestialBody *findBody(const std::string &name) const
    {
        for (const auto &body : bodies_)
        {
            if (body.name == name)
                return &body;
        }
        return nullptr;
    }

    void initPlayerAndCamera(const CelestialBody &home, int width, int height)
    {
        // start at the top of the home body facing -x, toward the sun in the main level.
        player_.init(home, kWorldUp, -kWorldRight);
        camera_.setPose(player_.eyePosition(), player_.viewForward(), player_.up());

        const float fov = 75.0f * std::numbers::pi_v<float> / 180.0f;
        camera_.setProjection(fov, static_cast<float>(width) / height, 0.1f, 5000.0f);
        viewProj_ = camera_.viewProjMatrix();
    }

    bool initSkyBox(const LevelLoader::LevelDesc &level)
    {
        if (level.skyboxPath.empty())
            return false;

        return renderer_.addSkybox(level.skyboxPath);
    }

    std::vector<CelestialBody> bodies_;
    std::vector<Alder::OBB> obstacles_;
    const CelestialBody *sun_ = nullptr;
    SceneRenderer renderer_;
    Player player_;
    Alder::Camera camera_;
    Matrix viewProj_;
    double time_ = 0.0;
};

GameScene::GameScene() = default;
GameScene::~GameScene() = default;

bool GameScene::init(int width, int height)
{
    auto scene = std::make_unique<GameSceneImpl>();
    if (!scene->init(width, height))
        return false;
    impl_ = std::move(scene);
    return true;
}

void GameScene::update(float dt) { impl_->update(dt, impl_->time_ + dt); }
void GameScene::update(float dt, double totalTime) { impl_->update(dt, totalTime); }

void GameScene::draw() const { impl_->draw(); }
