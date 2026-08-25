#ifndef MONITOR_H
#define MONITOR_H

#include "models.h"
#include <vector>

namespace Monitor {
    void showDashboard();
    void displayJobs(const std::vector<Job>& jobs);
    void displayJob(const Job& job);
    void displayScheduledJobs(const std::vector<ScheduledJob>& jobs);
}

#endif // MONITOR_H

