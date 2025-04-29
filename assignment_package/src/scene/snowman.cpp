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
    : EntityPhysics(pos, terrain, height, index, QString("Snowman")), m_pauseTime(0.f)
{
    m_wanderTime = 0.f;
    m_index = index;
    m_speed = 0.00005;
    m_jumpTimerLimit =10.f;
    m_hatredSpeed = 0.001f;
}

Snowman::~Snowman(){}

void Snowman::ai(float dT) {
    // m_acceleration += m_forward * m_speed * 0.01f;
    // std::cout << "x : " << m_velocity.x << " y: "<< m_velocity.y << " z: " << m_velocity.z << "\n";
    pathFinder(dT);
}

void Snowman::pathFinder(float dT) {
    // Update timers
    m_wanderTime -= dT;
    m_pauseTime -= dT;

    if (m_pauseTime > 0.0f) {
        // If pausing, don't move horizontally
        m_acceleration = glm::vec3(0.f, 0.f, 0.f);
    } else {
        if (m_wanderTime <= 0.0f) {
            // Finished moving for a while -> Pick a new direction
            float maxAngleChange = glm::radians(30.f); // up to 30 degrees turn
            float randomAngle = (static_cast<float>(rand()) / RAND_MAX * 2.0f - 1.0f) * maxAngleChange;

            float cosAngle = cos(randomAngle);
            float sinAngle = sin(randomAngle);
            glm::vec3 newForward;
            newForward.x = m_forward.x * cosAngle - m_forward.z * sinAngle;
            newForward.z = m_forward.x * sinAngle + m_forward.z * cosAngle;
            newForward.y = 0.f;
            m_forward = glm::normalize(newForward);

            // Reset wander timer
            float minMoveTime = 50.0f;
            float maxMoveTime = 75.f;
            m_wanderTime = minMoveTime + static_cast<float>(rand()) / RAND_MAX * (maxMoveTime - minMoveTime);

            // Set a pause
            float minPauseTime = 50.0f;
            float maxPauseTime = 75.0f;
            m_pauseTime = minPauseTime + static_cast<float>(rand()) / RAND_MAX * (maxPauseTime - minPauseTime);
        }

        // Set horizontal acceleration when not pausing
        glm::vec3 horizontalAccel = m_forward * m_speed;
        m_acceleration.x = horizontalAccel.x;
        m_acceleration.z = horizontalAccel.z;
    }

}

void Snowman::tick(float dT, InputBundle &input) {
    computePhysics(dT, mcr_terrain);
    handleJump(dT);
    handleGravityHang();
    ai(dT);
    handleHatred();
}

void Snowman::handleJump(float dT) {
    if (m_jumping) {
        if (m_jumpTimer < m_jumpTimerLimit) {
            m_acceleration.y += 0.0002f; // Jump strength
            m_jumpTimer += dT;
        } else {
            // Timer limit reached — end the jump even if space is held
            m_jumping = false;
        }
    }
}

// void Snowman::handleCollisions(glm::vec3& proposedMove, Terrain &terrain) {
//     glm::vec3 out_blockHit;

//     int size = static_cast<int>(m_collPts.size());
//     float minDistX = INFINITY;
//     float minDistY = INFINITY;
//     float minDistZ = INFINITY;
//     glm::ivec3 faceNormal(0);

//     // Track if we are in water or lava for drag effect
//     bool inWater = false;
//     bool inLava = false;

//     // Check X direction
//     for (int i = 0; i < size; i++) {
//         glm::vec3 ptsPos = m_collPts[i] + m_position;
//         bool collX = false;
//         float currDist;

//         if (proposedMove.x != 0) {
//             collX = gridMarch(ptsPos, glm::vec3(proposedMove.x, 0, 0),
//                               terrain, &currDist, &out_blockHit, &faceNormal);

//             BlockType currBlock = terrain.getGlobalBlockAt(out_blockHit);
//             if (currBlock == LAVA) {
//                 m_inBlock = currBlock;
//                 inLava = true;
//                 break;
//             } else if (currBlock == WATER) {
//                 inWater = true;
//                 continue;  // Allow movement through water
//             } else if (collX && currDist < minDistX) {
//                 minDistX = currDist;
//             }
//         }
//     }

//     m_onGround = false;

//     // Check Y direction
//     for (int i = 0; i < size; i++) {
//         glm::vec3 ptsPos = m_collPts[i] + m_position;
//         float currDist;
//         if (proposedMove.y != 0) {
//             bool feetY = gridMarch(ptsPos, glm::vec3(0, proposedMove.y, 0), terrain, &currDist, &out_blockHit, &faceNormal);
//             BlockType currBlock = terrain.getGlobalBlockAt(out_blockHit);
//             if (currBlock == LAVA) {
//                 m_inBlock = currBlock;
//                 inLava = true;
//                 break;
//             } else if (currBlock == WATER) {
//                 inWater = true;
//                 continue;  // No collision with water
//             } else if (feetY && currDist < minDistY) {
//                 minDistY = currDist;
//                 if (proposedMove.y < 0) {
//                     // m_jumping = false;
//                     // m_onGround = true;
//                 }
//             }
//         }
//     }

//     // Check Z direction
//     for (int i = 0; i < size; i++) {
//         glm::vec3 ptsPos = m_collPts[i] + m_position;
//         bool collZ = false;
//         float currDist;
//         if (proposedMove.z != 0) {
//             collZ = gridMarch(ptsPos, glm::vec3(0, 0, proposedMove.z),
//                               terrain, &currDist, &out_blockHit, &faceNormal);
//             BlockType currBlock = terrain.getGlobalBlockAt(out_blockHit);
//             if (currBlock == LAVA) {
//                 m_inBlock = currBlock;
//                 inLava = true;
//                 break;
//             } else if (currBlock == WATER) {
//                 inWater = true;
//                 continue;
//             } else if (currBlock != EMPTY) {
//                 mcr_terrain.setGlobalBlockAt(out_blockHit.x, out_blockHit.y, out_blockHit.z, EMPTY);
//                 // destory block
//             } else if (collZ && currDist < minDistZ) {
//                 // m_jumping = true;
//                 // m_jumpTimer = 0.f;
//                 minDistZ = currDist;
//             }
//         }
//     }

//     // Set inBlock based on last terrain status
//     if (inLava) {
//         m_inBlock = LAVA;
//     } else if (inWater) {
//         m_inBlock = WATER;
//     } else {
//         m_inBlock = EMPTY;
//     }

//     // Apply drag if in water
//     float waterDrag = 0.4f;
//     if (inWater || inLava) {
//         proposedMove *= waterDrag;
//     }

//     float epsilon = 0.0001f;

//     // Apply allowed movement
//     glm::vec3 dir;
//     if (proposedMove.x != 0.f) {
//         float moveX = glm::min(glm::abs(proposedMove.x), minDistX - epsilon);
//         dir = glm::vec3(glm::sign(proposedMove.x) * moveX, 0.f, 0.f);
//         moveAlongVector(dir);
//     }

//     if (proposedMove.y != 0.f) {
//         float moveY = glm::min(glm::abs(proposedMove.y), minDistY - epsilon);
//         dir = glm::vec3(0.f, glm::sign(proposedMove.y) * moveY, 0.f);
//         moveAlongVector(dir);
//     }

//     if (proposedMove.z != 0.f) {
//         float moveZ = glm::min(glm::abs(proposedMove.z), minDistZ - epsilon);
//         dir = glm::vec3(0.f, 0.f, glm::sign(proposedMove.z) * moveZ);
//         moveAlongVector(dir);
//     }
// }
