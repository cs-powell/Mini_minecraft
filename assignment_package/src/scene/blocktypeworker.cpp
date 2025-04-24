#include "blocktypeworker.h"
#include "terrain.h"
#include "chunk.h"

BlockTypeWorker::BlockTypeWorker()
    : QRunnable()
{}

BlockTypeWorker::BlockTypeWorker(QMutex* m, Terrain* t, int x, int z, std::vector<Chunk*>* output)
    : QRunnable(), mutex(m), x(x), z(z)
{}

BlockTypeWorker::BlockTypeWorker(QMutex* m, Chunk* c, int x, int z)
    : QRunnable(), mutex(m), chunk(c), x(x), z(z)
{}

BlockTypeWorker::BlockTypeWorker(QMutex* m, Chunk* c)
    : QRunnable(), mutex(m), chunk(c)
{}

BlockTypeWorker::BlockTypeWorker(QMutex* m, Chunk* c, std::vector<Chunk*>* output)
    : QRunnable(), mutex(m), chunk(c), output(output)
{}

void BlockTypeWorker::run() {
    chunk->populateChunk();
    chunk->buildTrees();
    mutex->lock();
    // terrain->populateChunk(x, z);
    // mutex->lock();
    output->push_back(chunk);
    mutex->unlock();
}
