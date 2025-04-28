#include "player.h"
#include <QString>
#include <algorithm>
#include <iostream>
#include "entityphysics.h"
#include "snail.h"
#include "chunk.h"
#include <queue>

// constructors
Snail::Snail(glm::vec3 pos, Terrain &terrain, const Player &player, OpenGLContext* context)
    : EntityPhysics(pos, terrain, context), mcr_player(player)
{
    m_name = QString("snail");
    createCollPts();
    createVBOdata();
}

void Snail::createCollPts() {
    m_collPts.clear();

    float playerSize = 0.5f; // Half width/depth
    // float height = 1.0f;

    // Bottom and top quad (Y = 0 and Y = 1)
    for (int i = 0; i < 2; i++) {
        float y = static_cast<float>(i);
        if (i > 0) y -= 0.01f;  // Slight offset to avoid overlapping

        m_collPts.push_back(glm::vec3(-playerSize, y, -playerSize));                       // Bottom-left corner
        m_collPts.push_back(glm::vec3(-playerSize, y, playerSize));           // Bottom-right
        m_collPts.push_back(glm::vec3(playerSize, y, playerSize));              // Top-right
        m_collPts.push_back(glm::vec3(playerSize, y, -playerSize));           // Top-left
    }
}

Snail::~Snail()
{}

void Snail::ai() {
    pathFinder();
}

void Snail::pathFinder() {
    glm::vec3 dir = mcr_player.mcr_position - mcr_position;
    float dist = glm::length(dir);
    if (dist > 1.0f) {
        glm::vec3 moveDir = glm::normalize(dir);
        m_acceleration += moveDir * m_speed;
    } else {
        m_acceleration = glm::vec3(0.0f);
        m_velocity = glm::vec3(0.f);
    }

    // A* search

}

void Snail::aStarSearch() {
    // each node is a block
    std::priority_queue<Node> discovered;

    // add starting position to discovered
    // discovered.push(Node(mcr_position));

    std::vector<Node> cameFrom;
    std::vector<float> cost;
    std::vector<float> heuristicCost;

    while (!discovered.empty()) {
        Node n = discovered.top();
        // discovered.pop();

        // check if n's coordinates = player's coordinates
        if (mcr_player.mcr_position == n.coord) {
            // backtrack
        }

        // for each neighbor of current
        //     // d(current,neighbor) is the weight of the edge from current to neighbor
        //     // tentative_gScore is the distance from start to the neighbor through current
        //     tentative_gScore := gScore[current] + d(current, neighbor)
        //     if tentative_gScore < gScore[neighbor]
        //         // This path to neighbor is better than any previous one. Record it!
        //         cameFrom[neighbor] := current
        //         gScore[neighbor] := tentative_gScore
        //         fScore[neighbor] := tentative_gScore + h(neighbor)
        //         if neighbor not in openSet
        //             openSet.add(neighbor)
    }
}

// tick
void Snail::tick(float dT, InputBundle &input) {
    // m_acceleration = glm::vec3(0);
    // m_acceleration += -0.01;
    // m_acceleration.x *= m_speed;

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
                if (proposedMove.y < 0){
                    m_jumping = false;
                    m_onGround = true;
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
            }  else if (collZ && currDist < minDistZ) {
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
    if (proposedMove.x != 0.f) {
        float moveX = glm::min(glm::abs(proposedMove.x), minDistX - epsilon);
        moveAlongVector(glm::vec3(glm::sign(proposedMove.x) * moveX, 0.f, 0.f));
    }

    if (proposedMove.y != 0.f) {
        float moveY = glm::min(glm::abs(proposedMove.y), minDistY - epsilon);
        moveAlongVector(glm::vec3(0.f, glm::sign(proposedMove.y) * moveY, 0.f));
    }

    if (proposedMove.z != 0.f) {
        float moveZ = glm::min(glm::abs(proposedMove.z), minDistZ - epsilon);
        moveAlongVector(glm::vec3(0.f, 0.f, glm::sign(proposedMove.z) * moveZ));
    }
}


glm::vec2 Snail::getUVStartCoord(const Direction dir, const size_t layer) const {
    const float UV_TILE_SIZE = 1.f/16.f;
    if (dir == YPOS || dir == ZNEG) {
        return glm::vec2(8, 1) * UV_TILE_SIZE;
    } else if (dir == YNEG){
        return glm::vec2(7, 1) * UV_TILE_SIZE;
    } else if (dir == ZPOS) {
        return glm::vec2(8, 2) * UV_TILE_SIZE;
    } else if (dir ==XPOS || dir == XNEG) {
        return glm::vec2(7, 2) * UV_TILE_SIZE;
    }

}
