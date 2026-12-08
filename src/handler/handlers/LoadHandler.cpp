#include "handler/handlers/LoadHandler.h"
#include "handler/HandlerUtils.h"
#include "facade/GameFacade.h"
#include "command/commands/LoadCommand.h"
#include <sstream>
#include <iostream>

bool LoadHandler::handle(const std::string& cmd) {
    std::istringstream iss(cmd);
    std::string action;
    iss >> action;
    if (action != "load") return next_ ? next_->handle(cmd) : false;

    std::string filename;
    if (!(iss >> filename) || HandlerUtils::hasExtraTokens(iss)) {
        std::cout << "[LoadHandler] Usage: load <filename>\n";
        return true;
    }

    if (auto facade = facade_.lock()) {
        auto command = std::make_shared<LoadCommand>(facade->getMediator(), filename);
        facade->execute(command);
    }
    return true;
}
