#ifndef CONFIG_H
#define CONFIG_H

#include <string>

namespace Config {
    extern int MAX_RETRIES;
    extern double BACKOFF_BASE;
    extern int WORKER_COUNT;
    extern int POLL_INTERVAL;
    extern int JOB_TIMEOUT;
    extern int SCHEDULER_POLL_INTERVAL;

    extern std::string DB_HOST;
    extern int DB_PORT;
    extern std::string DB_USER;
    extern std::string DB_PASSWORD;
    extern std::string DB_NAME;

    void loadFromEnv();
}

#endif // CONFIG_H

