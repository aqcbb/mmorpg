#pragma once
#include "neutral/NeutralObject.h"
#include "neutral/strategies/ResourceStrategy.h"

class TreasureChest : public NeutralObject {
public:
	explicit TreasureChest(std::shared_ptr<ILogger> logger) : NeutralObject(std::make_shared<ResourceStrategy>(logger), logger) { charges_ = 1; }

    void interact(Unit& unit) override {
        if (isUsed_ || charges_ <= 0) return;

        if (strategy_) {
            strategy_->apply(unit);
        }

        charges_--;
        if (charges_ <= 0) isUsed_ = true;

        if (logger_) {
            logger_->log(LogEvent("INFO", "ENV", "Treasure Chest opened and depleted!"));
        }
    }

	char getSymbol() const override { return 'C'; }
	std::string getTypeName() const override { return "chest"; }
    std::string getGlyph() const override { return "\xE2\xAC\x93"; }
};