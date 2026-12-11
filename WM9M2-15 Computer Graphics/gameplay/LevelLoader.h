#pragma once

#include <string>
#include <vector>

#include <GEHeader/GE_Math.h>

struct CelestialBody;

struct LevelLoader
{

    struct LevelDesc;
    struct LevelObjectDesc;

    static bool load(const std::string &filename, LevelDesc &level);

    /**
     * Load a level from a file.
     *
     * @param filename The path to the level file.
     * @param objects A vector to store the loaded level objects.
     * @return True if the level was successfully loaded, false otherwise.
     *
     * per line as: type position x y z rotation x y z scale x y z [model <.gem path>] [texture <albedo path>]
     */
    static bool load(const std::string &filename, std::vector<LevelObjectDesc> &objects);

    enum class LevelObjectType
    {
        Plane,
        Cube,
        Sphere,
        StaticMesh,
        Grass
    };

    struct LevelBodyDesc
    {
        std::string name;
        float radius = 0.0f;
        Vec3 position;
        Vec3 colour;
        std::string texturePath;
        bool emissive = false;
    };

    struct LevelObjectDesc
    {
        Matrix worldMatrix() const;

        Matrix surfaceWorldMatrix(const CelestialBody &bodyr) const;

        LevelObjectType type = LevelObjectType::Plane;
        Vec3 position;
        Vec3 rotation;
        Vec3 scale = {1, 1, 1};
        std::string modelPath;
        std::string texturePath;

        // an empty body name selects world-space placement.
        std::string bodyName;
        Vec3 surfaceDir;
        float height = 0.0f;
        float yaw = 0.0f;
    };

    struct LevelDesc
    {
        std::string homeBody = "Earth";
        std::vector<LevelBodyDesc> bodies;
        std::vector<LevelObjectDesc> objects;
    };
};
