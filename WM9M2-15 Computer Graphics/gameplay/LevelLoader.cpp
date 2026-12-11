#include <fstream>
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
    void parseObject(std::istream &fields, const std::string &type, LevelObjectDesc &object);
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
        else if (key == "body")
            parseBody(fields, level.bodies.emplace_back());
        else
            parseObject(fields, key, level.objects.emplace_back());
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

    // use the player's tangent frame handedness and yaw around its local y axis.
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

        return LevelObjectType::Plane;
    }

    void parseSurfacePlacement(std::istream &fields, LevelObjectDesc &object)
    {
        std::string key;
        fields >> object.bodyName >> key;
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

    void parsePlacement(std::istream &fields, LevelObjectDesc &object)
    {
        std::string key;
        fields >> key;

        if (key == "body")
        {
            parseSurfacePlacement(fields, object);
            return;
        }

        // world-space fields appear in position, rotation, scale order.
        readVec3(fields, object.position);
        readVec3(fields >> key, object.rotation);
        readVec3(fields >> key, object.scale);
    }

    void parseObject(std::istream &fields, const std::string &type, LevelObjectDesc &object)
    {
        object.type = parseType(type);
        parsePlacement(fields, object);

        std::string key;
        while (fields >> key)
        {
            if (key == "model")
                fields >> object.modelPath;
            else if (key == "texture")
                fields >> object.texturePath;
        }
    }
}
