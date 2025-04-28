#pragma once

#include "drawable.h"
#include <glm_includes.h>

class Hotbar : public Drawable
{
public:
    Hotbar(OpenGLContext* context) : Drawable(context){}
    virtual ~Hotbar() override;
    void createVBOdata() override;
    GLenum drawMode() override;
};
