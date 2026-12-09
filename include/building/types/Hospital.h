#pragma once
#include "building/Building.h"
class Hospital : public Building {
public:
    Hospital(int id, int x, int y, std::shared_ptr<ILogger> logger) : Building(id, "Hospital", 200, 'H', x, y, logger) {}
    std::string getGlyph() const override { return "\xE2\x9C\x99"; }
};