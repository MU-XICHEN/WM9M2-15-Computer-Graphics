#pragma once

#include <memory>
#include <string>
#include <vector>

#include "AnimatedCharacter.h"
#include "LevelLoader.h"
#include "model/Mesh.h"
#include "model/OBB.h"
#include "pipeline/PSOManager.h"

struct FrameParams
{
    Matrix viewProj;
    Vec3 sunPos;
    Vec3 eye;
    float time;
    Matrix skyViewProj;
};

enum class RenderStage
{
    Emissive,
    Opaque,
    AlphaTest,
    Skybox,
    CollisionBoxes
};

struct RenderItem;

struct Material
{
    RenderStage stage;
    std::string psoName;
    const char *vsFile;
    const char *psFile;
    void (*setParams)(const RenderItem &, const FrameParams &);
    D3D12_INPUT_LAYOUT_DESC layout = Alder::VertexLayoutCache::getStaticLayout();
    Alder::PSOState psoState = {};

    Alder::Shader *vs = nullptr;
    Alder::Shader *ps = nullptr;

    bool init();
    void apply(const RenderItem &item, const FrameParams &frame) const;
};

struct RenderItem
{
    Material *material;
    Alder::StaticMesh mesh; // each submesh carries its own albedo.
    Vec3 origin; // world origin for individual meshes, shared lighting origin for batches.
    Vec4 tint = {1, 1, 1, 1};
    const Alder::Texture *normal = nullptr;
    std::unique_ptr<AnimatedCharacter> character;
};

class SceneRenderer
{
public:
    SceneRenderer();
    SceneRenderer(const SceneRenderer &) = delete;
    SceneRenderer &operator=(const SceneRenderer &) = delete;
    bool addBody(const LevelLoader::LevelBodyDesc &desc);
    void setObjectSurface(const Vec3 &center, float radius);
    // write worldBounds for objects with a collider.
    bool addObject(const LevelLoader::LevelObjectDesc &desc, Alder::OBB &worldBounds);
    bool addSkybox(const std::string &path);
    bool addCollisionBoxes(const std::vector<Alder::OBB> &bounds);
    bool init();
    void updateCharacters(float dt, const Vec3 &playerPos);
    void draw(const FrameParams &frame) const;

private:
    struct InstanceBatch
    {
        RenderItem item;
        std::string modelPath;
        std::string texturePath;
        std::vector<Alder::MeshInstance> instances;
    };

    bool addCharacter(const LevelLoader::LevelObjectDesc &desc, const Matrix &world, Alder::OBB &worldBounds);
    InstanceBatch *findOrCreateBatch(const LevelLoader::LevelObjectDesc &desc, Material *material);

    Material emissive_;
    Material opaque_;
    Material instancedOpaque_;
    Material animated_;
    Material normalMapped_;
    Material grass_;
    Material skybox_;
    Material collisionBoxes_;
    std::vector<RenderItem> items_;
    Alder::Mesh planeMesh_;
    std::vector<InstanceBatch> batches_;
    Vec3 surfaceCenter_;
    float surfaceRadius_ = 0.0f;
    float nextGrassPhase_ = 0.0f;
};
