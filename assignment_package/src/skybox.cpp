#include "skybox.h"

SkyBox::~SkyBox()
{}

void SkyBox::createVBOdata()
{

    GLuint idx[6] = {0, 1, 2, 0, 2, 3};
    glm::vec4 vert_pos[4] {glm::vec4(-1.f, -1.f, 1.f, 1.f),
                          glm::vec4(1.f, -1.f, 1.f, 1.f),
                          glm::vec4(1.f, 1.f, 1.f, 1.f),
                          glm::vec4(-1.f, 1.f, 1.f, 1.f)};

    // glm::vec4 col[6] = {glm::vec4(1,0,0,1), glm::vec4(1,0,0,1),
    //                     glm::vec4(0,1,0,1), glm::vec4(0,1,0,1),
    //                     glm::vec4(0,0,1,1), glm::vec4(0,0,1,1)};


    glm::vec2 uv[4] {
        glm::vec2(0,0),
        glm::vec2(1,0),
        glm::vec2(1,1),
        glm::vec2(0,1)
    };

    indexCounts[INDEX] = 6;

    generateBuffer(INDEX);
    mp_context->printGLErrorLog();
    bindBuffer(INDEX);
    mp_context->printGLErrorLog();
    // error gl_invalid_operation
    mp_context->glBufferData(GL_ELEMENT_ARRAY_BUFFER, 6 * sizeof(GLuint), idx, GL_STATIC_DRAW);
    mp_context->printGLErrorLog();
    generateBuffer(POSITION);
    bindBuffer(POSITION);
    mp_context->glBufferData(GL_ARRAY_BUFFER, 4 * sizeof(glm::vec4), vert_pos, GL_STATIC_DRAW);
    mp_context->printGLErrorLog();


    generateBuffer(UV);
    bindBuffer(UV);
    mp_context->glBufferData(GL_ARRAY_BUFFER, 4 * sizeof(glm::vec2), uv, GL_STATIC_DRAW);
    mp_context->printGLErrorLog();

    // generateBuffer(COLOR);
    // bindBuffer(COLOR);
    // mp_context->glBufferData(GL_ARRAY_BUFFER, 6 * sizeof(glm::vec4), col, GL_STATIC_DRAW);
}

GLenum SkyBox::drawMode()
{
    return GL_TRIANGLES;
}
