#pragma once
#include "entity.h"
#include "camera.h"
#include "terrain.h"
#include "entityphysicsinst.h"
#include "player.h"
#include <vector>
#include <queue>

struct Node {
private:
    int x;
    int y;
    int z;

    int id;

    float heuristicCost;
public:
    glm::vec3 coord;

    Node(int x, int y, int z)
        : x(x), y(y), z(z)
    {}

    Node(glm::vec3 c)
        : coord(c)
    {}
};

class Snail : public EntityPhysics {
protected:
    const Player& mcr_player;
    void ai();
    void pathFinder();
    void aStarSearch();




public:
    // static QString m_name;
    // constructor
    Snail(glm::vec3 pos, Terrain &terrain, const Player &player, int height, int index);
    virtual ~Snail() override;

    // tick
    void tick(float dT, InputBundle &input) override;

    void handleCollisions(glm::vec3& proposedMove, Terrain &terrain) override;

};
