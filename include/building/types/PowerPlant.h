#pragma once
#include "building/Building.h"
class PowerPlant : public Building {
public:
    PowerPlant(int id, int x, int y, std::shared_ptr<ILogger> logger) : Building(id, "PowerPlant", 200, 'E', x, y, logger) {}
    std::string getGlyph() const override { return "\xE2\x98\xBC"; }
};