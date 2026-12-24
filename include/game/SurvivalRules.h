#pragma once

#include "IGameRules.h"
#include "mediator/GameMediator.h"
#include "base/Base.h"
#include "core/Resources.h"
#include "manager/UnitManager.h"
#include "terrain/TerrainMap.h"
#include "units/Unit.h"
#include "logging/LoggingProxy.h"

#include <iostream>
#include <vector>
#include <algorithm>
#include <cmath>

class SurvivalRules : public IGameRules {
private:
    mutable std::vector<int> enemyUnitIds_;
    mutable int bossId_ = -1;
    mutable int currentWave_ = 0;

    bool isEnemyId(int id) const {
        return std::find(enemyUnitIds_.begin(), enemyUnitIds_.end(), id) != enemyUnitIds_.end();
    }

    void cleanupDeadEnemies(const GameMediator& mediator) const {
        auto unitMgr = mediator.getUnitManager();
        if (!unitMgr) return;

        enemyUnitIds_.erase(
            std::remove_if(enemyUnitIds_.begin(), enemyUnitIds_.end(),
                [&](int id) {
                    auto u = unitMgr->getUnitById(id);
                    return !u || !u->isAlive();
                }),
            enemyUnitIds_.end()
        );
    }

    int spawnEnemy(GameMediator& mediator, UnitType type, int x, int y,
        int bonusHp, int bonusAtk, int bonusArmor) const {
        auto unitMgr = mediator.getUnitManager();
        auto base = mediator.getBase();
        auto map = mediator.getTerrainMap();
        if (!unitMgr || !base || !map || !map->inBounds(x, y)) return -1;

        auto terrain = map->getTerrainAt(x, y);
        if (!terrain || !terrain->isPassable(type)) return -1;

        for (const auto& existing : unitMgr->getAllUnits()) {
            if (existing && existing->getPosition().x == x && existing->getPosition().y == y) {
                return -1;
            }
        }

        int prevMax = base->getMaxUnits();
        base->setMaxUnits(prevMax + 10);

        auto logger = std::dynamic_pointer_cast<LoggingProxy>(mediator.getLogger());
        if (logger) logger->setSilent(true);

        mediator.createUnit(type, x, y);

        if (logger) logger->setSilent(false);
        base->setMaxUnits(prevMax);

        auto allUnits = unitMgr->getAllUnits();
        if (allUnits.empty()) return -1;

        std::shared_ptr<Unit> spawned = nullptr;
        for (const auto& u : unitMgr->getAllUnits()) {
            if (u && u->getPosition().x == x && u->getPosition().y == y) {
                spawned = u;
                break;
            }
        }
        if (!spawned) return -1;

        spawned->setHealth(spawned->getHealth() + bonusHp, spawned->getMaxHealth() + bonusHp);
        spawned->setAttack(spawned->getDamageValue() + bonusAtk);
        spawned->setArmor(spawned->getArmorValue() + bonusArmor);

        int id = spawned->getId();
        enemyUnitIds_.push_back(id);
        return id;
    }

    void spawnWave(GameMediator& mediator, int wave) const {
        auto map = mediator.getTerrainMap();
        if (!map) return;

        int spawnX = map->getWidth() - 3;
        int midY = map->getHeight() / 2;

        if (wave < 15) {
            int count = 1 + (wave / 4);
            int bonusHp = wave * 8;
            int bonusAtk = wave * 2;
            int bonusArmor = wave / 3;

            std::cout << "\n[WAVE " << wave << "/15] Enemy raiders approaching from the east!\n";

            int spawnedCount = 0;
            for (int offset = -4; offset <= 4 && spawnedCount < count; ++offset) {
                int y = std::clamp(midY + offset * 2, 2, map->getHeight() - 3);
                UnitType type = (wave % 3 == 0 && spawnedCount == 0)
                    ? UnitType::Tank
                    : ((offset % 2 == 0) ? UnitType::Infantry : UnitType::Archer);

                if (spawnEnemy(mediator, type, spawnX, y, bonusHp, bonusAtk, bonusArmor) != -1) {
                    ++spawnedCount;
                }
            }
        }
        else if (wave == 15) {
            std::cout << "\n========================================\n";
            std::cout << "[FINAL WAVE 15/15] THE SIEGE BOSS HAS ARRIVED!\n";
            std::cout << "========================================\n";

            bossId_ = spawnEnemy(mediator, UnitType::Tank, spawnX, midY, 250, 25, 6);
            spawnEnemy(mediator, UnitType::Infantry, spawnX, std::max(2, midY - 3), 80, 12, 3);
            spawnEnemy(mediator, UnitType::Archer, spawnX, std::min(map->getHeight() - 3, midY + 3), 60, 15, 2);
        }
    }

    void processEnemyAI(GameMediator& mediator) const {
        auto unitMgr = mediator.getUnitManager();
        auto base = mediator.getBase();
        auto map = mediator.getTerrainMap();
        if (!unitMgr || !base || !map) return;

        cleanupDeadEnemies(mediator);

        int baseX = base->getX();
        int baseY = base->getY();
        int baseRadius = base->getRadius();

        std::vector<int> currentEnemies = enemyUnitIds_;

        for (int enemyId : currentEnemies) {
            auto enemy = unitMgr->getUnitById(enemyId);
            if (!enemy || !enemy->isAlive()) continue;

            Point pos = enemy->getPosition();

            std::shared_ptr<Unit> targetPlayerUnit = nullptr;
            for (const auto& u : unitMgr->getAllUnits()) {
                if (!u || !u->isAlive() || isEnemyId(u->getId())) continue;
                int dist = (std::max)(std::abs(u->getPosition().x - pos.x),
                    std::abs(u->getPosition().y - pos.y));
                if (dist <= 1) {
                    targetPlayerUnit = u;
                    break;
                }
            }

            if (targetPlayerUnit) {
                int dmg = (std::max)(5, enemy->getDamageValue() - targetPlayerUnit->getArmorValue());
                targetPlayerUnit->takeDamage(dmg);
                std::cout << "[Wave Enemy #" << enemyId << "] attacked your "
                    << targetPlayerUnit->getType() << " (ID " << targetPlayerUnit->getId()
                    << ") for " << dmg << " DMG!\n";

                if (!targetPlayerUnit->isAlive()) {
                    int deadId = targetPlayerUnit->getId();
                    unitMgr->removeUnit(deadId);
                    base->removeUnit(deadId);
                    std::cout << "[Wave Enemy #" << enemyId << "] destroyed your unit ID " << deadId << "!\n";
                }
                continue;
            }

            int distToBase = (std::max)(std::abs(pos.x - baseX), std::abs(pos.y - baseY));
            if (distToBase <= baseRadius + 1) {
                int baseDmg = (enemyId == bossId_) ? 90 : 30;
                int newHp = (std::max)(0, base->getHealth() - baseDmg);
                base->setHealth(newHp);
                std::cout << "[ALERT] " << (enemyId == bossId_ ? "BOSS" : "Wave enemy")
                    << " #" << enemyId << " struck your Base for " << baseDmg
                    << " DMG! Base HP: " << newHp << "\n";
                continue;
            }

            int stepX = (pos.x > baseX) ? -2 : ((pos.x < baseX) ? 1 : 0);
            int stepY = (pos.y > baseY) ? -1 : ((pos.y < baseY) ? 1 : 0);

            int nextX = std::clamp(pos.x + stepX, 1, map->getWidth() - 2);
            int nextY = std::clamp(pos.y + stepY, 1, map->getHeight() - 2);

            bool occupied = base->contains(nextX, nextY);
            for (const auto& u : unitMgr->getAllUnits()) {
                if (u && u->getPosition().x == nextX && u->getPosition().y == nextY) {
                    occupied = true;
                    break;
                }
            }

            if (occupied) {
                nextX = std::clamp(pos.x + (stepX != 0 ? (stepX > 0 ? 1 : -1) : 0), 1, map->getWidth() - 2);
                nextY = pos.y;
                occupied = base->contains(nextX, nextY);
                for (const auto& u : unitMgr->getAllUnits()) {
                    if (u && u->getPosition().x == nextX && u->getPosition().y == nextY) {
                        occupied = true;
                        break;
                    }
                }
            }

            if (!occupied) {
                unitMgr->moveUnit(enemyId, nextX, nextY);
            }
        }

        cleanupDeadEnemies(mediator);
    }

public:
    void setup(GameMediator& mediator) const override {
        setup(mediator, 1);
    }

    void setup(GameMediator& mediator, int playerCount) const override {
        enemyUnitIds_.clear();
        bossId_ = -1;
        currentWave_ = 0;

        auto base = mediator.getBase();
        if (base) {
            base->setHealth(500);
            base->setMaxUnits(12);
            base->setResources(Resources(120, 80, 60));
        }

        mediator.clearObjects();

        mediator.createUnit(UnitType::Infantry, 4, 2);
        if (playerCount == 2) {
            mediator.createUnit(UnitType::Infantry, 4, 4);
            mediator.createUnit(UnitType::Archer, 4, 3);
            mediator.createUnit(UnitType::Archer, 4, 5);
        }
        else {
            mediator.createUnit(UnitType::Archer, 4, 3);
        }

        if (auto unitMgr = mediator.getUnitManager()) {
            for (const auto& u : unitMgr->getAllUnits()) {
                if (u) {
                    u->setAttack(u->getDamageValue() + 15);
                }
            }
        }

        spawnWave(mediator, 1);
    }

    void onTurnEnd(GameMediator& mediator, int) const override {
        int currentTurn = mediator.getTimeManager().getTurn();

        processEnemyAI(mediator);

        if (currentTurn >= 1 && currentTurn <= 15) {
            spawnWave(mediator, currentTurn);
        }

        cleanupDeadEnemies(mediator);
        std::cout << "[Survival Status] Turn: " << currentTurn
            << " | Active wave enemies: " << enemyUnitIds_.size()
            << " | Base HP: " << (mediator.getBase() ? mediator.getBase()->getHealth() : 0) << "\n";
    }

    bool isEnemyUnit(int unitId) const override {
        return isEnemyId(unitId);
    }

    std::string getObjectiveHint() const override {
        return "Survive 15 enemy waves and defeat the Final Boss without letting your Base fall.";
    }

    bool isActionAllowed(
        const std::string& input,
        const GameMediator&,
        int
    ) const override {
        if (input.rfind("spawn", 0) == 0) {
            return false;
        }
        return true;
    }
    bool isVictory(const GameMediator& mediator) const override {
        cleanupDeadEnemies(mediator);
        auto base = mediator.getBase();
        bool baseAlive = base && base->getHealth() > 0;
        return baseAlive &&
            mediator.getTimeManager().getTurn() >= 15 &&
            enemyUnitIds_.empty();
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