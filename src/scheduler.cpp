#include "scheduler.h"
#include "job_manager.h"
#include "storage.h"
#include "config.h"
#include "logger.h"

#include <iostream>
#include <sstream>
#include <thread>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <stdexcept>

namespace Scheduler {

    static std::string getCurrentDateTimeString() {
        auto now = std::chrono::system_clock::now();
        auto in_time_t = std::chrono::system_clock::to_time_t(now);
        std::stringstream ss;
        ss << std::put_time(std::localtime(&in_time_t), "%Y-%m-%d %H:%M:%S");
        return ss.str();
    }

    int scheduleJob(
        const std::string& command,
        Priority priority,
        const std::string& run_at,
        int interval_seconds,
        JobType job_type,
        const std::string& plugin_name
    ) {
        if (run_at.empty() && interval_seconds <= 0) {
            throw std::invalid_argument("Provide either run_at or interval_seconds > 0");
        }
        if (!run_at.empty() && interval_seconds > 0) {
            throw std::invalid_argument("Use either run_at or interval_seconds, not both");
        }

        std::string sched_type = (interval_seconds > 0) ? "INTERVAL" : "ONCE";
        std::string target_run_at = run_at.empty() ? getCurrentDateTimeString() : run_at;

        MYSQL* conn = Storage::getConnection();
        try {
            std::stringstream ss;
            ss << "INSERT INTO scheduled_jobs (command, schedule_type, run_at, interval_seconds, priority, status, job_type, plugin_name) VALUES ("
               << "'" << Storage::escapeString(conn, command) << "', "
               << "'" << sched_type << "', "
               << "'" << Storage::escapeString(conn, target_run_at) << "', "
               << interval_seconds << ", "
               << "'" << priorityToString(priority) << "', "
               << "'ACTIVE', "
               << "'" << jobTypeToString(job_type) << "', "
               << (plugin_name.empty() ? "NULL" : "'" + Storage::escapeString(conn, plugin_name) + "'")
               << ")";

            if (mysql_query(conn, ss.str().c_str()) != 0) {
                std::string err = mysql_error(conn);
                Storage::closeConnection(conn);
                throw std::runtime_error("scheduleJob failed: " + err);
            }

            int scheduled_id = (int)mysql_insert_id(conn);
            Storage::closeConnection(conn);
            return scheduled_id;
        } catch (...) {
            Storage::closeConnection(conn);
            throw;
        }
    }

    int schedulePlugin(const std::string& plugin_name, Priority priority, const std::string& run_at, int interval_seconds) {
        return scheduleJob(plugin_name, priority, run_at, interval_seconds, JobType::PLUGIN, plugin_name);
    }

    int checkScheduledJobs() {
        int enqueued_count = 0;

        while (true) {
            MYSQL* conn = Storage::getConnection();
            try {
                mysql_query(conn, "START TRANSACTION");

                std::string select_query = R"(
                    SELECT id, command, schedule_type, run_at, interval_seconds, priority, last_run, status, job_type, plugin_name
                    FROM scheduled_jobs
                    WHERE status = 'ACTIVE' AND run_at <= NOW()
                    ORDER BY run_at, id
                    LIMIT 1 FOR UPDATE;
                )";

                if (mysql_query(conn, select_query.c_str()) != 0) {
                    mysql_query(conn, "ROLLBACK");
                    Storage::closeConnection(conn);
                    break;
                }

                MYSQL_RES* res = mysql_store_result(conn);
                if (!res) {
                    mysql_query(conn, "ROLLBACK");
                    Storage::closeConnection(conn);
                    break;
                }

                MYSQL_ROW row = mysql_fetch_row(res);
                if (!row) {
                    mysql_free_result(res);
                    mysql_query(conn, "COMMIT");
                    Storage::closeConnection(conn);
                    break;
                }

                int sched_id = std::atoi(row[0]);
                std::string cmd = row[1] ? row[1] : "";
                std::string sched_type = row[2] ? row[2] : "ONCE";
                int interval_sec = row[4] ? std::atoi(row[4]) : 0;
                Priority prio = stringToPriority(row[5] ? row[5] : "MEDIUM");
                JobType j_type = stringToJobType(row[8] ? row[8] : "SHELL");
                std::string p_name = row[9] ? row[9] : "";

                mysql_free_result(res);

                // Enqueue job into main queue
                if (j_type == JobType::PLUGIN) {
                    JobManager::enqueuePluginJob(p_name.empty() ? cmd : p_name, prio);
                } else {
                    JobManager::enqueueJob(cmd, prio, JobType::SHELL, "");
                }

                // Update scheduled_job status
                std::stringstream update_ss;
                if (sched_type == "INTERVAL" && interval_sec > 0) {
                    update_ss << "UPDATE scheduled_jobs SET last_run = NOW(), run_at = DATE_ADD(NOW(), INTERVAL "
                              << interval_sec << " SECOND), status = 'ACTIVE' WHERE id = " << sched_id;
                } else {
                    update_ss << "UPDATE scheduled_jobs SET last_run = NOW(), status = 'DONE' WHERE id = " << sched_id;
                }

                mysql_query(conn, update_ss.str().c_str());
                mysql_query(conn, "COMMIT");
                Storage::closeConnection(conn);

                Logger::info("Scheduled job " + std::to_string(sched_id) + " enqueued");
                enqueued_count++;
            } catch (const std::exception& exc) {
                mysql_query(conn, "ROLLBACK");
                Storage::closeConnection(conn);
                Logger::error("Failed processing scheduled job: " + std::string(exc.what()));
                break;
            }
        }

        return enqueued_count;
    }

    std::vector<ScheduledJob> listScheduledJobs(int limit) {
        std::vector<ScheduledJob> result;
        MYSQL* conn = Storage::getConnection();
        try {
            std::string query = "SELECT id, command, schedule_type, run_at, interval_seconds, priority, last_run, status, job_type, plugin_name, created_at FROM scheduled_jobs ORDER BY id DESC LIMIT " + std::to_string(limit);
            if (mysql_query(conn, query.c_str()) == 0) {
                MYSQL_RES* res = mysql_store_result(conn);
                if (res) {
                    MYSQL_ROW row;
                    while ((row = mysql_fetch_row(res))) {
                        ScheduledJob sj;
                        sj.id = std::atoi(row[0]);
                        sj.command = row[1] ? row[1] : "";
                        sj.schedule_type = stringToScheduleType(row[2] ? row[2] : "ONCE");
                        sj.run_at = row[3] ? row[3] : "";
                        sj.interval_seconds = row[4] ? std::atoi(row[4]) : 0;
                        sj.priority = stringToPriority(row[5] ? row[5] : "MEDIUM");
                        sj.last_run = row[6] ? row[6] : "";
                        sj.status = stringToScheduleStatus(row[7] ? row[7] : "ACTIVE");
                        sj.job_type = stringToJobType(row[8] ? row[8] : "SHELL");
                        sj.plugin_name = row[9] ? row[9] : "";
                        sj.created_at = row[10] ? row[10] : "";
                        result.push_back(sj);
                    }
                    mysql_free_result(res);
                }
            }
            Storage::closeConnection(conn);
        } catch (...) {
            Storage::closeConnection(conn);
        }
        return result;
    }

    void schedulerLoop() {
        Logger::info("Scheduler loop started");
        while (true) {
            checkScheduledJobs();
            std::this_thread::sleep_for(std::chrono::seconds(Config::SCHEDULER_POLL_INTERVAL));
        }
    }
}

