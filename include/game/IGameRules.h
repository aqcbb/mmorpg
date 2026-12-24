#pragma once

#include <string>

class GameMediator;

class IGameRules {
public:
    virtual ~IGameRules() = default;

    virtual void setup(GameMediator& mediator) const = 0;

    virtual void onTurnEnd(GameMediator& mediator, int currentPlayer) const {}

    virtual bool isActionAllowed(
        const std::string& input,
        const GameMediator& mediator,
        int currentPlayer
    ) const {
        return true;
    }

    virtual bool isVictory(const GameMediator& mediator) const = 0;

    virtual bool isDefeat(const GameMediator& mediator) const = 0;

    virtual int getMaxActionsPerTurn() const = 0;

    virtual int getStartingPlayer() const = 0;

    virtual const char* getName() const = 0;
};