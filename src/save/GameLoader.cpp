#include "save/GameLoader.h"
#include "save/FileValidator.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>

GameMemento GameLoader::load(const std::string& filename) {
    if (!FileValidator::validate(filename)) {
        throw std::runtime_error("Invalid or corrupted save file!");
    }

    std::ifstream file(filename);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot open file: " + filename);
    }

    std::string line;
    std::getline(file, line);
    std::getline(file, line);


    std::getline(file, line);
    int unitCount = std::stoi(line.substr(7));
    std::vector<UnitData> units;
    for (int i = 0; i < unitCount; ++i) {
        std::getline(file, line);
        std::istringstream iss(line);
        UnitData u;
        iss >> u.id >> u.type >> u.health >> u.maxHealth >> u.attack >> u.armor >> u.x >> u.y
            >> u.state >> u.statusDuration >> u.poisonDamage;
        units.push_back(u);
    }

    std::getline(file, line);
    std::istringstream issBase(line.substr(6));
    BaseData base;
    issBase >> base.health >> base.maxUnits >> base.wood >> base.metal >> base.energy;

    std::getline(file, line);
    int bCount = std::stoi(line.substr(11));
    for (int i = 0; i < bCount; ++i) {
        std::getline(file, line);
        std::istringstream issB(line);
        BuildingData b;
        issB >> b.id >> b.type >> b.x >> b.y >> b.buildProgress;
        base.buildings.push_back(b);
    }

    std::getline(file, line);
    int oCount = std::stoi(line.substr(9));
    std::vector<NeutralObjectData> objects;
    for (int i = 0; i < oCount; ++i) {
        std::getline(file, line);
        std::istringstream issO(line);
        NeutralObjectData o;
        issO >> o.type >> o.x >> o.y >> o.isUsed >> o.charges;
        objects.push_back(o);
    }

    std::getline(file, line);
    std::istringstream issProg(line.substr(10));
    GameProgressData progress;
    issProg >> progress.turnNumber >> progress.dayNumber >> progress.timeOfDay;

    std::getline(file, line);
    if (line.substr(0, 5) != "MAP: ") throw std::runtime_error("Corrupted map header");
    std::istringstream issMap(line.substr(5));
    MapData mapData;
    issMap >> mapData.width >> mapData.height;

    mapData.terrainTypes.resize(mapData.height);
    for (int y = 0; y < mapData.height; ++y) {
        std::getline(file, line);
        std::istringstream rowStream(line);
        mapData.terrainTypes[y].resize(mapData.width);
        for (int x = 0; x < mapData.width; ++x) {
            rowStream >> mapData.terrainTypes[y][x];
        }
    }

    file.close();

    return GameMemento(units, base, mapData, objects, progress, 1, "CHECKSUM");
}