#include "chunk.h"
#include <iostream>

Chunk::Chunk(int x, int z, OpenGLContext* context) :
    Drawable(context),
    m_blocks(), minX(x), minZ(z), m_neighbors{{XPOS, nullptr}, {XNEG, nullptr}, {ZPOS, nullptr}, {ZNEG, nullptr}},
    hasVBO(false), posCol(), idx()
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
    // For some reason I'm generating multiple layers... I should not be.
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

    buffer(posCol, idx); // can't call from thread

    hasVBO = true;
}

void Chunk::createVBODataInThread(std::vector<glm::vec4>& posCol, std::vector<GLuint>& idx) {
    if (idx.size() == 0) {
        std::array<BlockNeighbor, 6> blockNeighbors = {BlockNeighbor(glm::ivec3(1, 0, 0)),
                                                       BlockNeighbor(glm::ivec3(0, 1, 0)),
                                                       BlockNeighbor(glm::ivec3(0, 0, 1)),
                                                       BlockNeighbor(glm::ivec3(-1, 0, 0)),
                                                       BlockNeighbor(glm::ivec3(0, -1, 0)),
                                                       BlockNeighbor(glm::ivec3(0, 0, -1))};

        int minVerts = 0;
        // colors will be hardcoded for testing
        // For some reason I'm generating multiple layers... I should not be.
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
    }

}


// make sure that neighbors are not out of bounds
bool Chunk::border(int x, int y, int z, int dx, int dy, int dz) const {
    return (x + dx < 16 && x + dx >= 0
            && y + dy < 256 && y + dy >= 0
            && z + dz < 16 && z + dz >= 0);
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

void Chunk::buffer(std::vector<glm::vec4> &posCol, std::vector<GLuint> &idx) {

    // std::cout << "BUFFERING: " << minX << minZ << std::endl;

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

void Chunk::populateChunk() {
    //Archipelago
    int biomeDenom = 300;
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
                            //If block has not been set yet, and is within y = 128-138, set to water
                            setLocalBlockAt(blockX, currY, blockZ, WATER);
                        }
                    }
                }

            }
        }
    }
}

void Chunk::buffer() {

    std::cout << "BUFFERING NO ARGS: " << minX << minZ << std::endl;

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
}
