#include "handler/handlers/SaveHandler.h"
#include "facade/GameFacade.h"
#include "command/commands/SaveCommand.h"
#include <sstream>
#include <iostream>

bool SaveHandler::handle(const std::string& cmd) {
    if (cmd.substr(0, 4) != "save") return next_ ? next_->handle(cmd) : false;

    std::istringstream iss(cmd);
    std::string s, filename;
    iss >> s >> filename;

    if (filename.empty()) {
        std::cout << "[SaveHandler] Usage: save <filename>\n";
        return true;
    }

    if (auto facade = facade_.lock()) {
        auto command = std::make_shared<SaveCommand>(facade->getMediator(), filename);
        facade->execute(command);
    }
    return true;
}