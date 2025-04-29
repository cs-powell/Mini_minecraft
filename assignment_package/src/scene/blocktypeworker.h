#pragma once
#include "glm/detail/type_vec.hpp"
#include <QRunnable>
#include <QMutex>

class Terrain;
class Chunk;

class BlockTypeWorker : public QRunnable
{
private:
    QMutex* mutex;
    QMutex* treeMutex;
    Chunk* chunk;
    int x;
    int z;
    std::vector<glm::vec4>* treeInfo;

    std::vector<Chunk*>* output;

public:
    BlockTypeWorker();
    BlockTypeWorker(QMutex* m, Chunk* c);
    BlockTypeWorker(QMutex* m, QMutex* treeM, Chunk* c, std::vector<Chunk*>*, std::vector<glm::vec4>* treeInfo);
    BlockTypeWorker(QMutex* m, Terrain* t, int x, int z, std::vector<Chunk*>*);
    BlockTypeWorker(QMutex* m, Chunk* c, int x, int z);

    void run() override;
};
