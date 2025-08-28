#pragma once

#include <iostream>
#include <string>

namespace vibe
{

enum class LogLevel
{
	Debug,
	Info,
	Off
};

void setLogLevel(LogLevel level);
LogLevel getLogLevel();

void logDebug(const std::string& message);
void logInfo(const std::string& message);

}  // namespace vibe
