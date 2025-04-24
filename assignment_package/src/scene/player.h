#pragma once
#include "entity.h"
#include "camera.h"
#include "terrain.h"
#include "entityphysics.h"

class Player : public EntityPhysics {
private:

    Camera m_camera;

    //helpers
    // handle physics
    // void computePhysics(float dT, const Terrain &terrain);
    // void handleJump(float dT);
    // void handleHangTimer(float dT);
    // void handleCollisions(glm::vec3& proposedMove, float dT, const Terrain &terrain);
    // void handleGravityHang();

    // process Inputs
    void processInputs(InputBundle &inputs, float dT);
    void inputsFlying(InputBundle &inputs);
    void inputsGround(InputBundle &inputs, float dT);



public:
    // constructor
    Player(glm::vec3 pos, Terrain &terrain, OpenGLContext* context);
    virtual ~Player() override;


    // Readonly public reference to our camera
    // for easy access from MyGL
    const Camera& mcr_camera;
    // setters
    void setCameraWidthHeight(unsigned int w, unsigned int h);

    // getters
    glm::vec3 getForwardVector() const;

    // tick
    void tick(float dT, InputBundle &input) override;

    void createVBOdata() override;


    void createCollPts()override;

    // Player overrides all of Entity's movement
    // functions so that it transforms its camera
    // by the same amount as it transforms itself.
    void moveAlongVector(glm::vec3 dir) override;
    void moveForwardLocal(float amount) override;
    void moveRightLocal(float amount) override;
    void moveUpLocal(float amount) override;
    void moveForwardGlobal(float amount) override;
    void moveRightGlobal(float amount) override;
    void moveUpGlobal(float amount) override;
    void rotateOnForwardLocal(float degrees) override;
    void rotateOnRightLocal(float degrees) override;
    void rotateOnUpLocal(float degrees) override;
    void rotateOnForwardGlobal(float degrees) override;
    void rotateOnRightGlobal(float degrees) override;
    void rotateOnUpGlobal(float degrees) override;

    // For sending the Player's data to the GUI
    // for display
    QString posAsQString() const;
    QString velAsQString() const;
    QString accAsQString() const;
    QString lookAsQString() const;
};
