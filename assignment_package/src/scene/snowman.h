#pragma once
#include "entity.h"
#include "camera.h"
#include "terrain.h"
#include "entityphysicsinst.h"
#include "player.h"

class Snowman : public EntityPhysicsInst {
protected:
    const Player& mcr_player;
    void ai(float dT);
    void pathFinder(float dT);


    static GLuint static_mesh_vbo;
    static GLuint static_mesh_idx;
    static int static_mesh_index_count;
    static bool mesh_created;
    static int m_instanceCount;

    float wanderTimer;

public:
    // static QString m_name;
    // constructor
    Snowman(glm::vec3 pos, Terrain &terrain, const Player &player,OpenGLContext* context);
    virtual ~Snowman() override;

    // tick
    void tick(float dT, InputBundle &input) override;


    void createCollPts()override;

    void handleCollisions(glm::vec3& proposedMove, Terrain &terrain) override;

    glm::vec2 getUVStartCoord(const Direction dir, const size_t layer) const override;

    void bindStaticBuffers(std::vector<glm::vec4>* posCol, std::vector<GLuint>* idx) override;

    void createInstancedVBOdata(std::vector<glm::vec3> &offsets, std::vector<glm::vec3> &uvs) override;

    void draw(ShaderProgram* shader) override;
    // path finding
    // follow human
    // if collide with human then they die
    //  void createVBOdata() override;
    // glm::vec2 getUVStartCoord(const Direction dir) const override;
    // void buffer(std::vector<glm::vec4> &posCol, std::vector<GLuint> &idx, bool isOpaque);
};
