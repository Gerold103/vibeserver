#pragma once

#include <iostream>
#include <string>

namespace vibeserver {
namespace logging {

enum class LogLevel {
    Debug,
    Info,
    Off
};

class Logger {
public:
    static void setLogLevel(LogLevel level);
    static LogLevel getLogLevel();

    static void debug(const std::string& message);
    static void info(const std::string& message);

private:
    static LogLevel logLevel_;
};

}  // namespace logging
}  // namespace vibeserver
