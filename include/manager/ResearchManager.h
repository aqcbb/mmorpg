#pragma once
#include <string>
#include <vector>
#include <map>
#include <iostream>
#include "logging/ILogger.h"

struct ResearchProject {
	std::string name;
	int progress = 0;
	int costPerTurn = 25;
};

class ResearchManager {
private:
	ResearchProject current_;
	bool isResearching_ = false;
	std::vector<std::string> completedTechs_;
	std::shared_ptr<ILogger> logger_;
public:
	explicit ResearchManager(std::shared_ptr<ILogger> logger) : logger_(logger) {}

	static const std::map<std::string, std::string>& getAvailableTechs() {
		static const std::map<std::string, std::string> techs = {
			{ "armor",    "+2 Armor to all current and new units" },
			{ "attack",   "+5 Attack to all current and new units" },
			{ "health",   "+20 Max HP to all current and new units" },
			{ "capacity", "+10 Max Base Unit Capacity" }
		};
		return techs;
	}

	bool hasTech(const std::string& techName) const {
		return std::find(completedTechs_.begin(), completedTechs_.end(), techName) != completedTechs_.end();
	}

	void startResearch(const std::string& rawName);
	std::string update();

	std::string getCurrentResearch() const { return isResearching_ ? current_.name : "None"; }
	int getProgress() const { return isResearching_ ? current_.progress : 0; }
	const std::vector<std::string>& getCompletedTechs() const { return completedTechs_; }

	void restoreState(const std::string& current, int progress, const std::vector<std::string>& completed);
};