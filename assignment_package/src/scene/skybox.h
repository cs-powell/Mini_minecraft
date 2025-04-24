#pragma once

#include "drawable.h"
#include <glm_includes.h>

class SkyBox : public Drawable
{
public:
    SkyBox(OpenGLContext* context) : Drawable(context){}
    virtual ~SkyBox() override;
    void createVBOdata() override;
    GLenum drawMode() override;
};
