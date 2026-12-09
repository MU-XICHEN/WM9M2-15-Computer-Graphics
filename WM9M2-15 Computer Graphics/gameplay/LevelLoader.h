#pragma once

#include <string>
#include <vector>

#include <GEHeader/GE_Math.h>

struct LevelLoader
{
    enum class LevelObjectType
    {
        Plane,
        Cube,
        Sphere,
        StaticMesh
    };

    struct LevelObjectDesc
    {
        LevelObjectType type = LevelObjectType::Plane;
        Vec3 position;
        Vec3 rotation;
        Vec3 scale = {1, 1, 1};
        std::string modelPath;
        std::string texturePath;
    };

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
};
