#include "manager/ResearchManager.h"
#include "logging/LogEvent.h"

void ResearchManager::startResearch(const std::string& techId, int speed) {
    if (isResearching_) {
        if (logger_) logger_->log(LogEvent("WARNING", "BASE", "Already researching " + current_.name));
        return;
    }
    if (isResearched(techId)) {
        if (logger_) logger_->log(LogEvent("WARNING", "BASE", "Technology already researched: " + techId));
        return;
    }

    current_ = { techId, 0, speed };
    isResearching_ = true;
    if (logger_) logger_->log(LogEvent("INFO", "BASE", "Research started: " + techId));
}

void ResearchManager::update() {
    if (!isResearching_) return;

    current_.progress += current_.speed;
    if (current_.progress >= 100) {
        current_.progress = 100;
        completedTechs_.push_back(current_.name);
        if (logger_) logger_->log(LogEvent("INFO", "BASE", "Research completed: " + current_.name));
        isResearching_ = false;
    }
}

bool ResearchManager::isResearched(const std::string& techId) const {
    for (const auto& t : completedTechs_) {
        if (t == techId) return true;
    }
    return false;
}

std::string ResearchManager::getCurrentResearch() const {
    return isResearching_ ? current_.name : "None";
}

int ResearchManager::getProgress() const {
    return isResearching_ ? current_.progress : 0;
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