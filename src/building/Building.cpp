#include "building/Building.h"
#include "logging/LogEvent.h"

Building::Building(int id, std::string type, int hp, char sym, int x, int y, std::shared_ptr<ILogger> logger)
    : id_(id), type_(std::move(type)), health_(hp), maxHealth_(hp),
    symbol_(sym), x_(x), y_(y), buildProgress_(0), logger_(logger) {
}

void Building::update() {
    if (buildProgress_ >= 100) return;

    buildProgress_ += 25;

    if (buildProgress_ >= 100) {
        buildProgress_ = 100;
        if (logger_) {
            logger_->log(LogEvent("INFO", "BASE", "Building '" + type_ + "' at (" + std::to_string(x_) + "," + std::to_string(y_) + ") is COMPLETED!"));
        }
    }
}

void Building::produce() {}