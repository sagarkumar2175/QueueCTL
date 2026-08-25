#include "monitor.h"
#include "metrics.h"
#include <iostream>
#include <iomanip>

namespace Monitor {

    static void printSeparator(int width) {
        std::cout << "+" << std::string(width - 2, '-') << "+" << std::endl;
    }

    void showDashboard() {
        Metrics m = MetricsManager::getMetrics();
        std::cout << "\n================ QueueCTL Dashboard ================" << std::endl;
        std::cout << std::left << std::setw(20) << "Metric" << " | " << "Value" << std::endl;
        std::cout << "----------------------------------------------------" << std::endl;
        std::cout << std::left << std::setw(20) << "Pending" << " | " << m.pending << std::endl;
        std::cout << std::left << std::setw(20) << "Running" << " | " << m.running << std::endl;
        std::cout << std::left << std::setw(20) << "Retry"   << " | " << m.retry << std::endl;
        std::cout << std::left << std::setw(20) << "Success" << " | " << m.success << std::endl;
        std::cout << std::left << std::setw(20) << "Failed"  << " | " << m.failed << std::endl;
        std::cout << std::left << std::setw(20) << "DLQ"     << " | " << m.dlq << std::endl;
        std::cout << "====================================================\n" << std::endl;
    }

    void displayJobs(const std::vector<Job>& jobs) {
        std::cout << "\n=================== Queue Jobs ===================" << std::endl;
        std::cout << std::left
                  << std::setw(6)  << "ID" << " | "
                  << std::setw(30) << "Command" << " | "
                  << std::setw(10) << "Status" << " | "
                  << std::setw(8)  << "Priority" << " | "
                  << std::setw(7)  << "Retries" << std::endl;
        std::cout << "----------------------------------------------------------------------" << std::endl;

        for (const auto& j : jobs) {
            std::string cmd_short = j.command.length() > 28 ? j.command.substr(0, 25) + "..." : j.command;
            std::cout << std::left
                      << std::setw(6)  << j.id << " | "
                      << std::setw(30) << cmd_short << " | "
                      << std::setw(10) << jobStatusToString(j.status) << " | "
                      << std::setw(8)  << priorityToString(j.priority) << " | "
                      << std::setw(7)  << j.retries << std::endl;
        }
        std::cout << "================================================----------------------\n" << std::endl;
    }

    void displayJob(const Job& job) {
        std::cout << "\n================ Job Details [" << job.id << "] ================" << std::endl;
        std::cout << std::left << std::setw(15) << "Field" << " | " << "Value" << std::endl;
        std::cout << "-----------------------------------------------------------" << std::endl;
        std::cout << std::left << std::setw(15) << "ID" << " | " << job.id << std::endl;
        std::cout << std::left << std::setw(15) << "Command" << " | " << job.command << std::endl;
        std::cout << std::left << std::setw(15) << "Status" << " | " << jobStatusToString(job.status) << std::endl;
        std::cout << std::left << std::setw(15) << "Priority" << " | " << priorityToString(job.priority) << std::endl;
        std::cout << std::left << std::setw(15) << "Type" << " | " << jobTypeToString(job.job_type) << std::endl;
        std::cout << std::left << std::setw(15) << "Plugin" << " | " << job.plugin_name << std::endl;
        std::cout << std::left << std::setw(15) << "Retries" << " | " << job.retries << std::endl;
        std::cout << std::left << std::setw(15) << "Created At" << " | " << job.created_at << std::endl;
        std::cout << std::left << std::setw(15) << "Output" << " | " << (job.output.empty() ? "(none)" : job.output) << std::endl;
        std::cout << std::left << std::setw(15) << "Error" << " | " << (job.error.empty() ? "(none)" : job.error) << std::endl;
        std::cout << "===========================================================\n" << std::endl;
    }

    void displayScheduledJobs(const std::vector<ScheduledJob>& jobs) {
        std::cout << "\n============================== Scheduled Jobs ==============================" << std::endl;
        std::cout << std::left
                  << std::setw(5)  << "ID" << " | "
                  << std::setw(22) << "Command" << " | "
                  << std::setw(9)  << "Type" << " | "
                  << std::setw(20) << "Run At" << " | "
                  << std::setw(6)  << "Every" << " | "
                  << std::setw(8)  << "Priority" << " | "
                  << std::setw(8)  << "Status" << std::endl;
        std::cout << "------------------------------------------------------------------------------------------------" << std::endl;

        for (const auto& sj : jobs) {
            std::string cmd_short = sj.command.length() > 20 ? sj.command.substr(0, 17) + "..." : sj.command;
            std::cout << std::left
                      << std::setw(5)  << sj.id << " | "
                      << std::setw(22) << cmd_short << " | "
                      << std::setw(9)  << scheduleTypeToString(sj.schedule_type) << " | "
                      << std::setw(20) << sj.run_at << " | "
                      << std::setw(6)  << (sj.interval_seconds > 0 ? std::to_string(sj.interval_seconds) + "s" : "-") << " | "
                      << std::setw(8)  << priorityToString(sj.priority) << " | "
                      << std::setw(8)  << scheduleStatusToString(sj.status) << std::endl;
        }
        std::cout << "================================================------------------------------------------------\n" << std::endl;
    }
}

