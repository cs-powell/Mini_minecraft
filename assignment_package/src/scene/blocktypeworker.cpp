#include "blocktypeworker.h"
#include "terrain.h"

BlockTypeWorker::BlockTypeWorker()
    : QRunnable()
{}

BlockTypeWorker::BlockTypeWorker(QMutex* m, Terrain* t, int x, int z)
    : QRunnable(), mutex(m), terrain(t), x(x), z(z)
{}

void BlockTypeWorker::run() {
    terrain->populateChunk(x, z);
}
