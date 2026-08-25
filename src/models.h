#ifndef MODELS_H
#define MODELS_H

#include <string>
#include <map>

enum class JobStatus {
    PENDING,
    RUNNING,
    SUCCESS,
    FAILED,
    RETRY
};

enum class Priority {
    HIGH,
    MEDIUM,
    LOW
};

enum class JobType {
    SHELL,
    PLUGIN
};

enum class ScheduleType {
    ONCE,
    INTERVAL
};

enum class ScheduleStatus {
    ACTIVE,
    RUNNING,
    DONE,
    FAILED
};

inline std::string jobStatusToString(JobStatus status) {
    switch (status) {
        case JobStatus::PENDING: return "PENDING";
        case JobStatus::RUNNING: return "RUNNING";
        case JobStatus::SUCCESS: return "SUCCESS";
        case JobStatus::FAILED:  return "FAILED";
        case JobStatus::RETRY:   return "RETRY";
    }
    return "PENDING";
}

inline JobStatus stringToJobStatus(const std::string& str) {
    if (str == "RUNNING") return JobStatus::RUNNING;
    if (str == "SUCCESS") return JobStatus::SUCCESS;
    if (str == "FAILED")  return JobStatus::FAILED;
    if (str == "RETRY")   return JobStatus::RETRY;
    return JobStatus::PENDING;
}

inline std::string priorityToString(Priority priority) {
    switch (priority) {
        case Priority::HIGH:   return "HIGH";
        case Priority::MEDIUM: return "MEDIUM";
        case Priority::LOW:    return "LOW";
    }
    return "MEDIUM";
}

inline Priority stringToPriority(const std::string& str) {
    if (str == "HIGH" || str == "high") return Priority::HIGH;
    if (str == "LOW" || str == "low")   return Priority::LOW;
    return Priority::MEDIUM;
}

inline std::string jobTypeToString(JobType type) {
    switch (type) {
        case JobType::SHELL:  return "SHELL";
        case JobType::PLUGIN: return "PLUGIN";
    }
    return "SHELL";
}

inline JobType stringToJobType(const std::string& str) {
    if (str == "PLUGIN" || str == "plugin") return JobType::PLUGIN;
    return JobType::SHELL;
}

inline std::string scheduleTypeToString(ScheduleType type) {
    switch (type) {
        case ScheduleType::ONCE:     return "ONCE";
        case ScheduleType::INTERVAL: return "INTERVAL";
    }
    return "ONCE";
}

inline ScheduleType stringToScheduleType(const std::string& str) {
    if (str == "INTERVAL" || str == "interval") return ScheduleType::INTERVAL;
    return ScheduleType::ONCE;
}

inline std::string scheduleStatusToString(ScheduleStatus status) {
    switch (status) {
        case ScheduleStatus::ACTIVE:  return "ACTIVE";
        case ScheduleStatus::RUNNING: return "RUNNING";
        case ScheduleStatus::DONE:    return "DONE";
        case ScheduleStatus::FAILED:  return "FAILED";
    }
    return "ACTIVE";
}

inline ScheduleStatus stringToScheduleStatus(const std::string& str) {
    if (str == "RUNNING") return ScheduleStatus::RUNNING;
    if (str == "DONE")    return ScheduleStatus::DONE;
    if (str == "FAILED")  return ScheduleStatus::FAILED;
    return ScheduleStatus::ACTIVE;
}

struct Job {
    int id = 0;
    std::string command;
    JobStatus status = JobStatus::PENDING;
    Priority priority = Priority::MEDIUM;
    int retries = 0;
    std::string output;
    std::string error;
    std::string created_at;
    JobType job_type = JobType::SHELL;
    std::string plugin_name;
};

struct ScheduledJob {
    int id = 0;
    std::string command;
    ScheduleType schedule_type = ScheduleType::ONCE;
    std::string run_at;
    int interval_seconds = 0;
    Priority priority = Priority::MEDIUM;
    std::string last_run;
    ScheduleStatus status = ScheduleStatus::ACTIVE;
    JobType job_type = JobType::SHELL;
    std::string plugin_name;
    std::string created_at;
};

struct DLQItem {
    int id = 0;
    std::string command;
    std::string error;
    std::string failed_at;
};

struct Metrics {
    int pending = 0;
    int running = 0;
    int retry = 0;
    int success = 0;
    int failed = 0;
    int dlq = 0;
};

#endif // MODELS_H

