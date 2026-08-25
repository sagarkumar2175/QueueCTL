#include "storage.h"
#include "config.h"
#include "logger.h"
#include <iostream>
#include <stdexcept>
#include <vector>

namespace Storage {

    MYSQL* getConnection(bool select_db) {
        MYSQL* conn = mysql_init(NULL);
        if (!conn) {
            Logger::error("mysql_init() failed");
            throw std::runtime_error("mysql_init() failed");
        }

        unsigned int timeout = 10;
        mysql_options(conn, MYSQL_OPT_CONNECT_TIMEOUT, &timeout);

        const char* db = select_db ? Config::DB_NAME.c_str() : NULL;
        const char* pass = Config::DB_PASSWORD.empty() ? NULL : Config::DB_PASSWORD.c_str();

        if (!mysql_real_connect(
                conn,
                Config::DB_HOST.c_str(),
                Config::DB_USER.c_str(),
                pass,
                db,
                Config::DB_PORT,
                NULL,
                0)) {
            std::string err_msg = "MySQL Connection Error: ";
            err_msg += mysql_error(conn);
            mysql_close(conn);
            Logger::error(err_msg);
            throw std::runtime_error(err_msg);
        }

        return conn;
    }

    void closeConnection(MYSQL* conn) {
        if (conn) {
            mysql_close(conn);
        }
    }

    std::string escapeString(MYSQL* conn, const std::string& str) {
        if (str.empty()) return "";
        std::vector<char> buffer(str.length() * 2 + 1);
        unsigned long len = mysql_real_escape_string(conn, buffer.data(), str.c_str(), str.length());
        return std::string(buffer.data(), len);
    }

    static void executeQuery(MYSQL* conn, const std::string& query) {
        if (mysql_query(conn, query.c_str()) != 0) {
            std::string err = "Query Failed: ";
            err += query + " | Error: " + mysql_error(conn);
            Logger::error(err);
            throw std::runtime_error(err);
        }
    }

    static void createIndexIfNotExists(MYSQL* conn, const std::string& table, const std::string& index_name, const std::string& columns) {
        std::string check_query = "SELECT COUNT(1) FROM INFORMATION_SCHEMA.STATISTICS WHERE TABLE_SCHEMA = '" +
                                  Config::DB_NAME + "' AND TABLE_NAME = '" + table + "' AND INDEX_NAME = '" + index_name + "'";
        if (mysql_query(conn, check_query.c_str()) == 0) {
            MYSQL_RES* res = mysql_store_result(conn);
            if (res) {
                MYSQL_ROW row = mysql_fetch_row(res);
                bool exists = (row && std::atoi(row[0]) > 0);
                mysql_free_result(res);
                if (!exists) {
                    std::string create_idx = "CREATE INDEX " + index_name + " ON " + table + " (" + columns + ")";
                    mysql_query(conn, create_idx.c_str());
                }
            }
        }
    }

    void initDb() {
        Config::loadFromEnv();
        MYSQL* conn = NULL;
        try {
            conn = getConnection(false);
            std::string create_db = "CREATE DATABASE IF NOT EXISTS `" + Config::DB_NAME + "`";
            executeQuery(conn, create_db);
            closeConnection(conn);

            conn = getConnection(true);

            executeQuery(conn, R"(
                CREATE TABLE IF NOT EXISTS jobs (
                    id INT AUTO_INCREMENT PRIMARY KEY,
                    command TEXT NOT NULL,
                    status VARCHAR(32) NOT NULL DEFAULT 'PENDING',
                    priority VARCHAR(32) NOT NULL DEFAULT 'MEDIUM',
                    retries INT NOT NULL DEFAULT 0,
                    output LONGTEXT,
                    error LONGTEXT,
                    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
                    job_type VARCHAR(32) DEFAULT 'SHELL',
                    plugin_name VARCHAR(255)
                ) ENGINE=InnoDB;
            )");

            executeQuery(conn, R"(
                CREATE TABLE IF NOT EXISTS dlq (
                    id INT NOT NULL,
                    command TEXT NOT NULL,
                    error LONGTEXT,
                    failed_at DATETIME DEFAULT CURRENT_TIMESTAMP
                ) ENGINE=InnoDB;
            )");

            executeQuery(conn, R"(
                CREATE TABLE IF NOT EXISTS scheduled_jobs (
                    id INT AUTO_INCREMENT PRIMARY KEY,
                    command TEXT NOT NULL,
                    schedule_type VARCHAR(32) NOT NULL,
                    run_at DATETIME NOT NULL,
                    interval_seconds INT DEFAULT 0,
                    priority VARCHAR(32) NOT NULL DEFAULT 'MEDIUM',
                    last_run DATETIME DEFAULT NULL,
                    status VARCHAR(32) NOT NULL DEFAULT 'ACTIVE',
                    job_type VARCHAR(32) DEFAULT 'SHELL',
                    plugin_name VARCHAR(255),
                    created_at DATETIME DEFAULT CURRENT_TIMESTAMP
                ) ENGINE=InnoDB;
            )");

            createIndexIfNotExists(conn, "jobs", "idx_jobs_claim", "status, priority, created_at, id");
            createIndexIfNotExists(conn, "jobs", "idx_jobs_status", "status");
            createIndexIfNotExists(conn, "scheduled_jobs", "idx_scheduled_jobs_due", "status, run_at, last_run");

            closeConnection(conn);
            Logger::info("MySQL Database and tables initialized successfully.");
        } catch (const std::exception& e) {
            if (conn) closeConnection(conn);
            throw;
        }
    }
}

