#pragma once

#include "State.h"
#include <iostream>

#include "State.h"
#include "IGameRules.h"
#include "facade/GameFacade.h"
#include <iostream>
#include <sstream>

class WaitingForActionState : public State {
private:
    static bool isFreeCommand(const std::string& input) {
        std::istringstream iss(input);
        std::string cmd;
        iss >> cmd;
        return cmd == "help" || cmd == "stats" || cmd == "map" ||
            cmd == "save" || cmd == "load" || cmd == "log" || cmd == "undo";
    }

public:
    const char* getName() const override {
        return "WaitingForActionState";
    }

    void enter(
        GameMediator&,
        const IGameRules& rules,
        int&,
        int currentPlayer
    ) override {
        std::string hint = rules.getObjectiveHint();
        if (!hint.empty()) {
            std::cout << "[Rules] " << hint << "\n";
        }
        std::cout << "[Player " << (currentPlayer + 1) << "] Waiting for action...\n> ";
    }

    StateTransition handleInput(
        const std::string& input,
        GameMediator& mediator,
        GameFacade& facade,
        const IGameRules& rules,
        int& actionsLeft,
        int currentPlayer
    ) override {
        if (input == "end_turn" || input == "next_turn") {
            return StateTransition::EndTurn;
        }

        if (actionsLeft <= 0) {
            return StateTransition::EndTurn;
        }

        if (!rules.isActionAllowed(input, mediator, currentPlayer)) {
            std::cout << "[Rules] Action forbidden by '" << rules.getName() << "' rules!\n> ";
            return StateTransition::None;
        }

        facade.processInput(input);

        if (!isFreeCommand(input)) {
            --actionsLeft;
            std::cout << "[Player " << (currentPlayer + 1)
                << "] Remaining actions: " << actionsLeft << "\n";
        }

        if (actionsLeft <= 0) {
            return StateTransition::EndTurn;
        }

        std::string hint = rules.getObjectiveHint();
        if (!hint.empty()) {
            std::cout << "[Rules] " << hint << "\n";
        }
        std::cout << "[Player " << (currentPlayer + 1) << "] Waiting for action...\n> ";
        return StateTransition::None;
    }
};