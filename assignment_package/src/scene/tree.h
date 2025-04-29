#pragma once
#include "entity.h"
#include "camera.h"
#include "terrain.h"
#include "entityphysics.h"

class Tree : public EntityPhysics {
protected:


public:
    // static QString m_name;
    // constructor
    Tree(glm::vec3 pos, Terrain &terrain, int height, int index);
    virtual ~Tree() override;

    // tick
    void tick(float dT, InputBundle &input) override;

};
