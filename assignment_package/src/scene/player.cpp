#include "player.h"
#include <QString>
#include <algorithm>
#include <iostream>

Player::Player(glm::vec3 pos, const Terrain &terrain)
    : Entity(pos), m_velocity(0,0,0), m_acceleration(0,0,0),
    m_speed(0.0003f), m_drag(0.015f), m_jumping(false), m_dashing(false), m_jumpTimer(0.f), m_dashTimer(0.f), m_jumpTimerLimit(100.f), m_minJumpTime(50.f),
    m_inHangTime(false), m_hangTimer(0.f), m_hangDuration(100.f),
    m_flight(true), m_camera(pos + glm::vec3(0, 1.5f, 0)), mcr_terrain(terrain), mcr_camera(m_camera)
{
    float playerSize = 0.5f;
    for (int i = 0; i < 3; i++) {
        float y = static_cast<float>(i);
        if (i > 0) {
            y -= 0.001f;
        }
        // if (i == 2) {
        //     y -= 0.0001f;
        // }
        m_collPts.push_back(glm::vec3(-playerSize, y, -playerSize));
        m_collPts.push_back(glm::vec3(playerSize, y, -playerSize));
        m_collPts.push_back(glm::vec3(-playerSize, y, playerSize));
        m_collPts.push_back(glm::vec3(playerSize, y, playerSize));
    }
}

Player::~Player()
{}

void Player::tick(float dT, InputBundle &input) {
    computePhysics(dT, mcr_terrain);
    processInputs(input, dT);
    // handleJump(dT);
}

// void checkOnGround() {

// }

void Player::dashOnset() {
    m_dashing = true;
    m_dashTime = 0.f;
    m_targetFov = m_dashFov;

    // Apply a burst of acceleration (or direct velocity)
    // glm::vec3 dashDir = glm::normalize(glm::vec3(m_forward.x, 0, m_forward.z));
    m_acceleration += m_forward * 0.003f;
}


void Player::jumpOnset(float dT) {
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

void Player::inputsFlying(InputBundle &inputs) {
    // std::cout << "Curr Pos Inputs Flying beginninng: "
    //           << m_position.x << ", " << m_position.y << ", " << m_position.z << "\n";
    // Forward & Backward movement (along local forward)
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

    if (inputs.zPressed && !m_dashing) {
        dashOnset();
    } else {
        m_dashing = false;
    }
    // std::cout << "Curr Pos Inputs Flying end: "
    //           << m_position.x << ", " << m_position.y << ", " << m_position.z << "\n";

}

// glm::vec3 Player::vectorWalking(int vector) {
//     glm::vec3 proposed;

//     if (vector == 0) {
//         proposed = m_right * m_speed;
//     } else if (vector == 1) {
//         proposed = m_up * m_speed;
//     } else {
//         proposed = m_forward * m_speed;
//     }

//     proposed.y = 0.f;

//     if (glm::length(proposed) < 1e-6f) {
//         return glm::vec3(0.f); // Safe fallback
//     }

//     return glm::normalize(proposed);
// }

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
    // proposedAcc.y = 0.f;

    // std::cout << "before add acc x:" << m_acceleration.x << " y: " << m_acceleration.y << " z: "<< m_acceleration.z << "\n";
    // if (glm::length(proposedAcc) >= 1e-6f) {
    //     proposedAcc = glm::normalize(proposedAcc);
    // }
    // proposedAcc = glm::normalize(proposedAcc);

    m_acceleration = proposedAcc;

    // std::cout << "norm acc x:" << norm.x << " y: " << norm.y << " z: "<< norm.z << "\n";
    // if (glm::isnan(proposedAcc.x)) {
    //     std::cout<< "isnan \n";
    // }
    if (inputs.spacePressed && m_onGround && !m_jumping) {
        m_jumping = true;
        m_jumpTimer = 0.f;
    }

    if (!inputs.spacePressed && m_jumpTimer >= m_minJumpTime) {
        m_jumping = false;
    }
    jumpOnset(dT);

    if (inputs.zPressed && !m_dashing) {
        dashOnset();
    } else {
        m_dashing = false;
    }

    if (!m_inHangTime) {
        m_acceleration += m_gravity;
    } else {
        // Slight gravity to prevent perfect float
        m_acceleration += m_gravity * 0.001f;  // much weaker gravity during hang
    }



    // std::cout << "finished acc x:" << m_acceleration.x << " y: " << m_acceleration.y << " z: "<< m_acceleration.z << "\n";
}

void Player::processInputs(InputBundle &inputs, float dT) {
    // TODO: Update the Player's velocity and acceleration based on the
    // state of the inputs.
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

bool Player::gridMarch(glm::vec3 rayOrigin, glm::vec3 rayDirection, const Terrain &terrain, float *out_dist, glm::vec3 *out_blockHit) {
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
            std::cout << "ERROR: interfaceAxis = -1, rayDirection: "
                      << rayDirection.x << ", " << rayDirection.y << ", " << rayDirection.z << std::endl;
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
            std::cout << "Out of bounds! No chunk at (" << currCell.x << ", " << currCell.y << ", " << currCell.z << ")\n";
            return false; // Prevents crash
        }
        BlockType cellType = terrain.getGlobalBlockAt(currCell.x, currCell.y, currCell.z);
        if(cellType != EMPTY) {
            *out_blockHit = currCell;
            *out_dist = glm::min(maxLen, curr_t);
            return true;
        }
    }
    *out_dist = glm::min(maxLen, curr_t);
    return false;
}



void Player::computePhysics(float dT, const Terrain &terrain) {
    // const float bounceThreshold = 0.07f;
    // const float bounceFactor = 1.5f;
    const float friction = 0.50f;

    m_velocity += m_acceleration * dT;
    m_velocity *= (1.0f - m_drag * dT); // Apply drag

    // if (glm::abs(m_velocity.x) < 1e-6f) m_velocity.x = 0.f;
    // if (glm::abs(m_velocity.y) < 1e-6f) m_velocity.y = 0.f;
    // if (glm::abs(m_velocity.z) < 1e-6f) m_velocity.z = 0.f;
    // Proposed movement
    glm::vec3 proposedMove = m_velocity * dT;
    // std::cout << "physics x:" << m_acceleration.x << " y: " << m_acceleration.y << " z: "<< m_acceleration.z << "\n";
    if (m_flight) {
        moveAlongVector(proposedMove);
        return;
    }
    // std::cout<<"velocity: " << m_velocity.y << "\n";
    if (m_velocity.y > -0.2f && m_velocity.y < 0.08f && m_jumping && !m_onGround && !m_inHangTime) {
        m_inHangTime = true;
        std::cout<<"hang time";
        m_hangTimer = 0.f;
    }

    if (m_inHangTime) {
        m_hangTimer += dT;
        if (m_hangTimer >= m_hangDuration) {
            m_inHangTime = false;
        }
    }

    glm::vec3 actualMove = proposedMove;


    float out_dist;
    glm::vec3 out_blockHit;


    if (m_dashing) {
        m_dashTime += dT;
        if (m_dashTime >= m_dashDuration) {
            m_targetFov = 45.f; // Reset FOV
        }
    }
    float fovSpeed = 20.f; // higher = snappier
    m_fov += (m_targetFov - m_fov) * fovSpeed * dT;
    m_camera.setFOV(m_fov);

    // // Helper function for smooth stopping
    // auto smoothStop = [&](float& velocity, float& move) {


    //     if (glm::abs(velocity) > bounceThreshold) {
    //         velocity *= -bounceFactor; // Reduce and reverse velocity
    //         move = velocity * dT;
    //     } else {
    //         velocity *= friction; // Apply friction-based slowdown
    //         move = 0; // Eventually stop completely
    //     }
    // };

    glm::vec3 cam_pos = m_camera.getPosition();
    // std::cout << "Cam Pos Before Collision: "
    //           << cam_pos.x << ", " << cam_pos.y << ", " << cam_pos.z << "\n";
    int size = static_cast<int>(m_collPts.size());
    for (int i = 0; i < size; i++) {
        int layer = i / 4;
        glm::vec3 ptsPos = m_collPts[i] + m_position;
        bool collX = false;
        bool feetY = false;
        bool headY = false;
        bool collZ = false;
        // std::cout << "Checking collision for point " << i
                  // << " at position " << m_collPts[i].x << ", " << m_collPts[i].y << ", " << m_collPts[i].z << "\n";
        if (proposedMove.x != 0) collX = gridMarch(ptsPos, glm::vec3(proposedMove.x, 0, 0),
                              terrain, &out_dist, &out_blockHit);

        if (collX) {

            // std::cout << "Testing X collision at pos: "
            //           << ptsPos.x << ", " << ptsPos.y << ", " << ptsPos.z << "\n";
            // std::cout<<"side Collide\n";
            actualMove.x = out_dist;
            // smoothStop(m_velocity.x, actualMove.x);
            break;
        }
    }

    for (int i = 0; i < size; i++) {
        int layer = i / 4;
        glm::vec3 ptsPos = m_collPts[i] + m_position;

        if (proposedMove.y != 0 && layer == 0) {
            // std::cout << "Testing Y collision at pos: "
            //           << ptsPos.x << ", " << ptsPos.y << ", " << ptsPos.z << "\n";
            bool feetY = gridMarch(ptsPos, glm::vec3(0, proposedMove.y, 0), terrain, &out_dist, &out_blockHit);
            if (feetY) {
                // m_velocity.y = std::max(m_velocity.y, 0.f);
                std::cout << "Move Before: "
                          << out_dist << "\n";

                actualMove.y = out_dist;
                m_velocity *= friction;
                std::cout << "Move after: "
                          << out_dist << "\n";
                m_onGround = true;
                break;
            } else {
                m_onGround = false;
            }
        }

        // if (proposedMove.y != 0 && layer == 1) {
        //     std::cout << "Testing Y collision at pos: "
        //               << ptsPos.x << ", " << ptsPos.y << ", " << ptsPos.z << "\n";
        //     bool y = gridMarch(ptsPos, glm::vec3(0, proposedMove.y, 0), terrain, &out_dist, &out_blockHit);
        //     if (y) {
        //         // m_velocity.y = std::max(m_velocity.y, 0.f);
        //         actualMove.y = out_dist;
        //         // m_onGround = true;
        //         break;
        //     }
        // }

        if (proposedMove.y != 0 && layer == 2) {
            // std::cout << "Curr Pos: "
            //           << m_position.x << ", " << m_position.y << ", " << m_position.z << "\n";
            // std::cout << "Testing Y collision at pos: "
            //           << ptsPos.x << ", " << ptsPos.y << ", " << ptsPos.z << "\n";
            bool headY = gridMarch(ptsPos, glm::vec3(0, proposedMove.y, 0), terrain, &out_dist, &out_blockHit);
            if (headY) {
                actualMove.y =out_dist;

                // smoothStop(m_velocity.y, actualMove.y);
                break;
            }
        }
    }

    // if (m_onGround && glm::abs(m_velocity.y) < 0.01f) {
    //     m_position.y = glm::floor(m_position.y) + 0.001f;
    //     m_velocity.y = 0.f;
    // }

    for (int i = 0; i < size; i++) {
        int layer = i / 4;
        glm::vec3 ptsPos = m_collPts[i] + m_position;
        bool collX = false;
        bool feetY = false;
        bool headY = false;
        bool collZ = false;
        if (proposedMove.z != 0) collZ = gridMarch(ptsPos, glm::vec3(0, 0, proposedMove.z),
                              terrain, &out_dist, &out_blockHit);
        // std::cout << "collide z\n";


        if (collZ) {
            // std::cout << "Curr Pos: "
            //           << m_position.x << ", " << m_position.y << ", " << m_position.z << "\n";
            // std::cout << "Testing Y collision at pos: "
            //           << ptsPos.x << ", " << ptsPos.y << ", " << ptsPos.z << "\n";
            // // std::cout<<"forward " << layer;
            actualMove.z = out_dist;
            // smoothStop(m_velocity.z, actualMove.z);
            break;
        }


    }



    // // **Ensure the player doesn't float slightly above ground**
    // if (m_onGround && actualMove.y > 0) {
    //     actualMove.y = 0;
    // }

    // if (!(std::isfinite(actualMove.x) &&
    //       std::isfinite(actualMove.y) &&
    //       std::isfinite(actualMove.z))) {
    //     std::cerr << "[Warning] Non-finite movement detected! actualMove = ("
    //               << actualMove.x << ", " << actualMove.y << ", " << actualMove.z << ")\n";
    //     actualMove = glm::vec3(0.f);
    //     m_velocity = glm::vec3(0.f);
    // }

    // **Apply movement**
    moveAlongVector(actualMove);
}

void Player::setCameraWidthHeight(unsigned int w, unsigned int h) {
    m_camera.setWidthHeight(w, h);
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
