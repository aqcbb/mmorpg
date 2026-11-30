#pragma once
#include "save/MementoData.h"
#include <string>

std::string serializeUnit(const UnitData& u);
std::string serializeBuilding(const BuildingData& b);
std::string serializeObject(const NeutralObjectData& o);
std::string serializeMap(const MapData& m);

UnitData deserializeUnit(const std::string& json);
BuildingData deserializeBuilding(const std::string& json);
NeutralObjectData deserializeObject(const std::string& json);
MapData deserializeMap(const std::string& json);

int extractInt(const std::string& json, const std::string& key);
std::string extractString(const std::string& json, const std::string& key);