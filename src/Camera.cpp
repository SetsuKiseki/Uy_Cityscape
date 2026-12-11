#include "Camera.h"

static const float MAX_PITCH = glm::radians(89.0f); //so the view doesn't flip upside down

static const float MIN_HEIGHT = 1.0f; // camera will never go below or at the ground plane

Camera::Camera(wolf::App* pApp)
    : m_pApp(pApp)
{
    m_lastMousePos = m_pApp->getMousePos();
}

// direction camera faces, yaw = 0, pitch = 0, gives (0, 0, -1) which is straight down the -z axis
glm::vec3 Camera::getForward() const
{
    return glm::vec3(
        cos(m_pitch) * sin(m_yaw),
        sin(m_pitch),
        -cos(m_yaw) * cos(m_pitch)
    );
}

// camera's right is always flat on the ground, so it should never go up or down
glm::vec3 Camera::_getRight() const
{
    return glm::vec3(
        cos(m_yaw),
        0.0f,
        sin(m_yaw)
    );
}

void Camera::update(float dt)
{
    glm::vec2 mousePos = m_pApp->getMousePos();
    glm::vec2 mouseMovement = mousePos - m_lastMousePos; // mouse movement in pixels since last frame
    m_lastMousePos = mousePos; // updated every frame

    if(m_pApp -> isLMBDown())
    {
        m_yaw += mouseMovement.x * m_lookSensitivity;

        // normal mouse up looks up while inverted mouse up looks down, so multiply by -1 if not inverted
        float direction = m_invertY ? 1.0f : -1.0f;
        m_pitch += direction * mouseMovement.y * m_lookSensitivity;

        if(m_pitch > MAX_PITCH) m_pitch = MAX_PITCH;
        if(m_pitch < -MAX_PITCH) m_pitch = -MAX_PITCH;
    }

    // toggles invert y
    if(m_pApp -> isKeyJustDown('Y'))
    {
        m_invertY = !m_invertY;
        printf("Camera: Invert Y %s\n", m_invertY ? "ON" : "OFF");
    }

    // returns camera to starting view
    if(m_pApp -> isKeyJustDown('T')) focusOn(m_focusMin, m_focusMax);

    // Camera Movement
    glm::vec3 forward = getForward();
    glm::vec3 right = _getRight();
    glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f);

    glm::vec3 move = glm::vec3(0.0f);
    if(m_pApp -> isKeyDown('W')) move += forward;
    if(m_pApp -> isKeyDown('S')) move -= forward;
    if(m_pApp -> isKeyDown('D')) move += right;
    if(m_pApp -> isKeyDown('A')) move -= right;
    if(m_pApp -> isKeyDown('Q')) move += up;
    if(m_pApp -> isKeyDown('E')) move -= up;

    // makes it so going on a diagonal i.e. W + D isn't faster than moving straight like in old video games
    if(glm::length(move) > 0.0f)
    {
        float speed = m_moveSpeed;
        if(m_pApp -> isKeyDown(GLFW_KEY_LEFT_SHIFT)) speed *= m_fastMultiplier;

        // so that the speed is the same on any computer
        m_position += glm::normalize(move) * speed * dt;
    }

    if(m_position.y < MIN_HEIGHT) m_position.y = MIN_HEIGHT; // makes it so camera doesn't go at or below the ground plane
}

glm::mat4 Camera::getViewMatrix() const
{
    return glm::lookAt(
        m_position,
        m_position + getForward(),
        glm::vec3(0.0f, 1.0f, 0.0f)
    );
}

glm::mat4 Camera::getProjMatrix(int width, int height) const
{
    return glm::perspective(
        m_fov,
        (float)width / (float)height,
        m_near,
        m_far
    );
}

void Camera::focusOn(const glm::vec3& min, const glm::vec3& max)
{
    m_focusMin = min;
    m_focusMax = max;

    glm::vec3 center = min + (max - min) * 0.5f;
    glm::vec3 size = max - min;
    float dist = wolf::max(size.x, size.y) * 0.9f;

    // start above and in front of the city looking at the city's center
    m_position = center + glm::vec3(0.0f, dist * 0.7f, dist * 0.7f);
    _lookAt(center);
}

void Camera::_lookAt(const glm::vec3& target)
{
    glm::vec3 dir = glm::normalize(target - m_position);
    m_pitch = asin(dir.y);
    m_yaw = atan2(dir.x, -dir.z);
}