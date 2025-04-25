#pragma once
#include "entity.h"
#include "camera.h"
#include "terrain.h"
#include "entityphysics.h"
#include "player.h"

class Snail : public EntityPhysics {
private:
    const Player& mcr_player;
    void ai();
    void pathFinder();


public:
    // constructor
    Snail(glm::vec3 pos, Terrain &terrain, const Player &player,OpenGLContext* context);
    virtual ~Snail() override;

    // tick
    void tick(float dT, InputBundle &input) override;


    void createCollPts()override;

    void handleCollisions(glm::vec3& proposedMove, Terrain &terrain) override;

    glm::vec2 getUVStartCoord(const Direction dir, const size_t layer) const override;

    // path finding
    // follow human
    // if collide with human then they die
    //  void createVBOdata() override;
    // glm::vec2 getUVStartCoord(const Direction dir) const override;
    // void buffer(std::vector<glm::vec4> &posCol, std::vector<GLuint> &idx, bool isOpaque);
};
