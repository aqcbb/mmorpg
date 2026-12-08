#include "handler/handlers/HealHandler.h"
#include "handler/HandlerUtils.h"
#include "facade/GameFacade.h"
#include <sstream>
#include <iostream>

bool HealHandler::handle(const std::string& cmd) {
    std::istringstream iss(cmd);
    std::string action;
    iss >> action;
    if (action != "heal") return next_ ? next_->handle(cmd) : false;

    std::string u, id1, t, id2;
    int unitId = 0, targetId = 0;

    if (!(iss >> u >> id1 >> t >> id2) || u != "unit" || t != "target" ||
        !HandlerUtils::parseInt(id1, unitId) || !HandlerUtils::parseInt(id2, targetId) ||
        HandlerUtils::hasExtraTokens(iss)) {
        std::cout << "[HealHandler] Usage: heal unit <id> target <id>\n";
        return true;
    }

    if (auto facade = facade_.lock()) {
        facade->heal(unitId, targetId);
    }
    return true;
}