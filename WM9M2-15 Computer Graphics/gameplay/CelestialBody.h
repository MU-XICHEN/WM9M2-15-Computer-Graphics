#pragma once

#include <string>

#include <GEHeader/GE_Math.h>

struct CelestialBody
{
    std::string name;
    float radius;
    Vec3 position;
    bool emissive = false;
};
