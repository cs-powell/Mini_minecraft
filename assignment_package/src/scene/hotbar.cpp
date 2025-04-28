#include "hotbar.h"

Hotbar::~Hotbar()
{}

void Hotbar::createVBOdata()
{
    GLuint idx[6] = {0, 1, 2, 0, 2, 3};
    glm::vec4 pos[4] = {glm::vec4(0, 0, 0, 1), glm::vec4(9, 0, 0, 1),
                        glm::vec4(9, 1, 0, 1), glm::vec4(0, 1, 0, 1)};

    // placeholder - replace with textures
    /* glm::vec4 col[4] = {glm::vec4(1,0,0,1), glm::vec4(1,0,0,1),
                        glm::vec4(0,1,0,1), glm::vec4(0,1,0,1)}; */

    glm::vec2 uv[4] = {glm::vec2(pos[0]), glm::vec2(pos[1]),
                       glm::vec2(pos[2]), glm::vec2(pos[3])};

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

GLenum Hotbar::drawMode() {
    return GL_TRIANGLES;
}
