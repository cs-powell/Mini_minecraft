#include "player.h"
#include <QString>
#include <algorithm>
#include <iostream>
#include "entityphysics.h"
#include "snail.h"
#include "chunk.h"

// villager struct keep track of movement and rotation
// static draw function pass in data

// strcuture
// use static class. one list of vector 3s for position and float for rotation

// constructors
Snail::Snail(glm::vec3 pos, Terrain &terrain, const Player &player, int height, int index)
    : EntityPhysics(pos, terrain, height, index, QString("Snail")), mcr_player(player)
{
    m_speed = 0.00001f;
}

    Snail::~Snail(){}

void Snail::ai() {
    pathFinder();
}

void Snail::pathFinder() {
    glm::vec3 dir = mcr_player.mcr_position - mcr_position;
    float dist = glm::length(dir);

    if (dist > 1.0f) {
        glm::vec3 moveDir = glm::normalize(dir);

        // Calculate angle to rotate the snail to face the player
        glm::vec3 currentForward = glm::normalize(m_forward); // Snail's current forward vector
        float dotProd = glm::dot(currentForward, moveDir);
        dotProd = glm::clamp(dotProd, -1.0f, 1.0f); // Clamp to avoid acos domain errors
        float angle = acos(dotProd); // Angle in radians

        // Convert angle to degrees for rotateOnForwardLocal
        float angleInDegrees = glm::degrees(angle);

        // Apply the rotation to the Snail using the player’s forward vector
        rotateOnForwardLocal(angleInDegrees);

        // Set the acceleration to move towards the player
        glm::vec3 accelHoriz = moveDir * m_speed;
        m_acceleration.x = accelHoriz.x;
        // m_acceleration.y stays untouched! (gravity modifies this elsewhere)
        m_acceleration.z = accelHoriz.z;
    } else {
        m_acceleration.x = 0.f;
        m_acceleration.z = 0.f;
    }
}

// tick
void Snail::tick(float dT, InputBundle &input) {
    // m_acceleration = glm::vec3(0);
    // m_acceleration += -0.01;
    // // m_acceleration.x *= m_speed;
    computePhysics(dT, mcr_terrain);
    handleJump(dT);
    handleGravityHang();
    ai();
    handleHatred();
}

void Snail::handleCollisions(glm::vec3& proposedMove, Terrain &terrain) {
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
                // mcr_terrain.setGlobalBlockAt(out_blockHit.x, out_blockHit.y, out_blockHit.z, EMPTY);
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
            } else if (collZ && currDist < minDistZ) {
                std::cout << "hit wall\n";
                // mcr_terrain.setGlobalBlockAt(out_blockHit.x, out_blockHit.y, out_blockHit.z, EMPTY);
                // terrain.setGlobalBlockAt()
                m_jumping = true;
                m_jumpTimer = 0.f;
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
