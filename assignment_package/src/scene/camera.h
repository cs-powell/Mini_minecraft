#pragma once
#include "glm_includes.h"
#include "scene/entity.h"

//A perspective projection camera
//Receives its eye position and reference point from the scene XML file
class Camera : public Entity {
private:
    float m_fovy;
    unsigned int m_width, m_height;  // Screen dimensions
    float m_near_clip;  // Near clip plane distance
    float m_far_clip;  // Far clip plane distance
    float m_aspect;    // Aspect ratio
    float m_sensitivity;
    float m_pitch;
    float m_yaw;

public:
    Camera(glm::vec3 pos);
    Camera(unsigned int w, unsigned int h, glm::vec3 pos);
    Camera(const Camera &c);
    void setWidthHeight(unsigned int w, unsigned int h);

    glm::vec2 processMouseMovement(InputBundle &input);
    void processMousePress(InputBundle &input);

    void changeSensitivity(float sensitivity);
    void tick(float dT, InputBundle &input) override;

    float normalizeX(float x);
    float normalizeY(float y);

    glm::mat4 getViewProj() const;

    void setFOV(float fov);

    void rotateOnUpGlobal(float degrees) override;

};
