#pragma once
#include <QRunnable>
#include <QMutex>

class Terrain;
class Chunk;

class BlockTypeWorker : public QRunnable
{
private:
    QMutex* mutex;
    Chunk* chunk;
    int x;
    int z;

    std::vector<Chunk*>* output;

public:
    BlockTypeWorker();

    BlockTypeWorker(QMutex* m, Chunk* c);
    BlockTypeWorker(QMutex* m, Chunk* c, std::vector<Chunk*>*);
    BlockTypeWorker(QMutex* m, Terrain* t, int x, int z, std::vector<Chunk*>*);
    BlockTypeWorker(QMutex* m, Chunk* c, int x, int z);

    void run() override;
};
