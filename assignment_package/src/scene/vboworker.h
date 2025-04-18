#pragma once
#include <QRunnable>
#include "chunk.h"
#include "terrain.h"

class VBOWorker : public QRunnable
{
private:
    std::vector<glm::vec4> vert;
    std::vector<GLuint> index;
    Chunk* chunk;
public:
    VBOWorker();
    VBOWorker(Chunk* c);

    void run() override;

    void getVboData(ChunkVBOData&);
};
