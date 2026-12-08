#pragma once
#include <string>
#include <vector>
#include <map>
#include <iostream>
#include "logging/ILogger.h"

class ResearchManager {
private:
	struct ActiveResearch {
		std::string name;
		int progress;
		int speed;
	};

	ActiveResearch current_;
	bool isResearching_ = false;
	std::vector<std::string> completedTechs_;
	std::shared_ptr<ILogger> logger_;
public:
	explicit ResearchManager(std::shared_ptr<ILogger> logger) : logger_(logger) {}

	void startResearch(const std::string& techId, int speed = 25);
	void update();

	bool isResearched(const std::string& techId) const;

	std::string getCurrentResearch() const;
	int getProgress() const;
	const std::vector<std::string>& getCompletedTechs() const { return completedTechs_; }

	void restoreState(const std::string& current, int progress, const std::vector<std::string>& completed);
};