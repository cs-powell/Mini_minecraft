#include "mygl.h"
#include <glm_includes.h>

#include <iostream>
#include <QApplication>
#include <QKeyEvent>
#include <QDateTime>
#include <QDir>
#define uPtr std::unique_ptr
#define mkU std::make_unique

// NEW
QString getCurrentPath() {
    QString path = QDir::currentPath();
    path = path.left(path.lastIndexOf("/"));

    path = path.left(path.lastIndexOf("/"));
    path = path.left(path.lastIndexOf("/"));
#ifdef __APPLE__
    path = path.left(path.lastIndexOf("/"));
    path = path.left(path.lastIndexOf("/"));
    path = path.left(path.lastIndexOf("/"));
#endif
    return path;
}



MyGL::MyGL(QWidget *parent)
    : OpenGLContext(parent),
    m_worldAxes(this),
    m_progLambert(this), m_progFlat(this), m_progInstanced(this), m_progEntity(this),
    m_sky(this), m_skybox(this),
    m_terrain(this), m_player(glm::vec3(0.f, 150.f, 0.f), m_terrain, 2), hate(),footsteps(), water(),
    m_hotbar(this), m_inventory(this), currIndex(0), inventoryOpen(false), sItem(this, -1), m_sItem(this)
{
    // Connect the timer to a function so that when the timer ticks the function is executed
    connect(&m_timer, SIGNAL(timeout()), this, SLOT(tick()));
    // Tell the timer to redraw 60 times per second
    m_timer.start(16);
    setFocusPolicy(Qt::ClickFocus);

    // NEW - sound effect
    QString soundPath = getCurrentPath() + "/sounds/";
    hate.setSource(QUrl::fromLocalFile(soundPath + "ihatethistree.wav"));
    footsteps.setSource(QUrl::fromLocalFile(soundPath + "footsteps.wav"));
    footsteps.setLoopCount(QSoundEffect::Infinite); // set to infinite, will stop manually at 0 velocity
    water.setSource(QUrl::fromLocalFile(soundPath + "water.wav"));
    water.setLoopCount(QSoundEffect::Infinite);

    setMouseTracking(true); // MyGL will track the mouse's movements even if a mouse button is not pressed
    setCursor(Qt::BlankCursor); // Make the cursor invisible

    // NEW - sound for footsteps
    connect(this, SIGNAL(sig_footsteps()), this, SLOT(slot_footsteps()));
    connect(this, SIGNAL(sig_stopFootsteps()), this, SLOT(slot_stopFootsteps()));
}

MyGL::~MyGL() {
    makeCurrent();
    glDeleteVertexArrays(1, &vao);
}


void MyGL::moveMouseToCenter() {
    QCursor::setPos(this->mapToGlobal(QPoint(width() / 2, height() / 2)));
}

// void MyGL::initializeShaderProgram(ShaderProgram* shader, const char* vertAddy,const char* fragAddy) {
//     // Create and set up the diffuse shader


//     shader->create(vertAddy, fragAddy);
//     printGLErrorLog();

//     // Create and set up the flat lighting shader
//     // m_progFlat.create(":/glsl/flat.vert.glsl", ":/glsl/flat.frag.glsl");
//     // m_progInstanced.create(":/glsl/instanced.vert.glsl", ":/glsl/lambert.frag.glsl");

//     // We have to have a VAO bound in OpenGL 3.2 Core. But if we're not
//     // using multiple VAOs, we can just bind one once.
//     glBindVertexArray(vao);

//     printGLErrorLog();

//     // m_terrain.CreateTestScene();

//     shader->setUnifMat4("u_Model", glm::mat4());
//     shader->setUnifMat4("u_ModelInvTr", glm::mat4());
//     shader->setUnifVec4("u_Color", glm::vec4(1, 1, 1, 1));
//     // m_progLambert.setUnifFloat("u_Time", float);
//     printGLErrorLog();


//     // NEW bind texture handle
//     glGenTextures(1, &m_textureHandle);

//     glActiveTexture(GL_TEXTURE0);
//     glBindTexture(GL_TEXTURE_2D, m_textureHandle);

//     // shader->m_textureHandle = m_textureHandle;

//     // NEW get texture file
//     QString texturePath = getCurrentPath() + "/textures/minecraft_textures_all.png";
//     QImage img(texturePath.toStdString().c_str());
//     img = img.convertToFormat(QImage::Format_RGBA8888);
//     img = img.mirrored();
//     m_texWidth = img.width();
//     m_texHeight = img.height();
//     glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, m_texWidth, m_texHeight, 0,
//                  GL_RGBA, GL_UNSIGNED_BYTE, img.bits());
//     printGLErrorLog();

//     // NEW set up textures
//     glUseProgram(shader->prog);
//     int unifSampler = glGetUniformLocation(shader->prog, "textureSampler");
//     glUniform1i(unifSampler, 0);
//     // m_progLambert.setUnifInt("textureSampler", 0);

//     // NEW flags to handle sampling
//     // out of bound UV coords
//     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_MIRRORED_REPEAT);
//     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_MIRRORED_REPEAT);
//     printGLErrorLog();

//     // NEWcoords that do not fit neatly into one pixel
//     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
//     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

//     // alpha  handling NEW
//     glEnable(GL_BLEND);
//     glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
//     printGLErrorLog();
// }

void MyGL::initializeShaderDiffTexture(ShaderProgram* shader, const char* vertAddy,const char* fragAddy, QString texturePath, QString progName) {
    shader->create(vertAddy, fragAddy);
    printGLErrorLog();

    // We have to have a VAO bound in OpenGL 3.2 Core. But if we're not
    // using multiple VAOs, we can just bind one once.
    glBindVertexArray(vao);

    printGLErrorLog();

    shader->setUnifMat4("u_Model", glm::mat4());
    shader->setUnifMat4("u_ModelInvTr", glm::mat4());
    shader->setUnifVec4("u_Color", glm::vec4(1, 1, 1, 1));
    printGLErrorLog();

    m_textureHandleMap[progName] = 0;
    // NEW bind texture handle
    glGenTextures(1, &m_textureHandleMap[progName]);
    if (progName == "hotbar") {
        glActiveTexture(GL_TEXTURE2);
    } else if (progName == "sitem") {
        glActiveTexture(GL_TEXTURE1);
    } else{
        glActiveTexture(GL_TEXTURE0);
    }
    glBindTexture(GL_TEXTURE_2D, m_textureHandleMap[progName]);

    // shader->m_textureHandle = m_textureHandle;

    // NEW get texture file
    QImage img(texturePath.toStdString().c_str());
    img = img.convertToFormat(QImage::Format_RGBA8888);
    img = img.mirrored();
    m_texWidth = img.width();
    m_texHeight = img.height();
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, m_texWidth, m_texHeight, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, img.bits());
    printGLErrorLog();

    // NEW set up textures
    glUseProgram(shader->prog);
    int unifSampler = glGetUniformLocation(shader->prog, "textureSampler");
    glUniform1i(unifSampler, 0);

    // NEW flags to handle sampling
    // out of bound UV coords
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_MIRRORED_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_MIRRORED_REPEAT);
    printGLErrorLog();

    // NEWcoords that do not fit neatly into one pixel
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    // alpha  handling NEW
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    printGLErrorLog();
}

void MyGL::initializeGL()
{
    // Create an OpenGL context using Qt's QOpenGLFunctions_3_2_Core class
    // If you were programming in a non-Qt context you might use GLEW (GL Extension Wrangler)instead
    initializeOpenGLFunctions();
    // Print out some information about the current OpenGL context
    debugContextVersion();

    // Set a few settings/modes in OpenGL rendering
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    // Set the color with which the screen is filled at the start of each render call.
    glClearColor(0.37f, 0.74f, 1.0f, 1);

    printGLErrorLog();

    // Create a Vertex Attribute Object
    glGenVertexArrays(1, &vao);
    printGLErrorLog();

    //Create the instance of the world axes
    // m_worldAxes.createVBOdata();
    printGLErrorLog();

    std::string lambVert = ":/glsl/lambert.vert.glsl";
    std::string lambFrag =  ":/glsl/lambert.frag.glsl";
    std::string entityVert = ":/glsl/instanced.vert.glsl";
    std::string entityFrag =  ":/glsl/entity.frag.glsl";
    std::string skyVert = ":/glsl/sky.vert.glsl";
    std::string skyFrag = ":/glsl/sky.frag.glsl";
    std::string flatVert = ":/glsl/flat.vert.glsl";
    std::string flatFrag = ":/glsl/flat.frag.glsl";
    std::string inventoryVert = ":/glsl/inventory.vert.glsl";
    std::string inventoryFrag = ":/glsl/inventory.frag.glsl";

    initializeShaderDiffTexture(&m_progLambert, lambVert.c_str(),lambFrag.c_str(), getCurrentPath() + "/textures/minecraft_textures_all.png", "lambert");
    initializeShaderDiffTexture(&m_progEntity, entityVert.c_str(), entityFrag.c_str(), getCurrentPath() + "/textures/minecraft_textures_all.png", "entity");

    initializeShaderDiffTexture(&m_sky, skyVert.c_str(), skyFrag.c_str(), getCurrentPath() + "/textures/minecraft_textures_all.png", "sky"); //ADDING SKY STUFF

    QString hotbarTexture = getCurrentPath() + "/textures/hotbar.png";
    initializeShaderDiffTexture(&m_progFlat, flatVert.c_str(), flatFrag.c_str(), hotbarTexture, "hotbar");

    initializeShaderDiffTexture(&m_inventory, flatVert.c_str(), flatFrag.c_str(), getCurrentPath() + "/textures/minecraft_textures_all.png", "inventory"); // inventory

    initializeShaderDiffTexture(&m_sItem, flatVert.c_str(), flatFrag.c_str(), getCurrentPath() + "/textures/hotbar_selection.png", "sitem"); // inventory

    printGLErrorLog();

    m_prevTime = QDateTime::currentMSecsSinceEpoch();
    m_startTime = QDateTime::currentMSecsSinceEpoch();
    moveMouseToCenter();

    printGLErrorLog();

    // std::vector<glm::vec4> firstTrees = m_terrain.addNewChunk(m_player.mcr_position.x, m_player.mcr_position.z);
    // std::vector<glm::vec4> treeInfo = std::vector<glm::vec4>();
    m_terrain.addNewChunk(m_player.mcr_position.x, m_player.mcr_position.z);


    printGLErrorLog();

    // glBindVertexArray(vao);
    printGLErrorLog();
    m_skybox.createVBOdata(); //ADDING SKY STUFF
    printGLErrorLog();

    // glBindVertexArray(vao);
    m_hotbar.createVBOdata();
    printGLErrorLog();
    // glBindVertexArray(vao);
    sItem.createVBOdata();
    printGLErrorLog();



    std::vector<glm::vec4> posSnails = {};
    // posSnails.push_back(glm::vec4(0.f, 150.f, 0.f,0.f));
    // posSnails.push_back(glm::vec4(5.f, 150.f, 0.f,0.f));
    // posSnails.push_back(glm::vec4(0.f, 150.f, 20.f,0.f));
    // // printGLErrorLog();
    // m_entityManagerMap.insert({"Snail", mkU<InstEntityManager>(posSnails, m_terrain, QString("Snail"), m_player, this)});

    std::vector<glm::vec4> posSnowmen = {};
    // posSnowmen.push_back(glm::vec4(0.f, 170.f, 5.f,0.f));
    // posSnowmen.push_back(glm::vec4(5.f, 150.f, 10.f,0.f));
    //  posSnowmen.push_back(glm::vec4(10.f, 150.f, 15.f,0.f));
    // m_entityManagerMap.insert({"Snowman", mkU<InstEntityManager>(posSnowmen, m_terrain, QString("Snowman"), m_player, this)});

    std::vector<glm::vec4> Tree = {};
    std::cout << "SIZE: " << m_terrain.treeInfo.size() << std::endl;
    // for (glm::vec4 t : m_terrain.treeInfo){
    //     Tree.push_back(glm::vec3(t[0],t[1],t[2]));
    // }
    // m_terrain.treeInfo
    // Tree.push_back(glm::vec4(0.f, 170.f, 10.f,10));
    // Tree.push_back(glm::vec4(5.f, 170.f, 10.f,50));
    // m_entityManagerMap.insert({"Tree", mkU<InstEntityManager>(Tree, m_terrain, QString("Tree"), m_player, this)});
}



GLuint MyGL::filterWaterCheck() {
    if (m_terrain.hasChunkAt(m_player.mcr_camera.mcr_position.x, m_player.mcr_camera.mcr_position.z)) {
        BlockType currBlock = m_terrain.getGlobalBlockAt(glm::floor(m_player.mcr_camera.mcr_position.x),glm::floor(m_player.mcr_camera.mcr_position.y),glm::floor(m_player.mcr_camera.mcr_position.z));
        if(currBlock == WATER) {
            return 1;
        } else if(currBlock == LAVA) {
            return 2;
        } else {
            return 0;
        }
    }

}


void MyGL::resizeGL(int w, int h) {
    //This code sets the concatenated view and perspective projection matrices used for
    //our scene's camera view.
    m_player.setCameraWidthHeight(static_cast<unsigned int>(w), static_cast<unsigned int>(h));
    glm::mat4 viewproj = m_player.mcr_camera.getViewProj();

    // Upload the view-projection matrix to our shaders (i.e. onto the graphics card)

    m_progLambert.setUnifMat4("u_ViewProj", viewproj);
    m_progFlat.setUnifMat4("u_ViewProj", viewproj);
    m_progInstanced.setUnifMat4("u_ViewProj", viewproj);

    printGLErrorLog();
}

float MyGL::getDT() {
    qint64 currTime = QDateTime::currentMSecsSinceEpoch();
    float dT = (currTime - m_prevTime);  // Convert milliseconds to seconds
    m_prevTime = currTime;  // Update previous time for next frame
    return dT;
}
// MyGL's constructor links tick() to a timer that fires 60 times per second.
// We're treating MyGL as our game engine class, so we're going to perform
// all per-frame actions here, such as performing physics updates on all
// entities in the scene.
void MyGL::tick() {
    m_terrain.addNewChunk(m_player.mcr_position.x, m_player.mcr_position.z);
    m_terrain.bufferVBOOutput();


    //Adds new entity locations:


    std::vector<glm::vec4> Tree = {};
    std::vector<glm::vec4> posSnowmen = {};
    std::vector<glm::vec4> posSnails = {};
    if(m_terrain.hasNewEntity()){
        std::vector<glm::vec4> newEntities = m_terrain.getNewEntityLocation();
        for(glm::vec4 e : newEntities){
                std::cout << "Entity Added at: "<< e[0] << e[1] << e[2] << "    " << e[3] << std::endl;
                Tree.push_back(std::move(e));


                float spawnNoise = Chunk::perlinNoise3D(glm::vec3(e[0],e[1],e[2]));
                //Spawn a snowman somewhere around the tree
                int offsetX = e[0] + fmax(14, 14 * spawnNoise);
                int offsetY = e[1] + 10;
                int offsetZ = e[2] + fmax(14,14 * spawnNoise);


                posSnowmen.push_back(glm::vec4(offsetX, offsetY, offsetZ,0.f));

                //Spawn a snail somewhere around the tree
                posSnails.push_back(glm::vec4(offsetX, offsetY, offsetZ,0.f));
                printGLErrorLog();

        }
        m_entityManagerMap.insert({"Snowman", mkU<InstEntityManager>(posSnowmen, m_terrain, QString("Snowman"), m_player, this)});
        m_entityManagerMap.insert({"Snail", mkU<InstEntityManager>(posSnails, m_terrain, QString("Snail"), m_player, this)});
        m_entityManagerMap.insert({"Tree", mkU<InstEntityManager>(Tree, m_terrain, QString("Tree"), m_player, this)});
    }

    update(); // Calls paintGL() as part of a larger QOpenGLWidget pipeline
    float dT = getDT();
    m_player.tick(dT, m_inputs);
    for (auto& pair : m_entityManagerMap) {
        pair.second->tick(dT, m_inputs);
    }
    sendPlayerDataToGUI(); // Updates the info in the secondary window displaying player data
    // water check
    waterSounds();
    m_progLambert.setUnifFloat("u_Time", (QDateTime::currentMSecsSinceEpoch() - m_startTime)/1000.f);
}

void MyGL::sendPlayerDataToGUI() const {
    emit sig_sendPlayerPos(m_player.posAsQString());
    emit sig_sendPlayerVel(m_player.velAsQString());
    emit sig_sendPlayerAcc(m_player.accAsQString());
    emit sig_sendPlayerLook(m_player.lookAsQString());
    glm::vec2 pPos(m_player.mcr_position.x, m_player.mcr_position.z);
    glm::ivec2 chunk(16 * glm::ivec2(glm::floor(pPos / 16.f)));
    glm::ivec2 zone(64 * glm::ivec2(glm::floor(pPos / 64.f)));
    emit sig_sendPlayerChunk(QString::fromStdString("( " + std::to_string(chunk.x) + ", " + std::to_string(chunk.y) + " )"));
    emit sig_sendPlayerTerrainZone(QString::fromStdString("( " + std::to_string(zone.x) + ", " + std::to_string(zone.y) + " )"));
}

void MyGL::bindTextureHelper(ShaderProgram& shader, QString progName) {
    shader.useMe();
    if (progName == "hotbar") {
        glActiveTexture(GL_TEXTURE2);
    } else if (progName == "sitem") {
        glActiveTexture(GL_TEXTURE1);
    } else{
        glActiveTexture(GL_TEXTURE0);
    }
    this->printGLErrorLog();
    this->glBindTexture(GL_TEXTURE_2D, m_textureHandleMap[progName]);   // This must be the actual texture used
    this->printGLErrorLog();
    // this->glUniform1i(this->glGetUniformLocation(shader.prog, "textureSampler"), 0);
    sendUnifVarsHelper(shader, progName);
}

void MyGL::sendUnifVarsHelper(ShaderProgram& shader, QString progName) {
    shader.useMe();
    // send water status
    if (progName == "entity" || progName == "lambert") {
        GLuint status = filterWaterCheck();
        glm::vec4 statusVec = glm::vec4(status,0,0,0);
        shader.setUnifVec4("water",statusVec);
    }


    //send view projection
    if (progName == "flat" || progName == "instanced" || progName == "inventory"
        ||progName == "sitem" || progName == "lambert" || progName == "entity") {
        glm::mat4 viewproj = m_player.mcr_camera.getViewProj();
        shader.setUnifMat4("u_ViewProj", viewproj);
    }


    // send u_Time
    if (progName == "entity" || progName == "lambert" || progName == "sky") {
        float elapsedSec = (QDateTime::currentMSecsSinceEpoch() - m_startTime) / 1000.f;
        shader.setUnifFloat("u_Time", elapsedSec);
    }

    // send texture
    if (progName == "entity" || progName == "lambert" || progName == "inventory" || progName == "hotbar" || progName == "sitem") {
        this->glUniform1i(this->glGetUniformLocation(shader.prog, "textureSampler"), 0);
    }

    if (progName == "sky") {
        shader.setUnifVec3("u_Eye",m_player.mcr_position);
        shader.setUnifVec3("R", m_player.mcr_camera.getRightVec());
        shader.setUnifVec3("U",m_player.mcr_camera.getUpVec());
        shader.setUnifVec3("F",m_player.mcr_camera.getForwardVec());
        m_sky.setUnifFloat("u_Aspect",this->width()/(float)this->height());
        m_sky.setUnifFloat("u_FOV", 45.f);
    }
}

// This function is called whenever update() is called.
// MyGL's constructor links update() to a timer that fires 60 times per second,
// so paintGL() called at a rate of 60 frames per second.
void MyGL::paintGL() {
    // Clear the screen so that we only see newly drawn images
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    bindTextureHelper(m_progLambert, "lambert");


    // glm::mat4 projection = glm::ortho(0.f, 320.0f, 240.0f, 0.f, -1.f, 1.f);
    // m_progFlat.setUnifMat4("u_ViewProj", viewproj); // for screen space
    // m_progInstanced.setUnifMat4("u_ViewProj", viewproj);
    // m_inventory.setUnifMat4("u_ViewProj", viewproj);
    // m_sItem.setUnifMat4("u_ViewProj", viewproj);

    // set time
    // sendUnifVarsHelper(m_progLambert, "lambert");
    renderTerrain();

    bindTextureHelper(m_progInstanced, "instanced");
    bindTextureHelper(m_inventory, "inventory");
    bindTextureHelper(m_sItem, "sitem");

    printGLErrorLog();
    bindTextureHelper(m_progLambert, "lambert");
    // bindTextureHelper(m_hotbar, "hotbar");

    // m_progEntity.useMe();
    // this->glUniform1i(this->glGetUniformLocation(m_progEntity.prog, "textureSampler"), 0);
    // // m_progEntity.setUnifVec4("water",statusVec);

    // m_progEntity.setUnifMat4("u_ViewProj", viewproj);

    // // set time
    // // float elapsedSec = (QDateTime::currentMSecsSinceEpoch() - m_startTime) / 1000.f;
    // m_progEntity.setUnifFloat("u_Time", elapsedSec);
    // printGLErrorLog();
    bindTextureHelper(m_progEntity, "entity");
    drawEntities(&m_progEntity);



    // //ADDING SKY STUFF
    // m_sky.useMe();
    // // std::cout << m_player.mcr_camera.mcr_position[0] << "," << m_player.mcr_camera.mcr_position[1] << "," << m_player.mcr_camera.mcr_position[2] << std::endl;
    // // m_sky.setUnifVec3("u_Eye",glm::vec3(m_player.mcr_camera.mcr_position.x,m_player.mcr_camera.mcr_position.y,m_player.mcr_camera.mcr_position.z));


    // m_sky.setUnifFloat("u_Time", elapsedSec);

    bindTextureHelper(m_sky, "sky");
    m_sky.draw(m_skybox);

    if (inventoryOpen) {
        bindTextureHelper(m_progFlat, "hotbar");

        m_progFlat.useMe();
        glDisable(GL_DEPTH_TEST);

        glm::mat4 model = glm::mat4();
        model = glm::scale(model, glm::vec3(0.1f, 0.1f, 1.f));
        model = glm::translate(model, glm::vec3(-4.5f, -8.f, 0.f));
        m_progFlat.setUnifMat4("u_Model", model);
        // std::cout << "MIN X FOR HOTBAR: " <<
        // x: 0 - 0.9, y: 0 - 0.1?
        glm::vec4 testOne = model * glm::vec4(0, 0, 0, 0);
        glm::vec4 testTwo = model * glm::vec4(9, 1, 0, 0);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, 4);
        // glUniform1i(glGetUniformLocation(, "textureSampler"), 0);
        m_progFlat.draw(m_hotbar);

        glm::mat4 invModel = glm::mat4();
        invModel = glm::scale(invModel, glm::vec3(0.04f, 0.06f, 1.f));
        invModel = glm::translate(invModel, glm::vec3(-10.35f, -13.f, 0.f));

        if (sItem.getIndex() != -1) {
            glm::mat4 itemModel = model;
            itemModel = glm::translate(itemModel, glm::vec3(sItem.getIndex(), 0.f, 0.f));
            m_sItem.useMe();
            bindTextureHelper(m_sItem, "sitem");
            m_sItem.setUnifMat4("u_Model", itemModel);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, 6);
            m_sItem.draw(sItem);
        }

        m_inventory.useMe();
        bindTextureHelper(m_inventory, "inventory");

        for (int i = 0; i < 9; i++) {
            auto& invBlock = inventory[i];
            if (invBlock) {
                // std::cout << "x: " << -10.35f + 0.5f * i;
                glm::mat4 indivBlockModel = glm::translate(invModel, glm::vec3(2.45f * i, 0.f, 0.f));
                m_inventory.setUnifMat4("u_Model", indivBlockModel);
                m_inventory.draw(*invBlock);
            }
        }
        glEnable(GL_DEPTH_TEST);
    }


    // m_inventory.useMe();
    // glDisable(GL_DEPTH_TEST);

    // glm::mat4 invModel = glm::mat4();
    // invModel = glm::scale(invModel, glm::vec3(0.1f, 0.1f, 1.f));
    // invModel = glm::translate(invModel, glm::vec3(-4.5f, -8.f, 0.f));
    // m_inventory.setUnifMat4("u_Model", invModel);
    // for (auto& invBlock: inventory) {
    //     if (invBlock) {
    //         m_progFlat.draw(*invBlock);
    //     }
    // }

    // GLuint texUniform = glGetUniformLocation(m_progLambert, "u_Texture");
}

void MyGL::drawEntities(ShaderProgram *shaderProgram) {
    // shaderProgram->useMe();
    for (auto& pair : m_entityManagerMap) {
        pair.second->draw(shaderProgram);
    }
}

// TODO: Change this so it renders the nine zones of generated
// terrain that surround the player (refer to Terrain::m_generatedTerrain
// for more info)
void MyGL::renderTerrain() {

    // Changed to lambert because not using instanced drawable
    // Want to use player radius
    int xFloor = static_cast<int>(glm::floor(m_player.mcr_position.x / 16.f));
    int zFloor = static_cast<int>(glm::floor(m_player.mcr_position.z / 16.f));
    // Can change player radius
    int playerRadius = 64;

    // Clamping boundaries so we don't crash?
    m_terrain.draw(16 * xFloor - playerRadius, 16 * xFloor + playerRadius, 16 * zFloor - playerRadius, 16 * zFloor + playerRadius, &m_progLambert);
    // m_terrain.draw(std::max(16 * xFloor - playerRadius, 0), std::min(16 * xFloor + playerRadius, 256), std::max(16 * zFloor - playerRadius, 0), std::min(16 * zFloor + playerRadius, 256), &m_progLambert);
    // m_terrain.draw(0, 64, 0, 64, &m_progLambert);
}


void MyGL::keyPressEvent(QKeyEvent *e) {
    float amount = 2.0f;
    if(e->modifiers() & Qt::ShiftModifier){
        amount = 10.0f;
    }
    // http://doc.qt.io/qt-5/qt.html#Key-enum
    // This could all be much more efficient if a switch
    // statement were used, but I really dislike their
    // syntax so I chose to be lazy and use a long
    // chain of if statements instead
    if (e->key() == Qt::Key_Escape) {
        QApplication::quit();
    } else if (e->key() == Qt::Key_Right) {
        m_inputs.rightPressed = true;
        m_player.rotateOnUpGlobal(-amount);
    } else if (e->key() == Qt::Key_Left) {
        m_inputs.leftPressed = true;
        m_player.rotateOnUpGlobal(amount);
    } else if (e->key() == Qt::Key_Up) {
        m_inputs.upPressed = true;
        m_player.rotateOnRightLocal(-amount);
    } else if (e->key() == Qt::Key_Down) {
        m_inputs.downPressed = true;
        m_player.rotateOnRightLocal(amount);

    } else if (e->key() == Qt::Key_W) {
        // m_player.moveForwardLocal(amount);
        if (!m_player.getFlight()) {
            emit sig_footsteps();
        }
        m_inputs.wPressed = true;
    } else if (e->key() == Qt::Key_S) {
        // m_player.moveForwardLocal(-amount);
        if (!m_player.getFlight()) {
            emit sig_footsteps();
        }
        m_inputs.sPressed = true;
    } else if (e->key() == Qt::Key_D) {
        // m_player.moveRightLocal(amount);
        if (!m_player.getFlight()) {
            emit sig_footsteps();
        }
        m_inputs.dPressed = true;
    } else if (e->key() == Qt::Key_A) {
        // m_player.moveRightLocal(-amount);
        if (!m_player.getFlight()) {
            emit sig_footsteps();
        }
        m_inputs.aPressed = true;
    } else if (e->key() == Qt::Key_Q) {
        // m_player.moveUpGlobal(-amount);
        m_inputs.qPressed = true;
    } else if (e->key() == Qt::Key_E) {
        // m_player.moveUpGlobal(amount);
        m_inputs.ePressed = true;
    } else if (e->key() == Qt::Key_Space) {
        m_inputs.spacePressed = true;
    } else if(e->key() == Qt::Key_Z && inventoryOpen) { // for left and right on menu
        sItem.setIndex(sItem.getIndex() - 1);
        sItem.createVBOdata();
    } else if (e->key() == Qt::Key_X && inventoryOpen) {
        sItem.setIndex(sItem.getIndex() + 1);
        sItem.createVBOdata();
    } else if (e->key() == Qt::Key_F) {
        m_player.toggleFlight();
    } else if (e->key() == Qt::Key_H) {
        m_player.toggleIsHated();
    } else if (e->key() == Qt::Key_I) {
        // open inventory
        inventoryOpen = !inventoryOpen;
    }
}

void MyGL::keyReleaseEvent(QKeyEvent *e) {
    if (e->key() == Qt::Key_Escape) {
        QApplication::quit();
    } else if (e->key() == Qt::Key_Right) {
        m_inputs.rightPressed = false;
    } else if (e->key() == Qt::Key_Left) {
        m_inputs.leftPressed = false;
    } else if (e->key() == Qt::Key_Up) {
        m_inputs.upPressed = false;
    } else if (e->key() == Qt::Key_Down) {
        m_inputs.downPressed = false;
    } else if (e->key() == Qt::Key_W) {
        m_inputs.wPressed = false;
        emit sig_stopFootsteps();
    } else if (e->key() == Qt::Key_S) {
        m_inputs.sPressed = false;
        emit sig_stopFootsteps();
    } else if (e->key() == Qt::Key_D) {
        m_inputs.dPressed = false;
        emit sig_stopFootsteps();
    } else if (e->key() == Qt::Key_A) {
        m_inputs.aPressed = false;
        emit sig_stopFootsteps();
    } else if (e->key() == Qt::Key_Q) {
        m_inputs.qPressed = false;
    } else if (e->key() == Qt::Key_E) {
        m_inputs.ePressed = false;
    } else if (e->key() == Qt::Key_Space){
        m_inputs.spacePressed = false;
    } else if(e->key() == Qt::Key_Z) {
        m_inputs.zPressed = false;
    }
}

void MyGL::mouseMoveEvent(QMouseEvent *e) {
    m_inputs.mouseX = e->pos().x();
    m_inputs.mouseY = e->pos().y();
    moveMouseToCenter();
}

void MyGL::mousePressEvent(QMouseEvent *e) {
    glm::vec3 rayOrigin = m_player.mcr_camera.mcr_position;
    //std::cout << "ray origin: " << rayOrigin.x << " " << rayOrigin.y << " " << rayOrigin.z << "\n";
    glm::vec3 rayDirection = m_player.mcr_camera.getForward();
    //std::cout << "ray direction" << rayDirection.x << " " << rayDirection.y << " " << rayDirection.z << "\n";
    glm::vec3 out_blockHit;
    float maxDistance = 3.f;
    float out_dist;
    if (e->buttons() & Qt::LeftButton ) {
        glm::ivec3 faceNormal(0);

        bool hit = m_player.gridMarch(rayOrigin, rayDirection * maxDistance, m_terrain, &out_dist, &out_blockHit, &faceNormal);
        if (hit && out_dist <= maxDistance && m_terrain.getGlobalBlockAt(out_blockHit.x, out_blockHit.y, out_blockHit.z) != WATER) {
            // NEW - for GUI integration
            if (currIndex < 9) {
                inventory[currIndex] = mkU<InventoryBlock>(this, m_terrain.getGlobalBlockAt(out_blockHit.x, out_blockHit.y, out_blockHit.z));
                inventory[currIndex]->createVBOdata();
                if (sItem.getIndex() == -1) {
                    sItem.setIndex(currIndex);
                }

                currIndex++;
            }
            m_terrain.setGlobalBlockAt(out_blockHit.x, out_blockHit.y, out_blockHit.z, EMPTY);
            m_terrain.editChunk(m_terrain.getChunkAt(out_blockHit.x, out_blockHit.z).get());
        }
    }
    if (e->buttons() == Qt::RightButton) {
        glm::ivec3 faceNormal(0);
        bool hit = m_player.gridMarch(rayOrigin, rayDirection * maxDistance, m_terrain, &out_dist, &out_blockHit, &faceNormal);
        if (hit && out_dist <= maxDistance) {
            // NEW - GUI integration

            glm::vec3 placementPos = out_blockHit + glm::vec3(faceNormal); // Go slightly forward from face
            placementPos = glm::ceil(placementPos); // Snap to grid
            if (inventory[sItem.getIndex()]) {
                m_terrain.setGlobalBlockAt(placementPos.x, placementPos.y, placementPos.z, inventory[sItem.getIndex()]->getBlock());
                inventory[sItem.getIndex()] = NULL;
                // need to add some checks for removing a block then adding it again
                currIndex = sItem.getIndex(); // will add next item to this
                sItem.setIndex(sItem.getIndex() + 1);
                m_terrain.editChunk(m_terrain.getChunkAt(out_blockHit.x, out_blockHit.z).get());
            }
        }

    }
}

// NEW - sound slots
void MyGL::slot_checkText(QString s) {
    // parsing for "I hate this "
    if (s.startsWith("I hate this", Qt::CaseInsensitive)) {
        // add hate physics
        QStringList words = s.split(" ");
        QString hateObject = words.back().toLower();
        for (auto& pair: m_entityManagerMap) {
            if (hateObject == pair.second->m_name.toLower()) {
                pair.second->toggleIsHated();
                hate.play();
            }
        }


    } else if (s.startsWith("I hate ", Qt::CaseInsensitive)) {
        QStringList words = s.split(" ");
        QString hateObject = words.back().toLower();
        if (hateObject == m_player.m_name.toLower()) {
            m_player.toggleIsHated();
        }
    }
}

void MyGL::slot_footsteps() {
    footsteps.play(); // placeholder sound
}

void MyGL::slot_stopFootsteps() {
    footsteps.stop(); // placeholder sound
}

// NEW - called on tick() to check for water sound
void MyGL::waterSounds() {
    if (filterWaterCheck() == 1 && !inWater && glm::length(m_player.getVelocity()) > 0.001f) {
        // std::cout << "velocity: " << glm::length(m_player.getVelocity()) << std::endl;
        emit sig_stopFootsteps();
        water.play();
        inWater = true;
    } else if (filterWaterCheck() != 1 || glm::length(m_player.getVelocity()) <= 0.001f) {
        water.stop();
        inWater = false;
    }
}

glm::vec2 MyGL::getUVStartCoord(const BlockType b) const {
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

void MyGL::findNextSIndex(int i) {
    // sIndex - move over to next right element
    int iNext = ++i;
    iNext = iNext % 9;
    while (inventory[i] && iNext != i) {
        ++iNext;
        iNext = iNext % 9;
    }
    if (iNext == i) {
        sItem.setIndex(-1);
    } else {
        sItem.setIndex(iNext);
    }

}

void MyGL::findNextCIndex(int i) {
    // currIndex - find the most left element
    int iNext = ++i;
    iNext = iNext % 9;
    while (inventory[i] && iNext != i) {
        ++iNext;
        iNext = iNext % 9;
    }
    if (iNext == i) {
        currIndex = 9;
    } else {
        currIndex = iNext;
    }
}
