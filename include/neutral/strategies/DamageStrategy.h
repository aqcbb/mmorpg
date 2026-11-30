#pragma once
#include "neutral/IInteractionStrategy.h"
#include "units/Unit.h"
#include <iostream>

class DamageStrategy : public IInteractionStrategy {
private:
	std::shared_ptr<ILogger> logger_;
	int damageAmount_;
public:
	explicit DamageStrategy(std::shared_ptr<ILogger> logger, int dmg = 30) : logger_(logger), damageAmount_(dmg) {}

	void apply(Unit& unit) override {
		int actualDmg = unit.takeDamage(damageAmount_);
		if (logger_) {
			logger_->log(LogEvent("INFO", "ENV", "Trap hit Unit " + std::to_string(unit.getId()) + " for " + std::to_string(actualDmg) + " damage."));
		}
	}
};