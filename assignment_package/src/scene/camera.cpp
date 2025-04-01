#include "camera.h"
#include "glm_includes.h"
#include <QString>

Camera::Camera(glm::vec3 pos)
    : Camera(400, 400, pos)
{}

Camera::Camera(unsigned int w, unsigned int h, glm::vec3 pos)
    : Entity(pos), m_fovy(45), m_width(w), m_height(h),
      m_near_clip(0.1f), m_far_clip(1000.f), m_aspect(w / static_cast<float>(h)),
    m_sensitivity(0.1f)
{}

Camera::Camera(const Camera &c)
    : Entity(c),
      m_fovy(c.m_fovy),
      m_width(c.m_width),
      m_height(c.m_height),
      m_near_clip(c.m_near_clip),
      m_far_clip(c.m_far_clip),
      m_aspect(c.m_aspect),
    m_sensitivity(c.m_sensitivity)
{}


void Camera::changeSensitivity(float sensitivity) {
    m_sensitivity = sensitivity;
}

void Camera::setWidthHeight(unsigned int w, unsigned int h) {
    m_width = w;
    m_height = h;
    m_aspect = w / static_cast<float>(h);
}


void Camera::tick(float dT, InputBundle &input) {
    // Do nothing
}

glm::mat4 Camera::getViewProj() const {
    return glm::perspective(glm::radians(m_fovy), m_aspect, m_near_clip, m_far_clip) * glm::lookAt(m_position, m_position + m_forward, m_up);
}

// float Camera::normalizeX(float x) {
//     return (2.0f * x) / m_width - 1.0f;
// }

// float Camera::normalizeY(float y) {
//     return 1.0f - (2.0f * y) / m_height;
// }


glm::vec2 Camera::processMouseMovement(InputBundle &inputs) {
    float dX = inputs.mouseX - inputs.prevMouseX;
    float dY = inputs.mouseY - inputs.prevMouseY;
    float yaw = dX * m_sensitivity;
    float pitch = dY * m_sensitivity;
    // pitch = std::clamp(pitch, -89.999999f, 89.999999f);
    return glm::vec2(-pitch, -yaw);

    // float dX = normalizeX(inputs.mouseX) - normalizeX(inputs.prevMouseX);
    // float dY = normalizeY(inputs.mouseY) - normalizeY(inputs.prevMouseY);
    // float yawDelta =dX * m_sensitivity;
    // float pitchDelta = dY * m_sensitivity;
    // float currentPitch = glm::degrees(asin(glm::normalize(m_forward).y));
    // float maxPitchAngle = 89.0f;
    // float newPitch = glm::clamp(currentPitch - pitchDelta, -maxPitchAngle, maxPitchAngle);
    // float pitchRotation = newPitch - currentPitch;
    // // pitch = std::clamp(pitch, -89.999999f, 89.999999f);
    // return glm::vec2(pitchRotation, -yawDelta);
}
