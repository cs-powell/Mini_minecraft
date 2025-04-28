#pragma once

#include "drawable.h"
#include <glm_includes.h>
#include "scene/chunk.h"

class InventoryBlock : public Drawable
{
private:
    BlockType b;

    const float UV_TILE_SIZE = 1.f/16.f;
public:
    InventoryBlock(OpenGLContext* context, BlockType b)
        : Drawable(context), b(b)
    {}

    InventoryBlock(OpenGLContext* context)
        : Drawable(context)
    {}
    virtual ~InventoryBlock() override;
    void createVBOdata() override;
    GLenum drawMode() override;

    glm::vec2 getUVStartCoord(const BlockType b) const;

    void setBlock(BlockType b);

    BlockType getBlock() const;
};
