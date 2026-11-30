#pragma once
#include "logging/ILogger.h"
#include <vector>
#include <string>
#include <memory>

class LoggingProxy : public ILogger {
private:
	std::shared_ptr<ILogger> currentLogger_;
	std::shared_ptr<ILogFormatter> formatter_;
	std::vector<std::string> recentLogs_;
	bool isConsole_ = true;
	bool isSilent_ = false;

public:
	LoggingProxy();

	void log(const LogEvent& event) override;
	void setFormatter(std::shared_ptr<ILogFormatter> formatter) override;

	void setLogger(std::unique_ptr<ILogger> logger);
	void setLoggerFromString(const std::string& type, const std::string& filename = "");
	void setFormatterFromString(const std::string& type);

	void setSilent(bool silent) { isSilent_ = silent; }

	bool isConsole() const { return isConsole_; }
	const std::vector<std::string>& getRecentLogs() const { return recentLogs_; }
};