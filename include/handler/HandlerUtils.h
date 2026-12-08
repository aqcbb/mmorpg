#pragma once
#include <string>
#include <sstream>
#include <algorithm>
#include <cctype>
#include "units/UnitType.h"

namespace HandlerUtils {

    inline bool parseCoords(const std::string& coordsStr, int& x, int& y) {
        std::istringstream cs(coordsStr);
        char comma = 0;
        if (!(cs >> x >> comma >> y) || comma != ',') {
            return false;
        }
        std::string extra;
        return !(cs >> extra);
    }

    inline bool parseInt(const std::string& str, int& out) {
        try {
            size_t pos = 0;
            out = std::stoi(str, &pos);
            return pos == str.size();
        }
        catch (const std::exception&) {
            return false;
        }
    }

    inline bool parseUnitType(std::string typeStr, UnitType& out) {
        std::transform(typeStr.begin(), typeStr.end(), typeStr.begin(),
            [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

        if (typeStr == "infantry") { out = UnitType::Infantry;   return true; }
        if (typeStr == "archer") { out = UnitType::Archer;     return true; }
        if (typeStr == "mage") { out = UnitType::Mage;       return true; }
        if (typeStr == "flying" || typeStr == "flyingunit") { out = UnitType::FlyingUnit; return true; }
        if (typeStr == "scout") { out = UnitType::Scout;      return true; }
        if (typeStr == "tank") { out = UnitType::Tank;       return true; }
        if (typeStr == "worker") { out = UnitType::Worker;     return true; }
        if (typeStr == "medic") { out = UnitType::Medic;      return true; }
        return false;
    }

    inline bool hasExtraTokens(std::istringstream& iss) {
        std::string extra;
        return static_cast<bool>(iss >> extra);
    }

}