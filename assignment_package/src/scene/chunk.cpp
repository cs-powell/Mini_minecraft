#include "chunk.h"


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

                        // might not need bound checking, but just in case
                        if (boundChecking(x, y, z, dx, dy, dz)) {
                            if (this->getLocalBlockAt(x + dx, y + dy, z + dz) == EMPTY) {
                                glm::vec3 col = getColor(b);
                                for (int i = 0; i < 4; i++) {
                                    posCol.push_back(glm::vec4(minX + x, y, minZ + z, 0) + blockNeighbor.faceData[i]);
                                    posCol.push_back(glm::vec4(col, 1.f));
                                    posCol.push_back(blockNeighbor.nor);
                                }

                                // index of positions after parsed from interleaved
                                for (int i = 0; i < 2; i++) {
                                    idx.push_back(minVerts);
                                    idx.push_back(minVerts + i + 1);
                                    idx.push_back(minVerts + i + 2);
                                }

                                minVerts = posCol.size() / 3;

                            }

                        }

                    }

                    // bad implementation, will delete
                    // check block neighbors
                    /* for (int dx = -1; dx <= 1; ++dx) {
                        for (int dy = -1; dy <= 1; ++dy) {
                            for (int dz = -1; dz <= 1; ++dz) {
                                // doesn't matter even if original block
                                // original block should not be empty
                                // one direction should stay the same (only checking bordering faces)
                                if (boundChecking(x, y, z, dx, dy, dz)) {
                                    // z changes
                                    glm::vec3 col = getColor(b);
                                    // CHECK THAT THESE ARE CCW?? idk if that affects anything
                                    if ((dx == 0 && dy == 0) && this->getLocalBlockAt(x + dx, y + dy, z + dz) == EMPTY) {
                                        // interleaving: pos then col then pos then col
                                        // pos first
                                        posCol.push_back(glm::vec4(minX + x + 1, y + 1, minZ + z + dz, 1));
                                        posCol.push_back(glm::vec4(col, 1));

                                        // HARDCODED NORMALS PLS FIX
                                        posCol.push_back(glm::vec4(0, 0, 1, 1));
                                        posCol.push_back(glm::vec4(minX + x, y + 1, minZ + z + dz, 1));
                                        posCol.push_back(glm::vec4(col, 1));
                                        posCol.push_back(glm::vec4(0, 0, 1, 1));
                                        posCol.push_back(glm::vec4(minX + x, y, minZ + z + dz, 1));
                                        posCol.push_back(glm::vec4(col, 1));
                                        posCol.push_back(glm::vec4(0, 0, 1, 1));
                                        posCol.push_back(glm::vec4(minX + x + 1, y, minZ + z + dz, 1));
                                        posCol.push_back(glm::vec4(col, 1));
                                        posCol.push_back(glm::vec4(0, 0, 1, 1));
                                    } else if ((dy == 0 && dz == 0) && this->getLocalBlockAt(x + dx, y + dy, z + dz) == EMPTY) {
                                        posCol.push_back(glm::vec4(minX + x + dx, y + 1, minZ + z - 1, 1));
                                        posCol.push_back(glm::vec4(col, 1));
                                        posCol.push_back(glm::vec4(0, 0, 1, 1));
                                        posCol.push_back(glm::vec4(minX + x + dx, y + 1, minZ + z, 1));
                                        posCol.push_back(glm::vec4(col, 1));
                                        posCol.push_back(glm::vec4(0, 0, 1, 1));
                                        posCol.push_back(glm::vec4(minX + x + dx, y, minZ + z, 1));
                                        posCol.push_back(glm::vec4(col, 1));
                                        posCol.push_back(glm::vec4(0, 0, 1, 1));
                                        posCol.push_back(glm::vec4(minX + x + dx, y, minZ + z - 1, 1));
                                        posCol.push_back(glm::vec4(col, 1));
                                        posCol.push_back(glm::vec4(0, 0, 1, 1));
                                    } else if ((dx == 0 && dz == 0) && this->getLocalBlockAt(x + dx, y + dy, z + dz) == EMPTY) {
                                        posCol.push_back(glm::vec4(minX + x + 1, y + dy, minZ + z - 1, 1));
                                        posCol.push_back(glm::vec4(col, 1));
                                        posCol.push_back(glm::vec4(0, 0, 1, 1));
                                        posCol.push_back(glm::vec4(minX + x, y + dy, minZ + z - 1, 1));
                                        posCol.push_back(glm::vec4(col, 1));
                                        posCol.push_back(glm::vec4(0, 0, 1, 1));
                                        posCol.push_back(glm::vec4(minX + x, y + dy, minZ + z, 1));
                                        posCol.push_back(glm::vec4(col, 1));
                                        posCol.push_back(glm::vec4(0, 0, 1, 1));
                                        posCol.push_back(glm::vec4(minX + x + 1, y + dy, minZ + z, 1));
                                        posCol.push_back(glm::vec4(col, 1));
                                        posCol.push_back(glm::vec4(0, 0, 1, 1));
                                    } else {
                                        continue;
                                    }

                                    for (int i = 0; i < 2; i++) {
                                        idx.push_back(posCol.size() - 12);
                                        idx.push_back(posCol.size() - 12 + 3 * i + 3);
                                        idx.push_back(posCol.size() - 12 + 3 * i + 6);
                                    }


                                }
                            }
                        }
                    } */
                }
            }
        }
    }

    buffer(posCol, idx);
}

void Chunk::checkFace(int x, int y, int z, int dx, int dy, int dz, int nonZero) {

}

// make sure that neighbors are not out of bounds
bool Chunk::boundChecking(int x, int y, int z, int dx, int dy, int dz) {
    return (x + dx < 16 && x + dx >= 0
            && y + dy < 256 && y + dy >= 0
            && z + dz < 16 && z + dz >= 0);
}

// just for testing, hardcoding
glm::vec3 Chunk::getColor(BlockType b) {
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
    default:
        // Other block types are not yet handled, so we default to debug purple
        return glm::vec3(1.f, 0.f, 1.f);
    }
}

void Chunk::buffer(std::vector<glm::vec4> posCol, std::vector<GLuint> idx) {

    // indices
    generateBuffer(INDEX);
    bindBuffer(INDEX);
    mp_context->glBufferData(GL_ELEMENT_ARRAY_BUFFER, idx.size() * sizeof(GLuint), idx.data(), GL_STATIC_DRAW);

    indexCounts[INDEX] = idx.size();

    // interleaved VBOs
    generateBuffer(INTERLEAVED);
    bindBuffer(INTERLEAVED);
    mp_context->glBufferData(GL_ARRAY_BUFFER, posCol.size() * sizeof(glm::vec4), posCol.data(), GL_STATIC_DRAW);
}

/* void Chunk::makeNeighbors() {
    for (const auto& neighbor: m_neighbors) {
        if (neighbor.second == nullptr) {

        }
    }
} */

std::unordered_map<Direction, Chunk*, EnumHash> Chunk::getNeighbors() {
    return m_neighbors;
}
