#pragma once
#include "smartpointerhelp.h"
#include "glm_includes.h"
#include <array>
#include <unordered_map>
#include <cstddef>
#include "drawable.h"

//using namespace std;

// C++ 11 allows us to define the size of an enum. This lets us use only one byte
// of memory to store our different block types. By default, the size of a C++ enum
// is that of an int (so, usually four bytes). This *does* limit us to only 256 different
// block types, but in the scope of this project we'll never get anywhere near that many.
enum BlockType : unsigned char
{
    EMPTY, GRASS, DIRT, STONE, WATER, SNOW, LAVA, ICE, BEDROCK, LEAF
};

// The six cardinal directions in 3D space
enum Direction : unsigned char
{
    XPOS, XNEG, YPOS, YNEG, ZPOS, ZNEG
};

class Chunk;

// will need to modify struct to hold opaque/translucent buffers
struct ChunkVBOData {
    Chunk* representedChunk;
    std::vector<glm::vec4> opaqueVert;
    std::vector<GLuint> opaqueIndex;
    std::vector<glm::vec4> transVert;
    std::vector<GLuint> transIndex;

    ChunkVBOData(Chunk* c)
        : representedChunk(c)
    {}

    ChunkVBOData(Chunk* c, std::vector<glm::vec4>& vertData, std::vector<GLuint> indexData)
        : representedChunk(c), opaqueVert(vertData), opaqueIndex(indexData)
    {}

    ChunkVBOData(Chunk* c, std::vector<glm::vec4>& oVert, std::vector<GLuint> oIndex,
                 std::vector<glm::vec4>& tVert, std::vector<GLuint>& tIndex)
        : representedChunk(c), opaqueVert(oVert), opaqueIndex(oIndex),
        transVert(tVert), transIndex(tIndex)
    {}
};

static glm::ivec3 directionToVec(Direction d);


static Direction vecToDirection(const glm::ivec3& offset);
// Lets us use any enum class as the key of a
// std::unordered_map
struct EnumHash {
    template <typename T>
    size_t operator()(T t) const {
        return static_cast<size_t>(t);
    }
};

struct BlockNeighbor {
    glm::ivec3 direction;
    std::array<glm::vec4, 4> faceData;
    glm::vec4 nor;

    BlockNeighbor(glm::ivec3 d)
        : direction(d)
    {
        // lower left is x = z = 0
        if (direction.x != 0) { // change in x
            faceData = {glm::vec4(direction, 1.f), glm::vec4(direction + glm::ivec3(0, 0, 1), 1.f),
                        glm::vec4(direction + glm::ivec3(0, 1, 1), 1.f), glm::vec4(direction + glm::ivec3(0, 1, 0), 1.f)};
        }
        if (direction.y != 0) {
            faceData = {glm::vec4(direction + glm::ivec3(0, 0, 1), 1.f), glm::vec4(direction, 1.f),
                        glm::vec4(direction + glm::ivec3(1, 0, 0), 1.f), glm::vec4(direction + glm::ivec3(1, 0, 1), 1.f)};
        }
        if (direction.z != 0) {
            faceData = {glm::vec4(direction, 1.f), glm::vec4(direction + glm::ivec3(1, 0, 0), 1.f),
                        glm::vec4(direction + glm::ivec3(1, 1, 0), 1.f), glm::vec4(direction + glm::ivec3(0, 1, 0), 1.f)};
        }

        // have to handle negative directions because we don't actually want to subtract anything, just take the other side of the cube
        if (direction.x == -1) {
            for (int i = 0; i < 4; i++) {
                faceData[i] += glm::vec4(1, 0, 0, 0);
            }
        }

        if (direction.y == -1) {
            for (int i = 0; i < 4; i++) {
                faceData[i] += glm::vec4(0, 1, 0, 0);
            }
        }

        if (direction.z == -1) {
            for (int i = 0; i < 4; i++) {
                faceData[i] += glm::vec4(0, 0, 1, 0);
            }
        }

        nor = glm::vec4(direction, 0.f);
    }
};

// One Chunk is a 16 x 256 x 16 section of the world,
// containing all the Minecraft blocks in that area.
// We divide the world into Chunks in order to make
// recomputing its VBO data faster by not having to
// render all the world at once, while also not having
// to render the world block by block.

// TODO have Chunk inherit from Drawable
class Chunk : public Drawable {
private:
    // All of the blocks contained within this Chunk
    std::array<BlockType, 65536> m_blocks;

    // The coordinates of the chunk's lower-left corner in world space
    int minX, minZ;
    // This Chunk's four neighbors to the north, south, east, and west
    // The third input to this map just lets us use a Direction as
    // a key for this map.
    // These allow us to properly determine
    std::unordered_map<Direction, Chunk*, EnumHash> m_neighbors;

    bool border(int x, int y, int z, int dx, int dy, int dz) const;
    bool chunkNeigborExists(Direction dir) const;
    BlockType getBlockNextChunk(glm::ivec3 pos, Direction dir) const;
    glm::vec3 getColor(BlockType b) const;

    glm::vec2 getUVStartCoord(const BlockType b, const Direction dir) const;

    glm::ivec3 globalToLocalCoords(const glm::ivec3 &pos, Direction dir) const;
    bool isTransparentBlock(BlockType b) const;
public:
    glm::vec4 buildTrees();
    float PerlinNoise(glm::vec2 uv);
    float surflet2(glm::vec2 P, glm::vec2 gridPoint);
    glm::vec2 random2( glm::vec2 p );
    const float UV_TILE_SIZE = 1.f / 16.f;
    Chunk(int x, int z, OpenGLContext* context);
    BlockType getLocalBlockAt(unsigned int x, unsigned int y, unsigned int z) const;
    BlockType getLocalBlockAt(int x, int y, int z) const;
    void setLocalBlockAt(unsigned int x, unsigned int y, unsigned int z, BlockType t);
    void linkNeighbor(uPtr<Chunk>& neighbor, Direction dir);
    void createVBOdata() override;

    int getMinX();
    int getMinZ();

    bool hasVBO;
    bool hasBuffer;

    void populateChunk();

    float noise2D(glm::vec2 p);
    float interpNoise2D(float x, float y);
    float fbm(glm::vec2 xz);
    float returnBlockDirt(int x, int z, float denom);
    float biomeBlender(int x, int z, float denom);
    float returnBlockStone(int x, int z, float denom);

    void createVBODataInThread(std::vector<glm::vec4>& posCol, std::vector<GLuint>& idx);

    void buffer(std::vector<glm::vec4>& posCol, std::vector<GLuint>& idx);

    void buffer();

    std::vector<GLuint> idx;

    void createVBOdataOpaque();
    void createVBOdataTrans();

    void createVBODataInThreadOpaque(std::vector<glm::vec4>& posCol, std::vector<GLuint>& idx);
    void createVBODataInThreadTrans(std::vector<glm::vec4>& posCol, std::vector<GLuint>& idx);

    void buffer(std::vector<glm::vec4>& posCol, std::vector<GLuint>& idx, bool isOpaque);

    static glm::vec3 random3(glm::vec3 p );
    static float surflet(glm::vec3 p, glm::vec3 gridPoint);
    static float perlinNoise3D(glm::vec3 p);
    float returnCave(int x, int y, int z,float denom);
};
