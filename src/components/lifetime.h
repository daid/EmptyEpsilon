#pragma once

#include "script/callback.h"

class LifeTime
{
public:
    float maximum = 1.0f;
    float alive_for = 0.0f;
    sp::script::Callback on_expire;
};
