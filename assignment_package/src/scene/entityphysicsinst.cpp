// #include "player.h"
// #include <QString>
// #include <algorithm>
// #include <iostream>
// #include "scene/entityphysicsinst.h"
// #include <glm_includes.h>

// // constructors
// EntityPhysicsInst::EntityPhysicsInst(glm::vec3 pos, Terrain &terrain, OpenGLContext* context)
//     : Entity(pos), InstancedDrawable(context), isHated(false), m_velocity(0,0,0), m_acceleration(0,0,0),
//     m_speed(0.0003f), m_drag(0.015f),
//     m_jumping(false),m_jumpTimer(0.f), m_jumpTimerLimit(50.f), m_minJumpTime(25.f),
//     m_inHangTime(false), m_hangTimer(0.f), m_hangDuration(100.f),
//     m_flight(false), mcr_terrain(terrain)
// {
// }

// EntityPhysicsInst::~EntityPhysicsInst()
// {}


// // helpers
// // handle physics
// void EntityPhysicsInst::computePhysics(float dT, Terrain &terrain) {
//     m_velocity += (m_acceleration * dT);
//     // m_velocity *= (1.0f - m_drag * dT); // Apply drag
//     m_velocity *= expf(-m_drag * dT); // Apply drag

//     float length = glm::length(m_velocity);
//     if (length > 50) {
//         glm::vec3 m_vel_dir = glm::normalize(m_velocity);
//         m_velocity = m_vel_dir * glm::min(length, 50.f);
//     }

//     // Proposed movement
//     glm::vec3 proposedMove = m_velocity * dT;

//     if (m_flight) {
//         moveAlongVector(proposedMove);
//         return;
//     }

//     handleHangTimer(dT);
//     handleCollisions(proposedMove, terrain);
// }

// void EntityPhysicsInst::handleGravityHang() {
//     if (!m_inHangTime && !m_onGround) {
//         m_acceleration += m_gravity;
//     } else {
//         // Slight gravity to prevent perfect float
//         m_acceleration += m_gravity * 0.001f;  // much weaker gravity during hang
//     }
// }

// void EntityPhysicsInst::handleJump(float dT) {
//     if (m_jumping) {
//         if (m_jumpTimer < m_jumpTimerLimit) {
//             m_acceleration.y += 0.0015f; // Jump strength
//             m_jumpTimer += dT;
//         } else {
//             // Timer limit reached — end the jump even if space is held
//             m_jumping = false;
//         }
//     }
// }

// void EntityPhysicsInst::handleHangTimer(float dT) {
//     if (m_velocity.y > -0.2f && m_velocity.y < 0.08f && m_jumping && !m_onGround && !m_inHangTime) {
//         m_inHangTime = true;
//         m_hangTimer = 0.f;
//     }

//     if (m_inHangTime) {
//         m_hangTimer += dT;
//         if (m_hangTimer >= m_hangDuration) {
//             m_inHangTime = false;
//         }
//     }
// }

// void EntityPhysicsInst::handleCollisions(glm::vec3& proposedMove, Terrain &terrain) {
//     glm::vec3 out_blockHit;

//     int size = static_cast<int>(m_collPts.size());
//     float minDistX = INFINITY;
//     float minDistY = INFINITY;
//     float minDistZ = INFINITY;
//     glm::ivec3 faceNormal(0);

//     // Track if we are in water or lava for drag effect
//     bool inWater = false;
//     bool inLava = false;

//     // Check X direction
//     for (int i = 0; i < size; i++) {
//         glm::vec3 ptsPos = m_collPts[i] + m_position;
//         bool collX = false;
//         float currDist;

//         if (proposedMove.x != 0) {
//             collX = gridMarch(ptsPos, glm::vec3(proposedMove.x, 0, 0),
//                               terrain, &currDist, &out_blockHit, &faceNormal);

//             BlockType currBlock = terrain.getGlobalBlockAt(out_blockHit);
//             if (currBlock == LAVA) {
//                 m_inBlock = currBlock;
//                 inLava = true;
//                 break;
//             } else if (currBlock == WATER) {
//                 inWater = true;
//                 continue;  // Allow movement through water
//             } else if (collX && currDist < minDistX) {
//                 minDistX = currDist;
//             }
//         }
//     }

//     m_onGround = false;

//     // Check Y direction
//     for (int i = 0; i < size; i++) {
//         glm::vec3 ptsPos = m_collPts[i] + m_position;
//         float currDist;
//         if (proposedMove.y != 0) {
//             bool feetY = gridMarch(ptsPos, glm::vec3(0, proposedMove.y, 0), terrain, &currDist, &out_blockHit, &faceNormal);
//             BlockType currBlock = terrain.getGlobalBlockAt(out_blockHit);
//             if (currBlock == LAVA) {
//                 m_inBlock = currBlock;
//                 inLava = true;
//                 break;
//             } else if (currBlock == WATER) {
//                 inWater = true;
//                 continue;  // No collision with water
//             } else if (feetY && currDist < minDistY) {
//                 minDistY = currDist;
//                 if (proposedMove.y < 0) m_onGround = true;
//             }
//         }
//     }

//     // Check Z direction
//     for (int i = 0; i < size; i++) {
//         glm::vec3 ptsPos = m_collPts[i] + m_position;
//         bool collZ = false;
//         float currDist;
//         if (proposedMove.z != 0) {
//             collZ = gridMarch(ptsPos, glm::vec3(0, 0, proposedMove.z),
//                               terrain, &currDist, &out_blockHit, &faceNormal);
//             BlockType currBlock = terrain.getGlobalBlockAt(out_blockHit);
//             if (currBlock == LAVA) {
//                 m_inBlock = currBlock;
//                 inLava = true;
//                 break;
//             } else if (currBlock == WATER) {
//                 inWater = true;
//                 continue;
//             } else if (collZ && currDist < minDistZ) {
//                 minDistZ = currDist;
//             }
//         }
//     }

//     // Set inBlock based on last terrain status
//     if (inLava) {
//         m_inBlock = LAVA;
//     } else if (inWater) {
//         m_inBlock = WATER;
//     } else {
//         m_inBlock = EMPTY;
//     }

//     // Apply drag if in water
//     float waterDrag = 0.4f;
//     if (inWater || inLava) {
//         proposedMove *= waterDrag;
//     }

//     float epsilon = 0.0001f;

//     // Apply allowed movement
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
// }

// // publi
// // collisions/ray
// bool EntityPhysicsInst::gridMarch(glm::vec3 rayOrigin, glm::vec3 rayDirection, Terrain &terrain, float *out_dist, glm::vec3 *out_blockHit, glm::ivec3 *out_blockFaceNormal) {
//     float maxLen = glm::length(rayDirection); // Farthest we search
//     glm::vec3 currCell = glm::vec3(glm::floor(rayOrigin));
//     rayDirection = glm::normalize(rayDirection); // Now all t values represent world dist.

//     float curr_t = 0.f;
//     while(curr_t < maxLen) {
//         float min_t = glm::sqrt(3.f);
//         float interfaceAxis = -1; // Track axis for which t is smallest
//         for(int i = 0; i < 3; ++i) { // Iterate over the three axes
//             if(rayDirection[i] != 0) { // Is ray parallel to axis i?
//                 float offset = glm::max(0.f, glm::sign(rayDirection[i])); // See slide 5
//                 // If the player is *exactly* on an interface then
//                 // they'll never move if they're looking in a negative direction
//                 if(currCell[i] == rayOrigin[i] && offset == 0.f) {
//                     offset = -1.f;
//                 }
//                 int nextIntercept = currCell[i] + offset;
//                 float axis_t = (nextIntercept - rayOrigin[i]) / rayDirection[i];
//                 axis_t = glm::min(axis_t, maxLen); // Clamp to max len to avoid super out of bounds errors
//                 if(axis_t < min_t) {
//                     min_t = axis_t;
//                     interfaceAxis = i;
//                 }
//             }
//         }

//         if(interfaceAxis == -1) {
//             //std::cout << "ERROR: interfaceAxis = -1, rayDirection: "<< rayDirection.x << ", " << rayDirection.y << ", " << rayDirection.z << std::endl;
//             throw std::out_of_range("interfaceAxis was -1 after the for loop in gridMarch!");
//         }
//         curr_t += min_t; // min_t is declared in slide 7 algorithm
//         rayOrigin += rayDirection * min_t;
//         glm::vec3 offset = glm::vec3(0,0,0);
//         // Sets it to 0 if sign is +, -1 if sign is -
//         offset[interfaceAxis] = glm::min(0.f, glm::sign(rayDirection[interfaceAxis]));
//         currCell = glm::vec3(glm::floor(rayOrigin)) + offset;
//         // If currCell contains something other than EMPTY, return
//         // curr_t
//         if (!terrain.hasChunkAt(currCell.x, currCell.z)) {
//             // //std::cout << "Out of bounds! No chunk at (" << currCell.x << ", " << currCell.y << ", " << currCell.z << ")\n";
//             return false; // Prevents crash
//         }
//         BlockType cellType = terrain.getGlobalBlockAt(currCell.x, currCell.y, currCell.z);
//         if(cellType != EMPTY) {
//             *out_blockHit = currCell;
//             // //std::cout << "HERE out_blockHit " << out_blockHit->x << " " << out_blockHit->y << " " << out_blockHit->z << "\n";
//             *out_dist = glm::min(maxLen, curr_t);
//             if (out_blockFaceNormal) {
//                 glm::ivec3 faceNormal(0);
//                 faceNormal[interfaceAxis] = -glm::sign(rayDirection[interfaceAxis]);
//                 *out_blockFaceNormal = faceNormal;
//             }
//             return true;
//         }
//     }
//     *out_dist = glm::min(maxLen, curr_t);
//     //std::cout << *out_dist <<"\n";
//     return false;
// }

// // setters
// void EntityPhysicsInst::setDrag(float drag){
//     m_drag = drag;
// }
// void EntityPhysicsInst::setSpeed(float speed) {
//     m_speed = speed;
// }
// void EntityPhysicsInst::toggleFlight() {
//     m_flight = !m_flight;
// }
// void EntityPhysicsInst::setFlight(bool flight) {
//     m_flight = flight;
// }
// // getters
// glm::vec3 EntityPhysicsInst::getForwardVector() const{
//     return m_forward;
// }

// GLuint EntityPhysicsInst::buildFaceHelper(std::array<glm::vec3, 4>& verts, std::vector<glm::vec4>* posCol, std::vector<GLuint>* idx, GLuint minVert, size_t layer, Direction dir) {
//     float UV_TILE_SIZE = 1.f / 16.f;
//     std::array<glm::vec2, 4> uvOffsets = {

//     glm::vec2(UV_TILE_SIZE, 0),
//         glm::vec2(UV_TILE_SIZE, UV_TILE_SIZE),
//         glm::vec2(0, UV_TILE_SIZE),
//         glm::vec2(0, 0)
// };

// if (m_name=="Snail" && dir == XNEG) {
//     uvOffsets = {
//         glm::vec2(0, 0),
//         glm::vec2(0, UV_TILE_SIZE),
//         glm::vec2(UV_TILE_SIZE, UV_TILE_SIZE),
//         glm::vec2(UV_TILE_SIZE, 0)


//     };
// }

// glm::vec3 normal = glm::normalize(glm::cross(verts[1] - verts[0], verts[2] - verts[0]));
// for (int i = 0; i < 4; ++i) {
//     posCol->push_back(glm::vec4(verts[i], 1.0f));            // position
//     posCol->push_back(glm::vec4(uvOffsets[i] + getUVStartCoord(dir, layer) , 0, 0));                // UV
//     posCol->push_back(glm::vec4(normal, 0));                         // normal
// }

// // Two triangles: 0-1-2 and 0-2-3
// idx->push_back(minVert + 0);
// idx->push_back(minVert + 1);
// idx->push_back(minVert + 2);

// idx->push_back(minVert + 0);
// idx->push_back(minVert + 2);
// idx->push_back(minVert + 3);
// minVert += 4;

// return minVert;
// }

// GLuint EntityPhysicsInst::buildSideFaceVBO(std::vector<glm::vec4>* posCol, std::vector<GLuint>* idx, GLuint minVert, size_t currVert, size_t layer, Direction dir) {
//     size_t startVert = layer * 4;
//     size_t nextVert = (currVert == 3) ? 0: currVert + 1;
//     std::array<glm::vec3, 4> verts = {m_collPts[currVert + startVert],
//                                       m_collPts[currVert + startVert + 4],
//                                       m_collPts[nextVert + startVert + 4 ],
//                                       m_collPts[nextVert + startVert]};

//     return buildFaceHelper(verts, posCol, idx, minVert, layer, dir);

// }

// GLuint EntityPhysicsInst::buildHorzFaceVBO(std::vector<glm::vec4>* posCol, std::vector<GLuint>* idx, GLuint minVert, size_t layer, Direction dir) {
//     size_t startVert = layer * 4;
//     std::array<glm::vec3, 4> verts = {m_collPts[startVert],
//                                       m_collPts[startVert + 1],
//                                       m_collPts[startVert + 2],
//                                       m_collPts[startVert + 3]};
//     return buildFaceHelper(verts, posCol, idx, minVert, layer, dir);
// }

// void EntityPhysicsInst::createVBOdataHelper(std::vector<glm::vec4>* posCol, std::vector<GLuint>* idx) {
//     GLuint minVert = 0;

//     std::array<Direction, 4> dirs = {XNEG,
//                                      ZPOS,
//                                      XPOS,
//                                      ZNEG};


//     // per layer
//     for (size_t layer = 0; layer < m_collPts.size() / 4 - 1; layer ++) {
//         // draw bottom
//         if (layer == 0) {
//             minVert = buildHorzFaceVBO(posCol, idx, minVert, layer, YNEG);
//         }

//         // draw sides
//         for (size_t currVert = 0; currVert < 4; currVert++) {
//             Direction dir  = dirs[currVert];
//             minVert = buildSideFaceVBO(posCol, idx, minVert, currVert, layer, dir);
//         }
//     }

//     // draw top
//     size_t layer = m_collPts.size() / 4 - 1;

//     minVert = buildHorzFaceVBO(posCol, idx, minVert, layer, YPOS);
// }


// void EntityPhysicsInst::createVBOdata() {
//     std::vector<glm::vec4> posColOpaque;
//     std::vector<GLuint> idxOpaque;
//     // std::vector<glm::vec4> posColTrans;
//     // std::vector<GLuint> idxTrans;

//     createVBOdataHelper(&posColOpaque, &idxOpaque);
//     bindStaticBuffers(&posColOpaque, &idxOpaque);
//     // createVBOdataHelper(&posColTrans, &idxTrans);
//     buffer(posColOpaque, idxOpaque, true);
//     // buffer(posColOpaque, idxTrans, false);

// }

// void EntityPhysicsInst::buffer(std::vector<glm::vec4> &posCol, std::vector<GLuint> &idx, bool isOpaque) {

//     // indices
//     BufferType bufIdx = isOpaque ? INDEX_OPAQUE: INDEX_TRANS;
//     // BufferType bufIdx = INDEX;
//     generateBuffer(bufIdx);
//     mp_context->printGLErrorLog();
//     bindBuffer(bufIdx);
//     mp_context->printGLErrorLog();
//     mp_context->glBufferData(GL_ELEMENT_ARRAY_BUFFER, idx.size() * sizeof(GLuint), idx.data(), GL_STATIC_DRAW);
//     mp_context->printGLErrorLog();

//     indexCounts[bufIdx] = idx.size();

//     BufferType bufInter = isOpaque ? INTERLEAVED_OPAQUE: INTERLEAVED_TRANS;

//     // interleaved VBOs
//     generateBuffer(bufInter);
//     mp_context->printGLErrorLog();
//     bindBuffer(bufInter);
//     mp_context->printGLErrorLog();
//     mp_context->glBufferData(GL_ARRAY_BUFFER, posCol.size() * sizeof(glm::vec4), posCol.data(), GL_STATIC_DRAW);

// }

// void EntityPhysicsInst::handleHatred() {
//     if (isHated) {
//         m_acceleration.y += 0.005;
//     }
// }

// void EntityPhysicsInst::toggleIsHated() {
//     isHated = !isHated;
// }

// // glm::vec2 EntityPhysicsInst::getUVStartCoord(const Direction dir, const size_t layer) const {}
