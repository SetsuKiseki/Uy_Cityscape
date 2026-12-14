#pragma once
#include "../wolf/wolf.h"

// one directional light, so a single "sun"
struct DirectionalLight
{
    // direction pointing towards the light
    glm::vec3 direction = glm::vec3(0.5f, 0.8f, 0.3f);

    glm::vec3 color   = glm::vec3(0.80f, 0.80f, 0.75f); // slightly warm sunlight
    glm::vec3 ambient = glm::vec3(0.35f);               // what unlit faces still receive
};
