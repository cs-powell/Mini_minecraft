#pragma once

#include "drawable.h"
#include <glm_includes.h>

class SelectedItem : public Drawable
{
private:
    int i;
public:
    SelectedItem(OpenGLContext* context) : Drawable(context){}
    SelectedItem(OpenGLContext* context, int i)
        : Drawable(context), i(i)
    {}
    virtual ~SelectedItem() override;
    void createVBOdata() override;
    GLenum drawMode() override;

    int getIndex() const;

    void setIndex(int i);
};
