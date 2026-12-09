#pragma once
#include "neutral/NeutralObject.h"
#include "neutral/strategies/HealthRestoreStrategy.h"

class EnergySource : public NeutralObject {
public:
    explicit EnergySource(std::shared_ptr<ILogger> logger)
        : NeutralObject(std::make_shared<HealthRestoreStrategy>(logger), logger) {
        charges_ = 3;
    }

    void interact(Unit& unit) override {
        if (isUsed_ || charges_ <= 0) return;

        if (strategy_) {
            strategy_->apply(unit);
        }

        charges_--;
        if (charges_ <= 0) isUsed_ = true;

        if (logger_) {
            logger_->log(LogEvent("INFO", "ENV", "Energy Source used. Charges left: " + std::to_string(charges_)));
        }
    }

    char getSymbol() const override { return 'E'; }
    std::string getTypeName() const override { return "source"; }
    std::string getGlyph() const override { return "\xE2\x9C\xA6"; }
};