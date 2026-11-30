#pragma once
#include "neutral/NeutralObject.h"
#include "neutral/strategies/ResourceStrategy.h"

class TreasureChest : public NeutralObject {
public:
	explicit TreasureChest(std::shared_ptr<ILogger> logger) : NeutralObject(std::make_shared<ResourceStrategy>(logger), logger) { charges_ = 1; }

	char getSymbol() const override { return 'C'; }
	std::string getTypeName() const override { return "chest"; }
};