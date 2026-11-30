#pragma once
#include "neutral/NeutralObject.h"
#include "neutral/strategies/DamageStrategy.h"

class Trap : public NeutralObject {
private:
	std::string trapType_;
public:
	explicit Trap(std::shared_ptr<ILogger> logger, std::string type = "damage")
		: NeutralObject(std::make_shared<DamageStrategy>(logger), logger), trapType_(type) {
		charges_ = 1;
	}

	void interact(Unit& unit) override {
		if (trapType_ == "damage") {
			unit.takeDamage(30);	
		}
		else if (trapType_ == "poison") {
			unit.applyStatus(StatusEffect::Poisoned, 3, 10);
		}
		else if (trapType_ == "stun") {
			unit.applyStatus(StatusEffect::Stunned, 1);
		}	
		strategy_->apply(unit);

		if (logger_) {
			logger_->log(LogEvent("INFO", "ENV", "Unit stepped on a " + trapType_ + " trap!"));
		}
	}

	char getSymbol() const override { return 'T'; }
};