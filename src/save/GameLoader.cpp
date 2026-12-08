#include "save/GameLoader.h"
#include "save/FileValidator.h"
#include "save/Serialization.h"
#include <stdexcept>

namespace {
    std::vector<std::string> readStringArray(const JsonValue& obj, const std::string& key) {
        std::vector<std::string> result;
        if (obj.type != JsonValue::Type::Object) return result;
        auto it = obj.objectVal.find(key);
        if (it != obj.objectVal.end() && it->second.type == JsonValue::Type::Array) {
            for (const auto& item : it->second.arrayVal) {
                if (item.type == JsonValue::Type::String) result.push_back(item.strVal);
            }
        }
        return result;
    }
} // namespace

GameMemento GameLoader::load(const std::string& filename) {
    std::string jsonBody;
    std::string checksumHex;

    if (!FileValidator::validateAndExtractBody(filename, jsonBody, checksumHex)) {
        throw std::runtime_error("Invalid or corrupted save file!");
    }

    JsonValue root = parseJsonStrict(jsonBody);

    std::vector<UnitData> units;
    const JsonValue& unitsArr = root.at("units");
    if (unitsArr.type != JsonValue::Type::Array) throw std::runtime_error("'units' must be an array");
    for (const auto& item : unitsArr.arrayVal) {
        units.push_back(deserializeUnit(item));
    }

    BaseData base;
    const JsonValue& baseObj = root.at("base");
    base.health = baseObj.asInt("health");
    base.maxUnits = baseObj.asInt("maxUnits");
    base.defenseLevel = baseObj.asInt("defenseLevel");
    base.currentUnits = baseObj.asInt("currentUnits");
    base.wood = baseObj.asInt("wood");
    base.metal = baseObj.asInt("metal");
    base.energy = baseObj.asInt("energy");

    const JsonValue& bldArr = baseObj.at("buildings");
    if (bldArr.type != JsonValue::Type::Array) throw std::runtime_error("'buildings' must be an array");
    for (const auto& item : bldArr.arrayVal) {
        base.buildings.push_back(deserializeBuilding(item));
    }

    std::vector<NeutralObjectData> objects;
    const JsonValue& objArr = root.at("objects");
    if (objArr.type != JsonValue::Type::Array) throw std::runtime_error("'objects' must be an array");
    for (const auto& item : objArr.arrayVal) {
        objects.push_back(deserializeObject(item));
    }

    MapData mapData;
    const JsonValue& mapObj = root.at("map");
    mapData.width = mapObj.asInt("width");
    mapData.height = mapObj.asInt("height");
    const JsonValue& terrainArr = mapObj.at("terrainTypes");
    if (terrainArr.type != JsonValue::Type::Array || static_cast<int>(terrainArr.arrayVal.size()) != mapData.height) {
        throw std::runtime_error("Invalid terrainTypes height");
    }
    mapData.terrainTypes.resize(mapData.height);
    for (int y = 0; y < mapData.height; ++y) {
        const JsonValue& row = terrainArr.arrayVal[y];
        if (row.type != JsonValue::Type::Array || static_cast<int>(row.arrayVal.size()) != mapData.width) {
            throw std::runtime_error("Invalid terrainTypes width");
        }
        mapData.terrainTypes[y].resize(mapData.width);
        for (int x = 0; x < mapData.width; ++x) {
            mapData.terrainTypes[y][x] = row.arrayVal[x].numVal;
        }
    }

    GameProgressData progress;
    const JsonValue& progObj = root.at("progress");
    progress.currentResearch = progObj.asString("currentResearch");
    progress.researchProgress = progObj.asInt("researchProgress");
    progress.completedTechs = readStringArray(progObj, "completedTechs");
    progress.productionQueue = readStringArray(progObj, "productionQueue");
    progress.activeMissions = readStringArray(progObj, "activeMissions");
    progress.turnNumber = progObj.asInt("turnNumber", 1);
    progress.dayNumber = progObj.asInt("dayNumber", 1);
    progress.timeOfDay = progObj.asInt("timeOfDay", 0);

    return GameMemento(units, base, mapData, objects, progress, 1, checksumHex);
}
