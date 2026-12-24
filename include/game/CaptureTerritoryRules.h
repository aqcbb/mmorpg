#pragma once

#include "IGameRules.h"
#include "ControlPoint.h"

#include "mediator/GameMediator.h"
#include "base/Base.h"
#include "core/Resources.h"
#include "terrain/TerrainMap.h"
#include "manager/UnitManager.h"
#include "manager/BuildingManager.h"
#include "units/Unit.h"
#include "logging/LoggingProxy.h"

#include <iostream>
#include <vector>
#include <memory>
#include <cmath>
#include <stdexcept>
#include <algorithm>
#include <sstream>

class CaptureTerritoryRules : public IGameRules {
private:
    mutable std::vector<ControlPoint> controlPoints_;
    mutable std::vector<int> neutralGuardIds_;

    static int distance(const Point& a, const Point& b) {
        return (std::max)(
            std::abs(a.x - b.x),
            std::abs(a.y - b.y)
            );
    }

    bool isGuardId(int id) const {
        return std::find(neutralGuardIds_.begin(), neutralGuardIds_.end(), id) != neutralGuardIds_.end();
    }

    void cleanupDeadGuards(const GameMediator& mediator) const {
        auto unitMgr = mediator.getUnitManager();
        if (!unitMgr) return;

        neutralGuardIds_.erase(
            std::remove_if(neutralGuardIds_.begin(), neutralGuardIds_.end(),
                [&](int id) {
                    auto u = unitMgr->getUnitById(id);
                    return !u || !u->isAlive();
                }),
            neutralGuardIds_.end()
        );
    }

    bool isSuitableCell(
        const GameMediator& mediator,
        int x,
        int y
    ) const {
        auto map = mediator.getTerrainMap();
        auto base = mediator.getBase();
        auto unitManager = mediator.getUnitManager();
        auto buildingManager = mediator.getBuildingManager();

        if (!map || !base || !unitManager || !buildingManager) {
            return false;
        }

        if (!map->inBounds(x, y)) {
            return false;
        }

        if (x == 0 || y == 0 ||
            x == map->getWidth() - 1 ||
            y == map->getHeight() - 1) {
            return false;
        }

        if (base->contains(x, y)) {
            return false;
        }

        for (const auto& unit : unitManager->getAllUnits()) {
            if (!unit) continue;
            Point position = unit->getPosition();
            if (position.x == x && position.y == y) {
                return false;
            }
        }

        for (const auto& building : buildingManager->getAllBuildings()) {
            if (!building) continue;
            if (building->getX() == x && building->getY() == y) {
                return false;
            }
        }

        if (mediator.getObjectAt(x, y)) {
            return false;
        }

        auto terrain = map->getTerrainAt(x, y);
        if (!terrain) {
            return false;
        }

        return terrain->isPassable(UnitType::Infantry) &&
            terrain->isPassable(UnitType::Archer);
    }

    void spawnNeutralGuardNear(GameMediator& mediator, const Point& cp) const {
        auto unitMgr = mediator.getUnitManager();
        auto base = mediator.getBase();
        if (!unitMgr || !base) return;

        const int dx[8] = { 1, -1, 0, 0, 1, -1, 1, -1 };
        const int dy[8] = { 0, 0, 1, -1, 1, 1, -1, -1 };

        for (int i = 0; i < 8; ++i) {
            int gx = cp.x + dx[i];
            int gy = cp.y + dy[i];

            if (!isSuitableCell(mediator, gx, gy)) continue;

            int prevMax = base->getMaxUnits();
            base->setMaxUnits(prevMax + 5);

            auto logger = std::dynamic_pointer_cast<LoggingProxy>(mediator.getLogger());
            if (logger) logger->setSilent(true);

            mediator.createUnit(UnitType::Infantry, gx, gy);

            if (logger) logger->setSilent(false);
            base->setMaxUnits(prevMax);

            const auto& units = unitMgr->getAllUnits();
            if (!units.empty() && units.back()->getPosition().x == gx && units.back()->getPosition().y == gy) {
                neutralGuardIds_.push_back(units.back()->getId());
                return;
            }
        }
    }

    void generateControlPoints(GameMediator& mediator) const {
        controlPoints_.clear();
        neutralGuardIds_.clear();

        auto map = mediator.getTerrainMap();
        auto base = mediator.getBase();

        if (!map || !base) {
            throw std::runtime_error("Map or base is not initialized");
        }

        constexpr int requiredPoints = 4;
        constexpr int minDistance = 10;

        std::vector<Point> candidates;

        auto logger = std::dynamic_pointer_cast<LoggingProxy>(mediator.getLogger());
        if (logger) logger->setSilent(true);

        try {
            for (int y = 1; y < map->getHeight() - 1; ++y) {
                for (int x = 1; x < map->getWidth() - 1; ++x) {
                    if (isSuitableCell(mediator, x, y)) {
                        candidates.push_back(Point{ x, y });
                    }
                }
            }
        }
        catch (...) {
            if (logger) logger->setSilent(false);
            throw;
        }

        if (logger) logger->setSilent(false);

        if (candidates.size() < requiredPoints) {
            throw std::runtime_error("Not enough suitable cells for control points");
        }

        std::vector<Point> selected;

        while (selected.size() < requiredPoints) {
            int bestIndex = -1;
            int bestScore = -1;

            for (size_t i = 0; i < candidates.size(); ++i) {
                int score;

                if (selected.empty()) {
                    Point basePosition{ base->getX(), base->getY() };
                    score = distance(candidates[i], basePosition);
                }
                else {
                    score = 100000;
                    for (const auto& point : selected) {
                        score = (std::min)(score, distance(candidates[i], point));
                    }
                }

                if (score >= minDistance && score > bestScore) {
                    bestScore = score;
                    bestIndex = static_cast<int>(i);
                }
            }

            if (bestIndex == -1) {
                throw std::runtime_error("Cannot distribute control points across the map");
            }

            selected.push_back(candidates[bestIndex]);
            candidates.erase(candidates.begin() + bestIndex);
        }

        for (const auto& position : selected) {
            controlPoints_.emplace_back(position);
            spawnNeutralGuardNear(mediator, position);
        }
    }

    void updateControlPointsStatus(const GameMediator& mediator) const {
        auto unitManager = mediator.getUnitManager();
        if (!unitManager) return;

        cleanupDeadGuards(mediator);
        const auto& units = unitManager->getAllUnits();

        for (auto& point : controlPoints_) {
            if (point.isCaptured()) continue;

            const Point& target = point.getPosition();

            bool guarded = false;
            for (int guardId : neutralGuardIds_) {
                auto guard = unitManager->getUnitById(guardId);
                if (guard && guard->isAlive() && distance(guard->getPosition(), target) <= 1) {
                    guarded = true;
                    break;
                }
            }

            if (guarded) continue;

            for (const auto& unit : units) {
                if (!unit || !unit->isAlive() || isGuardId(unit->getId())) {
                    continue;
                }

                if (unit->getPosition() == target) {
                    point.capture();
                    std::cout << "\n>>> Control point CAPTURED at ("
                        << target.x << ", " << target.y << ")! <<<\n";
                    break;
                }
            }
        }
    }

public:
    void setup(GameMediator& mediator) const override {
        auto base = mediator.getBase();

        if (base) {
            base->setHealth(1000);
            base->setMaxUnits(20);
            base->setResources(Resources(300, 200, 150));
        }

        mediator.clearObjects();

        mediator.createUnit(UnitType::Infantry, 4, 2);
        mediator.createUnit(UnitType::Archer, 4, 3);

        generateControlPoints(mediator);

        std::cout << "\n=== CAPTURE TERRITORY MODE INITIALIZED ===\n";
        std::cout << "Defeat neutral guards and capture all 4 control points:\n";
        std::cout << "(Restriction: new units can only be created near your Base)\n";

        for (size_t i = 0; i < controlPoints_.size(); ++i) {
            const Point& position = controlPoints_[i].getPosition();
            std::cout << "  Point " << i + 1
                << ": (" << position.x << ", " << position.y << ")\n";
        }
    }

    void onTurnEnd(GameMediator& mediator, int) const override {
        updateControlPointsStatus(mediator);

        std::cout << "[Control Points Status]:\n";
        for (size_t i = 0; i < controlPoints_.size(); ++i) {
            const Point& p = controlPoints_[i].getPosition();
            std::cout << "  #" << (i + 1) << " (" << p.x << ", " << p.y << ") - "
                << (controlPoints_[i].isCaptured() ? "[CAPTURED]" : "[OPEN]") << "\n";
        }
    }

    bool isActionAllowed(
        const std::string& input,
        const GameMediator& mediator,
        int
    ) const override {
        std::istringstream iss(input);
        std::string cmd;
        iss >> cmd;

        if (cmd == "create") {
            std::string unitType;
            int x = 0, y = 0;
            if (iss >> unitType >> x >> y) {
                auto base = mediator.getBase();
                if (base) {
                    int dist = distance(Point{ x, y }, Point{ base->getX(), base->getY() });
                    if (dist > base->getRadius() + 2) {
                        std::cout << "[Capture Rules] New units can only be spawned within 2 cells of the Base!\n";
                        return false;
                    }
                }
            }
        }
        return true;
    }
    bool isVictory(const GameMediator& mediator) const override {
        updateControlPointsStatus(mediator);
        for (const auto& point : controlPoints_) {
            if (!point.isCaptured()) {
                return false;
            }
        }
        return !controlPoints_.empty();
    }
    bool isDefeat(const GameMediator& mediator) const override {
        auto base = mediator.getBase();
        auto unitManager = mediator.getUnitManager();
        int playerUnitsAlive = 0;
        if (unitManager) {
            for (const auto& u : unitManager->getAllUnits()) {
                if (u && u->isAlive() && !isGuardId(u->getId())) {
                    ++playerUnitsAlive;
                }
            }
        }
        return !base ||
            base->getHealth() <= 0 ||
            playerUnitsAlive == 0;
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