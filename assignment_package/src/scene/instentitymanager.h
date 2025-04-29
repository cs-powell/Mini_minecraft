#pragma once
#include "entity.h"
#include "camera.h"
#include "terrain.h"
#include "entityphysicsinst.h"
#include "player.h"
#include "drawable.h"
#include "entityphysics.h"

class InstEntityManager : public InstancedDrawable {
protected:
    // static GLuint static_mesh_vbo;
    // static GLuint static_mesh_idx;
    // static int static_mesh_index_count;
    // static bool mesh_created;
    // static std::vector<glm::vec3> static_offsets;
    // static std::vector<float> static_rotation;

    std::vector<uPtr<EntityPhysics>> m_entities;
    // std::vector<glm::vec3> m_offsets;
    std::vector<float> m_rotations;

    // static
    std::vector<glm::vec3> m_collPts;
    GLuint m_mesh_vbo = 0;
    GLuint m_mesh_idx = 0;
    int m_mesh_idx_count = 0;


    Player& mcr_player;

    void buffer(std::vector<glm::vec4> &posCol, std::vector<GLuint> &idx, bool isOpaque);



    GLuint buildFaceHelper(std::array<glm::vec3, 4>& verts, std::vector<glm::vec4>* posCol, std::vector<GLuint>* idx, GLuint minVert, size_t layer, Direction dir);

    GLuint buildSideFaceVBO(std::vector<glm::vec4>* posCol, std::vector<GLuint>* idx, GLuint minVert, size_t currVert, size_t layer, Direction dir);

    GLuint buildHorzFaceVBO(std::vector<glm::vec4>* posCol, std::vector<GLuint>* idx, GLuint minVert, size_t layer, Direction dir);

    void createVBOdataHelper(std::vector<glm::vec4>* posCol, std::vector<GLuint>* idx);



public:
    QString m_name;

    // static QString m_name;
    // constructor
    InstEntityManager(std::vector<glm::vec3> positions, Terrain &terrain, const QString name,Player& player, OpenGLContext* context);
    virtual ~InstEntityManager() override;

    // tick
    void tick(float dT, InputBundle &input);


    // void createCollPts(const int height);

    glm::vec2 getUVStartCoord(const Direction dir, const size_t layer) const;

    void bindStaticBuffers(std::vector<glm::vec4>* posCol, std::vector<GLuint>* idx);

    void createVBOdata() override;

    void createInstancedVBOdata(std::vector<glm::vec3> &offsets, std::vector<glm::vec3> &uvs) override;

    void draw(ShaderProgram* shader);

    void toggleIsHated();

};
