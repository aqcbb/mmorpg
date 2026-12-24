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

enum class SessionResult {
    Exit,
    Restart
};

template <typename Rules, int Players>
SessionResult runGame(std::shared_ptr<LoggingProxy> logger) {
    auto mediator = std::make_shared<GameMediator>(logger);
    auto facade = std::make_shared<GameFacade>(mediator, logger);
    facade->init();

    auto& game = Game<Rules, Players>::getInstance();

    game.reset();
    game.configure(mediator, facade);
    game.start();

    std::string input;

    while (true) {
        if (!std::getline(std::cin, input)) {
            game.reset();
            return SessionResult::Exit;
        }

        if (input == "exit" || input == "quit" || input == "end_game") {
            game.reset();
            return SessionResult::Exit;
        }

        if (input == "restart" || input == "menu") {
            std::cout << "[Session] Resetting current game session...\n";
            game.reset();
            return SessionResult::Restart;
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

    while (true) {
        std::cout << "\n=== MMORPG ===\n";
        std::cout << "Select game mode:\n";
        std::cout << "1. Capture Territory\n";
        std::cout << "2. Survival\n";
        std::cout << "0. Exit\n";
        std::cout << "Your choice: ";

        std::string modeChoice;
        if (!std::getline(std::cin, modeChoice) ||
            modeChoice == "0" || modeChoice == "exit" || modeChoice == "end_game") {
            break;
        }

        if (modeChoice != "1" && modeChoice != "2") {
            std::cout << "Invalid game mode.\n";
            continue;
        }

        std::cout << "Select number of players (1 or 2): ";
        std::string playersChoice;
        if (!std::getline(std::cin, playersChoice)) {
            break;
        }

        if (playersChoice != "1" && playersChoice != "2") {
            std::cout << "Invalid player count. Supported: 1 or 2.\n";
            continue;
        }

        SessionResult result = SessionResult::Exit;

        try {
            if (modeChoice == "1" && playersChoice == "1") {
                result = runGame<CaptureTerritoryRules, 1>(logger);
            }
            else if (modeChoice == "1" && playersChoice == "2") {
                result = runGame<CaptureTerritoryRules, 2>(logger);
            }
            else if (modeChoice == "2" && playersChoice == "1") {
                result = runGame<SurvivalRules, 1>(logger);
            }
            else if (modeChoice == "2" && playersChoice == "2") {
                result = runGame<SurvivalRules, 2>(logger);
            }
        }
        catch (const std::exception& e) {
            std::cerr << "[Error] " << e.what() << "\n";
            break;
        }

        if (result == SessionResult::Exit) {
            break;
        }
    }

    std::cout << "Game closed.\n";
    return 0;
}