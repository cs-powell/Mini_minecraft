#include "camera.h"
#include "glm_includes.h"
#include <QString>
#include <iostream>

Camera::Camera(glm::vec3 pos)
    : Camera(400, 400, pos)
{}

Camera::Camera(unsigned int w, unsigned int h, glm::vec3 pos)
    : Entity(pos), m_fovy(45), m_width(w), m_height(h),
      m_near_clip(0.1f), m_far_clip(1000.f), m_aspect(w / static_cast<float>(h)),
    m_sensitivity(0.1f), m_pitch(0.f)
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

void Camera::rotateOnUpGlobal(float degrees) {
    float rad = glm::radians(degrees);
    m_forward = glm::vec3(glm::rotate(glm::mat4(), rad, glm::vec3(0,1,0)) * glm::vec4(m_forward, 0.f));
    m_right = glm::vec3(glm::rotate(glm::mat4(), rad, glm::vec3(0,1,0)) * glm::vec4(m_right, 0.f));
    m_up = glm::vec3(glm::rotate(glm::mat4(), rad, glm::vec3(0,1,0)) * glm::vec4(m_up, 0.f));
}



void Camera::tick(float dT, InputBundle &input) {
    // Do nothing
}

glm::mat4 Camera::getViewProj() const {
    return glm::perspective(glm::radians(m_fovy), m_aspect, m_near_clip, m_far_clip) * glm::lookAt(m_position, m_position + m_forward, m_up);
}



glm::vec2 Camera::processMouseMovement(InputBundle &inputs) {
    float dX = inputs.mouseX - m_width / 2;
    float dY = inputs.mouseY - m_height / 2;
    float yaw = dX * m_sensitivity;
    float pitch = dY * m_sensitivity;

    float newPitch = m_pitch + pitch;

    newPitch = std::clamp(newPitch, -89.99f, 89.99f);

    pitch = newPitch - m_pitch;

    m_pitch = newPitch;

    return glm::vec2(-pitch, -yaw);
}

void Camera::setFOV(float fov) {
    m_fovy = fov;
}


glm::vec3 Camera::getForward() const{
    return m_forward;
}
