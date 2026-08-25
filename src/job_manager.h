#ifndef JOB_MANAGER_H
#define JOB_MANAGER_H

#include "models.h"
#include <string>
#include <vector>
#include <optional>

namespace JobManager {
    void enqueueJob(
        const std::string& command,
        Priority priority = Priority::MEDIUM,
        JobType job_type = JobType::SHELL,
        const std::string& plugin_name = ""
    );

    void enqueuePluginJob(
        const std::string& plugin_name,
        Priority priority = Priority::MEDIUM
    );

    bool fetchNextJob(Job& out_job);

    void updateJob(
        int job_id,
        JobStatus status,
        int retries = -1,
        const std::string* output = nullptr,
        const std::string* error = nullptr
    );

    void moveToDlq(const Job& job, const std::string& error_msg);

    std::optional<Job> getJobById(int job_id);

    std::vector<Job> listJobs(int limit = 20);
}

#endif // JOB_MANAGER_H

