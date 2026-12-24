#pragma once

#include "State.h"
#include <iostream>

class WaitingForActionState : public State {
public:
    const char* getName() const override {
        return "WaitingForActionState";
    }

    void enter(
        GameMediator&,
        const IGameRules&,
        int&
    ) override {
        std::cout << "Waiting for player action...\n";
    }

    StateTransition handleInput(
        const std::string& input,
        GameMediator&,
        GameFacade& facade,
        const IGameRules&,
        int& actionsLeft
    ) override {
        if (input == "end_turn") {
            return StateTransition::EndTurn;
        }

        if (actionsLeft <= 0) {
            return StateTransition::EndTurn;
        }

        facade.processInput(input);

        --actionsLeft;

        std::cout << "Remaining actions: "
            << actionsLeft << "\n";

        if (actionsLeft <= 0) {
            return StateTransition::EndTurn;
        }

        return StateTransition::None;
    }
};