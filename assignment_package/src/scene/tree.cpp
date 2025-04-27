#include "player.h"
#include <QString>
#include <algorithm>
#include <iostream>
#include "entityphysics.h"
#include "tree.h"
#include "chunk.h"


GLuint Tree::static_mesh_vbo = 0;
GLuint Tree::static_mesh_idx = 0;
int Tree::static_mesh_index_count = 0;
bool Tree::mesh_created = false;
int Tree::m_instanceCount = 0;

// constructors
Tree::Tree(glm::vec3 pos, Terrain &terrain, OpenGLContext* context)
    : EntityPhysicsInst(pos, terrain, context)
{
    m_name = QString("Tree");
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

void Tree::bindStaticBuffers(std::vector<glm::vec4>* posCol, std::vector<GLuint>* idx) {
    mp_context->glGenBuffers(1, &static_mesh_vbo);
    mp_context->glBindBuffer(GL_ARRAY_BUFFER, static_mesh_vbo);
    mp_context->glBufferData(GL_ARRAY_BUFFER, posCol->size() * sizeof(glm::vec4), posCol->data(), GL_STATIC_DRAW);

    mp_context->glGenBuffers(1, &static_mesh_idx);
    mp_context->glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, static_mesh_idx);
    mp_context->glBufferData(GL_ELEMENT_ARRAY_BUFFER, idx->size() * sizeof(GLuint), idx->data(), GL_STATIC_DRAW);

    static_mesh_index_count = idx->size();
    mesh_created = true;
}
void Tree::createInstancedVBOdata(std::vector<glm::vec3> &offsets, std::vector<glm::vec3> &uvs) {

    // The offset is your world position
    offsets.push_back(m_position);

    generateBuffer(INSTANCED_OFFSET);
    bindBuffer(INSTANCED_OFFSET);
    mp_context->glBufferData(GL_ARRAY_BUFFER, offsets.size() * sizeof(glm::vec4), offsets.data(), GL_STATIC_DRAW);

    m_instanceCount = offsets.size();
}

void Tree::draw(ShaderProgram* shader) {
    mp_context->glBindBuffer(GL_ARRAY_BUFFER, static_mesh_vbo);
    mp_context->glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, static_mesh_idx);

    // Tell OpenGL how to read position, normal, UVs, etc
    shader->drawInstanced(*this);
}
