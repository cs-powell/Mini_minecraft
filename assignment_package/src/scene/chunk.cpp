#include "chunk.h"
#include <iostream>


Chunk::Chunk(int x, int z, OpenGLContext* context) :
    Drawable(context),
    m_blocks(), minX(x), minZ(z), m_neighbors{{XPOS, nullptr}, {XNEG, nullptr}, {ZPOS, nullptr}, {ZNEG, nullptr}}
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

    buffer(posCol, idx, true);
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

                        if (!isTransparentBlock(b)) continue;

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
    for (int i = 0; i < 2; i++) {
        if (neighborVec[i] == -1) {
            neighbor[i] = 15;
        } else if (neighborVec[i] == -1) {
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
    default:
        // Other block types are not yet handled, so we default to debug purple
        return glm::vec2(7, 1) * UV_TILE_SIZE;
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
    mp_context->printGLErrorLog();
}
