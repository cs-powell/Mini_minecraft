#pragma once
#include "entity.h"
#include "camera.h"
#include "terrain.h"

class Player : public Entity {
private:
    // speed
    glm::vec3 m_velocity, m_acceleration;
    float m_speed;
    float m_drag;

    // jump
    bool  m_jumping;
    float m_jumpTimer, m_minJumpTime, m_jumpTimerLimit;
    bool m_inHangTime;
    float m_hangTimer, m_hangDuration;

    // booleans
    bool m_flight;
    bool m_onGround;
    BlockType m_inBlock;

    Camera m_camera;
    const Terrain &mcr_terrain;
    std::vector<glm::vec3> m_collPts;

    //helpers
    // handle physics
    void computePhysics(float dT, const Terrain &terrain);
    void handleJump(float dT);
    void handleHangTimer(float dT);
    void handleCollisions(glm::vec3& proposedMove, float dT, const Terrain &terrain);
    void handleGravityHang();
    void setInBlock();

    // process Inputs
    void processInputs(InputBundle &inputs, float dT);
    void inputsFlying(InputBundle &inputs);
    void inputsGround(InputBundle &inputs, float dT);



public:
    // constructor
    Player(glm::vec3 pos, const Terrain &terrain);
    virtual ~Player() override;


    // Readonly public reference to our camera
    // for easy access from MyGL
    const Camera& mcr_camera;

    // collisions/ray
    bool gridMarch(glm::vec3 rayOrigin, glm::vec3 rayDirection, const Terrain &terrain, float *out_dist, glm::vec3 *out_blockHit, glm::ivec3 *out_blockFaceNormal);

    // setters
    void setCameraWidthHeight(unsigned int w, unsigned int h);
    void setSpeed(float speed);
    void setDrag(float drag);
    void toggleFlight();
    void setFlight(bool flight);

    // getters
    glm::vec3 getForwardVector() const;

    // tick
    void tick(float dT, InputBundle &input) override;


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
