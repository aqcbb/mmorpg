#pragma once
#include "neutral/IInteractionStrategy.h"
#include "units/Unit.h"
#include "logging/ILogger.h"
#include "logging/LogEvent.h"
#include <memory>

class PoisonStrategy : public IInteractionStrategy {
private:
    std::shared_ptr<ILogger> logger_;
    int damagePerTurn_;
    int duration_;
public:
    explicit PoisonStrategy(std::shared_ptr<ILogger> logger, int dmg = 10, int dur = 3)
        : logger_(logger), damagePerTurn_(dmg), duration_(dur) {
    }

    void apply(Unit& unit) override {
        unit.applyStatus(StatusEffect::Poisoned, duration_, damagePerTurn_);
        if (logger_) {
            logger_->log(LogEvent("INFO", "ENV", "Unit " + std::to_string(unit.getId()) + " is poisoned for " + std::to_string(duration_) + " turns."));
        }
    }
};