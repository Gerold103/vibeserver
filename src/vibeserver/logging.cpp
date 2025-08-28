#include "vibeserver/logging.hpp"

namespace vibe
{

// Private implementation detail, not exposed in the header
static LogLevel logLevel_ = LogLevel::Info;

void setLogLevel(LogLevel level)
{
	logLevel_ = level;
}

LogLevel getLogLevel()
{
	return logLevel_;
}

void logDebug(const std::string& message)
{
	if (logLevel_ <= LogLevel::Debug)
	{
		std::cout << "[DEBUG] " << message << std::endl;
	}
}

void logInfo(const std::string& message)
{
	if (logLevel_ <= LogLevel::Info)
	{
		std::cout << "[INFO] " << message << std::endl;
	}
}

}  // namespace vibe
