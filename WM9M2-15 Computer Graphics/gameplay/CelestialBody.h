#pragma once

#include <string>

#include "model/ProceduralGeometry.h"

struct CelestialBody
{
    std::string name;
    float radius;
    Vec3 position;
    Vec4 colour;
    bool emissive = false;
    Alder::Sphere mesh;
    const Alder::Texture *albedo = nullptr;
};
