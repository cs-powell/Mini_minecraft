#ifndef MYGL_H
#define MYGL_H

#include "openglcontext.h"
#include "shaderprogram.h"
#include "scene/worldaxes.h"
#include "scene/camera.h"
#include "scene/terrain.h"
#include "scene/player.h"
#include "scene/entityphysics.h"
#include "scene/snail.h"
#include "scene/tree.h"
#include "skybox.h"
#include "scene/hotbar.h"
#include "scene/inventoryblock.h"
#include "scene/selecteditem.h"
#include "scene/snowman.h"
#include "scene/instentitymanager.h"

#include <QOpenGLVertexArrayObject>
#include <QOpenGLShaderProgram>
#include <smartpointerhelp.h>
#include <QLineEdit>
#include <QSoundEffect> // for Qt 6

class MyGL : public OpenGLContext
{
    Q_OBJECT
private:
    WorldAxes m_worldAxes; // A wireframe representation of the world axes. It is hard-coded to sit centered at (32, 128, 32).
    ShaderProgram m_progLambert;// A shader program that uses lambertian reflection
    ShaderProgram m_progFlat;// A shader program that uses "flat" reflection (no shadowing at all)
    ShaderProgram m_progInstanced;// A shader program that is designed to be compatible with instanced rendering
    ShaderProgram m_progEntity;
    ShaderProgram m_sky;//adding Sky stuff
    ShaderProgram m_inventory;
    ShaderProgram m_sItem;
    SkyBox m_skybox;
    Hotbar m_hotbar; // hotbar for GUI


    GLuint vao; // A handle for our vertex array object. This will store the VBOs created in our geometry classes.
        // Don't worry too much about this. Just know it is necessary in order to render geometry.

    Terrain m_terrain; // All of the Chunks that currently comprise the world.
    Player m_player; // The entity controlled by the user. Contains a camera to display what it sees as well.
    InputBundle m_inputs; // A collection of variables to be updated in keyPressEvent, mouseMoveEvent, mousePressEvent, etc.

    std::unordered_map<QString, uPtr<InstEntityManager>> m_entityManagerMap;
    // std::vector<uPtr<EntityPhysicsInst>> m_entities;

    std::unordered_map<QString, GLuint> m_textureHandleMap;
    // GLuint m_textureHandle;
    int m_texWidth;
    int m_texHeight;

    qint64 m_prevTime;
    qint64 m_startTime;

    QTimer m_timer; // Timer linked to tick(). Fires approximately 60 times per second.

    void moveMouseToCenter(); // Forces the mouse position to the screen's center. You should call this
        // from within a mouse move event after reading the mouse movement so that
        // your mouse stays within the screen bounds and is always read.

    void sendPlayerDataToGUI() const;
    float getDT();

    // void initializeShaderProgram(ShaderProgram* shader, const char* vertAddy, const char* fragAddy);
    void initializeShaderDiffTexture(ShaderProgram* shader, const char* vertAddy, const char* fragAddy, QString texturePath, QString progName);
    void bindTextureHelper(ShaderProgram& shader, QString progName);
    void sendUnifVarsHelper(ShaderProgram& shader, QString progaName);


    // QLineEdit m_textBox;

    // NEW for sound
    QSoundEffect hate;
    QSoundEffect footsteps;
    QSoundEffect water;

    bool inWater;

    void waterSounds();

    // fixed at 9 - not currently keeping counts but could
    std::array<uPtr<InventoryBlock>, 9> inventory;
    int currIndex;
    SelectedItem sItem;

    const float UV_TILE_SIZE = 1.f / 16.f;

    bool inventoryOpen;

    void findNextSIndex(int i);
    void findNextCIndex(int i);

public:
    explicit MyGL(QWidget *parent = nullptr);
    ~MyGL();

    // Called once when MyGL is initialized.
    // Once this is called, all OpenGL function
    // invocations are valid (before this, they
    // will cause segfaults)
    void initializeGL() override;
    // Called whenever MyGL is resized.
    void resizeGL(int w, int h) override;
    // Called whenever MyGL::update() is called.
    // In the base code, update() is called from tick().
    void paintGL() override;

    // Called from paintGL().
    // Calls Terrain::draw().
    void renderTerrain();

    void drawEntities(ShaderProgram *shaderProgram);

    // NEW
    GLuint filterWaterCheck();

    glm::vec2 getUVStartCoord(const BlockType b) const;

protected:
    // Automatically invoked when the user
    // presses a key on the keyboard
    void keyPressEvent(QKeyEvent *e) override;
    void keyReleaseEvent(QKeyEvent *e) override;
    // Automatically invoked when the user
    // moves the mouse
    void mouseMoveEvent(QMouseEvent *e) override;
    // Automatically invoked when the user
    // presses a mouse button
    void mousePressEvent(QMouseEvent *e) override;

private slots:
    void tick(); // Slot that gets called ~60 times per second by m_timer firing.

    // sounds
    void slot_checkText(QString);
    void slot_footsteps();
    void slot_stopFootsteps();
    // void slot_startWater();

signals:
    void sig_sendPlayerPos(QString) const;
    void sig_sendPlayerVel(QString) const;
    void sig_sendPlayerAcc(QString) const;
    void sig_sendPlayerLook(QString) const;
    void sig_sendPlayerChunk(QString) const;
    void sig_sendPlayerTerrainZone(QString) const;

    // sounds
    void sig_footsteps();
    void sig_stopFootsteps();
    // void sig_stopWater();
};


#endif // MYGL_H
