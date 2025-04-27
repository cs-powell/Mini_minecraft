#include "player.h"
#include <QString>
#include <algorithm>
#include <iostream>
#include "entityphysics.h"
#include "tree.h"
#include "chunk.h"

// constructors
Tree::Tree(glm::vec3 pos, Terrain &terrain, OpenGLContext* context)
    : EntityPhysics(pos, terrain, context)
{
    m_name = QString("tree");
    createCollPts();
    createVBOdata();
}

void Tree::createCollPts() {
    m_collPts.clear();

    float playerSize = 0.4f; // Half width/depth
    // float height = 1.0f;

    // Bottom and top quad (Y = 0 and Y = 1)
    for (int i = 0; i < 4; i++) {
        float y = static_cast<float>(i);
        if (i > 0) y -= 0.01f;  // Slight offset to avoid overlapping

        m_collPts.push_back(glm::vec3(-playerSize, y, -playerSize));                       // Bottom-left corner
        m_collPts.push_back(glm::vec3(-playerSize, y, playerSize));           // Bottom-right
        m_collPts.push_back(glm::vec3(playerSize, y, playerSize));              // Top-right
        m_collPts.push_back(glm::vec3(playerSize, y, -playerSize));           // Top-left
    }
}

Tree::~Tree()
{}


// tick
void Tree::tick(float dT, InputBundle &input) {

    computePhysics(dT, mcr_terrain);
    handleHatred();
    handleGravityHang();
}

glm::vec2 Tree::getUVStartCoord(const Direction dir, const size_t layer) const {
    const float UV_TILE_SIZE = 1.f/16.f;
    size_t topLayer = m_collPts.size() / 4 - 2;
    bool belowTopLayer = (layer < topLayer);
    if (!belowTopLayer) {
        return glm::vec2(4, 12) * UV_TILE_SIZE;
    }else if ((dir == YNEG || dir==YPOS) && belowTopLayer){
        return glm::vec2(5, 14) * UV_TILE_SIZE;
    } else if (belowTopLayer) {
        return glm::vec2(4, 14) * UV_TILE_SIZE;
    }

}
