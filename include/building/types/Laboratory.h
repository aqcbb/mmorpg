#pragma once
#include "building/Building.h"
class Laboratory : public Building {
public:
    Laboratory(int id, int x, int y, std::shared_ptr<ILogger> logger) : Building(id, "Laboratory", 150, 'L', x, y, logger) {}
};