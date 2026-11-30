#include "save/GameLoader.h"
#include "save/FileValidator.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>

GameMemento GameLoader::load(const std::string& filename) {
    if (!FileValidator::validate(filename)) {
        throw std::runtime_error("Invalid save file!");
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
        iss >> u.id >> u.type >> u.health >> u.maxHealth >> u.attack >> u.armor >> u.x >> u.y;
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
    }

    file.close();

    return GameMemento(units, base, MapData(), {}, GameProgressData(), 1, "CHECKSUM");
}