// #pragma once
// #include "entity.h"
// #include "camera.h"
// #include "terrain.h"

// class EntityPhysicsInst : public Entity, public InstancedDrawable{
// protected:
//     bool isHated;

//     // speed
//     glm::vec3 m_velocity, m_acceleration;
//     float m_speed;
//     float m_drag;

//     // jump
//     bool  m_jumping;
//     float m_jumpTimer, m_minJumpTime, m_jumpTimerLimit;
//     bool m_inHangTime;
//     float m_hangTimer, m_hangDuration;

//     // booleans
//     bool m_flight;
//     bool m_onGround;
//     BlockType m_inBlock;

//     Terrain &mcr_terrain;

//     std::vector<glm::vec3> m_collPts;

//     //helpers
//     // handle physics
//     virtual void computePhysics(float dT, Terrain &terrain);
//     virtual void handleJump(float dT);
//     virtual void handleHangTimer(float dT);

//     virtual void handleGravityHang();
//     virtual GLuint buildFaceHelper(std::array<glm::vec3, 4>& verts, std::vector<glm::vec4>* posCol, std::vector<GLuint>* idx, GLuint minVert, size_t layer, Direction dir);
//     virtual GLuint buildSideFaceVBO(std::vector<glm::vec4>* posCol, std::vector<GLuint>* idx, GLuint minVert, size_t currVert, size_t layer, Direction dir);
//     virtual GLuint buildHorzFaceVBO(std::vector<glm::vec4>* posCol, std::vector<GLuint>* idx, GLuint minVert, size_t layer, Direction dir);

//     void createVBOdataHelper(std::vector<glm::vec4>* posCol, std::vector<GLuint>* idx);

// public:
//     QString m_name;


//     // constructor
//     EntityPhysicsInst(glm::vec3 pos, Terrain &terrain, OpenGLContext* context);
//     virtual ~EntityPhysicsInst() override;


//     virtual void handleHatred();
//     virtual void handleCollisions(glm::vec3& proposedMove,Terrain &terrain);


//     // collisions/ray
//     bool gridMarch(glm::vec3 rayOrigin, glm::vec3 rayDirection, Terrain &terrain, float *out_dist, glm::vec3 *out_blockHit, glm::ivec3 *out_blockFaceNormal);

//     // setters
//     void setSpeed(float speed);
//     void setDrag(float drag);
//     void toggleFlight();
//     void setFlight(bool flight);

//     // getters
//     glm::vec3 getForwardVector() const;

//     // virtual void moveModel();


//     virtual void createCollPts() = 0;

//     void createVBOdata() override;
//     void buffer(std::vector<glm::vec4> &posCol, std::vector<GLuint> &idx, bool isOpaque);
//     // virtual glm::vec2 getUVStartCoord(const Direction dir, const size_t layer) const;
//     virtual void draw(ShaderProgram* shader) = 0;
//     void toggleIsHated();

//     virtual void bindStaticBuffers(std::vector<glm::vec4>* posCol, std::vector<GLuint>* idx) = 0;

// };
