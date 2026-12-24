#pragma once

#include "State.h"
#include <iostream>

class GameOverState : public State {
public:
    const char* getName() const override {
        return "GameOverState";
    }

    void enter(
        GameMediator&,
        const IGameRules&,
        int&,
        int
    ) override {
        std::cout << "\n=== GAME OVER ===\n";
        std::cout << "Type 'restart' to return to mode selection or 'exit' to quit.\n> ";
    }

    StateTransition handleInput(
        const std::string&,
        GameMediator&,
        GameFacade&,
        const IGameRules&,
        int&,
        int
    ) override {
        std::cout << "Game is over. Type 'restart' or 'exit'.\n> ";
        return StateTransition::None;
    }
};