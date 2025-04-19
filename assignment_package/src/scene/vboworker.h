#pragma once
#include <QRunnable>
#include "chunk.h"
#include "terrain.h"

class VBOWorker : public QRunnable
{
private:
    QMutex* mutex;
    std::vector<ChunkVBOData>* output;
    std::vector<glm::vec4> vert;
    std::vector<GLuint> index;
    Chunk* chunk;
public:
    VBOWorker();
    VBOWorker(QMutex* m, Chunk* c);
    VBOWorker(Chunk* c, std::vector<glm::vec4>& posCol, std::vector<GLuint>& idx);
    VBOWorker(QMutex* m, Chunk* c, std::vector<ChunkVBOData>* output);

    void run() override;

    void getVboData(ChunkVBOData&);
};
