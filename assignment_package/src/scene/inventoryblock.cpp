#include "inventoryblock.h"

InventoryBlock::~InventoryBlock()
{}

void InventoryBlock::createVBOdata()
{
    GLuint idx[6] = {0, 1, 2, 0, 2, 3};
    glm::vec4 pos[4] = {glm::vec4(0, 0, 0, 1), glm::vec4(1, 0, 0, 1),
                        glm::vec4(1, 1, 0, 1), glm::vec4(0, 1, 0, 1)};

    // all from Chunk - maybe refactor?

    // These represent (0,0), (1,0), (1,1), (0,1) scaled by tile size
    std::array<glm::vec2, 4> uvOffsets = {
        glm::vec2(0, 0),
        glm::vec2(UV_TILE_SIZE, 0),
        glm::vec2(UV_TILE_SIZE, UV_TILE_SIZE),
        glm::vec2(0, UV_TILE_SIZE)
    };

    // maps to minecraft textures
    glm::vec2 uvStart = getUVStartCoord(b);
    glm::vec2 uv[4];

    for (int i = 0; i < 4; i++) {
        uv[i] = glm::vec2(uvStart + uvOffsets[i]);
    }

    indexCounts[INDEX] = 6;

    generateBuffer(INDEX);
    bindBuffer(INDEX);
    mp_context->glBufferData(GL_ELEMENT_ARRAY_BUFFER, 6 * sizeof(GLuint), idx, GL_STATIC_DRAW);
    generateBuffer(POSITION);
    bindBuffer(POSITION);
    mp_context->glBufferData(GL_ARRAY_BUFFER, 4 * sizeof(glm::vec4), pos, GL_STATIC_DRAW);
    generateBuffer(UV);
    bindBuffer(UV);
    mp_context->glBufferData(GL_ARRAY_BUFFER, 4 * sizeof(glm::vec4), uv, GL_STATIC_DRAW);

}

GLenum InventoryBlock::drawMode() {
    return GL_TRIANGLES;
}

glm::vec2 InventoryBlock::getUVStartCoord(const BlockType b) const {
    switch(b) {
    case GRASS:
        return glm::vec2(8, 13) * UV_TILE_SIZE;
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

void InventoryBlock::setBlock(BlockType b) {
    this->b = b;
}

BlockType InventoryBlock::getBlock() const {
    return b;
}
