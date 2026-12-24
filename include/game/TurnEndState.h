#pragma once

#include "State.h"
#include "IGameRules.h"
#include "mediator/GameMediator.h"
#include <iostream>

class TurnEndState : public State {
public:
    const char* getName() const override {
        return "TurnEndState";
    }

    void enter(
        GameMediator& mediator,
        const IGameRules&,
        int&
    ) override {
        std::cout << "\n=== Turn finished ===\n";

        mediator.endTurn();
    }

    StateTransition handleInput(
        const std::string&,
        GameMediator& mediator,
        GameFacade&,
        const IGameRules& rules,
        int&
    ) override {
        if (rules.isVictory(mediator)) {
            std::cout << "VICTORY!\n";
            return StateTransition::GameOver;
        }

        if (rules.isDefeat(mediator)) {
            std::cout << "DEFEAT!\n";
            return StateTransition::GameOver;
        }

        return StateTransition::NextTurn;
    }
};