#include "chunk.h"
#include <iostream>

Chunk::Chunk(int x, int z, OpenGLContext* context) :
    Drawable(context),
    m_blocks(), minX(x), minZ(z), m_neighbors{{XPOS, nullptr}, {XNEG, nullptr}, {ZPOS, nullptr}, {ZNEG, nullptr}},
    hasVBO(false), hasBuffer(false)
{
    std::fill_n(m_blocks.begin(), 65536, EMPTY);
}

// Does bounds checking with at()
BlockType Chunk::getLocalBlockAt(unsigned int x, unsigned int y, unsigned int z) const {
    return m_blocks.at(x + 16 * y + 16 * 256 * z);
}

// Exists to get rid of compiler warnings about int -> unsigned int implicit conversion
BlockType Chunk::getLocalBlockAt(int x, int y, int z) const {
    return getLocalBlockAt(static_cast<unsigned int>(x), static_cast<unsigned int>(y), static_cast<unsigned int>(z));
}

// Does bounds checking with at()
void Chunk::setLocalBlockAt(unsigned int x, unsigned int y, unsigned int z, BlockType t) {
    m_blocks.at(x + 16 * y + 16 * 256 * z) = t;
}


static Direction vecToDirection(const glm::ivec3& offset) {
    if (offset == glm::ivec3(1, 0, 0)) return XPOS;
    if (offset == glm::ivec3(-1, 0, 0)) return XNEG;
    if (offset == glm::ivec3(0, 1, 0)) return YPOS;
    if (offset == glm::ivec3(0, -1, 0)) return YNEG;
    if (offset == glm::ivec3(0, 0, 1)) return ZPOS;
    if (offset == glm::ivec3(0, 0, -1)) return ZNEG;

    throw std::invalid_argument("Invalid offset: not a cardinal direction");
}

static glm::ivec3 directionToVec(Direction d) {
    switch (d) {
    case XPOS: return glm::ivec3(1, 0, 0);
    case XNEG: return glm::ivec3(-1, 0, 0);
    case YPOS: return glm::ivec3(0, 1, 0);
    case YNEG: return glm::ivec3(0, -1, 0);
    case ZPOS: return glm::ivec3(0, 0, 1);
    case ZNEG: return glm::ivec3(0, 0, -1);
    default:   return glm::ivec3(0); // fallback
    }
}

const static std::unordered_map<Direction, Direction, EnumHash> oppositeDirection {
    {XPOS, XNEG},
    {XNEG, XPOS},
    {YPOS, YNEG},
    {YNEG, YPOS},
    {ZPOS, ZNEG},
    {ZNEG, ZPOS}
};

void Chunk::linkNeighbor(uPtr<Chunk> &neighbor, Direction dir) {
    if(neighbor != nullptr) {
        this->m_neighbors[dir] = neighbor.get();
        neighbor->m_neighbors[oppositeDirection.at(dir)] = this;
    }
}

void Chunk::createVBOdata() {
    // only create VBO data for block faces that lie on the boundary between an EMPTY block and a filled block

    // interleaved
    std::vector<glm::vec4> posColOpaque;
    std::vector<glm::vec4> posColTransparent;
    std::vector<GLuint> idxOpaque;
    std::vector<GLuint> idxTransparent;

    // iterates over block neighbors
    std::array<BlockNeighbor, 6> blockNeighbors = {BlockNeighbor(glm::ivec3(1, 0, 0)),
                                                   BlockNeighbor(glm::ivec3(0, 1, 0)),
                                                   BlockNeighbor(glm::ivec3(0, 0, 1)),
                                                   BlockNeighbor(glm::ivec3(-1, 0, 0)),
                                                   BlockNeighbor(glm::ivec3(0, -1, 0)),
                                                   BlockNeighbor(glm::ivec3(0, 0, -1))};

    int minVertsOpaque = 0;
    int minVertsTrans = 0;
    // colors will be hardcoded for testing
    // For some reason I'm generating multiple layers... I should not be.

    // These represent (0,0), (1,0), (1,1), (0,1) scaled by tile size
    std::array<glm::vec2, 4> uvOffsets = {
        glm::vec2(0, 0),
        glm::vec2(UV_TILE_SIZE, 0),
        glm::vec2(UV_TILE_SIZE, UV_TILE_SIZE),
        glm::vec2(0, UV_TILE_SIZE)
    };

    for (int x = 0; x < 16; ++x) {
        for (int y = 100; y < 240; ++y) {
            for (int z = 0; z < 16; ++z) {
                // find faces of block

                BlockType b = getLocalBlockAt(x, y, z);
                // if block is empty, don't do anything
                if (b != EMPTY) {

                    for (const auto& blockNeighbor: blockNeighbors) {
                        int dx = blockNeighbor.direction.x;
                        int dy = blockNeighbor.direction.y;
                        int dz = blockNeighbor.direction.z;

                        // for opaque check if face is not border and get local block is EMPTY or Transparent
                        // for water check if neighbor is not water

                        // checks if block is on border of chunk or block is empty
                        if (!border(x, y, z, dx, dy, dz) || this->getLocalBlockAt(x + dx, y + dy, z + dz) == EMPTY) {
                            Direction dir = vecToDirection(glm::ivec3(dx, dy, dz));
                            glm::vec2 uvStart = getUVStartCoord(b, dir);

                            glm::vec4 nor = glm::vec4(blockNeighbor.direction, 0.f);
                            if (b == WATER || b == ICE) { // transparent

                                for (int i = 0; i < 4; i++) {
                                    glm::vec4 uv = glm::vec4(uvStart + uvOffsets[i], 0, 0);
                                    if (b == WATER) {
                                        uv.z = 1.f;
                                    }
                                    posColTransparent.push_back(glm::vec4(minX + x, y, minZ + z, 0) + blockNeighbor.faceData[i]);
                                    posColTransparent.push_back(uv);
                                    posColTransparent.push_back(nor);

                                }
                                for (int i = 0; i < 2; i++) {
                                    idxTransparent.push_back(minVertsTrans);
                                    idxTransparent.push_back(minVertsTrans + i + 1);
                                    idxTransparent.push_back(minVertsTrans + i + 2);
                                }
                                minVertsTrans += 4;

                            } else { // opaque
                                    for (int i = 0; i < 4; i++) {
                                        glm::vec4 uv = glm::vec4(uvStart + uvOffsets[i], 0, 0);

                                        if (b == LAVA) {
                                            uv.z = 1.f;
                                        }
                                        posColOpaque.push_back(glm::vec4(minX + x, y, minZ + z, 0) + blockNeighbor.faceData[i]);
                                        posColOpaque.push_back(uv);
                                        posColOpaque.push_back(nor);

                                    }
                                    // index of positions after parsed from interleaved
                                    // Two separate buffers for idx
                                    for (int i = 0; i < 2; i++) {
                                        idxOpaque.push_back(minVertsOpaque);
                                        idxOpaque.push_back(minVertsOpaque + i + 1);
                                        idxOpaque.push_back(minVertsOpaque + i + 2);
                                    }
                                    minVertsOpaque += 4;
                            }
                        }

                    }
                }
            }
        }
    }

    buffer(posColOpaque, idxOpaque, true);
    buffer(posColTransparent, idxTransparent, false);
}


void Chunk::createVBOdataOpaque() {
    // only create VBO data for block faces that lie on the boundary between an EMPTY block and a filled block

    // interleaved
    std::vector<glm::vec4> posCol;
    std::vector<GLuint> idx;

    // iterates over block neighbors
    std::array<BlockNeighbor, 6> blockNeighbors = {BlockNeighbor(glm::ivec3(1, 0, 0)),
                                                   BlockNeighbor(glm::ivec3(0, 1, 0)),
                                                   BlockNeighbor(glm::ivec3(0, 0, 1)),
                                                   BlockNeighbor(glm::ivec3(-1, 0, 0)),
                                                   BlockNeighbor(glm::ivec3(0, -1, 0)),
                                                   BlockNeighbor(glm::ivec3(0, 0, -1))};

    int minVerts = 0;
    // colors will be hardcoded for testing
    // For some reason I'm generating multiple layers... I should not be.

    // These represent (0,0), (1,0), (1,1), (0,1) scaled by tile size
    std::array<glm::vec2, 4> uvOffsets = {
        glm::vec2(0, 0),
        glm::vec2(UV_TILE_SIZE, 0),
        glm::vec2(UV_TILE_SIZE, UV_TILE_SIZE),
        glm::vec2(0, UV_TILE_SIZE)
    };

    for (int x = 0; x < 16; ++x) {
        for (int y = 130; y < 240; ++y) {
            for (int z = 0; z < 16; ++z) {
                // find faces of block

                BlockType b = getLocalBlockAt(x, y, z);
                // if block is empty, don't do anything
                if (b != EMPTY) {

                    for (const auto& blockNeighbor: blockNeighbors) {
                        int dx = blockNeighbor.direction.x;
                        int dy = blockNeighbor.direction.y;
                        int dz = blockNeighbor.direction.z;

                        // checks if block is on border of chunk or block is empty
                        if (!border(x, y, z, dx, dy, dz) || this->getLocalBlockAt(x + dx, y + dy, z + dz) == EMPTY) {
                            glm::vec4 col = glm::vec4(getColor(b), 1.f);
                            glm::vec4 nor = glm::vec4(blockNeighbor.direction, 0.f);
                            for (int i = 0; i < 4; i++) {
                                posCol.push_back(glm::vec4(minX + x, y, minZ + z, 0) + blockNeighbor.faceData[i]);
                                posCol.push_back(col);
                                posCol.push_back(nor);
                            }

                            // index of positions after parsed from interleaved
                            for (int i = 0; i < 2; i++) {
                                idx.push_back(minVerts);
                                idx.push_back(minVerts + i + 1);
                                idx.push_back(minVerts + i + 2);
                            }
                            minVerts += 4;
                        }

                    }
                }
            }
        }
    }

    // buffer(posCol, idx); // can't call from thread

    hasVBO = true;
}






void Chunk::createVBODataInThreadOpaque(std::vector<glm::vec4>& posCol, std::vector<GLuint>& idx) {
    // if (idx.size() == 0) {
        std::array<BlockNeighbor, 6> blockNeighbors = {BlockNeighbor(glm::ivec3(1, 0, 0)),
                                                       BlockNeighbor(glm::ivec3(0, 1, 0)),
                                                       BlockNeighbor(glm::ivec3(0, 0, 1)),
                                                       BlockNeighbor(glm::ivec3(-1, 0, 0)),
                                                       BlockNeighbor(glm::ivec3(0, -1, 0)),
                                                       BlockNeighbor(glm::ivec3(0, 0, -1))};

        int minVerts = 0;
        // colors will be hardcoded for testing
        // These represent (0,0), (1,0), (1,1), (0,1) scaled by tile size
        std::array<glm::vec2, 4> uvOffsets = {
            glm::vec2(0, 0),
            glm::vec2(UV_TILE_SIZE, 0),
            glm::vec2(UV_TILE_SIZE, UV_TILE_SIZE),
            glm::vec2(0, UV_TILE_SIZE)
        };

        for (int x = 0; x < 16; ++x) {
            for (int y = 0; y < 256; ++y) {
                for (int z = 0; z < 16; ++z) {
                    // find faces of block

                    BlockType b = getLocalBlockAt(x, y, z);
                    // if block is empty, don't do anything
                    if (b != EMPTY) {

                        for (const auto& blockNeighbor: blockNeighbors) {
                            int dx = blockNeighbor.direction.x;
                            int dy = blockNeighbor.direction.y;
                            int dz = blockNeighbor.direction.z;

                        if (!border(x, y, z, dx, dy, dz) || this->getLocalBlockAt(x + dx, y + dy, z + dz) == EMPTY || this->getLocalBlockAt(x + dx, y + dy, z + dz) == WATER) {
                            Direction dir = vecToDirection(glm::ivec3(dx, dy, dz));
                            glm::vec2 uvStart = getUVStartCoord(b, dir);

                            glm::vec4 nor = glm::vec4(blockNeighbor.direction, 0.f);
                            if (!(b == WATER || b == ICE) ) {
                                for (int i = 0; i < 4; i++) {
                                    glm::vec4 uv = glm::vec4(uvStart + uvOffsets[i], 0, 0);

                                    if (b == LAVA || b == WATER) {
                                        uv.z = 1.f;
                                    }
                                    posCol.push_back(glm::vec4(minX + x, y, minZ + z, 0) + blockNeighbor.faceData[i]);
                                    posCol.push_back(uv);
                                    posCol.push_back(nor);

                                }
                                // index of positions after parsed from interleaved
                                // Two separate buffers for idx
                                for (int i = 0; i < 2; i++) {
                                    idx.push_back(minVerts);
                                    idx.push_back(minVerts + i + 1);
                                    idx.push_back(minVerts + i + 2);
                                }
                                minVerts += 4;
                            }
                        }

                        }
                    }
                }
            }
        }
    // }
}

void Chunk::createVBODataInThreadTrans(std::vector<glm::vec4>& posCol, std::vector<GLuint>& idx) {
    // only create VBO data for block faces that lie on the boundary between an EMPTY block and a filled block

    // iterates over block neighbors
    std::array<BlockNeighbor, 6> blockNeighbors = {BlockNeighbor(glm::ivec3(1, 0, 0)),
                                                   BlockNeighbor(glm::ivec3(0, 1, 0)),
                                                   BlockNeighbor(glm::ivec3(0, 0, 1)),
                                                   BlockNeighbor(glm::ivec3(-1, 0, 0)),
                                                   BlockNeighbor(glm::ivec3(0, -1, 0)),
                                                   BlockNeighbor(glm::ivec3(0, 0, -1))};

    int minVerts = 0;
    // colors will be hardcoded for testing
    // For some reason I'm generating multiple layers... I should not be.

    // These represent (0,0), (1,0), (1,1), (0,1) scaled by tile size
    std::array<glm::vec2, 4> uvOffsets = {
        glm::vec2(0, 0),
        glm::vec2(UV_TILE_SIZE, 0),
        glm::vec2(UV_TILE_SIZE, UV_TILE_SIZE),
        glm::vec2(0, UV_TILE_SIZE)
    };

    for (int x = 0; x < 16; ++x) {
        for (int y = 0; y < 240; ++y) {
            for (int z = 0; z < 16; ++z) {
                // find faces of block

                BlockType b = getLocalBlockAt(x, y, z);
                // if block is empty, don't do anything
                if (b != EMPTY) {

                    for (const auto& blockNeighbor: blockNeighbors) {
                        int dx = blockNeighbor.direction.x;
                        int dy = blockNeighbor.direction.y;
                        int dz = blockNeighbor.direction.z;

                        // checks if block is on border of chunk or block is empty
                        if (!border(x, y, z, dx, dy, dz) || this->getLocalBlockAt(x + dx, y + dy, z + dz) == EMPTY) {
                            Direction dir = vecToDirection(glm::ivec3(dx, dy, dz));
                            glm::vec2 uvStart = getUVStartCoord(b, dir);
                            if (b == WATER && !border(x, y, z, dx, dy, dz) && chunkNeigborExists(dir)) continue;

                            glm::vec4 nor = glm::vec4(blockNeighbor.direction, 0.f);
                            if (b == WATER || b == ICE) {
                                for (int i = 0; i < 4; i++) {
                                    glm::vec4 uv = glm::vec4(uvStart + uvOffsets[i], 0, 0);

                                    if (b == LAVA || b == WATER) {
                                        uv.z = 1.f;
                                    }
                                    posCol.push_back(glm::vec4(minX + x, y, minZ + z, 0) + blockNeighbor.faceData[i]);
                                    posCol.push_back(uv);
                                    posCol.push_back(nor);

                                }
                                // index of positions after parsed from interleaved
                                // Two separate buffers for idx
                                for (int i = 0; i < 2; i++) {
                                    idx.push_back(minVerts);
                                    idx.push_back(minVerts + i + 1);
                                    idx.push_back(minVerts + i + 2);
                                }
                                minVerts += 4;
                            }
                        }

                    }
                }
            }
        }
    }

    hasVBO = true;
}

void Chunk::createVBOdataTrans() {
    // only create VBO data for block faces that lie on the boundary between an EMPTY block and a filled block

    // interleaved
    std::vector<glm::vec4> posCol;
    std::vector<GLuint> idx;

    // iterates over block neighbors
    std::array<BlockNeighbor, 6> blockNeighbors = {BlockNeighbor(glm::ivec3(1, 0, 0)),
                                                   BlockNeighbor(glm::ivec3(0, 1, 0)),
                                                   BlockNeighbor(glm::ivec3(0, 0, 1)),
                                                   BlockNeighbor(glm::ivec3(-1, 0, 0)),
                                                   BlockNeighbor(glm::ivec3(0, -1, 0)),
                                                   BlockNeighbor(glm::ivec3(0, 0, -1))};

    int minVerts = 0;
    // colors will be hardcoded for testing
    // For some reason I'm generating multiple layers... I should not be.

    // These represent (0,0), (1,0), (1,1), (0,1) scaled by tile size
    std::array<glm::vec2, 4> uvOffsets = {
        glm::vec2(0, 0),
        glm::vec2(UV_TILE_SIZE, 0),
        glm::vec2(UV_TILE_SIZE, UV_TILE_SIZE),
        glm::vec2(0, UV_TILE_SIZE)
    };

    for (int x = 0; x < 16; ++x) {
        for (int y = 130; y < 240; ++y) {
            for (int z = 0; z < 16; ++z) {
                // find faces of block

                BlockType b = getLocalBlockAt(x, y, z);
                // if block is empty, don't do anything
                if (b != EMPTY) {

                    for (const auto& blockNeighbor: blockNeighbors) {
                        int dx = blockNeighbor.direction.x;
                        int dy = blockNeighbor.direction.y;
                        int dz = blockNeighbor.direction.z;

                        Direction dir = vecToDirection(glm::ivec3(dx, dy, dz));
                        glm::vec2 uvStart = getUVStartCoord(b, dir);

                        BlockType neighborType;
                        if (!border(x, y, z, dx, dy, dz)) {
                            neighborType = getBlockNextChunk(glm::ivec3(x, y,z), dir);
                        } else {
                            neighborType = getLocalBlockAt(x + dx, y + dy, z + dz);
                        }

                        if (!isTransparentBlock(b) && neighborType != EMPTY) continue;

                        if (b == WATER && neighborType == WATER) continue;

                        glm::vec4 nor = glm::vec4(blockNeighbor.direction, 0.f);

                            for (int i = 0; i < 4; i++) {
                                glm::vec4 uv = glm::vec4(uvStart + uvOffsets[i], 0, 0);

                                if (b == LAVA || b == WATER) {
                                    uv.z = 1.f;
                                }
                                posCol.push_back(glm::vec4(minX + x, y, minZ + z, 0) + blockNeighbor.faceData[i]);
                                posCol.push_back(uv);
                                posCol.push_back(nor);

                            }
                            // index of positions after parsed from interleaved
                            // Two separate buffers for idx
                            for (int i = 0; i < 2; i++) {
                                idx.push_back(minVerts);
                                idx.push_back(minVerts + i + 1);
                                idx.push_back(minVerts + i + 2);
                            }
                            minVerts += 4;

                        // checks if block is on border of chunk or block is empty
                        // if (!border(x, y, z, dx, dy, dz) || this->getLocalBlockAt(x + dx, y + dy, z + dz) == EMPTY) {

                        // }

                    }
                }
            }
        }
    }

    buffer(posCol, idx, false);
}

bool Chunk::isTransparentBlock(BlockType b) const{
    return b == WATER || b == LAVA;
}

BlockType Chunk::getBlockNextChunk(glm::ivec3 pos, Direction dir) const {
    Chunk* c = m_neighbors.at(dir);
    glm::ivec3 neighborVec = directionToVec(dir);
    glm::ivec3 neighbor = pos;
    for (int i = 0; i < 3; i+= 2) {
        if (neighborVec[i] == -1) {
            neighbor[i] = 15;
        } else if (neighborVec[i] == 1) {
            neighbor[i] = 0;
        }
    }
    return c->getLocalBlockAt(neighbor.x, neighbor.y, neighbor.z);
}

// make sure that neighbors are not out of bounds
bool Chunk::border(int x, int y, int z, int dx, int dy, int dz) const {
    return (x + dx < 16 && x + dx >= 0
            && y + dy < 256 && y + dy >= 0
            && z + dz < 16 && z + dz >= 0);
}

bool Chunk::chunkNeigborExists(Direction dir) const {
    return m_neighbors.find(dir) != m_neighbors.end();
}

// just for testing, hardcoding
glm::vec3 Chunk::getColor(BlockType b) const {
    switch(b) {
    case GRASS:
        return glm::vec3(95.f, 159.f, 53.f) / 255.f;
        break;
    case DIRT:
        return glm::vec3(121.f, 85.f, 58.f) / 255.f;
        break;
    case STONE:
        return glm::vec3(0.5f);
        break;
    case WATER:
        return glm::vec3(0.f, 0.f, 0.75f);
        break;
    case SNOW:
        return glm::vec3(1.f);
        break;
    default:
        // Other block types are not yet handled, so we default to debug purple
        return glm::vec3(1.f, 0.f, 1.f);
    }
}

glm::vec2 Chunk::getUVStartCoord(const BlockType b, const Direction dir) const {
    switch(b) {
    case GRASS:
        if (dir == YPOS) {
            // GRASS TOP
            return glm::vec2(8, 13) * UV_TILE_SIZE;
        } else if (dir == YNEG) {
             // GRASS BOTTOM/DIRT
            return glm::vec2(2, 15) * UV_TILE_SIZE;
        } else {
            // GRASS SIDE
            return glm::vec2(3, 15) * UV_TILE_SIZE;
        }
        break;
    case DIRT:
        // DIRT
        return glm::vec2(2, 15) * UV_TILE_SIZE;
        break;
    case STONE:
        // STONE
        return glm::vec2(1, 15) * UV_TILE_SIZE;
        break;
    case WATER:
        // WATER
        return glm::vec2(13, 3) * UV_TILE_SIZE;
        break;
    case SNOW:
        // SNOW
        return glm::vec2(2, 11) * UV_TILE_SIZE;
        break;
    case ICE:
        // ICE
        return glm::vec2(3, 11) * UV_TILE_SIZE;
    case LAVA:
        // LAVA
        return glm::vec2(13, 1) * UV_TILE_SIZE;
    case BEDROCK:
        // LAVA
        return glm::vec2(1, 14) * UV_TILE_SIZE;
    case LEAF:
        return glm::vec2(4, 12) * UV_TILE_SIZE;
    default:
        // Other block types are not yet handled, so we default to debug purple
        return glm::vec2(10, 1) * UV_TILE_SIZE;
    }
}


void Chunk::buffer(std::vector<glm::vec4> &posCol, std::vector<GLuint> &idx, bool isOpaque) {

    // indices
    BufferType bufIdx = isOpaque ? INDEX_OPAQUE: INDEX_TRANS;
    // BufferType bufIdx = INDEX;
    generateBuffer(bufIdx);
    mp_context->printGLErrorLog();
    bindBuffer(bufIdx);
    mp_context->printGLErrorLog();
    mp_context->glBufferData(GL_ELEMENT_ARRAY_BUFFER, idx.size() * sizeof(GLuint), idx.data(), GL_STATIC_DRAW);
    mp_context->printGLErrorLog();

    indexCounts[bufIdx] = idx.size();

    BufferType bufInter = isOpaque ? INTERLEAVED_OPAQUE: INTERLEAVED_TRANS;

    // interleaved VBOs
    generateBuffer(bufInter);
    mp_context->printGLErrorLog();
    bindBuffer(bufInter);
    mp_context->printGLErrorLog();
    mp_context->glBufferData(GL_ARRAY_BUFFER, posCol.size() * sizeof(glm::vec4), posCol.data(), GL_STATIC_DRAW);

    hasVBO = true;
    hasBuffer = true;
}

int Chunk::getMinX() {
    return minX;
}

int Chunk::getMinZ() {
    return minZ;
}

float Chunk::noise2D(glm::vec2 p ) {
    return glm::fract(glm::sin(glm::dot(p, glm::vec2(127.1, 311.7))) *
                      43758.5453);
}

float Chunk::interpNoise2D(float x, float y) {
    int intX = int(floor(x));
    float fractX = glm::fract(x);
    int intY = int(floor(y));
    float fractY = glm::fract(y);

    float v1 = noise2D(glm::vec2(intX, intY));
    float v2 = noise2D(glm::vec2(intX + 1, intY));
    float v3 = noise2D(glm::vec2(intX, intY + 1));
    float v4 = noise2D(glm::vec2(intX + 1, intY + 1));

    float i1 = glm::mix(v1, v2, fractX);
    float i2 = glm::mix(v3, v4, fractX);
    return glm::mix(i1, i2, fractY);
}


float Chunk::fbm(glm::vec2 xz) {
    float total = 0;
    float persistence = 0.5f;
    int octaves = 8;
    float freq = 2.f;
    float amp = 0.5f;
    for(int i = 1; i <= octaves; i++) {
        total += interpNoise2D(xz[0] * freq,
                               xz[1] * freq) * amp;
        freq *= 2.f;
        amp *= persistence;
    }
    return total;
}

float Chunk::returnBlockDirt(int x, int z,float denom){
    float h = fbm((glm::vec2(float(x),float(z))/denom)); // In Range 0 to 1
    float scalar = 20.f;
    float amp = 0.5;

    float hScaled = h * scalar;
    float bottomOffset = 128.f; //
    float yLimit = hScaled + bottomOffset;

    return yLimit;
}

float Chunk::biomeBlender(int x, int z, float denom) {
    return fbm((glm::vec2(float(x),float(z))/denom));
}

float Chunk::returnBlockStone(int x, int z,float denom){
    float h = fbm((glm::vec2(float(x),float(z))/denom)); // In Range 0 to 1
    float scalar = 100.f;
    float amp = 0.5;

    float hScaled = h * scalar;
    float bottomOffset = 128.f;
    float yLimit = hScaled + bottomOffset;

    return yLimit;
}

glm::vec3 Chunk::random3(glm::vec3 p ) {
    return glm::fract(glm::sin(glm::vec3(glm::dot(p,glm::vec3(127.1, 311.7,245.5)),
                                         glm::dot(p,glm::vec3(269.5, 183.3,245.5)),
                                         glm::dot(p,glm::vec3(420.6, 631.2,245.5))
                                         )) * 43758.5453f);
}
float Chunk::surflet(glm::vec3 p, glm::vec3 gridPoint) {
    // Compute the distance between p and the grid point along each axis, and warp it with a
    // quintic function so we can smooth our cells
    glm::vec3 t2 = glm::abs(p - gridPoint);
    glm::vec3 t = glm::vec3(1.f) - 6.f * glm::pow(t2, glm::vec3(5.f)) + 15.f * glm::pow(t2, glm::vec3(4.f)) - 10.f * glm::pow(t2, glm::vec3(3.f));
    // Get the random vector for the grid point (assume we wrote a function random2
    // that returns a vec2 in the range [0, 1])
    glm::vec3 gradient = random3(gridPoint) * 2.f - glm::vec3(1., 1., 1.);
    // Get the vector from the grid point to P
    glm::vec3 diff = p - gridPoint;
    // Get the value of our height field by dotting grid->P with our gradient
    float height = glm::dot(diff, gradient);
    // Scale our height field (i.e. reduce it) by our polynomial falloff function
    return height * t.x * t.y * t.z;
}

float Chunk::perlinNoise3D(glm::vec3 p) { //BIG HOLE NOISE
    float surfletSum = 0.f;
    // Iterate over the four integer corners surrounding uv
    for(int dx = 0; dx <= 1; ++dx) {
        for(int dy = 0; dy <= 1; ++dy) {
            for(int dz = 0; dz <= 1; ++dz) {
                surfletSum += surflet(p, glm::floor(p) + glm::vec3(dx, dy, dz));
            }
        }
    }
    return surfletSum;
}


glm::vec2 Chunk::random2( glm::vec2 p ) {
    return glm::normalize(2.f * glm::fract(  glm::sin(glm::vec2(  glm::dot(p,glm::vec2(127.1,311.7)),  glm::dot(p,glm::vec2(269.5,183.3)) ))*43758.5453f) - 1.f);
}

float Chunk::surflet2(glm::vec2 P, glm::vec2 gridPoint)
{
    // Compute falloff function by converting linear distance to a polynomial (quintic smootherstep function)
    float distX = abs(P.x - gridPoint.x);
    float distY = abs(P.y - gridPoint.y);
    float tX = 1 - 6 * pow(distX, 5.0) + 15 * pow(distX, 4.0) - 10 * pow(distX, 3.0);
    float tY = 1 - 6 * pow(distY, 5.0) + 15 * pow(distY, 4.0) - 10 * pow(distY, 3.0);

    // Get the random vector for the grid point
    glm::vec2 gradient = random2(gridPoint);
    //  //std::cout << "gradient: " << gradient[0] << "," << gradient[1] << std::endl;

    // Get the vector from the grid point to P
    glm::vec2 diff = P - gridPoint;
    //  //std::cout << "Diff: " << diff[0] << "," << diff[1] << std::endl;

    // Get the value of our height field by dotting grid->P with our gradient
    float height = glm::dot(diff, gradient);
    //  //std::cout << "Height(surflet): " << height << std::endl;
    //  //std::cout << "tX,tY" << tX << "," << tY << std::endl;


    // Scale our height field (i.e. reduce it) by our polynomial falloff function
    float result = height * tX * tY;
    return result;
}

float Chunk::PerlinNoise(glm::vec2 uv)
{
    // Tile the space
    glm::vec2 uvXLYL = glm::floor(uv);
    glm::vec2 uvXHYL = uvXLYL + glm::vec2(1.f,0);
    glm::vec2 uvXHYH = uvXLYL + glm::vec2(1.f,1.f);
    glm::vec2 uvXLYH = uvXLYL + glm::vec2(0.f,1.f);

    return surflet2(uv, uvXLYL) + surflet2(uv, uvXHYL) + surflet2(uv, uvXHYH) + surflet2(uv, uvXLYH);
}

glm::vec4 Chunk::buildTrees() {
    glm::vec4 spawnPositionHeight = glm::vec4();
    float treeNoise = PerlinNoise(glm::vec2(float(minX)+0.1f,float(minZ)+0.1f) * 3.f);
    treeNoise = abs(treeNoise);
    // std::cout << "TREE NOISE: " << treeNoise << std::endl;
    int offset = int(14 * treeNoise);
    // std::cout << "Within Chunk Offset: " << offset << std::endl;
    int level = 0;
    int treeRadius = 4;
    treeRadius = int(glm::floor(treeRadius * treeNoise+0.3)) + 2;
    // std::cout << "Tree Radius:" << treeRadius << std::endl;

    int newX = 0+offset+treeRadius;
    int newZ = 0+offset+treeRadius;

    // int treeHeight = int(20 * treeNoise);
    int treeProposedHeight = int(20 * fmax(0.2f,fmin(1.f,treeNoise+0.3)));
    int treeHeight = fmax(4,treeProposedHeight);
    // int treeHeight = 10;
    // std::cout << "Tree Height:" << treeHeight << std::endl;


    int groundLevel = 0;
    //Find ground level (first empty block)
    for(int blockY = 129; blockY<140; blockY++) {
        if(getLocalBlockAt(newX,blockY,newZ) != EMPTY){

        } else {
            groundLevel = blockY;
            break;
        }
    }

    if(getLocalBlockAt(newX,groundLevel-1,newZ) == WATER){
        //Don't build a tree on water
    } else {



        //Build the tree starting from ground level
        //Build the Trunk

        //DONT DO THIS STEP IF SPAWINING ENTITIES
        // for(int blockY = groundLevel; blockY<groundLevel+treeHeight; blockY++) {
        //     setLocalBlockAt(newX, blockY, newZ, STONE);
        // }

        //Spawn Point for the entity
        spawnPositionHeight = glm::vec4(newX+minX,groundLevel,newZ+minZ,treeHeight);
        std::cout << "SPAWN POS HEIGHT: " << spawnPositionHeight[0] << std::endl;


        //Build Tree Leaves:

        //RANDOMIZED TREE
        // for(int blockY = groundLevel+6; blockY<(groundLevel+6+treeRadius); blockY++){
        //     if(level == 0 || level == 1){
        //         treeRadius = treeRadius;
        //     } else if (treeRadius >=1) {
        //         treeRadius = treeRadius - 1;
        //     } else {
        //         treeRadius = 1;
        //     }

        //     for(int blockX = newX-treeRadius; blockX<=newX+treeRadius; blockX++){
        //         for(int blockZ = newZ-treeRadius; blockZ<=newZ+treeRadius; blockZ++){
        //             if(blockX != newX || blockZ != newZ){
        //                 setLocalBlockAt(blockX, blockY, blockZ, GRASS);
        //             }
        //         }
        //     }

        //     level = level+1;
        // }


        //DEFAULT TREE
        treeRadius = 2;
        for(int blockY = groundLevel+treeHeight-5; blockY<(groundLevel+treeHeight); blockY++){
            if(level == 0 || level == 1){
                treeRadius = treeRadius;
            } else if ( level == 2) {
                treeRadius = treeRadius - 1;
            } else if (level == 3) {
                treeRadius = treeRadius;
            } else if(level == 4){
                treeRadius = 0;
            }


            // bool c0 = (level == 0) && (blockX = newX-treeRadius);
            // bool c1 = (level == 1) && (blockZ = newZ+treeRadius);
            // bool c2 = (level == 2) && (blockZ = newZ-treeRadius);
            // bool c3 = (level == 3) && (blockX = newX+treeRadius);
            bool corner = true;
            for(int blockX = newX-treeRadius; blockX<=newX+treeRadius; blockX++){
                for(int blockZ = newZ-treeRadius; blockZ<=newZ+treeRadius; blockZ++){
                    if(blockX != newX || blockZ != newZ){
                        //Missing Block Criteria


                            setLocalBlockAt(blockX, blockY, blockZ, GRASS);

                        // setLocalBlockAt(blockX, blockY, blockZ, GRASS);

                    }
                }
            }

            level = level+1;
        }



    }
    return spawnPositionHeight;
}



float Chunk::returnCave(int x, int y, int z,float denom) {
    float noiseOffset = 1.0f;
    float fract = fbm(glm::vec2(x,z));
    float h1 = perlinNoise3D((glm::vec3(float(x)*noiseOffset,float(y)*noiseOffset,float(z)*noiseOffset)/denom)); // In Range 0 to 1
    float h = (h1+1.0)/2.0;
    float scalar = 255.f;
    float amp = 0.5;
    float hScaled = h * scalar;
    float bottomOffset = 0.f;
    float yLimit = hScaled + bottomOffset * fract;
    return yLimit;
}

void Chunk::populateChunk() {
    //Archipelago
    /* int biomeDenom = 300;
    int mountainDenom = 30;
    int grassDenom = 30;


    //Bigger
    // int biomeDenom = 100;
    // int mountainDenom = 100;
    // int grassDenom = 100;

    for(int blockX = 0; blockX < 16; blockX++){
        for(int blockZ = 0; blockZ< 16; blockZ++){
            //Do magic
            int currX = blockX + minX;
            int currZ = blockZ + minZ;
            float t = biomeBlender(currX,currZ,biomeDenom);
            float mountainH = returnBlockStone(currX,currZ,mountainDenom);
            mountainH = floor(mountainH);
            float grassH = returnBlockDirt(currX,currZ,grassDenom);
            grassH = floor(grassH);
            t = glm::smoothstep(0.5f,0.6f,t);
            t = 0.f;
            float adjustH = glm::mix(grassH,mountainH,t);
            adjustH = glm::floor(adjustH);
            for(int blockY = 0; blockY< 256; blockY++){ //GOING UP A COLUMN

                int currY = blockY;

                //Work with the current values
                if(currY >= 0 && currY <= 128){ //STONE 0 - 128
                    setLocalBlockAt(blockX, currY, blockZ, STONE);
                } else if(currY> 128 && currY<=255) { //Parse other Block Types
                    if(t > 0.5 ) {
                        if(currY <= adjustH) { //STONE
                            if(currY > 200) {
                                setLocalBlockAt(blockX, currY, blockZ, SNOW);
                            } else {
                                setLocalBlockAt(blockX, currY, blockZ, STONE);
                            }
                        } else if(currY > 128 && currY<=138) { //WATER:
                            //If block has not been set yet, and is within y = 128-138, set to water
                            setLocalBlockAt(blockX, currY, blockZ, WATER);
                        }
                    } else if(t <= 0.5) {
                        if(currY == adjustH) {
                            if(currY <138) {
                                setLocalBlockAt(blockX, currY, blockZ, DIRT);
                            } else {
                                setLocalBlockAt(blockX, currY, blockZ, GRASS);
                            }
                        } else if(currY < adjustH){ //DIRT & GRASS
                            setLocalBlockAt(blockX, currY, blockZ, DIRT);
                        } else if(currY > 128 && currY<=138){ //WATER:
                            setLocalBlockAt(blockX, currY, blockZ, WATER);
                        }
                    }
                }

            }
        }
    } */

    //Archipelago
    int biomeDenom = 300;
    int mountainDenom = 30;
    int grassDenom = 30;
    //Bigger
    // int biomeDenom = 100;
    // int mountainDenom = 100;
    // int grassDenom = 100;
    int testVar = 0;
    for(int blockX = 0; blockX< 16; blockX++){
        for(int blockZ = 0; blockZ< 16; blockZ++){
            //Do magic
            int currX = blockX + minX;
            int currZ = blockZ + minZ;
            float t = biomeBlender(currX,currZ,biomeDenom);
            float mountainH = returnBlockStone(currX,currZ,mountainDenom);
            mountainH = floor(mountainH);
            float grassH = returnBlockDirt(currX,currZ,grassDenom);
            grassH = floor(grassH);
            t = glm::smoothstep(0.5f,0.6f,t);
            //FORCE T
            t = 0.f;
            float adjustH = glm::mix(grassH,mountainH,t);
            adjustH = glm::floor(adjustH);
            //  //std::cout << "T(Biome): " << t << std::endl;
            for(int blockY = 0; blockY< 256; blockY++){ //GOING UP A COLUMN
                int currY = blockY;
                //float caveH = returnCave(currX,currY,currZ,30.f);
                //caveH = floor(caveH);
                //  //std::cout << "AdjustH: " << adjustH << std::endl;
                //Work with the current values
                if(currY >= 0 && currY <= 128) { //STONE 0 - 128
                    if(currY >= 10 && currY <= 128) {
                        //std::cout << caveH << std::endl;
                        //CAVE GEN 1
                        // if(currY > caveH) {
                        //     setGlobalBlockAt(currX, currY, currZ, EMPTY);
                        // } else if(currY == caveH){
                        //     setGlobalBlockAt(currX, currY, currZ, SNOW);
                        // } else {
                        //     setGlobalBlockAt(currX, currY, currZ, STONE);
                        // }
                        setLocalBlockAt(blockX, currY, blockZ, STONE);
                    } else if(currY <= 128) {
                        setLocalBlockAt(blockX, currY, blockZ, STONE);
                    }
                }
                else if(currY> 128 && currY<=255) { //Parse other Block Types
                    //  //std::cout << "After currY: " << currY << std::endl;
                    // currY*=adjustH;
                    // currY = adjustH;
                    if(t > 0.5 ) {
                        // isBlockStone(currX,currY,currZ,30)
                        if(currY <= adjustH) { //STONE
                            if(currY > 200) {
                                setLocalBlockAt(blockX, currY, blockZ, SNOW);
                            } else {
                                setLocalBlockAt(blockX, currY, blockZ, STONE);
                            }
                        } else if(currY > 128 && currY<=138) { //WATER:
                            //If block has not been set yet, and is within y = 128-138, set to water
                            setLocalBlockAt(blockX, currY, blockZ, WATER);
                        }
                    } else if(t <= 0.5) {
                        //isBlockDirt(currX,currY,currZ,30)
                        //  //std::cout << "Compare:" << currY << ", " << grassH << std::endl;
                        if(currY == adjustH) {
                            if(currY <138) {
                                setLocalBlockAt(blockX, currY, blockZ, DIRT);
                            } else {
                                setLocalBlockAt(blockX, currY, blockZ, GRASS);
                            }
                        } else if(currY < adjustH){ //DIRT & GRASS
                            setLocalBlockAt(blockX, currY, blockZ, DIRT);
                        } else if(currY > 128 && currY<=138){ //WATER:
                            //If block has not been set yet, and is within y = 128-138, set to water
                            setLocalBlockAt(blockX, currY, blockZ, WATER);
                        }
                    }
                    ///CAVE ENTRANCE GENERATION:
                    // if(currY > caveH){
                    //     setGlobalBlockAt(currX, currY, currZ, EMPTY);
                    // }
                }
            }
        }
    }

    // buildTrees(minX,minZ);

    //CARVE
    // for(int blockX = 0; blockX< 16; blockX++) {
    //     for(int blockZ = 0; blockZ< 16; blockZ++) {
    //         for(int blockY = 0; blockY<= 138; blockY++) {
    //             int currX = blockX +minX;
    //             int currZ = blockZ +minZ;
    //             float offset = fbm(glm::vec2(float(currX),float(currZ)));
    //             if(blockY > 128) {
    //                 float noise = perlinNoise3D(glm::vec3(currX,blockY,currZ) / 90.f);
    //                 if(noise > 0.05) {
    //                     // setGlobalBlockAt(blockX, blockY, blockZ, EMPTY);
    //                 } else {
    //                 }

    //             } else {
    //                 // float noise =  0.5 + 0.5 * Pseudo3dNoise(glm::vec3(float(blockX+0.3f)/2.f,float(blockY+0.3f)/2.f,float(blockZ+0.3f))/40.f);
    //                 // METHOD 2: Best so far
    //                 float noise1 = perlinNoise3D(glm::vec3(float(currX +0.3f),float(currZ +0.3f),float(blockY+0.3f)*5.f) / 40.f);
    //                 //METHOD 3
    //                 // float tempDenom = 1000.f;
    //                 // float newX = WorleyNoise(glm::vec2(blockX+0.3f,blockZ+0.3f)/tempDenom);
    //                 // float newY = WorleyNoise(glm::vec2(blockZ+0.3f,blockY+0.3f)/tempDenom);
    //                 // float newZ = WorleyNoise(glm::vec2(blockZ+0.3f,blockX+0.3f)/tempDenom);
    //                 // float noise = perlinNoise3D(glm::vec3(newX*blockX,newZ*blockZ,newY*blockY) / 400.f);
    //                 //METHOD 4: SECOND BEST
    //                 // float noise2 = perlinNoise3D(glm::vec3(blockX,blockZ,blockY) / 25.f);
    //                 float noise2 = perlinNoise3D(glm::vec3(currX,blockY,currZ) / 25.f);
    //                 float noise = noise2*0.2/noise1;

    //                 noise = abs(noise);
    //                 if(noise > 0.2) {
    //                     if(blockY < 25 && blockY > 0) {
    //                         this->setLocalBlockAt(blockX, blockY, blockZ, LAVA);
    //                     } else {
    //                         this->setLocalBlockAt(blockX, blockY, blockZ, EMPTY);
    //                     }
    //                 } else {
    //                     // setGlobalBlockAt(blockX, blockY, blockZ, STONE);
    //                     // setGlobalBlockAt(blockX, blockY, blockZ, EMPTY);
    //                 }
    //             }
    //         }
    //     }
    // }

    // //Set Bedrock
    // for(int blockX = minX; blockX< minX+16; blockX++){
    //     for(int blockZ = minZ; blockZ< minZ+16; blockZ++){
    //         this->setLocalBlockAt(blockX - minX, 0, blockZ - minZ, BEDROCK);
    //     }
    // }
}

/* void Chunk::buffer() {

    if (idx.size() > 0) {
        // indices
        generateBuffer(INDEX);
        bindBuffer(INDEX);
        mp_context->glBufferData(GL_ELEMENT_ARRAY_BUFFER, idx.size() * sizeof(GLuint), idx.data(), GL_STATIC_DRAW);

        indexCounts[INDEX] = idx.size();

        // interleaved VBOs
        generateBuffer(INTERLEAVED);
        bindBuffer(INTERLEAVED);
        mp_context->glBufferData(GL_ARRAY_BUFFER, posCol.size() * sizeof(glm::vec4), posCol.data(), GL_STATIC_DRAW);

        hasVBO = true;
    }
=======
    mp_context->printGLErrorLog();
>>>>>>> origin/check_2-merge_test
} */
