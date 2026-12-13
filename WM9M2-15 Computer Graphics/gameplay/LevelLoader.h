#pragma once

#include <optional>
#include <string>
#include <vector>

#include "model/AABB.h"

struct LevelLoader
{

    struct LevelDesc;

    static bool load(const std::string &filename, LevelDesc &level);

    enum class LevelObjectType
    {
        StaticMesh,
        Grass,
        Character
    };

    struct LevelBodyDesc
    {
        std::string name;
        float radius = 0.0f;
        Vec3 position;
        Vec3 colour;
        std::string texturePath;
        bool emissive = false;
        std::string normalPath;
    };

    struct LevelObjectDesc
    {
        Matrix surfaceWorldMatrix(const Vec3 &center, float radius) const;

        LevelObjectType type = LevelObjectType::StaticMesh;
        Vec3 scale = {1, 1, 1};
        std::string modelPath;
        std::string texturePath;
        std::optional<Alder::AABB> localCollider; // model-space collision box override.

        // radial direction from the center of the placement surface.
        Vec3 surfaceDir;
        float height = 0.0f;
        float yaw = 0.0f;
    };

    struct LevelDesc
    {
        std::vector<LevelBodyDesc> bodies;
        std::vector<LevelObjectDesc> objects;
        std::string skyboxPath;
    };
};
