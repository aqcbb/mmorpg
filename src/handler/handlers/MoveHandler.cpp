#include "handler/handlers/MoveHandler.h"
#include "handler/HandlerUtils.h"
#include "facade/GameFacade.h"
#include <sstream>
#include <iostream>

bool MoveHandler::handle(const std::string& cmd) {
    std::istringstream iss(cmd);
    std::string action;
    iss >> action;
    if (action != "move") return next_ ? next_->handle(cmd) : false;

    std::string u, idStr, t, coords;
    int id = 0, x = 0, y = 0;

    if (!(iss >> u >> idStr >> t >> coords) || u != "unit" || t != "to" ||
        !HandlerUtils::parseInt(idStr, id) || !HandlerUtils::parseCoords(coords, x, y) ||
        HandlerUtils::hasExtraTokens(iss)) {
        std::cout << "[MoveHandler] Usage: move unit <id> to <x>,<y>\n";
        return true;
    }

    if (auto facade = facade_.lock()) {
        facade->moveUnit(id, x, y);
    }
    return true;
}
