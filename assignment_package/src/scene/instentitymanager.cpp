#include "player.h"
#include <QString>
#include <algorithm>
#include <iostream>
#include "entityphysics.h"
#include "snail.h"
#include "tree.h"
#include "snowman.h"
#include "instentitymanager.h"
#define uPtr std::unique_ptr
#define mkU std::make_unique


// villager struct keep track of movement and rotation
// static draw function pass in data

// strcuture
// use static class. one list of vector 3s for position and float for rotation

// constructors
InstEntityManager::InstEntityManager(std::vector<glm::vec3> positions, Terrain &terrain, const QString name,Player& player, OpenGLContext* context)
    : InstancedDrawable(context), m_name(name), m_offsets(positions), m_rotations(std::vector<float>(m_offsets.size(), 0.f))
{
    int index = 0;
    for (auto& pos: positions) {
        if (m_name == "Snail") {
            m_entities.push_back(mkU<Snail>(pos, terrain, player, 1, index));
            index++;
        } else if (m_name == "Snowman") {
            m_entities.push_back(mkU<Snowman>(pos, terrain, 2, index));
            index++;
        }  else if (m_name == "Tree") {
            m_entities.push_back(mkU<Tree>(pos, terrain, 3, index));
            index++;
        }
    }

    m_collPts = m_entities[0]->getCollPts();
    m_numInstances = m_entities.size();

    // createCollPts(height);
    createVBOdata();

    // if (!mesh_created) {

    //     createCollPts();
    //     createVBOdata();
    // }
    // static_offsets.push_back(m_position);
    // static_rotation.push_back(0.f);
    // index = static_offsets.size() - 1;

    // bindStaticBuffers(std::vector<glm::vec4>* posCol, std::vector<GLuint>* idx);
}

// void InstEntityManager::createCollPts(const int height) {
//     m_collPts.clear();

//     float playerSize = 0.4f; // Half width/depth
//     // float height = 1.0f;

//     // Bottom and top quad (Y = 0 and Y = 1)
//     for (int i = 0; i < height; i++) {
//         float y = static_cast<float>(i);
//         if (i > 0) y -= 0.01f;  // Slight offset to avoid overlapping

//         m_collPts.push_back(glm::vec3(-playerSize, y, -playerSize));                       // Bottom-left corner
//         m_collPts.push_back(glm::vec3(-playerSize, y, playerSize));           // Bottom-right
//         m_collPts.push_back(glm::vec3(playerSize, y, playerSize));              // Top-right
//         m_collPts.push_back(glm::vec3(playerSize, y, -playerSize));           // Top-left
//     }
// }

InstEntityManager::~InstEntityManager()
{}

// tick
void InstEntityManager::tick(float dT, InputBundle &input) {
    for (auto& entity : m_entities) {
        int index = entity->getIndex();
        // glm::vec3 oldF = entity->getForwardVector();  // Get the forward vector from last frame (or tick)

        // Update the entity's state
        entity->tick(dT, input);

        // After ticking, update the position and rotation
        m_offsets[index] = entity->getPosition();

        // Get the current forward vector and calculate the new rotation
        glm::vec3 newF = entity->getForwardVector();  // Get the new forward vector after the tick
        m_rotations[index] = entity->getRotation(newF); // Update the rotation with the angle between old and new forward vectors
    }
}

void InstEntityManager::bindStaticBuffers(std::vector<glm::vec4>* posCol, std::vector<GLuint>* idx) {
    mp_context->glGenBuffers(1, &m_mesh_vbo);
    mp_context->glBindBuffer(GL_ARRAY_BUFFER, m_mesh_vbo);
    mp_context->glBufferData(GL_ARRAY_BUFFER, posCol->size() * sizeof(glm::vec4), posCol->data(), GL_STATIC_DRAW);

    mp_context->glGenBuffers(1, &m_mesh_idx);
    mp_context->glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_mesh_idx);
    mp_context->glBufferData(GL_ELEMENT_ARRAY_BUFFER, idx->size() * sizeof(GLuint), idx->data(), GL_STATIC_DRAW);

    m_mesh_idx_count = idx->size();
}

// static functiomn
void InstEntityManager::createInstancedVBOdata(std::vector<glm::vec3> &offsets, std::vector<glm::vec3> &uvs) {

    // The offset is your world position

    generateBuffer(INSTANCED_OFFSET);
    bindBuffer(INSTANCED_OFFSET);
    mp_context->glBufferData(GL_ARRAY_BUFFER, offsets.size() * sizeof(glm::vec3), offsets.data(), GL_STATIC_DRAW);
}

// static function
void InstEntityManager::draw(ShaderProgram* shader) {
    // mp_context->glBindBuffer(GL_ARRAY_BUFFER, static_mesh_vbo);
    // mp_context->glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, static_mesh_idx);

    // shader->setUnifVec3("", );
    // Tell OpenGL how to read position, normal, UVs, etc
    std::vector<glm::vec3> uvs = {};
    createInstancedVBOdata(m_offsets, uvs);
    shader->drawInstanced(*this);
}

GLuint InstEntityManager::buildFaceHelper(std::array<glm::vec3, 4>& verts, std::vector<glm::vec4>* posCol, std::vector<GLuint>* idx, GLuint minVert, size_t layer, Direction dir) {
    float UV_TILE_SIZE = 1.f / 16.f;
    std::array<glm::vec2, 4> uvOffsets = {

    glm::vec2(UV_TILE_SIZE, 0),
        glm::vec2(UV_TILE_SIZE, UV_TILE_SIZE),
        glm::vec2(0, UV_TILE_SIZE),
        glm::vec2(0, 0)
};

if (m_name=="Snail" && dir == XNEG) {
    uvOffsets = {
        glm::vec2(0, 0),
        glm::vec2(0, UV_TILE_SIZE),
        glm::vec2(UV_TILE_SIZE, UV_TILE_SIZE),
        glm::vec2(UV_TILE_SIZE, 0)


    };
}

glm::vec3 normal = glm::normalize(glm::cross(verts[1] - verts[0], verts[2] - verts[0]));
for (int i = 0; i < 4; ++i) {
    posCol->push_back(glm::vec4(verts[i], 1.0f));            // position
    posCol->push_back(glm::vec4(uvOffsets[i] + getUVStartCoord(dir, layer) , 0, 0));                // UV
    posCol->push_back(glm::vec4(normal, 0));                         // normal
}

// Two triangles: 0-1-2 and 0-2-3
idx->push_back(minVert + 0);
idx->push_back(minVert + 1);
idx->push_back(minVert + 2);

idx->push_back(minVert + 0);
idx->push_back(minVert + 2);
idx->push_back(minVert + 3);
minVert += 4;

return minVert;
}

GLuint InstEntityManager::buildSideFaceVBO(std::vector<glm::vec4>* posCol, std::vector<GLuint>* idx, GLuint minVert, size_t currVert, size_t layer, Direction dir) {
    size_t startVert = layer * 4;
    size_t nextVert = (currVert == 3) ? 0: currVert + 1;
    std::array<glm::vec3, 4> verts = {m_collPts[currVert + startVert],
                                      m_collPts[currVert + startVert + 4],
                                      m_collPts[nextVert + startVert + 4 ],
                                      m_collPts[nextVert + startVert]};

    return buildFaceHelper(verts, posCol, idx, minVert, layer, dir);

}

GLuint InstEntityManager::buildHorzFaceVBO(std::vector<glm::vec4>* posCol, std::vector<GLuint>* idx, GLuint minVert, size_t layer, Direction dir) {
    size_t startVert = layer * 4;
    std::array<glm::vec3, 4> verts = {m_collPts[startVert],
                                      m_collPts[startVert + 1],
                                      m_collPts[startVert + 2],
                                      m_collPts[startVert + 3]};
    return buildFaceHelper(verts, posCol, idx, minVert, layer, dir);
}

void InstEntityManager::createVBOdataHelper(std::vector<glm::vec4>* posCol, std::vector<GLuint>* idx) {
    GLuint minVert = 0;

    std::array<Direction, 4> dirs = {XNEG,
                                     ZPOS,
                                     XPOS,
                                     ZNEG};


    // per layer
    for (size_t layer = 0; layer < m_collPts.size() / 4 - 1; layer ++) {
        // draw bottom
        if (layer == 0) {
            minVert = buildHorzFaceVBO(posCol, idx, minVert, layer, YNEG);
        }

        // draw sides
        for (size_t currVert = 0; currVert < 4; currVert++) {
            Direction dir  = dirs[currVert];
            minVert = buildSideFaceVBO(posCol, idx, minVert, currVert, layer, dir);
        }
    }

    // draw top
    size_t layer = m_collPts.size() / 4 - 1;

    minVert = buildHorzFaceVBO(posCol, idx, minVert, layer, YPOS);
}


void InstEntityManager::createVBOdata() {
    std::vector<glm::vec4> posColOpaque;
    std::vector<GLuint> idxOpaque;
    // std::vector<glm::vec4> posColTrans;
    // std::vector<GLuint> idxTrans;

    createVBOdataHelper(&posColOpaque, &idxOpaque);
    bindStaticBuffers(&posColOpaque, &idxOpaque);
    // createVBOdataHelper(&posColTrans, &idxTrans);
    buffer(posColOpaque, idxOpaque, true);
    // buffer(posColOpaque, idxTrans, false);

}

void InstEntityManager::buffer(std::vector<glm::vec4> &posCol, std::vector<GLuint> &idx, bool isOpaque) {

    // indices
    BufferType bufIdx = isOpaque ? INDEX_OPAQUE: INDEX_TRANS;
    // BufferType bufIdx = INDEX;
    generateBuffer(bufIdx);
    mp_context->printGLErrorLog();
    bindBuffer(bufIdx);
    mp_context->printGLErrorLog();
    mp_context->glBufferData(GL_ELEMENT_ARRAY_BUFFER, idx.size() * sizeof(GLuint), idx.data(), GL_STATIC_DRAW);
    mp_context->printGLErrorLog();

    indexCounts[bufIdx] = idx.size();

    BufferType bufInter = isOpaque ? INTERLEAVED_OPAQUE: INTERLEAVED_TRANS;

    // interleaved VBOs
    generateBuffer(bufInter);
    mp_context->printGLErrorLog();
    bindBuffer(bufInter);
    mp_context->printGLErrorLog();
    mp_context->glBufferData(GL_ARRAY_BUFFER, posCol.size() * sizeof(glm::vec4), posCol.data(), GL_STATIC_DRAW);

}

glm::vec2 InstEntityManager::getUVStartCoord(const Direction dir, const size_t layer) const {
    const float UV_TILE_SIZE = 1.f/16.f;
    if (m_name == "Snail") {
        if (dir == YPOS || dir == ZNEG) {
            return glm::vec2(8, 1) * UV_TILE_SIZE;
        } else if (dir == YNEG){
            return glm::vec2(7, 1) * UV_TILE_SIZE;
        } else if (dir == ZPOS) {
            return glm::vec2(8, 2) * UV_TILE_SIZE;
        } else if (dir ==XPOS || dir == XNEG) {
            return glm::vec2(7, 2) * UV_TILE_SIZE;
        }
    } else if (m_name == "Snowman") {
        if (layer < m_collPts.size() / 4 - 1) {
            return glm::vec2(2, 11) * UV_TILE_SIZE;
        } else if (dir == ZNEG || dir == XPOS || dir == XNEG || dir == YNEG) {
            return glm::vec2(6, 8) * UV_TILE_SIZE;
        } else if (dir == ZPOS) {
            return glm::vec2(7, 8) * UV_TILE_SIZE;
        } else {
            return glm::vec2(6, 9) * UV_TILE_SIZE;
        }
    } else if (m_name == "Tree") {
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

}
