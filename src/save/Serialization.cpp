#include "save/Serialization.h"
#include <sstream>
#include <iostream>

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

std::string serializeUnit(const UnitData& u) {
    std::ostringstream oss;
    oss << "{ \"id\": " << u.id << ", \"type\": " << u.type
        << ", \"health\": " << u.health << ", \"maxHealth\": " << u.maxHealth
        << ", \"attack\": " << u.attack << ", \"armor\": " << u.armor
        << ", \"x\": " << u.x << ", \"y\": " << u.y
        << ", \"state\": " << u.state
        << ", \"statusDuration\": " << u.statusDuration
        << ", \"poisonDamage\": " << u.poisonDamage << " }";
    return oss.str();
}

std::string serializeBuilding(const BuildingData& b) {
    std::ostringstream oss;
    oss << "{ \"id\": " << b.id << ", \"type\": \"" << b.type << "\", \"x\": " << b.x
        << ", \"y\": " << b.y << ", \"buildProgress\": " << b.buildProgress << " }";
    return oss.str();
}

std::string serializeObject(const NeutralObjectData& o) {
    std::ostringstream oss;
    oss << "{ \"type\": \"" << o.type << "\", \"x\": " << o.x << ", \"y\": " << o.y
        << ", \"isUsed\": " << (o.isUsed ? "true" : "false") << ", \"charges\": " << o.charges << " }";
    return oss.str();
}

UnitData deserializeUnit(const std::string& json) {
    UnitData u;
    u.id = extractInt(json, "id");
    u.type = extractInt(json, "type");
    u.health = extractInt(json, "health");
    u.maxHealth = extractInt(json, "maxHealth");
    u.attack = extractInt(json, "attack");
    u.armor = extractInt(json, "armor");
    u.x = extractInt(json, "x");
    u.y = extractInt(json, "y");
    u.state = extractInt(json, "state");
    u.statusDuration = extractInt(json, "statusDuration");
    u.poisonDamage = extractInt(json, "poisonDamage");
    return u;
}

BuildingData deserializeBuilding(const std::string& json) {
    BuildingData b;
    b.id = extractInt(json, "id");
    b.type = extractString(json, "type");
    b.x = extractInt(json, "x");
    b.y = extractInt(json, "y");
    b.buildProgress = extractInt(json, "buildProgress");
    return b;
}

NeutralObjectData deserializeObject(const std::string& json) {
    NeutralObjectData o;
    o.type = extractString(json, "type");
    o.x = extractInt(json, "x");
    o.y = extractInt(json, "y");
    o.isUsed = json.find("\"isUsed\": true") != std::string::npos;
    o.charges = extractInt(json, "charges");
    return o;
}