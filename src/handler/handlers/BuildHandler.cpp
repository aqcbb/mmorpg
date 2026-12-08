#include "handler/handlers/BuildHandler.h"
#include "handler/HandlerUtils.h"
#include "facade/GameFacade.h"
#include <sstream>
#include <iostream>

bool BuildHandler::handle(const std::string& cmd) {
    std::istringstream iss(cmd);
    std::string action;
    iss >> action;
    if (action != "build") return next_ ? next_->handle(cmd) : false;

    std::string typeStr, at, coords;
    int x = 0, y = 0;

    if (!(iss >> typeStr >> at >> coords) || at != "at" ||
        !HandlerUtils::parseCoords(coords, x, y) || HandlerUtils::hasExtraTokens(iss)) {
        std::cout << "[BuildHandler] Usage: build <type> at <x>,<y>\n";
        return true;
    }

    if (auto facade = facade_.lock()) {
        facade->buildBuilding(typeStr, x, y);
    }
    return true;
}
