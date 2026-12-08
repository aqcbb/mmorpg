#include "handler/handlers/SpawnObjectHandler.h"
#include "handler/HandlerUtils.h"
#include "facade/GameFacade.h"
#include <sstream>
#include <iostream>

bool SpawnObjectHandler::handle(const std::string& cmd) {
    std::istringstream iss(cmd);
    std::string action;
    iss >> action;
    if (action != "spawn") return next_ ? next_->handle(cmd) : false;

    std::string objKeyword, typeStr, at, coords;
    int x = 0, y = 0;

    if (!(iss >> objKeyword >> typeStr >> at >> coords) || objKeyword != "object" || at != "at" ||
        !HandlerUtils::parseCoords(coords, x, y) || HandlerUtils::hasExtraTokens(iss)) {
        std::cout << "[SpawnObjectHandler] Usage: spawn object <type> at <x>,<y>\n";
        return true;
    }

    if (auto facade = facade_.lock()) {
        facade->spawnObject(typeStr, x, y);
    }
    return true;
}
