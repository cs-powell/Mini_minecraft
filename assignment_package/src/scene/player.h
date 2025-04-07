#pragma once
#include "entity.h"
#include "camera.h"
#include "terrain.h"

class Player : public Entity {
private:
    glm::vec3 m_velocity, m_acceleration;
    float m_speed;
    float m_drag;
    bool  m_jumping, m_dashing;
    float m_jumpTimer, m_dashTimer;
    float m_jumpTimerLimit, m_dashTimerLimit;
    float m_minJumpTime;
    bool m_inHangTime;
    float m_hangTimer, m_hangDuration;
    bool m_flight;
    Camera m_camera;
    bool m_onGround;
    const Terrain &mcr_terrain;
    float m_dashTime = 0.f;
    float m_dashDuration = 0.25f;   // How long the dash lasts
    float m_dashSpeed = 15.f;       // Adjust for taste

    float m_fov = 45.f;             // Normal FOV
    float m_targetFov = 45.f;
    float m_dashFov = 90.f;
    std::vector<glm::vec3> m_collPts;

    void processInputs(InputBundle &inputs, float dT);
    void computePhysics(float dT, const Terrain &terrain);

    void inputsFlying(InputBundle &inputs);
    void inputsGround(InputBundle &inputs, float dT);
    glm::vec3 vectorWalking(int vector);

    void handleJump(float dT);

    void handleOnGround(glm::vec3* vector);
    bool gridMarch(glm::vec3 rayOrigin, glm::vec3 rayDirection, const Terrain &terrain, float *out_dist, glm::vec3 *out_blockHit);
public:
    // Readonly public reference to our camera
    // for easy access from MyGL
    const Camera& mcr_camera;

    Player(glm::vec3 pos, const Terrain &terrain);
    virtual ~Player() override;

    void setCameraWidthHeight(unsigned int w, unsigned int h);

    void tick(float dT, InputBundle &input) override;

    void setSpeed(float speed);

    void setDrag(float drag);

    void toggleFlight();

    void setFlight(bool flight);

    void jumpOnset(float dT);
    void dashOnset();

    // Player overrides all of Entity's movement
    // functions so that it transforms its camera
    // by the same amount as it transforms itself.
    void moveAlongVector(glm::vec3 dir) override;
    void moveForwardLocal(float amount) override;
    void moveRightLocal(float amount) override;
    void moveUpLocal(float amount) override;
    void moveForwardGlobal(float amount) override;
    void moveRightGlobal(float amount) override;
    void moveUpGlobal(float amount) override;
    void rotateOnForwardLocal(float degrees) override;
    void rotateOnRightLocal(float degrees) override;
    void rotateOnUpLocal(float degrees) override;
    void rotateOnForwardGlobal(float degrees) override;
    void rotateOnRightGlobal(float degrees) override;
    void rotateOnUpGlobal(float degrees) override;

    // For sending the Player's data to the GUI
    // for display
    QString posAsQString() const;
    QString velAsQString() const;
    QString accAsQString() const;
    QString lookAsQString() const;
};
