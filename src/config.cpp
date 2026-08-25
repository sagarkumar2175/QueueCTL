#include "config.h"
#include <cstdlib>
#include <iostream>

namespace Config {
    int MAX_RETRIES = 3;
    double BACKOFF_BASE = 2.0;
    int WORKER_COUNT = 2;
    int POLL_INTERVAL = 2;
    int JOB_TIMEOUT = 10;
    int SCHEDULER_POLL_INTERVAL = 10;

    std::string DB_HOST = "127.0.0.1";
    int DB_PORT = 3306;
    std::string DB_USER = "root";
    std::string DB_PASSWORD = "";
    std::string DB_NAME = "queuectl";

    void loadFromEnv() {
        if (const char* env_host = std::getenv("MYSQL_HOST")) {
            DB_HOST = env_host;
        }
        if (const char* env_port = std::getenv("MYSQL_PORT")) {
            DB_PORT = std::atoi(env_port);
        }
        if (const char* env_user = std::getenv("MYSQL_USER")) {
            DB_USER = env_user;
        }
        if (const char* env_pass = std::getenv("MYSQL_PASSWORD")) {
            DB_PASSWORD = env_pass;
        } else if (const char* env_pwd = std::getenv("MYSQL_PWD")) {
            DB_PASSWORD = env_pwd;
        }
        if (const char* env_db = std::getenv("MYSQL_DB")) {
            DB_NAME = env_db;
        }
        if (const char* env_retries = std::getenv("MAX_RETRIES")) {
            MAX_RETRIES = std::atoi(env_retries);
        }
        if (const char* env_workers = std::getenv("WORKER_COUNT")) {
            WORKER_COUNT = std::atoi(env_workers);
        }
        if (const char* env_timeout = std::getenv("JOB_TIMEOUT")) {
            JOB_TIMEOUT = std::atoi(env_timeout);
        }
    }
}

