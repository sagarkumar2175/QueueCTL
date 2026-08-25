#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "models.h"
#include <string>
#include <vector>

namespace Scheduler {
    int scheduleJob(
        const std::string& command,
        Priority priority = Priority::MEDIUM,
        const std::string& run_at = "",
        int interval_seconds = 0,
        JobType job_type = JobType::SHELL,
        const std::string& plugin_name = ""
    );

    int schedulePlugin(
        const std::string& plugin_name,
        Priority priority = Priority::MEDIUM,
        const std::string& run_at = "",
        int interval_seconds = 0
    );

    int checkScheduledJobs();

    std::vector<ScheduledJob> listScheduledJobs(int limit = 20);

    void schedulerLoop();
}

#endif // SCHEDULER_H

