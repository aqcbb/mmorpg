#include "handler/handlers/HelpHandler.h"
#include "facade/GameFacade.h"
#include <iostream>

bool HelpHandler::handle(const std::string& cmd) {
    if (cmd != "help") return next_ ? next_->handle(cmd) : false;

    if (auto facade = facade_.lock()) {
        facade->showHelp();
    }
    return true;
}