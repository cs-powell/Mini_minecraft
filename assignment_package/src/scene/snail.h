#pragma once
#include "entity.h"
#include "camera.h"
#include "terrain.h"
#include "entityphysicsinst.h"
#include "player.h"

class Snail : public EntityPhysics {
protected:
    const Player& mcr_player;
    void ai();
    void pathFinder();




public:
    // static QString m_name;
    // constructor
    Snail(glm::vec3 pos, Terrain &terrain, const Player &player, int height, int index);
    virtual ~Snail() override;

    // tick
    void tick(float dT, InputBundle &input) override;

    void handleCollisions(glm::vec3& proposedMove, Terrain &terrain) override;

};
