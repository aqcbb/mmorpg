#pragma once

#include "State.h"
#include "IGameRules.h"
#include "mediator/GameMediator.h"
#include <iostream>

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
        const IGameRules& rules,
        int&,
        int currentPlayer
    ) override {
        std::cout << "\n=== Turn finished (Player " << (currentPlayer + 1) << ") ===\n";

        mediator.endTurn();
        rules.onTurnEnd(mediator, currentPlayer);
    }

    StateTransition handleInput(
        const std::string&,
        GameMediator& mediator,
        GameFacade&,
        const IGameRules& rules,
        int&,
        int
    ) override {
        if (rules.isVictory(mediator)) {
            std::cout << "\n*** VICTORY! ***\n";
            return StateTransition::GameOver;
        }

        if (rules.isDefeat(mediator)) {
            std::cout << "\n*** DEFEAT! ***\n";
            return StateTransition::GameOver;
        }

        return StateTransition::NextTurn;
    }
};