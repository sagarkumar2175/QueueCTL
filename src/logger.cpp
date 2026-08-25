#include "logger.h"
#include <iostream>
#include <fstream>
#include <chrono>
#include <iomanip>

namespace Logger {
    static std::mutex log_mutex;

    static std::string getCurrentTimestamp() {
        auto now = std::chrono::system_clock::now();
        auto in_time_t = std::chrono::system_clock::to_time_t(now);
        std::stringstream ss;
        ss << std::put_time(std::localtime(&in_time_t), "%Y-%m-%d %H:%M:%S");
        return ss.str();
    }

    static void writeLog(const std::string& level, const std::string& message) {
        std::lock_guard<std::mutex> lock(log_mutex);
        std::string ts = getCurrentTimestamp();
        std::string formatted = ts + " [" + level + "] " + message;

        std::ofstream log_file("queuectl.log", std::ios::app);
        if (log_file.is_open()) {
            log_file << formatted << std::endl;
        }

        std::cout << formatted << std::endl;
    }

    void info(const std::string& message) {
        writeLog("INFO", message);
    }

    void error(const std::string& message) {
        writeLog("ERROR", message);
    }

    void warning(const std::string& message) {
        writeLog("WARNING", message);
    }
}

