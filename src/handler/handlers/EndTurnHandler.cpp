#include "handler/handlers/EndTurnHandler.h"
#include "handler/HandlerUtils.h"
#include "facade/GameFacade.h"
#include <sstream>

bool EndTurnHandler::handle(const std::string& cmd) {
    std::istringstream iss(cmd);
    std::string action;
    iss >> action;
    if (action != "end_turn" || HandlerUtils::hasExtraTokens(iss)) {
        return next_ ? next_->handle(cmd) : false;
    }

    if (auto facade = facade_.lock()) {
        facade->endTurn();
    }
    return true;
}
