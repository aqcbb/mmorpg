#pragma once
#include "units/Unit.h"

class Mage : public Unit {
public:
	explicit Mage(int id, std::shared_ptr<ILogger> logger) : Unit(60, 5, 30, 100, 'M', id, UnitTypeInfo::getInfo(UnitType::Mage), logger) {}

	std::string getType() const override { return "Mage"; }
	std::unique_ptr<Unit> clone() const override {
		return std::unique_ptr<Unit>(new Mage(*this));
	}
	std::string getGlyph() const override { return "\xE2\x98\x85"; }
};