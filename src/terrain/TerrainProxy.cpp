#include "terrain/TerrainProxy.h"
#include <iostream>

TerrainProxy::TerrainProxy(std::shared_ptr<Terrain> realTerrain) : realTerrain_(std::move(realTerrain)) {}

bool TerrainProxy::isPassable(UnitType type) const {
	if (type == UnitType::FlyingUnit) {
		return true;
	}

	return realTerrain_->isPassable(type);
}

double TerrainProxy::getSpeedModifier(UnitType type) const {
	if (type == UnitType::FlyingUnit) {
		return 1.0;
	}
	return realTerrain_->getSpeedModifier(type);
}

double TerrainProxy::getDefenseBonus(UnitType type) const {
	return realTerrain_->getDefenseBonus(type);
}