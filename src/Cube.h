#pragma once
#include "../wolf/wolf.h"

class Cube
{
    public:
        Cube() {}
        Cube(const glm::vec3& position, const glm::vec3& scale, const glm::vec4& color) : m_position(position), m_scale(scale), m_color(color) {}

        void update (float dt);

        // Transform methods
        void setPosition(const glm::vec3& pos) {m_position = pos;}
        void setScale(const glm::vec3& scale) {m_scale = scale;}
        void setScale(float uniformScale) {m_scale = glm::vec3(uniformScale);}
        void setRotation(const glm::vec3& radians) {m_rotation = radians;} // x,y,z angles in radians
        void rotate(const glm::vec3& deltaRadians) {m_rotation += deltaRadians;}

        // Color methods
        void setColor(const glm::vec4& color) {m_color = color;}
        void setColor(float r, float g, float b, float a = 1.0f) {m_color = glm::vec4(r,g,b,a);}

        // Texture methods
        void setTextureId(int id) {m_textureId = id;} // handles which texture the cube will use from a list 0 being first in the list
        int getTextureId() const {return m_textureId;} 

        // Getters
        glm::vec3 getPosition() const {return m_position;}
        glm::vec3 getScale() const {return m_scale;}
        glm::vec3 getRotation() const {return m_rotation;}
        glm::vec4 getColor() const {return m_color;}

        void render(const glm::mat4& view, const glm::mat4& proj);

        glm::mat4 getWorldMatrix() const;

    private:

        // Variables for individual cube instance
        glm::vec3 m_position = glm::vec3(0.0f);
        glm::vec3 m_scale = glm::vec3(1.0f);
        glm::vec3 m_rotation = glm::vec3(0.0f);
        glm::vec4 m_color = glm::vec4(1.0f);
        int m_textureId = 0;
    };