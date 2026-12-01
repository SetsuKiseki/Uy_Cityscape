#include "Cube.h"

void Cube::update(float dt)
{
    // placeholder
}

glm::mat4 Cube::getWorldMatrix() const
{
    glm::mat4 world = glm::mat4(1.0f);
    world = glm::translate(world, m_position);
    world = glm::rotate(world, m_rotation.x, glm::vec3(1.0f, 0.0f, 0.0f));
    world = glm::rotate(world, m_rotation.y, glm::vec3(0.0f, 1.0f, 0.0f));
    world = glm::rotate(world, m_rotation.z, glm::vec3(0.0f, 0.0f, 1.0f));
    world = glm::scale(world, m_scale);
    return world;
}