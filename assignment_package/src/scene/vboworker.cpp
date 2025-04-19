#include "vboworker.h"
#include <iostream>

VBOWorker::VBOWorker()
{}

VBOWorker::VBOWorker(Chunk* c, std::vector<glm::vec4>& posCol, std::vector<GLuint>& idx)
    : QRunnable(), chunk(c), opaqueVert(posCol), opaqueIndex(idx)
{}

VBOWorker::VBOWorker(QMutex* m, Chunk* c)
    : QRunnable(), mutex(m), chunk(c), opaqueVert(), opaqueIndex()
{}

/* VBOWorker::VBOWorker(QMutex* m, Chunk* c, std::vector<ChunkVBOData>& output)
    : QRunnable(), mutex(m), chunk(c), vert(), index()
{} */

VBOWorker::VBOWorker(QMutex* m, Chunk* c, std::vector<ChunkVBOData>* output)
    : QRunnable(), mutex(m), chunk(c), output(output)
{}

void VBOWorker::run() {
    chunk->createVBODataInThreadOpaque(opaqueVert, opaqueIndex);
    chunk->createVBODataInThreadTrans(transVert, transIndex);
    mutex->lock();
    output->push_back(ChunkVBOData(chunk, opaqueVert, opaqueIndex, transVert, transIndex));
    mutex->unlock();
    // chunk->destroyVBOdata();
}
