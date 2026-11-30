#pragma once
#include "save/MementoData.h"
#include <string>

class GameMemento {
	UnitDataList unitsData_;
	BaseData baseData_;
	MapData mapData_;
	NeutralObjectDataList neutralObjectsData_;
	GameProgressData gameProgressData_;
	int version_;
	std::string checksum_;

public:
	GameMemento(const UnitDataList& units, const BaseData& base, const MapData& map,
		const NeutralObjectDataList& objects, const GameProgressData& progress,
		int version, const std::string& checksum)
		: unitsData_(units), baseData_(base), mapData_(map),
		neutralObjectsData_(objects), gameProgressData_(progress),
		version_(version), checksum_(checksum) {
	}

	const UnitDataList& getUnits() const { return unitsData_; }
	const BaseData& getBase() const { return baseData_; }
	const MapData& getMap() const { return mapData_; }
	const NeutralObjectDataList& getObjects() const { return neutralObjectsData_; }
	const GameProgressData& getProgress() const { return gameProgressData_; }
	int getVersion() const { return version_; }
	std::string getChecksum() const { return checksum_; }
};