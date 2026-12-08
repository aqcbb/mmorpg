#include "handler/handlers/LoggerHandler.h"
#include "handler/HandlerUtils.h"
#include "facade/GameFacade.h"
#include "logging/LoggingProxy.h"
#include <sstream>
#include <iostream>

bool LoggerHandler::handle(const std::string& cmd) {
    std::istringstream iss(cmd);
    std::string command;
    iss >> command;

    if (command == "set_logger") {
        std::string type, filename;
        if (!(iss >> type) || HandlerUtils::hasExtraTokens(iss)) {
            std::cout << "[LoggerHandler] Usage: set_logger <console|file|null> [filename]\n";
            return true;
        }

        if (auto facade = facade_.lock()) {
            auto logger = facade->getLogger();
            if (type == "file") {
                logger->setLoggerFromString("file", filename);
            }
            else {
                logger->setLoggerFromString(type);
            }
            logger->log(LogEvent("INFO", "SYSTEM", "Logger switched to " + type));
        }
        return true;
    }

    if (command == "set_format") {
        std::string type;
        if (!(iss >> type) || HandlerUtils::hasExtraTokens(iss)) {
            std::cout << "[LoggerHandler] Usage: set_format <text|json|csv>\n";
            return true;
        }

        if (auto facade = facade_.lock()) {
            auto logger = facade->getLogger();
            logger->setFormatterFromString(type);
            logger->log(LogEvent("INFO", "SYSTEM", "Format switched to " + type));
        }
        return true;
    }

    return next_ ? next_->handle(cmd) : false;
}
