#include "manager/ResearchManager.h"
#include "logging/LogEvent.h"

#include "manager/ResearchManager.h"
#include "logging/LogEvent.h"
#include <algorithm>
#include <cctype>

void ResearchManager::startResearch(const std::string& rawName) {
    std::string techName = rawName;
    std::transform(techName.begin(), techName.end(), techName.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    const auto& available = getAvailableTechs();
    if (available.find(techName) == available.end()) {
        if (logger_) logger_->log(LogEvent("ERROR", "RESEARCH", "Unknown technology: " + rawName));
        return;
    }
    if (hasTech(techName)) {
        if (logger_) logger_->log(LogEvent("ERROR", "RESEARCH", "Technology already researched: " + techName));
        return;
    }
    if (isResearching_) {
        if (logger_) logger_->log(LogEvent("ERROR", "RESEARCH", "Already researching: " + current_.name));
        return;
    }

    current_ = { techName, 0, 25 };
    isResearching_ = true;
    if (logger_) {
        logger_->log(LogEvent("INFO", "RESEARCH", "Started researching '" + techName + "' (" + available.at(techName) + ")"));
    }
}

std::string ResearchManager::update() {
    if (!isResearching_) return "";

    current_.progress += current_.costPerTurn;
    if (current_.progress >= 100) {
        current_.progress = 100;
        isResearching_ = false;
        std::string finished = current_.name;
        completedTechs_.push_back(finished);

        if (logger_) {
            logger_->log(LogEvent("INFO", "RESEARCH", "Research '" + finished + "' COMPLETED!"));
        }
        return finished;
    }

    if (logger_) {
        logger_->log(LogEvent("INFO", "RESEARCH", "Research '" + current_.name + "' progress: " + std::to_string(current_.progress) + "%"));
    }
    return "";
}

void ResearchManager::restoreState(const std::string& current, int progress, const std::vector<std::string>& completed) {
    completedTechs_ = completed;
    if (!current.empty() && current != "None") {
        current_ = { current, progress, 25 };
        isResearching_ = true;
    }
    else {
        current_ = { "", 0, 25 };
        isResearching_ = false;
    }
}