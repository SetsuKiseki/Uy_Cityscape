#pragma once
#include "../wolf/wolf.h"

class Camera
{
public:
    Camera(wolf::App* pApp);

    void update(float dt);
    glm::mat4 getViewMatrix() const;
    glm::mat4 getProjMatrix(int width, int height) const;

    void focusOn(const glm::vec3& min, const glm::vec3& max);

    void setInvertY(bool invert) {m_invertY = invert;}
    bool getInvertY() const {return m_invertY;}

    void setMoveSpeed(float unitsPerSecond) {m_moveSpeed = unitsPerSecond;}
    void setLookSensitivity(float radiansPerPixel) {m_lookSensitivity = radiansPerPixel;}

    glm::vec3 getPosition() const {return m_position;}
    glm::vec3 getForward() const;

private:
    void _lookAt(const glm::vec3& target); // sets yaw and pitch of the camera so it faces the target
    glm::vec3 _getRight() const;

    wolf::App* m_pApp = nullptr;

    glm::vec3 m_position = glm::vec3(0.0f, 5.0f, 20.0f);
    float m_yaw = 0.0f;     // left/right rotation around the y-axis in radians (0 = looking down the -z axis)
    float m_pitch = 0.0f;   // up/down look in radians (0 = levelled)

    float m_moveSpeed = 40.0f;          // world units per second
    float m_fastMultiplier = 3.0f;      // multiplier while shift key is pressed
    float m_lookSensitivity = 0.003f;   // radians per pixel of mouse movement
    bool m_invertY = false;

    float m_fov = glm::radians(45.0f);
    float m_near = 0.1f;
    float m_far = 1000.0f;

    glm::vec2 m_lastMousePos = glm::vec2(0.0f);
    glm::vec3 m_focusMin = glm::vec3(0.0f);
    glm::vec3 m_focusMax = glm::vec3(0.0f);
};