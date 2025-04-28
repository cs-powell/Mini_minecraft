#include "player.h"
#include <QString>
#include <algorithm>
#include <iostream>
#include "entityphysics.h"
#include "snowman.h"
#include "chunk.h"

// villager struct keep track of movement and rotation
// static draw function pass in data

// strcuture
// use static class. one list of vector 3s for position and float for rotation

// constructors
Snowman::Snowman(glm::vec3 pos, Terrain &terrain, int height, int index)
    : EntityPhysics(pos, terrain, height, index, QString("Snowman"))
{
    m_wanderTime = 0.f;
    m_index = index;
    m_speed = 0.00007f;
}

Snowman::~Snowman(){}

void Snowman::ai(float dT) {
    pathFinder(dT);
}

void Snowman::pathFinder(float dT) {
    m_wanderTime -= dT;

    if (m_wanderTime <= 0.0f) {
        // Pick a new random direction
        float angle = rand() * 2.0f * M_PI;
        glm::vec3 randomAccel = glm::vec3(cos(angle), 0.0f, sin(angle)) * m_speed;
        m_acceleration += randomAccel;

        // Reset timer
        m_wanderTime = rand() * 3.f;
    }
}

void Snowman::tick(float dT, InputBundle &input) {
    computePhysics(dT, mcr_terrain);
    handleJump(dT);
    handleGravityHang();
    ai(dT);
    handleHatred();
}

void Snowman::handleCollisions(glm::vec3& proposedMove, Terrain &terrain) {
    glm::vec3 out_blockHit;

    int size = static_cast<int>(m_collPts.size());
    float minDistX = INFINITY;
    float minDistY = INFINITY;
    float minDistZ = INFINITY;
    glm::ivec3 faceNormal(0);

    // Track if we are in water or lava for drag effect
    bool inWater = false;
    bool inLava = false;

    // Check X direction
    for (int i = 0; i < size; i++) {
        glm::vec3 ptsPos = m_collPts[i] + m_position;
        bool collX = false;
        float currDist;

        if (proposedMove.x != 0) {
            collX = gridMarch(ptsPos, glm::vec3(proposedMove.x, 0, 0),
                              terrain, &currDist, &out_blockHit, &faceNormal);

            BlockType currBlock = terrain.getGlobalBlockAt(out_blockHit);
            if (currBlock == LAVA) {
                m_inBlock = currBlock;
                inLava = true;
                break;
            } else if (currBlock == WATER) {
                inWater = true;
                continue;  // Allow movement through water
            } else if (collX && currDist < minDistX) {
                minDistX = currDist;
            }
        }
    }

    m_onGround = false;

    // Check Y direction
    for (int i = 0; i < size; i++) {
        glm::vec3 ptsPos = m_collPts[i] + m_position;
        float currDist;
        if (proposedMove.y != 0) {
            bool feetY = gridMarch(ptsPos, glm::vec3(0, proposedMove.y, 0), terrain, &currDist, &out_blockHit, &faceNormal);
            BlockType currBlock = terrain.getGlobalBlockAt(out_blockHit);
            if (currBlock == LAVA) {
                m_inBlock = currBlock;
                inLava = true;
                break;
            } else if (currBlock == WATER) {
                inWater = true;
                continue;  // No collision with water
            } else if (feetY && currDist < minDistY) {
                minDistY = currDist;
                if (proposedMove.y < 0) {
                    // m_jumping = false;
                    // m_onGround = true;
                }
            }
        }
    }

    // Check Z direction
    for (int i = 0; i < size; i++) {
        glm::vec3 ptsPos = m_collPts[i] + m_position;
        bool collZ = false;
        float currDist;
        if (proposedMove.z != 0) {
            collZ = gridMarch(ptsPos, glm::vec3(0, 0, proposedMove.z),
                              terrain, &currDist, &out_blockHit, &faceNormal);
            BlockType currBlock = terrain.getGlobalBlockAt(out_blockHit);
            if (currBlock == LAVA) {
                m_inBlock = currBlock;
                inLava = true;
                break;
            } else if (currBlock == WATER) {
                inWater = true;
                continue;
            } else if (currBlock != EMPTY) {
                mcr_terrain.setGlobalBlockAt(out_blockHit.x, out_blockHit.y, out_blockHit.z, EMPTY);
                // destory block
            } else if (collZ && currDist < minDistZ) {
                // m_jumping = true;
                // m_jumpTimer = 0.f;
                minDistZ = currDist;
            }
        }
    }

    // Set inBlock based on last terrain status
    if (inLava) {
        m_inBlock = LAVA;
    } else if (inWater) {
        m_inBlock = WATER;
    } else {
        m_inBlock = EMPTY;
    }

    // Apply drag if in water
    float waterDrag = 0.4f;
    if (inWater || inLava) {
        proposedMove *= waterDrag;
    }

    float epsilon = 0.0001f;

    // Apply allowed movement
    glm::vec3 dir;
    if (proposedMove.x != 0.f) {
        float moveX = glm::min(glm::abs(proposedMove.x), minDistX - epsilon);
        dir = glm::vec3(glm::sign(proposedMove.x) * moveX, 0.f, 0.f);
        moveAlongVector(dir);
    }

    if (proposedMove.y != 0.f) {
        float moveY = glm::min(glm::abs(proposedMove.y), minDistY - epsilon);
        dir = glm::vec3(0.f, glm::sign(proposedMove.y) * moveY, 0.f);
        moveAlongVector(dir);
    }

    if (proposedMove.z != 0.f) {
        float moveZ = glm::min(glm::abs(proposedMove.z), minDistZ - epsilon);
        dir = glm::vec3(0.f, 0.f, glm::sign(proposedMove.z) * moveZ);
        moveAlongVector(dir);
    }
}
