#include "handler/handlers/DistributeHandler.h"
#include "handler/HandlerUtils.h"
#include "facade/GameFacade.h"
#include <sstream>
#include <iostream>

bool DistributeHandler::handle(const std::string& cmd) {
    std::istringstream iss(cmd);
    std::string action;
    iss >> action;
    if (action != "distribute") return next_ ? next_->handle(cmd) : false;

    std::string from, toKeyword, to, amountStr;
    int amount = 0;

    if (!(iss >> from >> toKeyword >> to >> amountStr) || toKeyword != "to" ||
        !HandlerUtils::parseInt(amountStr, amount) || HandlerUtils::hasExtraTokens(iss)) {
        std::cout << "[DistributeHandler] Usage: distribute <resource> to <target> <amount>\n";
        return true;
    }

    if (auto facade = facade_.lock()) {
        facade->distributeResources(from, to, amount);
    }
    return true;
}
