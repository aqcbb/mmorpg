#pragma once
#include "building/Building.h"
class Warehouse : public Building {
public:
    Warehouse(int id, int x, int y, std::shared_ptr<ILogger> logger) : Building(id, "Warehouse", 250, 'W', x, y, logger) {}
};