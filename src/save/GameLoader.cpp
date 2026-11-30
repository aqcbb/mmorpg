#include "save/GameLoader.h"
#include "save/FileValidator.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <cctype>

int extractInt(const std::string& json, const std::string& key) {
    size_t pos = json.find("\"" + key + "\":");
    if (pos == std::string::npos) return 0;
    pos = json.find_first_of("-0123456789", pos);
    if (pos == std::string::npos) return 0;
    return std::stoi(json.substr(pos));
}

std::string extractString(const std::string& json, const std::string& key) {
    std::string search = "\"" + key + "\": \"";
    size_t pos = json.find(search);
    if (pos == std::string::npos) return "";
    pos += search.length();
    size_t end = json.find("\"", pos);
    return json.substr(pos, end - pos);
}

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

    std::string json((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    file.close();

    BaseData base;
    size_t basePos = json.find("\"base\":");
    if (basePos != std::string::npos) {
        size_t start = json.find('{', basePos);
        size_t end = json.find('}', start);
        std::string baseStr = json.substr(start, end - start);

        base.health = extractInt(baseStr, "health");
        base.maxUnits = extractInt(baseStr, "maxUnits");
        base.wood = extractInt(baseStr, "wood");
        base.metal = extractInt(baseStr, "metal");
        base.energy = extractInt(baseStr, "energy");
    }

    GameProgressData progress;
    size_t progPos = json.find("\"progress\":");
    if (progPos != std::string::npos) {
        size_t start = json.find('{', progPos);
        size_t end = json.find('}', start);
        std::string progStr = json.substr(start, end - start);

        progress.turnNumber = extractInt(progStr, "turnNumber");
        progress.dayNumber = extractInt(progStr, "dayNumber");
        progress.timeOfDay = extractInt(progStr, "timeOfDay");
    }

    std::vector<UnitData> units;
    size_t unitsPos = json.find("\"units\":");
    if (unitsPos != std::string::npos) {
        size_t start = json.find('[', unitsPos);
        size_t end = json.find(']', start);
        std::string unitsStr = json.substr(start, end - start);

        size_t pos = 0;
        while ((pos = unitsStr.find('{', pos)) != std::string::npos) {
            size_t objEnd = unitsStr.find('}', pos);
            std::string obj = unitsStr.substr(pos, objEnd - pos);

            UnitData u;
            u.id = extractInt(obj, "id");
            u.type = extractInt(obj, "type");
            u.health = extractInt(obj, "health");
            u.maxHealth = extractInt(obj, "maxHealth");
            u.attack = extractInt(obj, "attack");
            u.armor = extractInt(obj, "armor");
            u.x = extractInt(obj, "x");
            u.y = extractInt(obj, "y");
            units.push_back(u);

            pos = objEnd + 1;
        }
    }

    size_t bldPos = json.find("\"buildings\":");
    if (bldPos != std::string::npos) {
        size_t start = json.find('[', bldPos);
        size_t end = json.find(']', start);
        std::string bldStr = json.substr(start, end - start);

        size_t pos = 0;
        while ((pos = bldStr.find('{', pos)) != std::string::npos) {
            size_t objEnd = bldStr.find('}', pos);
            std::string obj = bldStr.substr(pos, objEnd - pos);

            BuildingData b;
            b.id = extractInt(obj, "id");
            b.type = extractString(obj, "type");
            b.x = extractInt(obj, "x");
            b.y = extractInt(obj, "y");
            b.buildProgress = extractInt(obj, "buildProgress");
            base.buildings.push_back(b);

            pos = objEnd + 1;
        }
    }

    std::vector<NeutralObjectData> objects;
    size_t objPos = json.find("\"objects\":");
    if (objPos != std::string::npos) {
        size_t start = json.find('[', objPos);
        size_t end = json.find(']', start);
        std::string objStr = json.substr(start, end - start);

        size_t pos = 0;
        while ((pos = objStr.find('{', pos)) != std::string::npos) {
            size_t objEnd = objStr.find('}', pos);
            std::string obj = objStr.substr(pos, objEnd - pos);

            NeutralObjectData o;
            o.type = extractString(obj, "type");
            o.x = extractInt(obj, "x");
            o.y = extractInt(obj, "y");
            o.isUsed = obj.find("\"isUsed\": true") != std::string::npos;
            o.charges = extractInt(obj, "charges");
            objects.push_back(o);

            pos = objEnd + 1;
        }
    }

    MapData mapData;
    size_t mapPos = json.find("\"map\":");
    if (mapPos != std::string::npos) {
        size_t start = json.find('{', mapPos);
        size_t end = json.find('}', start);
        std::string mapStr = json.substr(start, end - start);

        mapData.width = extractInt(mapStr, "width");
        mapData.height = extractInt(mapStr, "height");

        size_t terrainPos = mapStr.find("\"terrainTypes\":");
        if (terrainPos != std::string::npos) {
            size_t arrStart = mapStr.find('[', terrainPos);
            size_t arrEnd = mapStr.rfind(']');
            std::string terrainStr = mapStr.substr(arrStart, arrEnd - arrStart);

            mapData.terrainTypes.resize(mapData.height);
            size_t pos = 0;
            for (int y = 0; y < mapData.height; ++y) {
                size_t rowStart = terrainStr.find('[', pos);
                size_t rowEnd = terrainStr.find(']', rowStart);
                std::string rowStr = terrainStr.substr(rowStart, rowEnd - rowStart);

                std::istringstream rowStream(rowStr.substr(1));
                mapData.terrainTypes[y].resize(mapData.width);
                for (int x = 0; x < mapData.width; ++x) {
                    rowStream >> mapData.terrainTypes[y][x];
                    char comma;
                    if (x < mapData.width - 1) rowStream >> comma;
                }
                pos = rowEnd + 1;
            }
        }
    }

    return GameMemento(units, base, mapData, objects, progress, 1, "CHECKSUM");
}