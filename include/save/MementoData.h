#pragma once
#include <string>
#include <vector>

struct UnitData {
    int id = 0;
    int type = 0;
    int health = 0;
    int maxHealth = 0;
    int attack = 0;
    int armor = 0;
    int x = 0;
    int y = 0;
    std::string currentOrder;
    int actionPoints = 1;
    int state = 0;
    int statusDuration = 0;
    int poisonDamage = 0;
};

struct BuildingData {
    int id = 0;
    std::string type;
    int health = 0;
    int x = 0;
    int y = 0;
    int buildProgress = 0;
    int level = 1;
};

struct BaseData {
    int health = 0;
    int maxUnits = 0;
    int defenseLevel = 0;
    int currentUnits = 0;
    int wood = 0;
    int metal = 0;
    int energy = 0;
    std::vector<BuildingData> buildings;
};

struct MapData {
    int width = 0;
    int height = 0;
    std::vector<std::vector<int>> terrainTypes;
};

struct NeutralObjectData {
    std::string type;
    int x = 0;
    int y = 0;
    bool isUsed = false;
    int charges = 0;
};

struct GameProgressData {
    std::string currentResearch;
    int researchProgress = 0;
    std::vector<std::string> completedTechs;
    std::vector<std::string> productionQueue;
    std::vector<std::string> activeMissions;
    int turnNumber = 1;
    int dayNumber = 1;
    int timeOfDay = 0;
};

using UnitDataList = std::vector<UnitData>;
using NeutralObjectDataList = std::vector<NeutralObjectData>;