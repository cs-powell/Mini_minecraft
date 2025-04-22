#include "player.h"
#include <QString>
#include <algorithm>
#include <iostream>

// constructors
Player::Player(glm::vec3 pos, const Terrain &terrain)
    : Entity(pos), m_velocity(0,0,0), m_acceleration(0,0,0),
    m_speed(0.0003f), m_drag(0.015f),
    m_jumping(false),m_jumpTimer(0.f), m_jumpTimerLimit(50.f), m_minJumpTime(25.f),
    m_inHangTime(false), m_hangTimer(0.f), m_hangDuration(100.f),
    m_flight(true), m_camera(pos + glm::vec3(0, 1.5f, 0)), mcr_terrain(terrain), mcr_camera(m_camera)
{
    float playerSize = 0.38f;
    for (int i = 0; i < 3; i++) {
        float y = static_cast<float>(i);
        if (i > 0) {
            y -= 0.01f;
        }
        m_collPts.push_back(glm::vec3(-playerSize, y, -playerSize));
        m_collPts.push_back(glm::vec3(playerSize, y, -playerSize));
        m_collPts.push_back(glm::vec3(-playerSize, y, playerSize));
        m_collPts.push_back(glm::vec3(playerSize, y, playerSize));
    }
}

Player::~Player()
{}

void Player::setInBlock() {
    // switch(m_inBlock) {
    //     case WATER:
    //     // std::cout<<"water\n";
    //         m_drag = 0.05;
    //         // m_jumping = false;
    //         break;
    //     case LAVA:
    //         m_drag = 0.05;
    //         // m_jumping = false;
    //         break;
    //     default:
    //         m_drag = 0.015f;
    //         // m_jumping = false;
    //         break;

    // }
}

// helpers
// handle physics
void Player::computePhysics(float dT, const Terrain &terrain) {
    m_velocity += (m_acceleration * dT);
    // m_velocity *= (1.0f - m_drag * dT); // Apply drag
    m_velocity *= expf(-m_drag * dT); // Apply drag

    float length = glm::length(m_velocity);
    if (length > 50) {
        glm::vec3 m_vel_dir = glm::normalize(m_velocity);
        m_velocity = m_vel_dir * glm::min(length, 50.f);
    }

    // Proposed movement
    glm::vec3 proposedMove = m_velocity * dT;

    if (m_flight) {
        moveAlongVector(proposedMove);
        return;
    }

    handleHangTimer(dT);
    handleCollisions(proposedMove, dT, terrain);
}

void Player::handleGravityHang() {
    if (!m_inHangTime && !m_onGround) {
        m_acceleration += m_gravity;
    } else {
        // Slight gravity to prevent perfect float
        m_acceleration += m_gravity * 0.001f;  // much weaker gravity during hang
    }
}

void Player::handleJump(float dT) {
    if (m_jumping) {
        if (m_jumpTimer < m_jumpTimerLimit) {
            m_acceleration.y += 0.0015f; // Jump strength
            m_jumpTimer += dT;
        } else {
            // Timer limit reached — end the jump even if space is held
            m_jumping = false;
        }
    }
}

void Player::handleHangTimer(float dT) {
    if (m_velocity.y > -0.2f && m_velocity.y < 0.08f && m_jumping && !m_onGround && !m_inHangTime) {
        m_inHangTime = true;
        m_hangTimer = 0.f;
    }

    if (m_inHangTime) {
        m_hangTimer += dT;
        if (m_hangTimer >= m_hangDuration) {
            m_inHangTime = false;
        }
    }
}

// void Player::handleCollisions(glm::vec3& proposedMove, float dT, const Terrain &terrain) {
//     glm::vec3 out_blockHit;

//     // collisions
//     int size = static_cast<int>(m_collPts.size());
//     float minDistX = INFINITY;
//     float minDistY = INFINITY;
//     float minDistZ = INFINITY;
//     glm::ivec3 faceNormal(0);
//     for (int i = 0; i < size; i++) {
//         glm::vec3 ptsPos = m_collPts[i] + m_position;
//         bool collX = false;
//         float currDist;

//         if (proposedMove.x != 0) collX = gridMarch(ptsPos, glm::vec3(proposedMove.x, 0, 0),
//                               terrain, &currDist, &out_blockHit, &faceNormal);

//         BlockType currBlock = terrain.getGlobalBlockAt(out_blockHit);
//         if (currBlock == WATER || currBlock == LAVA) {
//             m_inBlock = currBlock;
//             break;
//         } else if (collX && currDist < minDistX) {
//             minDistX = currDist;
//         }
//     }
//     m_onGround = false;
//     for (int i = 0; i < size; i++) {
//         glm::vec3 ptsPos = m_collPts[i] + m_position;
//         float currDist;
//         if (proposedMove.y != 0) {
//             bool feetY = gridMarch(ptsPos, glm::vec3(0, proposedMove.y, 0), terrain, &currDist, &out_blockHit,  &faceNormal);
//             BlockType currBlock = terrain.getGlobalBlockAt(out_blockHit);
//             if (currBlock == WATER || currBlock == LAVA) {
//                 m_inBlock = currBlock;
//                 break;
//             }else if (feetY && currDist < minDistY) {
//                 minDistY = currDist;
//                 m_onGround = true;
//             }
//         }
//     }

//     for (int i = 0; i < size; i++) {
//         glm::vec3 ptsPos = m_collPts[i] + m_position;
//         bool collZ = false;
//         float currDist;
//         if (proposedMove.z != 0) collZ = gridMarch(ptsPos, glm::vec3(0, 0, proposedMove.z),
//                               terrain, &currDist, &out_blockHit, &faceNormal);
//         BlockType currBlock = terrain.getGlobalBlockAt(out_blockHit);
//         if (currBlock == WATER || currBlock == LAVA) {
//             m_inBlock = currBlock;
//             break;
//         } else if (collZ && currDist < minDistZ) {
//             minDistZ = currDist;
//         }
//     }

//     float epsilon = 0.0001f;

//     if (proposedMove.x != 0.f) {
//         float moveX = glm::min(glm::abs(proposedMove.x), minDistX - epsilon);
//         moveAlongVector(glm::vec3(glm::sign(proposedMove.x) * moveX, 0.f, 0.f));
//     }

//     if (proposedMove.y != 0.f) {
//         float moveY = glm::min(glm::abs(proposedMove.y), minDistY - epsilon);
//         moveAlongVector(glm::vec3(0.f, glm::sign(proposedMove.y) * moveY, 0.f));
//     }

//     if (proposedMove.z != 0.f) {
//         float moveZ = glm::min(glm::abs(proposedMove.z), minDistZ - epsilon);
//         moveAlongVector(glm::vec3(0.f, 0.f, glm::sign(proposedMove.z) * moveZ));
//     }

//     setInBlock();
// }

void Player::handleCollisions(glm::vec3& proposedMove, float dT, const Terrain &terrain) {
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
                if (proposedMove.y < 0) m_onGround = true;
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

    setInBlock();
}

// processinputs
void Player::processInputs(InputBundle &inputs, float dT) {
    m_acceleration = glm::vec3(0);
    if (m_flight) {
        inputsFlying(inputs);
    } else {
        inputsGround(inputs, dT);
    }

    // camera
    glm::vec2 pitchYawDegrees = m_camera.processMouseMovement(inputs);
    rotateOnUpGlobal((pitchYawDegrees.y));
    rotateOnRightLocal((pitchYawDegrees.x));
}

void Player::inputsFlying(InputBundle &inputs) {
    if (inputs.wPressed) {
        m_acceleration += m_forward * m_speed;
    }
    if (inputs.sPressed) {
        m_acceleration -= m_forward * m_speed;
    }

    // Left & Right movement (along local right)
    if (inputs.aPressed) {
        m_acceleration -= m_right * m_speed;
    }
    if (inputs.dPressed) {
        m_acceleration += m_right * m_speed;
    }
    if (inputs.qPressed) {
        m_acceleration.y -= m_speed;
    }
    if (inputs.ePressed) {
        m_acceleration.y += m_speed;
    }

}
void Player::inputsGround(InputBundle &inputs, float dT) {
    glm::vec3 proposedAcc = m_acceleration;

    // Forward & Backward movement (along local forward)
    if (inputs.wPressed) {
        proposedAcc += m_forward * m_speed;

    }
    if (inputs.sPressed) {
        proposedAcc -= m_forward * m_speed;
    }

    // Left & Right movement (along local right)
    if (inputs.aPressed) {
        proposedAcc -= m_right * m_speed;
    }
    if (inputs.dPressed) {
        proposedAcc += m_right * m_speed;
    }

    m_acceleration = proposedAcc;
    if (inputs.spacePressed && m_onGround && !m_jumping && !(m_inBlock == WATER || m_inBlock == LAVA)) {
        m_jumping = true;
        m_jumpTimer = 0.f;
    }
    handleJump(dT);

    if (!inputs.spacePressed && m_jumpTimer >= m_minJumpTime) {
        m_jumping = false;
    }

    if (inputs.spacePressed && (m_inBlock == WATER || m_inBlock == LAVA)) {
        m_acceleration.y += 0.0010f;
    }

    handleGravityHang();
}

// publi
// collisions/ray
bool Player::gridMarch(glm::vec3 rayOrigin, glm::vec3 rayDirection, const Terrain &terrain, float *out_dist, glm::vec3 *out_blockHit, glm::ivec3 *out_blockFaceNormal) {
    float maxLen = glm::length(rayDirection); // Farthest we search
    glm::vec3 currCell = glm::vec3(glm::floor(rayOrigin));
    rayDirection = glm::normalize(rayDirection); // Now all t values represent world dist.

    float curr_t = 0.f;
    while(curr_t < maxLen) {
        float min_t = glm::sqrt(3.f);
        float interfaceAxis = -1; // Track axis for which t is smallest
        for(int i = 0; i < 3; ++i) { // Iterate over the three axes
            if(rayDirection[i] != 0) { // Is ray parallel to axis i?
                float offset = glm::max(0.f, glm::sign(rayDirection[i])); // See slide 5
                // If the player is *exactly* on an interface then
                // they'll never move if they're looking in a negative direction
                if(currCell[i] == rayOrigin[i] && offset == 0.f) {
                    offset = -1.f;
                }
                int nextIntercept = currCell[i] + offset;
                float axis_t = (nextIntercept - rayOrigin[i]) / rayDirection[i];
                axis_t = glm::min(axis_t, maxLen); // Clamp to max len to avoid super out of bounds errors
                if(axis_t < min_t) {
                    min_t = axis_t;
                    interfaceAxis = i;
                }
            }
        }

        if(interfaceAxis == -1) {
            //std::cout << "ERROR: interfaceAxis = -1, rayDirection: "<< rayDirection.x << ", " << rayDirection.y << ", " << rayDirection.z << std::endl;
            throw std::out_of_range("interfaceAxis was -1 after the for loop in gridMarch!");
        }
        curr_t += min_t; // min_t is declared in slide 7 algorithm
        rayOrigin += rayDirection * min_t;
        glm::vec3 offset = glm::vec3(0,0,0);
        // Sets it to 0 if sign is +, -1 if sign is -
        offset[interfaceAxis] = glm::min(0.f, glm::sign(rayDirection[interfaceAxis]));
        currCell = glm::vec3(glm::floor(rayOrigin)) + offset;
        // If currCell contains something other than EMPTY, return
        // curr_t
        if (!terrain.hasChunkAt(currCell.x, currCell.z)) {
            // //std::cout << "Out of bounds! No chunk at (" << currCell.x << ", " << currCell.y << ", " << currCell.z << ")\n";
            return false; // Prevents crash
        }
        BlockType cellType = terrain.getGlobalBlockAt(currCell.x, currCell.y, currCell.z);
        if(cellType != EMPTY) {
            *out_blockHit = currCell;
            // //std::cout << "HERE out_blockHit " << out_blockHit->x << " " << out_blockHit->y << " " << out_blockHit->z << "\n";
            *out_dist = glm::min(maxLen, curr_t);
            if (out_blockFaceNormal) {
                glm::ivec3 faceNormal(0);
                faceNormal[interfaceAxis] = -glm::sign(rayDirection[interfaceAxis]);
                *out_blockFaceNormal = faceNormal;
            }
            return true;
        }
    }
    *out_dist = glm::min(maxLen, curr_t);
    //std::cout << *out_dist <<"\n";
    return false;
}

// setters
void Player::setDrag(float drag){
    m_drag = drag;
}
void Player::setSpeed(float speed) {
    m_speed = speed;
}
void Player::toggleFlight() {
    m_flight = !m_flight;
}
void Player::setFlight(bool flight) {
    m_flight = flight;
}
void Player::setCameraWidthHeight(unsigned int w, unsigned int h) {
    m_camera.setWidthHeight(w, h);
}

// getters
glm::vec3 Player::getForwardVector() const{
    return m_forward;
}

// tick
void Player::tick(float dT, InputBundle &input) {
    computePhysics(dT, mcr_terrain);
    processInputs(input, dT);
}




void Player::moveAlongVector(glm::vec3 dir) {
    Entity::moveAlongVector(dir);
    m_camera.moveAlongVector(dir);
}
void Player::moveForwardLocal(float amount) {
    Entity::moveForwardLocal(amount);
    m_camera.moveForwardLocal(amount);
}
void Player::moveRightLocal(float amount) {
    Entity::moveRightLocal(amount);
    m_camera.moveRightLocal(amount);
}
void Player::moveUpLocal(float amount) {
    Entity::moveUpLocal(amount);
    m_camera.moveUpLocal(amount);
}
void Player::moveForwardGlobal(float amount) {
    Entity::moveForwardGlobal(amount);
    m_camera.moveForwardGlobal(amount);
}
void Player::moveRightGlobal(float amount) {
    Entity::moveRightGlobal(amount);
    m_camera.moveRightGlobal(amount);
}
void Player::moveUpGlobal(float amount) {
    Entity::moveUpGlobal(amount);
    m_camera.moveUpGlobal(amount);
}
void Player::rotateOnForwardLocal(float degrees) {
    Entity::rotateOnForwardLocal(degrees);
    m_camera.rotateOnForwardLocal(degrees);
}
void Player::rotateOnRightLocal(float degrees) {
    Entity::rotateOnRightLocal(degrees);
    m_camera.rotateOnRightLocal(degrees);
}
void Player::rotateOnUpLocal(float degrees) {
    Entity::rotateOnUpLocal(degrees);
    m_camera.rotateOnUpLocal(degrees);
}
void Player::rotateOnForwardGlobal(float degrees) {
    Entity::rotateOnForwardGlobal(degrees);
    m_camera.rotateOnForwardGlobal(degrees);
}
void Player::rotateOnRightGlobal(float degrees) {
    Entity::rotateOnRightGlobal(degrees);
    m_camera.rotateOnRightGlobal(degrees);
}
void Player::rotateOnUpGlobal(float degrees) {
    Entity::rotateOnUpGlobal(degrees);
    m_camera.rotateOnUpGlobal(degrees);
}

QString Player::posAsQString() const {
    std::string str("( " + std::to_string(m_position.x) + ", " + std::to_string(m_position.y) + ", " + std::to_string(m_position.z) + ")");
    return QString::fromStdString(str);
}
QString Player::velAsQString() const {
    std::string str("( " + std::to_string(m_velocity.x) + ", " + std::to_string(m_velocity.y) + ", " + std::to_string(m_velocity.z) + ")");
    return QString::fromStdString(str);
}
QString Player::accAsQString() const {
    std::string str("( " + std::to_string(m_acceleration.x) + ", " + std::to_string(m_acceleration.y) + ", " + std::to_string(m_acceleration.z) + ")");
    return QString::fromStdString(str);
}
QString Player::lookAsQString() const {
    std::string str("( " + std::to_string(m_forward.x) + ", " + std::to_string(m_forward.y) + ", " + std::to_string(m_forward.z) + ")");
    return QString::fromStdString(str);
}
