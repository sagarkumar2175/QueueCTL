#ifndef LOGGER_H
#define LOGGER_H

#include <string>
#include <mutex>

namespace Logger {
    void info(const std::string& message);
    void error(const std::string& message);
    void warning(const std::string& message);
}

#endif // LOGGER_H

