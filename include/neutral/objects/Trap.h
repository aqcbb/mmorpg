#pragma once
#include "neutral/NeutralObject.h"
#include "neutral/strategies/DamageStrategy.h"
#include "neutral/strategies/PoisonStrategy.h"
#include "neutral/strategies/StunStrategy.h"

class Trap : public NeutralObject {
private:
	std::string trapType_;
public:
	explicit Trap(std::shared_ptr<ILogger> logger, std::string type = "damage")
		: NeutralObject(std::make_shared<DamageStrategy>(logger), logger), trapType_(type) {
		charges_ = 1;

		if (trapType_ == "damage") {
			strategy_ = std::make_shared<DamageStrategy>(logger, 30);
		}
		else if (trapType_ == "poison") {
			strategy_ = std::make_shared<PoisonStrategy>(logger);
		}
		else if (trapType_ == "stun") {
			strategy_ = std::make_shared<StunStrategy>(logger);
		}
	}

	void interact(Unit& unit) override {
		if (isUsed_) return;

		if (strategy_) {
			strategy_->apply(unit);
		}

		charges_--;
		if (charges_ <= 0) {
			isUsed_ = true;
		}

		if (logger_) logger_->log(LogEvent("INFO", "ENV", "Unit stepped on a " + trapType_ + " trap!"));
	}

	char getSymbol() const override { return 'T'; }
	std::string getTypeName() const override { return "trap_" + trapType_; }
	std::string getGlyph() const override { return "\xE2\x80\xBB"; }
};