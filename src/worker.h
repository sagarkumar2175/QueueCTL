#ifndef WORKER_H
#define WORKER_H

#include "models.h"

namespace Worker {
    void executeJob(Job job);
    void workerLoop();
    void startWorkers(int count);
}

#endif // WORKER_H

