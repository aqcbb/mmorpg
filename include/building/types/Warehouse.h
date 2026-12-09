#pragma once
#include "building/Building.h"
class Warehouse : public Building {
public:
    Warehouse(int id, int x, int y, std::shared_ptr<ILogger> logger) : Building(id, "Warehouse", 250, 'W', x, y, logger) {}
    std::string getGlyph() const override { return "\xE2\x96\xA4"; }
};