#pragma once

#include "State.h"
#include "IGameRules.h"
#include <iostream>

class TurnStartState : public State {
public:
    const char* getName() const override {
        return "TurnStartState";
    }

    void enter(
        GameMediator&,
        const IGameRules& rules,
        int& actionsLeft,
        int currentPlayer
    ) override {
        actionsLeft = rules.getMaxActionsPerTurn();

        std::cout << "\n=== New turn (Player " << (currentPlayer + 1) << ") ===\n";
        std::cout << "Available actions: " << actionsLeft << "\n";
    }

    StateTransition handleInput(
        const std::string&,
        GameMediator&,
        GameFacade&,
        const IGameRules&,
        int&,
        int
    ) override {
        return StateTransition::WaitingForAction;
    }
};