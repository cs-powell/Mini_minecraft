#include "selecteditem.h"

SelectedItem::~SelectedItem()
{}

void SelectedItem::createVBOdata()
{
    GLuint idx[6] = {0, 1, 2, 0, 2, 3};
    glm::vec4 pos[4] = {glm::vec4(0, 0, 0, 1), glm::vec4(1, 0, 0, 1),
                        glm::vec4(1, 1, 0, 1), glm::vec4(0, 1, 0, 1)};

    glm::vec2 uv[4] = {glm::vec2(0, 0), glm::vec2(1, 0),
                       glm::vec2(1, 1), glm::vec2(0, 1)};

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

GLenum SelectedItem::drawMode() {
    return GL_TRIANGLES;
}

int SelectedItem::getIndex() const {
    return i;
}

void SelectedItem::setIndex(int i) {
    if (i < 0) {
        i = 8;
    } else if (i > 8) {
        i = 0;
    }
    this->i = i;
}
