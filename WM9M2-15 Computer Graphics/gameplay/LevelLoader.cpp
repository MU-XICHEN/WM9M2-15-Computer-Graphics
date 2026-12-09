#include <fstream>
#include <sstream>
#include <utility>

#include "LevelLoader.h"

namespace
{
    bool readVec3(std::istream &fields, const char *name, Vec3 &value)
    {
        std::string key;
        if (!(fields >> key) || key != name)
            return false;

        // read three components of the vector (x, y, z)
        for (float &component : value.v)
        {
            if (!(fields >> component))
                return false;
        }
        return true;
    }
}

bool LevelLoader::load(const std::string &filename, std::vector<LevelObjectDesc> &objects)
{
    std::ifstream file(filename);
    if (!file)
        return false;

    std::vector<LevelObjectDesc> level;
    std::string line;

    // read each line of the file and parse level objects
    while (std::getline(file, line))
    {
        // filter out comments.
        const auto comment = line.find('#');
        if (comment != std::string::npos)
            line.erase(comment); // remove the rest of the line after the comment.

        std::istringstream fields(line);
        std::string type;
        if (!(fields >> type))
            continue;

        LevelObjectDesc object;
        if (type == "plane")
            object.type = LevelObjectType::Plane;
        else if (type == "cube")
            object.type = LevelObjectType::Cube;
        else if (type == "sphere")
            object.type = LevelObjectType::Sphere;
        else if (type == "static_mesh")
            object.type = LevelObjectType::StaticMesh;
        else
            return false;

        if (!readVec3(fields, "position", object.position) ||
            !readVec3(fields, "rotation", object.rotation) ||
            !readVec3(fields, "scale", object.scale))
            return false;

        std::string key;
        while (fields >> key)
        {
            if (key == "model")
            {
                if (!(fields >> object.modelPath))
                    return false;
            }
            else if (key == "texture")
            {
                if (!(fields >> object.texturePath))
                    return false;
            }
            else
            {
                return false;
            }
        }
        level.push_back(std::move(object));
    }

    objects = std::move(level);
    return true;
}
