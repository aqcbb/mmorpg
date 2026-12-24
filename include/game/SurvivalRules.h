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
#include <string>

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

        if (bossId_ != -1) {
            auto boss = unitMgr->getUnitById(bossId_);
            if (!boss || !boss->isAlive()) {
                bossId_ = -1;
            }
        }
    }

    int spawnEnemy(GameMediator& mediator, UnitType type, int x, int y,
        int hp, int atk, int armor) const {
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
        base->setMaxUnits(prevMax + 15);

        auto logger = std::dynamic_pointer_cast<LoggingProxy>(mediator.getLogger());
        if (logger) logger->setSilent(true);

        mediator.createUnit(type, x, y);

        if (logger) logger->setSilent(false);
        base->setMaxUnits(prevMax);

        std::shared_ptr<Unit> spawned = nullptr;
        for (const auto& u : unitMgr->getAllUnits()) {
            if (u && u->getPosition().x == x && u->getPosition().y == y) {
                spawned = u;
                break;
            }
        }

        if (!spawned) return -1;

        spawned->setHealth(hp, hp);
        spawned->setAttack(atk);
        spawned->setArmor(armor);

        int id = spawned->getId();
        enemyUnitIds_.push_back(id);
        return id;
    }

    void spawnWave(GameMediator& mediator, int wave) const {
        auto map = mediator.getTerrainMap();
        if (!map) return;

        currentWave_ = wave;
        int spawnX = (std::min)(map->getWidth() - 3, 14 + wave);
        int midY = map->getHeight() / 2;

        if (wave < 15) {
            int count = 1 + (wave / 4);
            int hp = 35 + wave * 6;
            int atk = 10 + wave * 2;
            int armor = wave / 4;

            std::cout << "\n[WAVE " << wave << "/15] Enemy raiders spotted at X=" << spawnX << "!\n";

            int spawnedCount = 0;
            for (int offset = -4; offset <= 4 && spawnedCount < count; ++offset) {
                int y = std::clamp(midY + offset * 2, 2, map->getHeight() - 3);
                UnitType type = (wave % 3 == 0 && spawnedCount == 0)
                    ? UnitType::Tank
                    : ((offset % 2 == 0) ? UnitType::Infantry : UnitType::Archer);

                if (spawnEnemy(mediator, type, spawnX, y, hp, atk, armor) != -1) {
                    ++spawnedCount;
                }
            }
        }
        else if (wave == 15) {
            std::cout << "\n========================================\n";
            std::cout << "[FINAL WAVE 15/15] THE SIEGE BOSS HAS ARRIVED!\n";
            std::cout << "========================================\n";

            bossId_ = spawnEnemy(mediator, UnitType::Tank, spawnX, midY, 180, 28, 4);
            spawnEnemy(mediator, UnitType::Infantry, spawnX, std::max(2, midY - 2), 60, 18, 2);
            spawnEnemy(mediator, UnitType::Archer, spawnX, std::min(map->getHeight() - 3, midY + 2), 50, 20, 1);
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

            int attackRange = (enemy->getType() == "Archer") ? 2 : 1;
            std::shared_ptr<Unit> targetPlayerUnit = nullptr;

            for (const auto& u : unitMgr->getAllUnits()) {
                if (!u || !u->isAlive() || isEnemyId(u->getId())) continue;
                int dist = (std::max)(std::abs(u->getPosition().x - pos.x),
                    std::abs(u->getPosition().y - pos.y));
                if (dist <= attackRange) {
                    targetPlayerUnit = u;
                    break;
                }
            }

            if (targetPlayerUnit) {
                int dmg = (std::max)(5, enemy->getDamageValue() - targetPlayerUnit->getArmorValue());
                targetPlayerUnit->takeDamage(dmg);
                std::cout << "[" << (enemyId == bossId_ ? "BOSS" : "Wave Enemy") << " #" << enemyId
                    << "] attacked your " << targetPlayerUnit->getType()
                    << " (ID " << targetPlayerUnit->getId() << ") for " << dmg << " DMG!\n";

                if (!targetPlayerUnit->isAlive()) {
                    int deadId = targetPlayerUnit->getId();
                    unitMgr->removeUnit(deadId);
                    base->removeUnit(deadId);
                    std::cout << "[ALERT] Your unit ID " << deadId << " was killed!\n";
                }
                continue;
            }

            int distToBase = (std::max)(std::abs(pos.x - baseX), std::abs(pos.y - baseY));
            if (distToBase <= baseRadius + 1) {
                int baseDmg = (enemyId == bossId_) ? 80 : 25;
                int newHp = (std::max)(0, base->getHealth() - baseDmg);
                base->setHealth(newHp);
                std::cout << "[BASE UNDER ATTACK] " << (enemyId == bossId_ ? "BOSS" : "Raider")
                    << " #" << enemyId << " dealt " << baseDmg
                    << " DMG to Base! Remaining Base HP: " << newHp << "\n";
                continue;
            }

            int stepX = (pos.x > baseX) ? -3 : ((pos.x < baseX) ? 1 : 0);
            int stepY = (pos.y > baseY) ? -1 : ((pos.y < baseY) ? 1 : 0);

            int nextX = std::clamp(pos.x + stepX, 1, map->getWidth() - 2);
            int nextY = std::clamp(pos.y + stepY, 1, map->getHeight() - 2);

            auto isOccupied = [&](int cx, int cy) {
                if (base->contains(cx, cy)) return true;
                for (const auto& u : unitMgr->getAllUnits()) {
                    if (u && u->getPosition().x == cx && u->getPosition().y == cy) return true;
                }
                return false;
                };

            if (isOccupied(nextX, nextY)) {
                nextX = std::clamp(pos.x + (stepX < 0 ? -1 : (stepX > 0 ? 1 : 0)), 1, map->getWidth() - 2);
                nextY = pos.y;
            }

            if (!isOccupied(nextX, nextY)) {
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

        std::cout << "\n=== SURVIVAL MODE INITIALIZED ===\n";
        std::cout << "Defend your base through 15 waves and defeat the Final Boss!\n";
    }

    void onActionExecuted(GameMediator& mediator, int) const override {
        cleanupDeadEnemies(mediator);
    }

    void onTurnEnd(GameMediator& mediator, int) const override {
            processEnemyAI(mediator);
        int nextWave = currentWave_ + 1;
        if (nextWave >= 2 && nextWave <= 15) {
            spawnWave(mediator, nextWave);
        }
        cleanupDeadEnemies(mediator);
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
    bool isEnemyUnit(int unitId) const override {
        return isEnemyId(unitId);
    }
    std::string getHudStatus(const GameMediator& mediator) const override {
        cleanupDeadEnemies(mediator);
        auto unitMgr = mediator.getUnitManager();
        std::string status = "Wave: " + std::to_string(currentWave_) + "/15" +
            " | Enemies (" + std::to_string(enemyUnitIds_.size()) + "): ";
        if (enemyUnitIds_.empty()) {
            status += "None";
        }
        else if (unitMgr) {
            for (size_t i = 0; i < enemyUnitIds_.size(); ++i) {
                auto u = unitMgr->getUnitById(enemyUnitIds_[i]);
                if (!u) continue;
                if (u->getId() == bossId_) {
                    status += "[BOSS ID:" + std::to_string(u->getId()) + " HP:" + std::to_string(u->getHealth()) + "]";
                }
                else {
                    status += "ID:" + std::to_string(u->getId()) + " " + u->getType() +
                        "(" + std::to_string(u->getPosition().x) + "," + std::to_string(u->getPosition().y) + ")" +
                        "[HP:" + std::to_string(u->getHealth()) + "]";
                }
                if (i + 1 < enemyUnitIds_.size()) status += "  ";
            }
        }
        return status;
    }
    std::string getObjectiveHint() const override {
        if (bossId_ != -1) {
            return "FINAL WAVE! Defeat Boss (ID:" + std::to_string(bossId_) + ") and remaining raiders to win!";
        }
        return "Survive 15 enemy waves and protect your Base (HP > 0). Attack red enemies before they reach your Base!";
    }
    bool isVictory(const GameMediator& mediator) const override {
        cleanupDeadEnemies(mediator);
        auto base = mediator.getBase();
        bool baseAlive = base && base->getHealth() > 0;
        return baseAlive &&
            currentWave_ >= 15 &&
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