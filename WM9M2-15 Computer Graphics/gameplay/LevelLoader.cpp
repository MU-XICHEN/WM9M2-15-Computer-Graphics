#include <cmath>
#include <fstream>
#include <numbers>
#include <optional>
#include <random>
#include <sstream>
#include <utility>

#include "LevelLoader.h"
#include "CelestialBody.h"

namespace
{

    using LevelBodyDesc = LevelLoader::LevelBodyDesc;
    using LevelObjectDesc = LevelLoader::LevelObjectDesc;
    using LevelObjectType = LevelLoader::LevelObjectType;

    void stripComment(std::string &line);
    void parseBody(std::istream &fields, LevelBodyDesc &body);
    void parseObject(std::istream &fields, const std::string &type, std::vector<LevelObjectDesc> &objects);
}

// LevelLoader implementation.
bool LevelLoader::load(const std::string &filename, std::vector<LevelObjectDesc> &objects)
{
    LevelDesc level;
    if (!load(filename, level))
        return false;

    objects = std::move(level.objects);
    return true;
}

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

        if (key == "home")
            fields >> level.homeBody;
        else if (key == "skybox")
            fields >> level.skyboxPath;
        else if (key == "body")
            parseBody(fields, level.bodies.emplace_back());
        else
            parseObject(fields, key, level.objects);
    }

    return true;
}

// LevelObjectDesc
Matrix LevelLoader::LevelObjectDesc::worldMatrix() const
{
    return Matrix::translation(position) * Matrix::rotationZ(rotation.z) * Matrix::rotationY(rotation.y) *
           Matrix::rotationX(rotation.x) * Matrix::scaling(scale);
}

Matrix LevelLoader::LevelObjectDesc::surfaceWorldMatrix(const CelestialBody &body) const
{
    const Vec3 up = surfaceDir.normalize();
    const Vec3 pos = body.position + up * (body.radius + height);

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

    LevelObjectType parseType(const std::string &key)
    {
        if (key == "cube")
            return LevelObjectType::Cube;
        if (key == "sphere")
            return LevelObjectType::Sphere;
        if (key == "static_mesh")
            return LevelObjectType::StaticMesh;
        if (key == "grass")
            return LevelObjectType::Grass;
        if (key == "character")
            return LevelObjectType::Character;

        return LevelObjectType::Plane;
    }

    void parseSurfacePlacement(std::istream &fields, LevelObjectDesc &object)
    {
        std::string key;
        readVec3(fields, object.surfaceDir);

        // scale ends surface placement and leaves model and texture to the object parser.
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
        {
            Alder::AABB bounds;
            readVec3(fields, bounds.min);
            readVec3(fields, bounds.max);
            if (fields)
                object.localCollider = bounds;
        }
    }

    void parseScatter(std::istream &fields, LevelObjectDesc &object, std::vector<LevelObjectDesc> &objects)
    {
        int count = 0;
        std::optional<unsigned int> seed;
        float minScale = 1.0f;
        float maxScale = 1.0f;
        fields >> count;

        std::string key;
        while (fields >> key)
        {
            if (key == "seed")
                fields >> seed.emplace();
            else if (key == "height")
                fields >> object.height;
            else if (key == "scale")
            {
                fields >> minScale;
                maxScale = minScale;
            }
            else if (key == "scale_range")
                fields >> minScale >> maxScale;
            else
                parseAsset(fields, key, object);
        }

        std::mt19937 rng(seed ? *seed : std::random_device{}());
        std::uniform_real_distribution<float> upDist(-1.0f, 1.0f);
        std::uniform_real_distribution<float> angleDist(0.0f, 2.0f * std::numbers::pi_v<float>);
        std::uniform_real_distribution<float> scaleDist(minScale, maxScale);

        for (int i = 0; i < count; ++i)
        {
            const float up = upDist(rng);
            const float theta = angleDist(rng);
            const float r = std::sqrt(1.0f - up * up);
            object.surfaceDir = {r * std::cos(theta), up, r * std::sin(theta)};
            object.yaw = angleDist(rng);
            const float scale = scaleDist(rng);
            object.scale = {scale, scale, scale};
            objects.push_back(object);
        }
    }

    void parseObject(std::istream &fields, const std::string &type, std::vector<LevelObjectDesc> &objects)
    {
        LevelObjectDesc object;
        object.type = parseType(type);

        std::string key;
        fields >> key;
        if (key == "body")
        {
            fields >> object.bodyName >> key;
            if (key == "count")
            {
                parseScatter(fields, object, objects);
                return;
            }
            parseSurfacePlacement(fields, object);
        }
        else
        {
            readVec3(fields, object.position);
            readVec3(fields >> key, object.rotation);
            readVec3(fields >> key, object.scale);
        }

        while (fields >> key)
            parseAsset(fields, key, object);

        objects.push_back(std::move(object));
    }
}
