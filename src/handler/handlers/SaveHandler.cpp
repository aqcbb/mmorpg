#include "handler/handlers/SaveHandler.h"
#include "handler/HandlerUtils.h"
#include "facade/GameFacade.h"
#include "command/commands/SaveCommand.h"
#include <sstream>
#include <iostream>

bool SaveHandler::handle(const std::string& cmd) {
    std::istringstream iss(cmd);
    std::string action;
    iss >> action;
    if (action != "save") return next_ ? next_->handle(cmd) : false;

    std::string filename;
    if (!(iss >> filename) || HandlerUtils::hasExtraTokens(iss)) {
        std::cout << "[SaveHandler] Usage: save <filename>\n";
        return true;
    }

    if (auto facade = facade_.lock()) {
        auto command = std::make_shared<SaveCommand>(facade->getMediator(), filename);
        facade->execute(command);
    }
    return true;
}
