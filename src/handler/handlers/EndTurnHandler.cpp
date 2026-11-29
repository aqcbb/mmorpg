#include "handler/handlers/EndTurnHandler.h"
#include "facade/GameFacade.h"

bool EndTurnHandler::handle(const std::string& cmd) {
    if (cmd == "end_turn") {
        if (auto facade = facade_.lock()) {
            facade->endTurn();
        }
        return true;
    }
    return next_ ? next_->handle(cmd) : false;
}