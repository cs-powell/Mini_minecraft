#pragma once
#include "entity.h"
#include "camera.h"
#include "terrain.h"
#include "entityphysicsinst.h"

class Tree : public EntityPhysicsInst {
protected:
    static GLuint static_mesh_vbo;
    static GLuint static_mesh_idx;
    static int static_mesh_index_count;
    static bool mesh_created;
    static int m_instanceCount;


public:
    // static QString m_name;
    // constructor
    Tree(glm::vec3 pos, Terrain &terrain, OpenGLContext* context);
    virtual ~Tree() override;

    // tick
    void tick(float dT, InputBundle &input) override;


    void createCollPts()override;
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
