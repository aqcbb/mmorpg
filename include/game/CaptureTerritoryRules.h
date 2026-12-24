#pragma once

#include "IGameRules.h"
#include "mediator/GameMediator.h"
#include "base/Base.h"
#include "core/Resources.h"
#include <iostream>

class CaptureTerritoryRules : public IGameRules {
public:
    void setup(GameMediator& mediator) const override {
        auto base = mediator.getBase();

        if (base) {
            base->setHealth(1000);
            base->setMaxUnits(20);
            base->setResources(Resources(300, 200, 150));
        }

        mediator.createUnit(UnitType::Infantry, 4, 2);
        mediator.createUnit(UnitType::Archer, 4, 3);

        mediator.clearObjects();

        mediator.spawnObject("source", 10, 5);
        mediator.spawnObject("source", 20, 5);
        mediator.spawnObject("source", 30, 5);
        mediator.spawnObject("source", 40, 5);

        std::cout << "Capture Territory mode initialized!\n";
    }

    bool isVictory(const GameMediator& mediator) const override {
        return mediator.getAllObjectsData().empty();
    }

    bool isDefeat(const GameMediator& mediator) const override {
        auto base = mediator.getBase();

        return !base || base->getHealth() <= 0 ||
            base->getUnitCount() == 0;
    }

    int getMaxActionsPerTurn() const override {
        return 3;
    }

    int getStartingPlayer() const override {
        return 0;
    }

    const char* getName() const override {
        return "Capture Territory";
    }
};