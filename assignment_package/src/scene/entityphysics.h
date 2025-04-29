#pragma once
#include "entity.h"
#include "camera.h"
#include "terrain.h"

class EntityPhysics : public Entity{
protected:
    bool isHated;

    // speed
    glm::vec3 m_velocity, m_acceleration;
    float m_speed;
    float m_drag;
    float m_hatredSpeed;

    // jump
    bool  m_jumping;
    float m_jumpTimer, m_minJumpTime, m_jumpTimerLimit;
    bool m_inHangTime;
    float m_hangTimer, m_hangDuration;

    // booleans
    bool m_flight;
    bool m_onGround;
    BlockType m_inBlock;

    std::vector<glm::vec3> m_collPts;
    Terrain &mcr_terrain;

    int m_index;

    //helpers
    // handle physics
    virtual void computePhysics(float dT, Terrain &terrain);
    virtual void handleJump(float dT);
    virtual void handleHangTimer(float dT);

    virtual void handleGravityHang();

public:
    QString m_name;

    // constructor
    EntityPhysics(glm::vec3 pos, Terrain &terrain, int height, int index, QString name);
    virtual ~EntityPhysics() override;

    virtual void handleHatred();
    virtual void handleCollisions(glm::vec3& proposedMove,Terrain &terrain);


    // collisions/ray
    bool gridMarch(glm::vec3 rayOrigin, glm::vec3 rayDirection, Terrain &terrain, float *out_dist, glm::vec3 *out_blockHit, glm::ivec3 *out_blockFaceNormal);

    // setters
    void setSpeed(float speed);
    void setDrag(float drag);
    void toggleFlight();
    void setFlight(bool flight);

    // getters
    glm::vec3 getForwardVector() const;
    bool getFlight() const; // new - added for footsteps
    glm::vec3 getVelocity() const;
    glm::vec3 getAcceleration() const;

    void createCollPts(int height);

    void toggleIsHated();

    std::vector<glm::vec3> getCollPts();

    int getIndex();

    float getRotation(glm::vec3 oldForwardVector);
};
