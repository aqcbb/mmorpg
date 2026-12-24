#pragma once

#include "game/ControlPoint.h"
#include <string>
#include <vector>

class GameMediator;

class IGameRules {
public:
    virtual ~IGameRules() = default;

    virtual void setup(GameMediator& mediator) const = 0;

    virtual void setup(GameMediator& mediator, int /*playerCount*/) const {
        setup(mediator);
    }

    virtual void onActionExecuted(GameMediator& mediator, int currentPlayer) const {}

    virtual void onTurnEnd(GameMediator& mediator, int currentPlayer) const {}

    virtual bool isActionAllowed(
        const std::string& input,
        const GameMediator& mediator,
        int currentPlayer
    ) const {
        return true;
    }

    virtual const std::vector<ControlPoint>& getControlPoints() const {
        static const std::vector<ControlPoint> empty;
        return empty;
    }

    virtual int getGuardAtPoint(const Point&, const GameMediator&) const {
        return -1;
    }

    virtual bool isEnemyUnit(int) const {
        return false;
    }

    virtual std::string getHudStatus(const GameMediator&) const {
        return "";
    }

    virtual std::string getObjectiveHint() const {
        return "";
    }

    virtual bool isVictory(const GameMediator& mediator) const = 0;

    virtual bool isDefeat(const GameMediator& mediator) const = 0;

    virtual int getMaxActionsPerTurn() const = 0;

    virtual int getStartingPlayer() const = 0;

    virtual const char* getName() const = 0;
};