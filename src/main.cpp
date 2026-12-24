#include "mediator/GameMediator.h"
#include "facade/GameFacade.h"
#include "logging/LoggingProxy.h"
#include "core/Colors.h"
#include "game/Game.h"
#include "game/CaptureTerritoryRules.h"
#include <iostream>
#include <string>

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    Color::enableTrueColor();
    auto logger = std::make_shared<LoggingProxy>();
    auto mediator = std::make_shared<GameMediator>(logger);
    auto facade = std::make_shared<GameFacade>(mediator, logger);

    facade->init();

    auto& game = Game<CaptureTerritoryRules, 1>::getInstance();
    game.configure(mediator, facade);
    game.start();

    std::string input;
    while (true) {
        std::getline(std::cin, input);

        if (input == "exit" || input == "quit") {
            break;
        }
        if (input.empty()) {
            continue;
        }

        game.processInput(input);
    }

    std::cout << "Game closed.\n";
    return 0;
}