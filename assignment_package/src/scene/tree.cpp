#include "player.h"
#include <QString>
#include <algorithm>
#include <iostream>
#include "entityphysics.h"
#include "tree.h"
#include "chunk.h"


// constructors
Tree::Tree(glm::vec3 pos, Terrain &terrain, int height, int index)
    : EntityPhysics(pos, terrain, height, index, QString("Tree"))
{
    m_name = QString("tree");
    createCollPts(height);
    m_hatredSpeed = 0.003f;
}


Tree::~Tree()
{}


// tick`
void Tree::tick(float dT, InputBundle &input) {

    computePhysics(dT, mcr_terrain);
    handleGravityHang();
    handleHatred();
    // handleGravityHang();
}
