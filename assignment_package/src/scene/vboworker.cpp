#include "vboworker.h"
#include <iostream>

VBOWorker::VBOWorker()
{}

VBOWorker::VBOWorker(Chunk* c, std::vector<glm::vec4>& posCol, std::vector<GLuint>& idx)
    : QRunnable(), chunk(c), vert(posCol), index(idx)
{}

VBOWorker::VBOWorker(QMutex* m, Chunk* c)
    : QRunnable(), mutex(m), chunk(c), vert(), index()
{}

/* VBOWorker::VBOWorker(QMutex* m, Chunk* c, std::vector<ChunkVBOData>& output)
    : QRunnable(), mutex(m), chunk(c), vert(), index()
{} */

VBOWorker::VBOWorker(QMutex* m, Chunk* c, std::vector<ChunkVBOData>* output)
    : QRunnable(), mutex(m), chunk(c), output(output)
{}

void VBOWorker::run() {
    chunk->createVBODataInThread(vert, index);
    mutex->lock();
    output->push_back(ChunkVBOData(chunk, vert, index));
    // std::cout << "OUTPUT SIZE: " << output->size() << std::endl;
    mutex->unlock();

    // chunk->createVBODataInThread(vert, index);
}
