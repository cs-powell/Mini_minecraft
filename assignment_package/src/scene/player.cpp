#include "player.h"
#include <QString>
#include <algorithm>
#include <iostream>
#include "entityphysics.h"

// constructors
Player::Player(glm::vec3 pos, Terrain &terrain, int height)
    : EntityPhysics(pos, terrain, height, 0, QString("Player")), m_camera(pos + glm::vec3(0, 1.5f, 0)), mcr_camera(m_camera)
{
    createCollPts();
    m_hatredSpeed = 0.001f;
}

void Player::createCollPts() {
    m_collPts.clear();

    float playerSize = 0.4f; // Half width/depth
    // float height = 1.0f;

    // Bottom and top quad (Y = 0 and Y = 1)
    for (int i = 0; i < 2; i++) {
        float y = static_cast<float>(i);
        if (i > 0) y -= 0.01f;  // Slight offset to avoid overlapping

        m_collPts.push_back(glm::vec3(-playerSize, y, -playerSize));                       // Bottom-left corner
        m_collPts.push_back(glm::vec3(-playerSize, y, playerSize));           // Bottom-right
        m_collPts.push_back(glm::vec3(playerSize, y, -playerSize));           // Top-left
        m_collPts.push_back(glm::vec3(playerSize, y,playerSize)); // Top-right
    }
}

Player::~Player()
{}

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


}

// publi

void Player::setCameraWidthHeight(unsigned int w, unsigned int h) {
    m_camera.setWidthHeight(w, h);
}

// tick


void Player::tick(float dT, InputBundle &input) {
    computePhysics(dT, mcr_terrain);
    processInputs(input, dT);
    handleGravityHang();
    handleHatred();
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


// void Player::createVBOdata() {
//     return;
// }
