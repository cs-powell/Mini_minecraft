#include "vboworker.h"

VBOWorker::VBOWorker() {}

VBOWorker::VBOWorker(Chunk* c)
    : QRunnable(), chunk(c)
{}

void VBOWorker::run() {
    chunk->createVBOdata();
}
