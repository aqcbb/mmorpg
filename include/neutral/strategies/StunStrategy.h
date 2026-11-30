#pragma once
#include "neutral/IInteractionStrategy.h"
#include "units/Unit.h"
#include "logging/ILogger.h"
#include "logging/LogEvent.h"
#include <memory>

class StunStrategy : public IInteractionStrategy {
private:
    std::shared_ptr<ILogger> logger_;
    int duration_;
public:
    explicit StunStrategy(std::shared_ptr<ILogger> logger, int dur = 1)
        : logger_(logger), duration_(dur) {
    }

    void apply(Unit& unit) override {
        unit.applyStatus(StatusEffect::Stunned, duration_);
        if (logger_) {
            logger_->log(LogEvent("INFO", "ENV", "Unit " + std::to_string(unit.getId()) + " is stunned for " + std::to_string(duration_) + " turns."));
        }
    }
};