#pragma once
#include "building/Building.h"
class Barracks : public Building {
public:
    Barracks(int id, int x, int y, std::shared_ptr<ILogger> logger) : Building(id, "Barracks", 300, 'K', x, y, logger) {}
};