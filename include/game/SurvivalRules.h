#pragma once

#include "IGameRules.h"
#include "mediator/GameMediator.h"
#include "base/Base.h"
#include "core/Resources.h"
#include <iostream>

class SurvivalRules : public IGameRules {
public:
    void setup(GameMediator& mediator) const override {
        auto base = mediator.getBase();

        if (base) {
            base->setHealth(500);
            base->setMaxUnits(12);
            base->setResources(Resources(120, 80, 60));
        }

        mediator.createUnit(UnitType::Infantry, 4, 2);
        mediator.createUnit(UnitType::Archer, 4, 3);

        mediator.clearObjects();

        std::cout << "Survival mode initialized!\n";
        std::cout << "Defend your base for 15 waves!\n";
    }

    bool isVictory(const GameMediator& mediator) const override {
        return mediator.getTimeManager().getTurn() >= 16;
    }

    bool isDefeat(const GameMediator& mediator) const override {
        auto base = mediator.getBase();

        return !base || base->getHealth() <= 0;
    }

    int getMaxActionsPerTurn() const override {
        return 2;
    }

    int getStartingPlayer() const override {
        return 0;
    }

    const char* getName() const override {
        return "Survival";
    }
};