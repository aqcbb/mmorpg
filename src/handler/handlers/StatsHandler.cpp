#include "handler/handlers/StatsHandler.h"
#include "handler/HandlerUtils.h"
#include "facade/GameFacade.h"
#include <sstream>

bool StatsHandler::handle(const std::string& cmd) {
    std::istringstream iss(cmd);
    std::string action;
    iss >> action;
    if (action != "stats" || HandlerUtils::hasExtraTokens(iss)) {
        return next_ ? next_->handle(cmd) : false;
    }

    if (auto facade = facade_.lock()) {
        facade->getStats();
    }
    return true;
}
