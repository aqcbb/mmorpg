#include "handler/handlers/CollectHandler.h"
#include "facade/GameFacade.h"
#include <sstream>
#include <iostream>

bool CollectHandler::handle(const std::string& cmd) {
    if (cmd.substr(0, 7) != "collect") return next_ ? next_->handle(cmd) : false;

    std::istringstream iss(cmd);
    std::string c, u, idStr, at, coords;
    iss >> c >> u >> idStr >> at >> coords;

    int unitId = std::stoi(idStr);
    int x, y;
    char comma;
    std::istringstream cs(coords);
    cs >> x >> comma >> y;

    if (auto facade = facade_.lock()) {
        facade->collectResource(unitId, x, y);
    }
    return true;
}