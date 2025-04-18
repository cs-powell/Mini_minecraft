#pragma once
#include <QRunnable>
#include <QMutex>

class Terrain;

class BlockTypeWorker : public QRunnable
{
private:
    QMutex* mutex;
    Terrain* terrain;
    int x;
    int z;

public:
    BlockTypeWorker();

    BlockTypeWorker(QMutex* m, Terrain* t, int x, int z);

    void run() override;
};
