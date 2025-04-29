#pragma once
#include "entity.h"
#include "camera.h"
#include "terrain.h"
#include "entityphysicsinst.h"
#include "player.h"

class Snowman : public EntityPhysics {
protected:
    float m_wanderTime;

    void ai(float dT);
    void pathFinder(float dT);

    float m_pauseTime;




public:
    // static QString m_name;
    // constructor
    Snowman(glm::vec3 pos, Terrain &terrain, int height, int index);
    virtual ~Snowman() override;

    // tick
    void tick(float dT, InputBundle &input) override;

    void handleJump(float dT) override;
    // void handleCollisions(glm::vec3& proposedMove, Terrain &terrain) override;

};
