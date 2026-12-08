#include "handler/handlers/CollectHandler.h"
#include "handler/HandlerUtils.h"
#include "facade/GameFacade.h"
#include <sstream>
#include <iostream>

bool CollectHandler::handle(const std::string& cmd) {
    std::istringstream iss(cmd);
    std::string action;
    iss >> action;
    if (action != "collect") return next_ ? next_->handle(cmd) : false;

    std::string u, idStr, at, coords;
    int unitId = 0, x = 0, y = 0;

    if (!(iss >> u >> idStr >> at >> coords) || u != "unit" || at != "at" ||
        !HandlerUtils::parseInt(idStr, unitId) || !HandlerUtils::parseCoords(coords, x, y) ||
        HandlerUtils::hasExtraTokens(iss)) {
        std::cout << "[CollectHandler] Usage: collect unit <id> at <x>,<y>\n";
        return true;
    }

    if (auto facade = facade_.lock()) {
        facade->collectResource(unitId, x, y);
    }
    return true;
}
