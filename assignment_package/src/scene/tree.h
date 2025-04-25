#pragma once
#include "entity.h"
#include "camera.h"
#include "terrain.h"
#include "entityphysics.h"

class Tree : public EntityPhysics {
private:


public:
    // constructor
    Tree(glm::vec3 pos, Terrain &terrain, OpenGLContext* context);
    virtual ~Tree() override;

    // tick
    void tick(float dT, InputBundle &input) override;


    void createCollPts()override;
    glm::vec2 getUVStartCoord(const Direction dir, const size_t layer) const override;

    // path finding
    // follow human
    // if collide with human then they die
    //  void createVBOdata() override;
    // glm::vec2 getUVStartCoord(const Direction dir) const override;
    // void buffer(std::vector<glm::vec4> &posCol, std::vector<GLuint> &idx, bool isOpaque);
};
