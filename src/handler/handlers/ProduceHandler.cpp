#include "handler/handlers/ProduceHandler.h"
#include "handler/HandlerUtils.h"
#include "facade/GameFacade.h"
#include <sstream>
#include <iostream>

bool ProduceHandler::handle(const std::string& cmd) {
    std::istringstream iss(cmd);
    std::string action;
    iss >> action;
    if (action != "produce") return next_ ? next_->handle(cmd) : false;

    std::string typeStr, in, idStr;
    int buildingId = 0;

    if (!(iss >> typeStr >> in >> idStr) || in != "in" ||
        !HandlerUtils::parseInt(idStr, buildingId) || HandlerUtils::hasExtraTokens(iss)) {
        std::cout << "[ProduceHandler] Usage: produce <type> in <buildingId>\n";
        return true;
    }

    UnitType type;
    if (!HandlerUtils::parseUnitType(typeStr, type)) {
        std::cout << "[ProduceHandler] Unknown unit type: " << typeStr << "\n";
        return true;
    }

    if (auto facade = facade_.lock()) {
        facade->produceUnit(buildingId, type);
    }
    return true;
}
