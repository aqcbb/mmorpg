#include "mediator/GameMediator.h"
#include "facade/GameFacade.h"
#include "logging/LoggingProxy.h"
#include "core/Colors.h"

#include "game/Game.h"
#include "game/CaptureTerritoryRules.h"
#include "game/SurvivalRules.h"

#include <iostream>
#include <string>
#include <memory>

template <typename Rules, int Players>
void runGame(
    std::shared_ptr<GameMediator> mediator,
    std::shared_ptr<GameFacade> facade
) {
    facade->init();

    auto& game = Game<Rules, Players>::getInstance();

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
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    Color::enableTrueColor();

    auto logger = std::make_shared<LoggingProxy>();
    auto mediator = std::make_shared<GameMediator>(logger);
    auto facade = std::make_shared<GameFacade>(mediator, logger);

    std::cout << "=== MMORPG ===\n";
    std::cout << "Select game mode:\n";
    std::cout << "1. Capture Territory\n";
    std::cout << "2. Survival\n";
    std::cout << "Your choice: ";

    std::string choice;
    std::getline(std::cin, choice);

    if (choice == "1") {
        runGame<CaptureTerritoryRules, 1>(mediator, facade);
    }
    else if (choice == "2") {
        runGame<SurvivalRules, 1>(mediator, facade);
    }
    else {
        std::cout << "Invalid game mode.\n";
        return 1;
    }

    std::cout << "Game closed.\n";
    return 0;
}