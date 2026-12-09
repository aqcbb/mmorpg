#pragma once

#include "IInteractionStrategy.h"
#include "logging/ILogger.h"
#include <memory>
#include <ostream>

class Unit;

class NeutralObject {
protected:
	std::shared_ptr<IInteractionStrategy> strategy_;
	std::shared_ptr<ILogger> logger_;
	bool isUsed_ = false;
	int charges_ = 1;
public:
	explicit NeutralObject(std::shared_ptr<IInteractionStrategy> strategy, std::shared_ptr<ILogger> logger) 
		: strategy_(std::move(strategy)), logger_(logger) {}
	virtual ~NeutralObject() = default;

	virtual char getSymbol() const = 0;
	virtual std::string getTypeName() const = 0;
	virtual std::string getGlyph() const { return std::string(1, getSymbol()); }

	virtual void interact(Unit& unit) {
		if (strategy_) {
			strategy_->apply(unit);
		}

		charges_--;
		if (charges_ <= 0) {
			isUsed_ = true;
		}
	}

	bool isUsed() const { return isUsed_; }
	int getCharges() const { return charges_; }

	void setCharges(int c) { charges_ = c; if (charges_ <= 0) isUsed_ = true; }
	void setUsed(bool u) { isUsed_ = u; }
};

inline std::ostream& operator<<(std::ostream& os, const NeutralObject& obj) {
	os << "NeutralObject";
	return os;
}