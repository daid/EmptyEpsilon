#pragma once

#include <algorithm>

#include "stringImproved.h"
#include "shipsystem.h"

// Warp drive component grants this entity high-speed warp propulsion.
class WarpDrive : public ShipSystem
{
public:
    float charge_time = 4.0f;
    float decharge_time = 2.0f;
    float heat_per_warp = 0.02f;
    float speed_per_level = 1000.0f;
    float energy_warp_per_second = 1.7f;

    int max_level = 4;
    int request = 0; // [input] Requested warp factor, from 0 to max_level
    float current = 0.0f; // [output] Current active warp factor, from 0.0 to max_level

    int getMaxLevel() { return max_level; }
    // Set the max warp level, and cap the request and current level to the new
    // max.
    void setMaxLevel(int value)
    {
        this->max_level = std::max(0, value);
        setRequest(request);
        setCurrent(current);
    }
    int getRequest() { return request; }
    void setRequest(int value)
    {
        this->request = std::clamp(value, 0, getMaxLevel());
    }
    float getCurrent() { return current; }
    void setCurrent(float value)
    {
        this->current = std::clamp(value, 0.0f, static_cast<float>(getMaxLevel()));
    }
};

class WarpJammer
{
public:
    float range = 7000.0f;
};