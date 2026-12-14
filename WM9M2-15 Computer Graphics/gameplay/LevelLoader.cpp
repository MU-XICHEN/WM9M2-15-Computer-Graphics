#include <cmath>
#include <fstream>
#include <numbers>
#include <optional>
#include <random>
#include <sstream>
#include <utility>

#include "LevelLoader.h"

namespace
{

    using LevelBodyDesc = LevelLoader::LevelBodyDesc;
    using LevelObjectDesc = LevelLoader::LevelObjectDesc;
    using LevelObjectType = LevelLoader::LevelObjectType;

    void stripComment(std::string &line);
    void parseBody(std::istream &fields, LevelBodyDesc &body);
    bool parseObject(std::istream &fields, const std::string &type, std::vector<LevelObjectDesc> &objects);
}

// LevelLoader implementation.
bool LevelLoader::load(const std::string &filename, LevelDesc &level)
{
    std::ifstream file(filename);
    if (!file)
        return false;

    level = LevelDesc{};
    std::string line;

    // read each line of the file and parse level objects and bodies
    while (std::getline(file, line))
    {
        stripComment(line);

        std::istringstream fields(line);

        std::string key;
        if (!(fields >> key))
            continue;

        if (key == "skybox")
            fields >> level.skyboxPath;
        else if (key == "body")
            parseBody(fields, level.bodies.emplace_back());
        else if (!parseObject(fields, key, level.objects))
            return false;
    }

    return true;
}

// LevelObjectDesc
Matrix LevelLoader::LevelObjectDesc::surfaceWorldMatrix(const Vec3 &center, float radius) const
{
    // build the object's position and orientation on the planet.
    const Vec3 up = surfaceDir.normalize();
    const Vec3 pos = center + up * (radius + height);

    const Vec3 right = Cross(up, kWorldForward).normalize();
    const Vec3 forward = Cross(right, up);
    return Matrix::fromBasis(right, up, forward, pos) * Matrix::rotationY(yaw) * Matrix::scaling(scale);
}

// helper functions.
namespace
{

    void stripComment(std::string &line)
    {
        const auto comment = line.find('#');
        if (comment != std::string::npos)
            line.erase(comment);
    }

    void readVec3(std::istream &fields, Vec3 &vec)
    {
        fields >> vec.x >> vec.y >> vec.z;
    }

    void parseBody(std::istream &fields, LevelBodyDesc &body)
    {
        std::string key;
        fields >> body.name >> key >> body.radius;
        readVec3(fields >> key, body.position);
        readVec3(fields >> key, body.colour);

        while (fields >> key)
        {
            if (key == "texture")
                fields >> body.texturePath;
            else if (key == "normal")
                fields >> body.normalPath;
            else if (key == "emissive")
                body.emissive = true;
        }
    }

    void parseSurfacePlacement(std::istream &fields, LevelObjectDesc &object)
    {
        std::string key;
        readVec3(fields, object.surfaceDir);

        // scale is the last placement field. The object parser reads model and texture next.
        while (fields >> key)
        {
            if (key == "scale")
            {
                readVec3(fields, object.scale);
                break;
            }

            if (key == "height")
                fields >> object.height;
            else if (key == "yaw")
                fields >> object.yaw;
        }
    }

    void parseAsset(std::istream &fields, const std::string &key, LevelObjectDesc &object)
    {
        if (key == "model")
            fields >> object.modelPath;
        else if (key == "texture")
            fields >> object.texturePath;
        else if (key == "collider")
            object.hasCollider = true;
    }

    void parseScatter(std::istream &fields, LevelObjectDesc &object, std::vector<LevelObjectDesc> &objects)
    {
        int count = 0;
        std::optional<unsigned int> seed;
        float scale = 1.0f;
        fields >> count;

        // read scatter options from the line.
        std::string key;
        while (fields >> key)
        {
            if (key == "seed")
                fields >> seed.emplace();
            else if (key == "height")
                fields >> object.height;
            else if (key == "scale")
                fields >> scale;
            else
                parseAsset(fields, key, object);
        }

        object.scale = {scale, scale, scale};

        std::mt19937 rng(seed ? *seed : std::random_device{}());
        std::uniform_real_distribution<float> upDist(-1.0f, 1.0f);
        std::uniform_real_distribution<float> angleDist(0.0f, 2.0f * std::numbers::pi_v<float>);

        // generate random instances on the sphere.
        for (int i = 0; i < count; ++i)
        {
            // pick a random y value and angle for an even spread over the sphere.
            const float up = upDist(rng);
            const float theta = angleDist(rng);
            const float r = std::sqrt(1.0f - up * up);
            object.surfaceDir = {r * std::cos(theta), up, r * std::sin(theta)};
            object.yaw = angleDist(rng);
            objects.push_back(object);
        }
    }

    bool parseObject(std::istream &fields, const std::string &type, std::vector<LevelObjectDesc> &objects)
    {
        LevelObjectDesc object;
        if (type == "grass")
            object.type = LevelObjectType::Grass;
        else if (type == "character")
            object.type = LevelObjectType::Character;
        else if (type != "static_mesh")
            return false;

        std::string key;
        fields >> key;
        if (key == "count")
        {
            parseScatter(fields, object, objects);
            return true;
        }
        if (key != "dir")
            return false;

        parseSurfacePlacement(fields, object);
        while (fields >> key)
            parseAsset(fields, key, object);

        objects.push_back(std::move(object));
        return true;
    }
}
