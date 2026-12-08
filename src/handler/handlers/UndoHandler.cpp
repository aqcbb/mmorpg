#include "handler/handlers/UndoHandler.h"
#include "handler/HandlerUtils.h"
#include "facade/GameFacade.h"
#include <sstream>

bool UndoHandler::handle(const std::string& cmd) {
    std::istringstream iss(cmd);
    std::string action;
    iss >> action;
    if (action != "undo" || HandlerUtils::hasExtraTokens(iss)) {
        return next_ ? next_->handle(cmd) : false;
    }

    if (auto facade = facade_.lock()) {
        facade->undoLastCommand();
    }
    return true;
}