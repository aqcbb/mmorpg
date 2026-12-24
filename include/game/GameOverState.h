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
        int&
    ) override {
        std::cout << "\n=== GAME OVER ===\n";
    }

    StateTransition handleInput(
        const std::string&,
        GameMediator&,
        GameFacade&,
        const IGameRules&,
        int&
    ) override {
        std::cout << "Game is over. Input ignored.\n";

        return StateTransition::None;
    }
};