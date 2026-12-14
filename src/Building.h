#pragma once
#include "Cube.h"

struct Building
{
    enum Section {BASE = 0, BODY = 1, TOP = 2, SECTION_COUNT = 3};

    Cube sections[SECTION_COUNT];
    int styleId = 0; // which style the building will use

    void update(float dt)
    {
        for(int i = 0; i < SECTION_COUNT; ++i) sections[i].update(dt);
    }
};