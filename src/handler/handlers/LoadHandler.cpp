#include "handler/handlers/LoadHandler.h"
#include "facade/GameFacade.h"
#include "command/commands/LoadCommand.h"
#include <sstream>
#include <iostream>

bool LoadHandler::handle(const std::string& cmd) {
    if (cmd.substr(0, 4) != "load") return next_ ? next_->handle(cmd) : false;

    std::istringstream iss(cmd);
    std::string s, filename;
    iss >> s >> filename;

    if (filename.empty()) {
        std::cout << "[LoadHandler] Usage: save <filename>\n";
        return true;
    }

    if (auto facade = facade_.lock()) {
        auto command = std::make_shared<LoadCommand>(facade->getMediator(), filename);
        facade->execute(command);
    }
    return true;
}