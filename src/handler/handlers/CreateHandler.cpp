#include "handler/handlers/CreateHandler.h"
#include "handler/HandlerUtils.h"
#include "facade/GameFacade.h"
#include <sstream>
#include <iostream>

bool CreateHandler::handle(const std::string& cmd) {
    std::istringstream iss(cmd);
    std::string action;
    iss >> action;
    if (action != "create") return next_ ? next_->handle(cmd) : false;

    std::string u, typeStr, at, coords;
    if (!(iss >> u >> typeStr >> at >> coords) || u != "unit" || at != "at" ||
        HandlerUtils::hasExtraTokens(iss)) {
        std::cout << "[CreateHandler] Usage: create unit <type> at <x>,<y>\n";
        return true;
    }

    UnitType type;
    if (!HandlerUtils::parseUnitType(typeStr, type)) {
        std::cout << "[CreateHandler] Unknown unit type: " << typeStr << "\n";
        return true;
    }

    int x = 0, y = 0;
    if (!HandlerUtils::parseCoords(coords, x, y)) {
        std::cout << "[CreateHandler] Invalid coordinates format. Expected <x>,<y>\n";
        return true;
    }

    if (auto facade = facade_.lock()) {
        facade->createUnit(type, x, y);
    }
    return true;
}
