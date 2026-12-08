#pragma once
#include <string>
#include <vector>
#include <map>
#include <stdexcept>
#include "save/MementoData.h"

struct JsonValue {
    enum class Type { Null, Bool, Number, String, Array, Object };
    Type type = Type::Null;
    bool boolVal = false;
    int numVal = 0;
    std::string strVal;
    std::vector<JsonValue> arrayVal;
    std::map<std::string, JsonValue> objectVal;

    const JsonValue& at(const std::string& key) const {
        if (type != Type::Object) throw std::runtime_error("JSON node is not an object");
        auto it = objectVal.find(key);
        if (it == objectVal.end()) throw std::runtime_error("Missing required JSON key: " + key);
        return it->second;
    }

    int asInt(const std::string& key, int defaultVal = 0) const {
        if (type != Type::Object) return defaultVal;
        auto it = objectVal.find(key);
        if (it == objectVal.end() || it->second.type != Type::Number) return defaultVal;
        return it->second.numVal;
    }

    std::string asString(const std::string& key, const std::string& defaultVal = "") const {
        if (type != Type::Object) return defaultVal;
        auto it = objectVal.find(key);
        if (it == objectVal.end() || it->second.type != Type::String) return defaultVal;
        return it->second.strVal;
    }

    bool asBool(const std::string& key, bool defaultVal = false) const {
        if (type != Type::Object) return defaultVal;
        auto it = objectVal.find(key);
        if (it == objectVal.end() || it->second.type != Type::Bool) return defaultVal;
        return it->second.boolVal;
    }
};

JsonValue parseJsonStrict(const std::string& text);
std::string buildSaveJson(const std::vector<UnitData>& units,
    const BaseData& base,
    const MapData& map,
    const std::vector<NeutralObjectData>& objects,
    const GameProgressData& progress);

UnitData deserializeUnit(const JsonValue& obj);
BuildingData deserializeBuilding(const JsonValue& obj);
NeutralObjectData deserializeObject(const JsonValue& obj);
