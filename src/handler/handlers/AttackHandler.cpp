#include "handler/handlers/AttackHandler.h"
#include "handler/HandlerUtils.h"
#include "facade/GameFacade.h"
#include <sstream>
#include <iostream>

bool AttackHandler::handle(const std::string& cmd) {
    std::istringstream iss(cmd);
    std::string action;
    iss >> action;
    if (action != "attack") return next_ ? next_->handle(cmd) : false;

    std::string u, id1, t, id2;
    int attackerId = 0, targetId = 0;

    if (!(iss >> u >> id1 >> t >> id2) || u != "unit" || t != "target" ||
        !HandlerUtils::parseInt(id1, attackerId) || !HandlerUtils::parseInt(id2, targetId) ||
        HandlerUtils::hasExtraTokens(iss)) {
        std::cout << "[AttackHandler] Usage: attack unit <id> target <id>\n";
        return true;
    }

    if (auto facade = facade_.lock()) {
        facade->attack(attackerId, targetId);
    }
    return true;
}