#pragma once

class GameMediator;

class IGameRules {
public:
    virtual ~IGameRules() = default;

    virtual void setup(GameMediator& mediator) const = 0;

    virtual bool isVictory(const GameMediator& mediator) const = 0;

    virtual bool isDefeat(const GameMediator& mediator) const = 0;

    virtual int getMaxActionsPerTurn() const = 0;

    virtual int getStartingPlayer() const = 0;

    virtual const char* getName() const = 0;
};