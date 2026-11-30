#pragma once
#include <string>
#include <vector>

struct UnitData {
	int id;
    std::string type;
    int health;
    int maxHealth;
    int attack;
    int armor;
    int x, y;
    std::string currentOrder;
    int actionPoints;
    std::string state;
    int statusDuration;
    int poisonDamage;
};

struct BuildingData {
    int id;
    std::string type;
    int health;
    int x, y;
    int level;
    int buildProgress;
};

struct BaseData {
    int health;
    int defenseLevel;
    int maxUnits;
    int currentUnits;
    int wood, metal, energy;
    std::vector<BuildingData> buildings;
};

struct MapData {
    int width;
    int height;
    std::vector<std::vector<int>> terrainTypes;
};

struct NeutralObjectData {
    std::string type;
    int x, y;
    bool isUsed;
    int charges;
};

struct GameProgressData {
    std::string currentResearch;
    int researchProgress;
    std::vector<std::string> completedTechs;
    int turnNumber;
    int dayNumber;
    int timeOfDay;
};

using UnitDataList = std::vector<UnitData>;
using NeutralObjectDataList = std::vector<NeutralObjectData>;