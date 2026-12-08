#include "handler/handlers/ResearchHandler.h"
#include "handler/HandlerUtils.h"
#include "facade/GameFacade.h"
#include <sstream>
#include <iostream>

bool ResearchHandler::handle(const std::string& cmd) {
    std::istringstream iss(cmd);
    std::string action;
    iss >> action;
    if (action != "research") return next_ ? next_->handle(cmd) : false;

    std::string techId;
    if (!(iss >> techId) || HandlerUtils::hasExtraTokens(iss)) {
        std::cout << "[ResearchHandler] Usage: research <techId>\n";
        return true;
    }

    if (auto facade = facade_.lock()) {
        facade->research(techId);
    }
    return true;
}
