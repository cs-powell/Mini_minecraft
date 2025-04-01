#include "player.h"
#include <QString>
#include <algorithm>

Player::Player(glm::vec3 pos, const Terrain &terrain)
    : Entity(pos), m_velocity(0,0,0), m_acceleration(0,0,0),
      m_camera(pos + glm::vec3(0, 1.5f, 0)), mcr_terrain(terrain),
    mcr_camera(m_camera), m_drag(0.01f), m_flight(false), m_speed(0.0003f)
{}

Player::~Player()
{}

void Player::tick(float dT, InputBundle &input) {
    computePhysics(dT, mcr_terrain);
    processInputs(input);
}

// void checkOnGround() {

// }

void Player::processInputs(InputBundle &inputs) {
    // TODO: Update the Player's velocity and acceleration based on the
    // state of the inputs.
    m_acceleration = glm::vec3(0);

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

    if (inputs.spacePressed && m_onGround) {
        m_velocity += glm::vec3(0, 0.5f, 0);
    }

    if (inputs.zPressed) {
        m_acceleration += m_forward * 0.003f;
    }


    if (!m_flight) {
        glm::vec3 gravity(0.f, -.00098f, 0.f);
        m_acceleration += gravity;
        m_drag = 0.015f;
        // m_speed = 0.0002;
    } else {
        if (inputs.qPressed) {
            m_acceleration -= m_up * m_speed;
        }
        if (inputs.ePressed) {
            m_acceleration += m_up * m_speed;
        }
    }

    // function for inputting mouse's x and y pos, calculate differetnce in x posiiton and find degree between them then input that degree into move up right left etc
    glm::vec2 pitchYawDegrees = m_camera.processMouseMovement(inputs);
    rotateOnUpLocal((pitchYawDegrees.y));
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
    // Constants
    const float bounceThreshold = 0.07f;
    const float bounceFactor = 1.5f;
    const float friction = 0.85f;
    const float penetrationCorrection = 0.01f; // Tiny push up if inside block

    // Apply acceleration to velocity
    m_velocity += m_acceleration * dT;
    m_velocity *= (1.0f - m_drag * dT); // Apply drag

    // Proposed movement
    glm::vec3 proposedMove = m_velocity * dT + 0.5f * m_acceleration * dT * dT;
    glm::vec3 actualMove = proposedMove;

    float out_dist;
    glm::vec3 out_blockHit;

    // Offsets for feet, body, head
    glm::vec3 feetPos = m_position + glm::vec3(0, 1.f, 0);
    glm::vec3 bodyPos = m_position + glm::vec3(0, 2.f, 0);
    glm::vec3 headPos = m_position + glm::vec3(0, 3.f, 0);

    // Helper function for smooth stopping
    auto smoothStop = [&](float& velocity, float& move) {
        if (glm::abs(velocity) > bounceThreshold) {
            velocity *= -bounceFactor; // Reduce and reverse velocity
            move = velocity * dT;
        } else {
            velocity *= friction; // Apply friction-based slowdown
            move = 0; // Eventually stop completely
        }
    };


    // **Check X movement**
    if (proposedMove.x != 0) {
        bool feetCollision = gridMarch(feetPos, glm::vec3(proposedMove.x, 0, 0), terrain, &out_dist, &out_blockHit);
        bool bodyCollision = gridMarch(bodyPos, glm::vec3(proposedMove.x, 0, 0), terrain, &out_dist, &out_blockHit);
        bool headCollision = gridMarch(headPos, glm::vec3(proposedMove.x, 0, 0), terrain, &out_dist, &out_blockHit);

        if (feetCollision || bodyCollision || headCollision) {
            smoothStop(m_velocity.x, actualMove.x);
        }
    }

    // **Check Y movement (Up/Down)**
    if (proposedMove.y > 0) { // Jumping
        bool headCollision = gridMarch(headPos, glm::vec3(0, proposedMove.y, 0), terrain, &out_dist, &out_blockHit);
        if (headCollision) {
            smoothStop(m_velocity.y, actualMove.y);
        }
    } else if (proposedMove.y < 0) { // Falling
        bool feetCollision = gridMarch(feetPos, glm::vec3(0, proposedMove.y, 0), terrain, &out_dist, &out_blockHit);
        if (feetCollision) {
            m_velocity.y = 0; // Stop downward movement
            actualMove.y = penetrationCorrection; // Push slightly up if stuck
            m_onGround = true;
        } else {
            m_onGround = false;
        }
    }

    // **Check Z movement**
    if (proposedMove.z != 0) {
        bool feetCollision = gridMarch(feetPos, glm::vec3(0, 0, proposedMove.z), terrain, &out_dist, &out_blockHit);
        bool bodyCollision = gridMarch(bodyPos, glm::vec3(0, 0, proposedMove.z), terrain, &out_dist, &out_blockHit);
        bool headCollision = gridMarch(headPos, glm::vec3(0, 0, proposedMove.z), terrain, &out_dist, &out_blockHit);

        if (feetCollision || bodyCollision || headCollision) {
            smoothStop(m_velocity.z, actualMove.z);
        }
    }

    // **Ensure the player doesn't float slightly above ground**
    if (m_onGround && actualMove.y > 0) {
        actualMove.y = 0;
    }

    // **Apply movement**
    moveRightGlobal(actualMove.x);
    moveUpGlobal(actualMove.y);
    moveForwardGlobal(actualMove.z);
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
