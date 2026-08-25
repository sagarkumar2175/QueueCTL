#include "job_manager.h"
#include "storage.h"
#include "logger.h"
#include <iostream>
#include <sstream>

namespace JobManager {

    void enqueueJob(const std::string& command, Priority priority, JobType job_type, const std::string& plugin_name) {
        MYSQL* conn = Storage::getConnection();
        try {
            std::string esc_command = Storage::escapeString(conn, command);
            std::string esc_plugin = Storage::escapeString(conn, plugin_name);
            std::string prio_str = priorityToString(priority);
            std::string type_str = jobTypeToString(job_type);

            std::stringstream ss;
            ss << "INSERT INTO jobs (command, status, priority, job_type, plugin_name) VALUES ("
               << "'" << esc_command << "', "
               << "'PENDING', "
               << "'" << prio_str << "', "
               << "'" << type_str << "', "
               << (plugin_name.empty() ? "NULL" : "'" + esc_plugin + "'")
               << ")";

            if (mysql_query(conn, ss.str().c_str()) != 0) {
                std::string err = mysql_error(conn);
                Storage::closeConnection(conn);
                throw std::runtime_error("Enqueue job failed: " + err);
            }

            Storage::closeConnection(conn);
        } catch (...) {
            Storage::closeConnection(conn);
            throw;
        }
    }

    void enqueuePluginJob(const std::string& plugin_name, Priority priority) {
        enqueueJob(plugin_name, priority, JobType::PLUGIN, plugin_name);
    }

    bool fetchNextJob(Job& out_job) {
        MYSQL* conn = Storage::getConnection();
        try {
            mysql_query(conn, "START TRANSACTION");

            std::string select_query = R"(
                SELECT id, command, status, priority, retries, output, error, created_at, job_type, plugin_name
                FROM jobs
                WHERE status = 'PENDING'
                ORDER BY
                    CASE priority
                        WHEN 'HIGH' THEN 1
                        WHEN 'MEDIUM' THEN 2
                        ELSE 3
                    END,
                    created_at,
                    id
                LIMIT 1 FOR UPDATE;
            )";

            if (mysql_query(conn, select_query.c_str()) != 0) {
                mysql_query(conn, "ROLLBACK");
                Storage::closeConnection(conn);
                return false;
            }

            MYSQL_RES* res = mysql_store_result(conn);
            if (!res) {
                mysql_query(conn, "ROLLBACK");
                Storage::closeConnection(conn);
                return false;
            }

            MYSQL_ROW row = mysql_fetch_row(res);
            if (!row) {
                mysql_free_result(res);
                mysql_query(conn, "COMMIT");
                Storage::closeConnection(conn);
                return false;
            }

            int job_id = std::atoi(row[0]);
            std::string update_query = "UPDATE jobs SET status = 'RUNNING' WHERE id = " + std::to_string(job_id);
            if (mysql_query(conn, update_query.c_str()) != 0) {
                mysql_free_result(res);
                mysql_query(conn, "ROLLBACK");
                Storage::closeConnection(conn);
                return false;
            }

            out_job.id = job_id;
            out_job.command = row[1] ? row[1] : "";
            out_job.status = JobStatus::RUNNING;
            out_job.priority = stringToPriority(row[3] ? row[3] : "MEDIUM");
            out_job.retries = row[4] ? std::atoi(row[4]) : 0;
            out_job.output = row[5] ? row[5] : "";
            out_job.error = row[6] ? row[6] : "";
            out_job.created_at = row[7] ? row[7] : "";
            out_job.job_type = stringToJobType(row[8] ? row[8] : "SHELL");
            out_job.plugin_name = row[9] ? row[9] : "";

            mysql_free_result(res);
            mysql_query(conn, "COMMIT");
            Storage::closeConnection(conn);
            return true;
        } catch (...) {
            mysql_query(conn, "ROLLBACK");
            Storage::closeConnection(conn);
            return false;
        }
    }

    void updateJob(int job_id, JobStatus status, int retries, const std::string* output, const std::string* error) {
        MYSQL* conn = Storage::getConnection();
        try {
            std::stringstream ss;
            ss << "UPDATE jobs SET status = '" << jobStatusToString(status) << "'";

            if (retries >= 0) {
                ss << ", retries = " << retries;
            }
            if (output != nullptr) {
                ss << ", output = '" << Storage::escapeString(conn, *output) << "'";
            }
            if (error != nullptr) {
                ss << ", error = '" << Storage::escapeString(conn, *error) << "'";
            }

            ss << " WHERE id = " << job_id;

            if (mysql_query(conn, ss.str().c_str()) != 0) {
                std::string err = mysql_error(conn);
                Storage::closeConnection(conn);
                throw std::runtime_error("updateJob failed: " + err);
            }

            Storage::closeConnection(conn);
        } catch (...) {
            Storage::closeConnection(conn);
            throw;
        }
    }

    void moveToDlq(const Job& job, const std::string& error_msg) {
        MYSQL* conn = Storage::getConnection();
        try {
            std::stringstream ss;
            std::string err = error_msg.empty() ? job.error : error_msg;
            ss << "INSERT INTO dlq (id, command, error) VALUES ("
               << job.id << ", "
               << "'" << Storage::escapeString(conn, job.command) << "', "
               << "'" << Storage::escapeString(conn, err) << "'"
               << ")";

            mysql_query(conn, ss.str().c_str());
            Storage::closeConnection(conn);
        } catch (...) {
            Storage::closeConnection(conn);
        }
    }

    std::optional<Job> getJobById(int job_id) {
        MYSQL* conn = Storage::getConnection();
        try {
            std::string query = "SELECT id, command, status, priority, retries, output, error, created_at, job_type, plugin_name FROM jobs WHERE id = " + std::to_string(job_id);
            if (mysql_query(conn, query.c_str()) != 0) {
                Storage::closeConnection(conn);
                return std::nullopt;
            }

            MYSQL_RES* res = mysql_store_result(conn);
            if (!res) {
                Storage::closeConnection(conn);
                return std::nullopt;
            }

            MYSQL_ROW row = mysql_fetch_row(res);
            if (!row) {
                mysql_free_result(res);
                Storage::closeConnection(conn);
                return std::nullopt;
            }

            Job j;
            j.id = std::atoi(row[0]);
            j.command = row[1] ? row[1] : "";
            j.status = stringToJobStatus(row[2] ? row[2] : "PENDING");
            j.priority = stringToPriority(row[3] ? row[3] : "MEDIUM");
            j.retries = row[4] ? std::atoi(row[4]) : 0;
            j.output = row[5] ? row[5] : "";
            j.error = row[6] ? row[6] : "";
            j.created_at = row[7] ? row[7] : "";
            j.job_type = stringToJobType(row[8] ? row[8] : "SHELL");
            j.plugin_name = row[9] ? row[9] : "";

            mysql_free_result(res);
            Storage::closeConnection(conn);
            return j;
        } catch (...) {
            Storage::closeConnection(conn);
            return std::nullopt;
        }
    }

    std::vector<Job> listJobs(int limit) {
        std::vector<Job> result;
        MYSQL* conn = Storage::getConnection();
        try {
            std::string query = "SELECT id, command, status, priority, retries, output, error, created_at, job_type, plugin_name FROM jobs ORDER BY id DESC LIMIT " + std::to_string(limit);
            if (mysql_query(conn, query.c_str()) == 0) {
                MYSQL_RES* res = mysql_store_result(conn);
                if (res) {
                    MYSQL_ROW row;
                    while ((row = mysql_fetch_row(res))) {
                        Job j;
                        j.id = std::atoi(row[0]);
                        j.command = row[1] ? row[1] : "";
                        j.status = stringToJobStatus(row[2] ? row[2] : "PENDING");
                        j.priority = stringToPriority(row[3] ? row[3] : "MEDIUM");
                        j.retries = row[4] ? std::atoi(row[4]) : 0;
                        j.output = row[5] ? row[5] : "";
                        j.error = row[6] ? row[6] : "";
                        j.created_at = row[7] ? row[7] : "";
                        j.job_type = stringToJobType(row[8] ? row[8] : "SHELL");
                        j.plugin_name = row[9] ? row[9] : "";
                        result.push_back(j);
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
}

