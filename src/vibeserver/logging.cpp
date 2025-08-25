#include <vibeserver/logging.hpp>

namespace vibeserver {
namespace logging {

LogLevel Logger::logLevel_ = LogLevel::Info;

void Logger::setLogLevel(LogLevel level)
{
    logLevel_ = level;
}

LogLevel Logger::getLogLevel()
{
    return logLevel_;
}

void Logger::debug(const std::string& message)
{
    if (logLevel_ <= LogLevel::Debug) {
        std::cout << "[DEBUG] " << message << std::endl;
    }
}

void Logger::info(const std::string& message)
{
    if (logLevel_ <= LogLevel::Info) {
        std::cout << "[INFO] " << message << std::endl;
    }
}

}  // namespace logging
}  // namespace vibeserver
