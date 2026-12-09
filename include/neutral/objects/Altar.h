#pragma once
#include "neutral/NeutralObject.h"
#include "neutral/strategies/AttackBoostStrategy.h"
#include "neutral/strategies/ManaBoostStrategy.h"
#include "units/UnitType.h"
#include <iostream>

class Altar : public NeutralObject {
public:
	explicit Altar(std::shared_ptr<ILogger> logger) : NeutralObject(nullptr, logger) { charges_ = 3; }

	char getSymbol() const override { return 'A'; }
	std::string getTypeName() const override { return "altar"; }
	std::string getGlyph() const override { return "\xCE\xA0"; }

	void interact(Unit& unit) override {
		if (isUsed_ || charges_ <= 0) return;

		if (unit.getInfo()->type == UnitType::Infantry || unit.getInfo()->type == UnitType::Archer) {
			strategy_ = std::make_shared<AttackBoostStrategy>(logger_);
		}
		else if (unit.getInfo()->type == UnitType::Mage) {
			strategy_ = std::make_shared<ManaBoostStrategy>(logger_);
		}
		else {
			strategy_ = std::make_shared<AttackBoostStrategy>(logger_);
		}
		strategy_->apply(unit);

		charges_--;
		if (charges_ <= 0) {
			isUsed_ = true;
		}

		if (logger_) {
			logger_->log(LogEvent("INFO", "ENV", "Altar used. Charges left: " + std::to_string(charges_)));
		}
	}
};