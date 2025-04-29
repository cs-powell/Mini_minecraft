#include "blocktypeworker.h"
#include "terrain.h"
#include "chunk.h"
#include <iostream>
#include <ostream>

BlockTypeWorker::BlockTypeWorker()
    : QRunnable(),treeInfo()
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

BlockTypeWorker::BlockTypeWorker(QMutex* m, QMutex* treeM, Chunk* c, std::vector<Chunk*>* output, std::vector<glm::vec4> *treeInfo)
    : QRunnable(), mutex(m), treeMutex(treeM), chunk(c), treeInfo(treeInfo),output(output)
{}

void BlockTypeWorker::run() {
    chunk->populateChunk();
    glm::vec4 treePos = chunk->buildTrees();
    std::cout << "Trees built" << std::endl;
    treeMutex->lock();
    treeInfo->push_back(std::move(treePos));
    treeMutex->unlock();
    mutex->lock();
    output->push_back(chunk);
    mutex->unlock();
    std::cout << "Mutex Unlocked" << std::endl;

}
