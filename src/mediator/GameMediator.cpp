#include "mediator/GameMediator.h"
#include "base/Base.h"
#include "manager/UnitManager.h"
#include "manager/BuildingManager.h"
#include "manager/ResearchManager.h"
#include "combat/CombatSystem.h"
#include "resource/ResourceSystem.h"
#include "units/Unit.h"
#include "logging/LogEvent.h"
#include "neutral/objects/TreasureChest.h"
#include "neutral/objects/Trap.h"
#include "neutral/objects/Altar.h"
#include "neutral/objects/EnergySource.h"
#include "facade/GameFacade.h"
#include "save/GameSaver.h"
#include "save/GameLoader.h"
#include "save/GameMemento.h"
#include "core/Colors.h"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <cmath>
#include <algorithm>

namespace {

    bool isCellBlocked(int x, int y, const std::shared_ptr<TerrainMap>& map,
        const std::shared_ptr<Base>& base,
        const std::shared_ptr<BuildingManager>& bldMgr,
        const std::shared_ptr<UnitManager>& unitMgr,
        const std::shared_ptr<NeutralObject>& obj,
        bool allowObjects = false) {
        if (!map || !map->inBounds(x, y)) return true;
        if (x == 0 || y == 0 || x == map->getWidth() - 1 || y == map->getHeight() - 1) return true;
        if (x >= 1 && x <= 3 && y >= 1 && y <= 3) return true;

        for (const auto& b : bldMgr->getAllBuildings()) {
            if (b->getX() == x && b->getY() == y) return true;
        }
        for (const auto& u : unitMgr->getAllUnits()) {
            if (u->getPosition().x == x && u->getPosition().y == y) return true;
        }
        if (!allowObjects && obj != nullptr) return true;

        return false;
    }

    bool hasCompletedLaboratory(const std::shared_ptr<BuildingManager>& bldMgr) {
        if (!bldMgr) return false;
        for (const auto& b : bldMgr->getAllBuildings()) {
            if (b->getType() == "Laboratory" && b->getBuildProgress() >= 100) {
                return true;
            }
        }
        return false;
    }

    bool canPlayerControlUnit(int playerCount, int currentPlayer, int unitId) {
        if (playerCount <= 1) return true;
        return ((unitId - 1) % 2) == currentPlayer;
    }
}

GameMediator::GameMediator(std::shared_ptr<ILogger> logger)
    : logger_(logger), researchManager_(logger) {
    base_ = std::make_shared<Base>(1000, 50, 5, logger_);
    unitManager_ = std::make_shared<UnitManager>(logger_);
    buildingManager_ = std::make_shared<BuildingManager>(logger_);
    resourceSystem_ = std::make_shared<ResourceSystem>();
    combatSystem_ = std::make_shared<CombatSystem>(logger_);
    terrainMap_ = std::make_shared<TerrainMap>(81, 21, logger_);
    terrainMap_->generateRandomTerrain();
}

void GameMediator::createUnit(UnitType type, int x, int y) {
    if (isCellBlocked(x, y, terrainMap_, base_, buildingManager_, unitManager_, getObjectAt(x, y), false)) {
        if (logger_) logger_->log(LogEvent("ERROR", "BASE", "Cannot create unit: cell is invalid or occupied"));
        return;
    }

    auto terrain = terrainMap_->getTerrainAt(x, y);
    if (!terrain->isPassable(type)) {
        if (logger_) logger_->log(LogEvent("ERROR", "BASE", "Cannot create unit: terrain is not passable for this unit type"));
        return;
    }

    auto unit = base_->createUnit(type, x, y);
    if (unit) {
        if (researchManager_.hasTech("armor"))  unit->setArmor(unit->getArmorValue() + 2);
        if (researchManager_.hasTech("attack")) unit->setAttack(unit->getDamageValue() + 5);
        if (researchManager_.hasTech("health")) unit->setHealth(unit->getHealth() + 20, unit->getMaxHealth() + 20);
        unitManager_->addUnit(unit);
        notifyUnitCreated(unit->getId());
    }
    else {
        if (logger_) logger_->log(LogEvent("ERROR", "BASE", "Failed to create unit (limit reached)"));
    }
}

void GameMediator::moveUnit(int unitId, int x, int y) {
    if (isCellBlocked(x, y, terrainMap_, base_, buildingManager_, unitManager_, getObjectAt(x, y), true)) {
        if (logger_) logger_->log(LogEvent("ERROR", "UNIT", "Cannot move unit: cell is blocked or out of bounds"));
        return;
    }

    auto unit = unitManager_->getUnitById(unitId);
    if (!unit) {
        if (logger_) logger_->log(LogEvent("ERROR", "UNIT", "Unit not found"));
        return;
    }
    if (rules_ && rules_->isEnemyUnit(unitId)) {
        if (logger_) logger_->log(LogEvent("ERROR", "UNIT", "Cannot control enemy unit ID " + std::to_string(unitId)));
        return;
    }
    if (!canPlayerControlUnit(playerCount_, currentPlayer_, unitId)) {
        if (logger_) {
            logger_->log(LogEvent("ERROR", "PVP",
                "Player " + std::to_string(currentPlayer_ + 1) +
                " cannot move Unit ID " + std::to_string(unitId) +
                " (belongs to Player " + std::to_string(2 - currentPlayer_) + ")"));
        }
        return;
    }
    if (unit->isStunned()) {
        if (logger_) logger_->log(LogEvent("ERROR", "UNIT", "Unit is stunned and cannot move"));
        return;
    }
    if (unit->hasMoved()) {
        if (logger_) logger_->log(LogEvent("ERROR", "UNIT", "Unit has already moved this turn"));
        return;
    }

    auto terrain = terrainMap_->getTerrainAt(x, y);
    if (!terrain->isPassable(unit->getInfo()->type)) {
        if (logger_) logger_->log(LogEvent("ERROR", "UNIT", "Cannot move: terrain is not passable for " + unit->getType()));
        return;
    }

    unitManager_->moveUnit(unitId, x, y);

    if (auto obj = getObjectAt(x, y)) {
        if (logger_) {
            logger_->log(LogEvent("INFO", "ENV", "Unit " + std::to_string(unitId) + " stepped on a neutral object!"));
        }
        obj->interact(*unit);
        if (obj->isUsed() || obj->getCharges() <= 0) {
            objects_[y][x] = nullptr;
        }
    }
}

void GameMediator::spawnObject(const std::string& type, int x, int y) {
    if (isCellBlocked(x, y, terrainMap_, base_, buildingManager_, unitManager_, getObjectAt(x, y), false)) {
        if (logger_) logger_->log(LogEvent("ERROR", "ENV", "Cannot spawn object: cell is invalid or occupied"));
        return;
    }

    std::shared_ptr<NeutralObject> obj;
    if (type == "chest") obj = std::make_shared<TreasureChest>(logger_);
    else if (type == "trap_damage") obj = std::make_shared<Trap>(logger_, "damage");
    else if (type == "trap_poison") obj = std::make_shared<Trap>(logger_, "poison");
    else if (type == "trap_stun") obj = std::make_shared<Trap>(logger_, "stun");
    else if (type == "altar") obj = std::make_shared<Altar>(logger_);
    else if (type == "source") obj = std::make_shared<EnergySource>(logger_);
    else {
        if (logger_) logger_->log(LogEvent("ERROR", "ENV", "Unknown object type: " + type));
        return;
    }

    if (objects_.size() <= static_cast<size_t>(y)) objects_.resize(y + 1);
    if (objects_[y].size() <= static_cast<size_t>(x)) objects_[y].resize(x + 1);

    objects_[y][x] = obj;
    if (logger_) {
        logger_->log(LogEvent("INFO", "ENV", "Spawned " + type + " at (" + std::to_string(x) + "," + std::to_string(y) + ")"));
    }
}

std::shared_ptr<NeutralObject> GameMediator::getObjectAt(int x, int y) const {
    if (!terrainMap_ || !terrainMap_->inBounds(x, y)) return nullptr;
    if (y < 0 || x < 0 || static_cast<size_t>(y) >= objects_.size() || static_cast<size_t>(x) >= objects_[y].size()) {
        return nullptr;
    }
    return objects_[y][x];
}

void GameMediator::clearObjects() {
    objects_.clear();
}

std::vector<NeutralObjectData> GameMediator::getAllObjectsData() const {
    std::vector<NeutralObjectData> result;
    for (size_t y = 0; y < objects_.size(); ++y) {
        for (size_t x = 0; x < objects_[y].size(); ++x) {
            if (objects_[y][x]) {
                NeutralObjectData data;
                data.type = objects_[y][x]->getTypeName();
                data.x = static_cast<int>(x);
                data.y = static_cast<int>(y);
                data.isUsed = objects_[y][x]->isUsed();
                data.charges = objects_[y][x]->getCharges();
                result.push_back(data);
            }
        }
    }
    return result;
}

void GameMediator::attack(int attackerId, int targetId) {
    if (attackerId == targetId) {
        if (logger_) logger_->log(LogEvent("ERROR", "COMBAT", "Unit cannot attack itself"));
        return;
    }

    auto attacker = unitManager_->getUnitById(attackerId);
    auto target = unitManager_->getUnitById(targetId);

    if (!attacker || !target) {
        if (logger_) logger_->log(LogEvent("ERROR", "COMBAT", "Attacker or target not found"));
        return;
    }
    if (rules_ && rules_->isEnemyUnit(attackerId)) {
        if (logger_) logger_->log(LogEvent("ERROR", "COMBAT", "Cannot command enemy unit ID " + std::to_string(attackerId)));
        return;
    }
    if (!canPlayerControlUnit(playerCount_, currentPlayer_, attackerId)) {
        if (logger_) {
            logger_->log(LogEvent("ERROR", "PVP",
                "Player " + std::to_string(currentPlayer_ + 1) +
                " cannot command Unit ID " + std::to_string(attackerId) +
                " (belongs to Player " + std::to_string(2 - currentPlayer_) + ")"));
        }
        return;
    }
    if (attacker->isStunned()) {
        if (logger_) logger_->log(LogEvent("ERROR", "COMBAT", "Attacker is stunned"));
        return;
    }
    if (attacker->hasActed()) {
        if (logger_) logger_->log(LogEvent("ERROR", "COMBAT", "Attacker has already acted this turn"));
        return;
    }

    bool isNight = (timeManager_.getTime() == TimeOfDay::Night);

    int dist = (std::max)(std::abs(attacker->getPosition().x - target->getPosition().x),
        std::abs(attacker->getPosition().y - target->getPosition().y));

    int range = 1;
    if (attacker->getType() == "Archer" || attacker->getType() == "Mage") {
        range = isNight ? 2 : 3;
    }

    if (dist > range) {
        if (logger_) {
            std::string reason = "Target is out of range (dist=" + std::to_string(dist) +
                ", max range=" + std::to_string(range) +
                ", attacker at (" + std::to_string(attacker->getPosition().x) + "," + std::to_string(attacker->getPosition().y) + ")" +
                ", target at (" + std::to_string(target->getPosition().x) + "," + std::to_string(target->getPosition().y) + "))";
            logger_->log(LogEvent("ERROR", "COMBAT", reason));
        }
        return;
    }

    int originalAtk = attacker->getDamageValue();

    if (isNight && attacker->getType() == "Scout") {
        attacker->setAttack(originalAtk + 5);
        if (logger_) logger_->log(LogEvent("INFO", "COMBAT", "Night ambush! Scout gains +5 ATK"));
    }

    double coverBonus = 0.0;
    if (terrainMap_) {
        auto targetTerrain = terrainMap_->getTerrainAt(target->getPosition().x, target->getPosition().y);
        if (targetTerrain && target->getInfo()) {
            coverBonus = targetTerrain->getDefenseBonus(target->getInfo()->type);
        }
    }

    int actualDmg = combatSystem_->resolveCombat(*attacker, *target, coverBonus);

    if (isNight && attacker->getType() == "Scout") {
        attacker->setAttack(originalAtk);
    }

    attacker->setActed(true);
    notifyCombatResolved(attackerId, targetId, actualDmg);

    if (!target->isAlive()) {
        unitManager_->removeUnit(targetId);
        base_->removeUnit(targetId);
    }
}

void GameMediator::collectResource(int unitId, int x, int y) {
    auto unit = unitManager_->getUnitById(unitId);
    if (!unit) {
        if (logger_) logger_->log(LogEvent("ERROR", "UNIT", "Unit not found"));
        return;
    }
    if (unit->isStunned() || unit->hasActed()) {
        if (logger_) logger_->log(LogEvent("ERROR", "UNIT", "Unit cannot act right now"));
        return;
    }
    if (!terrainMap_ || !terrainMap_->inBounds(x, y)) {
        if (logger_) logger_->log(LogEvent("ERROR", "UNIT", "Coordinates out of bounds"));
        return;
    }

    int dist = (std::max)(std::abs(unit->getPosition().x - x), std::abs(unit->getPosition().y - y));
    if (dist > 1) {
        if (logger_) logger_->log(LogEvent("ERROR", "UNIT", "Resource is too far away"));
        return;
    }

    if (auto obj = getObjectAt(x, y)) {
        obj->interact(*unit);
        unit->setActed(true);
        if (obj->isUsed() || obj->getCharges() <= 0) {
            objects_[y][x] = nullptr;
        }
        if (logger_) {
            logger_->log(LogEvent("INFO", "UNIT", "Unit " + std::to_string(unitId) + " gathered from neutral object"));
        }
        return;
    }

    auto terrain = terrainMap_->getTerrainAt(x, y);
    char sym = terrain->getSymbol();

    Resources loot;
    if (sym == '^') loot = Resources(10, 0, 0);
    else if (sym == 'M') loot = Resources(0, 5, 0);
    else {
        if (logger_) logger_->log(LogEvent("ERROR", "UNIT", "Cannot gather from this terrain"));
        return;
    }

    unit->addResources(loot);
    base_->addResources(loot);
    unit->setActed(true);

    if (logger_) {
        logger_->log(LogEvent("INFO", "UNIT", "Unit " + std::to_string(unitId) + " gathered resources from terrain"));
    }
}

void GameMediator::heal(int unitId, int targetId) {
    auto unit = unitManager_->getUnitById(unitId);
    auto target = unitManager_->getUnitById(targetId);

    if (!unit || !target) {
        if (logger_) logger_->log(LogEvent("ERROR", "UNIT", "Healer or target not found"));
        return;
    }
    if (unit->getType() != "Medic") {
        if (logger_) logger_->log(LogEvent("ERROR", "UNIT", "Only Medic can heal"));
        return;
    }
    if (!canPlayerControlUnit(playerCount_, currentPlayer_, unitId)) {
        if (logger_) {
            logger_->log(LogEvent("ERROR", "PVP",
                "Player " + std::to_string(currentPlayer_ + 1) +
                " cannot command Medic ID " + std::to_string(unitId)));
        }
        return;
    }
    if (unit->isStunned() || unit->hasActed()) {
        if (logger_) logger_->log(LogEvent("ERROR", "UNIT", "Medic cannot act right now"));
        return;
    }
    int dist = (std::max)(std::abs(unit->getPosition().x - target->getPosition().x),
        std::abs(unit->getPosition().y - target->getPosition().y));
    if (dist > 2) {
        if (logger_) logger_->log(LogEvent("ERROR", "UNIT", "Target is too far to heal"));
        return;
    }
    target->heal(30);
    unit->setActed(true);
}

void GameMediator::buildBuilding(const std::string& type, int x, int y) {
    if (isCellBlocked(x, y, terrainMap_, base_, buildingManager_, unitManager_, getObjectAt(x, y), false)) {
        if (logger_) logger_->log(LogEvent("ERROR", "BASE", "Cannot build: cell is invalid or occupied"));
        return;
    }
    auto terrain = terrainMap_->getTerrainAt(x, y);
    if (terrain->getSymbol() == 'M') {
        if (logger_) logger_->log(LogEvent("ERROR", "BASE", "Cannot build: terrain is not suitable for building"));
        return;
    }
    auto b = buildingManager_->buildBuilding(type, x, y);
    if (b) {
        base_->addBuilding(b);
    }
}

void GameMediator::distributeResources(const std::string& from, const std::string& to, int amount) {
    if (!base_ || amount <= 0) {
        if (logger_) logger_->log(LogEvent("ERROR", "BASE", "Invalid resource amount"));
        return;
    }
    Resources current = base_->getResources();
    Resources cost;
    if (from == "wood") {
        if (current.getWood() < amount) {
            if (logger_) logger_->log(LogEvent("ERROR", "BASE", "Not enough wood"));
            return;
        }
        cost = Resources(amount, 0, 0);
    }
    else if (from == "metal") {
        if (current.getMetal() < amount) {
            if (logger_) logger_->log(LogEvent("ERROR", "BASE", "Not enough metal"));
            return;
        }
        cost = Resources(0, amount, 0);
    }
    else if (from == "energy") {
        if (current.getEnergy() < amount) {
            if (logger_) logger_->log(LogEvent("ERROR", "BASE", "Not enough energy"));
            return;
        }
        cost = Resources(0, 0, amount);
    }
    else {
        if (logger_) logger_->log(LogEvent("ERROR", "BASE", "Unknown resource type"));
        return;
    }
    if (base_->spendResources(cost)) {
        if (logger_) {
            logger_->log(LogEvent("INFO", "BASE", "Distributed " + std::to_string(amount) + " " + from + " to " + to));
        }
        notifyResourceCollected(0, amount);
    }
}

void GameMediator::produceUnit(int buildingId, UnitType type) {
    auto b = buildingManager_->getBuildingById(buildingId);
    if (!b) {
        if (logger_) logger_->log(LogEvent("ERROR", "BASE", "Building not found"));
        return;
    }
    if (b->getBuildProgress() < 100) {
        if (logger_) logger_->log(LogEvent("ERROR", "BASE", "Building is not completed yet"));
        return;
    }

    std::string bType = b->getType();
    if (type == UnitType::Medic) {
        if (bType != "Hospital" && bType != "Barracks") {
            if (logger_) logger_->log(LogEvent("ERROR", "BASE", "Medic can only be produced in Hospital or Barracks"));
            return;
        }
    }
    else if (type == UnitType::Worker) {
        if (bType != "Warehouse" && bType != "Barracks") {
            if (logger_) logger_->log(LogEvent("ERROR", "BASE", "Worker can only be produced in Warehouse or Barracks"));
            return;
        }
    }
    else {
        if (bType != "Barracks") {
            if (logger_) logger_->log(LogEvent("ERROR", "BASE", "Combat units can only be produced in Barracks"));
            return;
        }
    }

    const int dx[8] = { 0, 1, 0, -1, 1, 1, -1, -1 };
    const int dy[8] = { -1, 0, 1, 0, -1, 1, 1, -1 };
    for (int i = 0; i < 8; ++i) {
        int nx = b->getX() + dx[i];
        int ny = b->getY() + dy[i];
        if (!isCellBlocked(nx, ny, terrainMap_, base_, buildingManager_, unitManager_, getObjectAt(nx, ny), false) &&
            terrainMap_->getTerrainAt(nx, ny)->isPassable(type)) {
            buildingManager_->produceUnit(buildingId, type);
            createUnit(type, nx, ny);
            return;
        }
    }
    if (logger_) logger_->log(LogEvent("ERROR", "BASE", "No free space around building to spawn unit"));
}

void GameMediator::research(const std::string& techId) {
    if (!hasCompletedLaboratory(buildingManager_)) {
        if (logger_) {
            logger_->log(LogEvent("ERROR", "RESEARCH", "Requires a completed Laboratory to start research"));
        }
        return;
    }
    researchManager_.startResearch(techId);
}

void GameMediator::endTurn() {
    timeManager_.nextTurn();
    buildingManager_->updateAll();

    int energyGain = 0;
    int woodGain = 0;
    int metalGain = 0;
    int healedUnitsCount = 0;

    for (const auto& b : buildingManager_->getAllBuildings()) {
        if (b->getBuildProgress() < 100) continue;

        std::string bType = b->getType();
        if (bType == "PowerPlant") {
            energyGain += 15;
        }
        else if (bType == "Warehouse") {
            woodGain += 5;
            metalGain += 5;
        }
        else if (bType == "Hospital") {
            for (const auto& u : unitManager_->getAllUnits()) {
                if (u->isAlive() && u->getHealth() < u->getMaxHealth()) {
                    int dist = (std::max)(std::abs(u->getPosition().x - b->getX()),
                        std::abs(u->getPosition().y - b->getY()));
                    if (dist <= 2) {
                        u->heal(15);
                        healedUnitsCount++;
                    }
                }
            }
        }
    }

    if (base_ && (energyGain > 0 || woodGain > 0 || metalGain > 0)) {
        base_->addResources(Resources(woodGain, metalGain, energyGain));
        if (logger_) {
            logger_->log(LogEvent("INFO", "BASE",
                "Buildings generated: +" + std::to_string(woodGain) + " Wood, +" +
                std::to_string(metalGain) + " Metal, +" + std::to_string(energyGain) + " Energy"));
        }
    }

    if (healedUnitsCount > 0 && logger_) {
        logger_->log(LogEvent("INFO", "BASE",
            "Hospital healed " + std::to_string(healedUnitsCount) + " nearby unit(s)"));
    }

    std::string completedTech;
    if (hasCompletedLaboratory(buildingManager_)) {
        completedTech = researchManager_.update();
    }
    else if (researchManager_.getCurrentResearch() != "None") {
        if (logger_) {
            logger_->log(LogEvent("WARNING", "RESEARCH", "Research paused: no completed Laboratory available"));
        }
    }

    if (!completedTech.empty()) {
        if (completedTech == "armor") {
            for (auto& u : unitManager_->getAllUnits()) {
                u->setArmor(u->getArmorValue() + 2);
            }
        }
        else if (completedTech == "attack") {
            for (auto& u : unitManager_->getAllUnits()) {
                u->setAttack(u->getDamageValue() + 5);
            }
        }
        else if (completedTech == "health") {
            for (auto& u : unitManager_->getAllUnits()) {
                u->setHealth(u->getHealth() + 20, u->getMaxHealth() + 20);
            }
        }
        else if (completedTech == "capacity" && base_) {
            base_->setMaxUnits(base_->getMaxUnits() + 10);
        }
    }

    auto unitsCopy = unitManager_->getAllUnits();
    for (auto& unit : unitsCopy) {
        unit->updateStatus();
        if (!unit->isAlive()) {
            unitManager_->removeUnit(unit->getId());
            base_->removeUnit(unit->getId());
        }
    }
    if (logger_) {
        logger_->log(LogEvent("INFO", "GAME", "Turn " + std::to_string(timeManager_.getTurn()) + " started. Time: " + timeManager_.getTimeString()));
    }
}

void GameMediator::notifyUnitCreated(int unitId) {
    if (logger_) logger_->log(LogEvent("INFO", "MEDIATOR", "Unit created: " + std::to_string(unitId)));
}

void GameMediator::notifyCombatResolved(int attackerId, int targetId, int damage) {
    if (logger_) {
        logger_->log(LogEvent("INFO", "MEDIATOR", "Combat: " + std::to_string(attackerId) + " -> " + std::to_string(targetId) + " (" + std::to_string(damage) + " dmg)"));
    }
}

void GameMediator::notifyResourceCollected(int unitId, int amount) {
    if (logger_) {
        logger_->log(LogEvent("INFO", "MEDIATOR", "Resources updated by " + std::to_string(amount)));
    }
}

void GameMediator::saveGame(const std::string& filename) {
    if (auto facade = facade_.lock()) {
        try {
            GameSaver::save(*facade, filename);
            if (logger_) {
                logger_->log(LogEvent("INFO", "SAVE", "Game saved to " + filename));
            }
        }
        catch (const std::exception& e) {
            if (logger_) {
                logger_->log(LogEvent("ERROR", "SAVE", std::string("Save failed: ") + e.what()));
            }
        }
    }
}

void GameMediator::loadGame(const std::string& filename) {
    if (auto facade = facade_.lock()) {
        try {
            GameMemento memento = GameLoader::load(filename);
            facade->restore(memento);
            if (logger_) {
                logger_->log(LogEvent("INFO", "SAVE", "Game loaded from " + filename));
            }
        }
        catch (const std::exception& e) {
            if (logger_) {
                logger_->log(LogEvent("ERROR", "SAVE", std::string("Load failed: ") + e.what()));
            }
        }
    }
}

void GameMediator::getStats() const {
    std::cout << "\n" << Color::YELLOW << "====================================================================\n"
        << "                         GAME STATISTICS                            \n"
        << "====================================================================" << Color::RESET << "\n";

    std::cout << "\n" << Color::YELLOW << "[1] BASE & WORLD STATUS" << Color::RESET << "\n";
    std::cout << "  " << Color::WHITE << "Time & Turn: " << Color::RESET
        << "Day " << timeManager_.getDay() << " (" << timeManager_.getTimeString() << ")"
        << " | Turn " << timeManager_.getTurn() << "\n";

    if (base_) {
        int hp = base_->getHealth();
        std::string hpColor = (hp <= 250) ? Color::RED : ((hp <= 500) ? Color::YELLOW : Color::LIGHT_GREEN);
        std::cout << "  " << Color::WHITE << "Base Core:   " << Color::RESET
            << "HP: " << hpColor << hp << Color::RESET
            << " | Defense: " << Color::CYAN << base_->getDefenseLevel() << Color::RESET
            << " | Units: " << Color::LIGHT_GREEN << base_->getUnitCount() << "/" << base_->getMaxUnits() << Color::RESET << "\n";

        std::cout << "  " << Color::WHITE << "Resources:   " << Color::RESET
            << Color::LIGHT_YELLOW << "Wood: " << base_->getResources().getWood() << Color::RESET << " | "
            << Color::GRAY << "Metal: " << base_->getResources().getMetal() << Color::RESET << " | "
            << Color::LIGHT_CYAN << "Energy: " << base_->getResources().getEnergy() << Color::RESET << "\n";
    }

    std::vector<std::shared_ptr<Unit>> playerUnits;
    std::vector<std::shared_ptr<Unit>> enemyUnits;

    if (unitManager_) {
        for (const auto& u : unitManager_->getAllUnits()) {
            if (!u) continue;
            if (rules_ && rules_->isEnemyUnit(u->getId())) {
                enemyUnits.push_back(u);
            }
            else {
                playerUnits.push_back(u);
            }
        }
    }

    auto printUnitRow = [](const std::shared_ptr<Unit>& u, bool isEnemy) {
        std::string statusStr = "Ready";
        std::string statusColor = Color::LIGHT_GREEN;
        if (u->isStunned()) {
            statusStr = "STUNNED";
            statusColor = Color::RED;
        }
        else if (u->hasMoved() && u->hasActed()) {
            statusStr = "Done";
            statusColor = Color::GRAY;
        }
        else if (u->hasMoved() || u->hasActed()) {
            statusStr = "Partial";
            statusColor = Color::YELLOW;
        }

        std::string hpStr = std::to_string(u->getHealth()) + "/" + std::to_string(u->getMaxHealth());
        std::string posStr = "(" + std::to_string(u->getPosition().x) + "," + std::to_string(u->getPosition().y) + ")";

        std::string tag = isEnemy
            ? (Color::RED + std::string("[ENEMY]    ") + Color::RESET)
            : (Color::LIGHT_GREEN + std::string("[YOUR UNIT]") + Color::RESET);

        std::cout << "  " << tag << " "
            << Color::CYAN << "ID " << std::left << std::setw(3) << u->getId() << Color::RESET
            << std::left << std::setw(12) << u->getType()
            << " | HP: " << Color::LIGHT_GREEN << std::left << std::setw(8) << hpStr << Color::RESET
            << " | ATK: " << std::left << std::setw(3) << u->getDamageValue()
            << " DEF: " << std::left << std::setw(3) << u->getArmorValue()
            << " | Pos: " << std::left << std::setw(8) << posStr
            << " | " << statusColor << statusStr << Color::RESET << "\n";
        };

    std::cout << "\n" << Color::YELLOW << "[2] YOUR UNITS (" << playerUnits.size() << ")" << Color::RESET << "\n";
    if (playerUnits.empty()) {
        std::cout << "  " << Color::GRAY << "No active units." << Color::RESET << "\n";
    }
    else {
        for (const auto& u : playerUnits) {
            printUnitRow(u, false);
        }
    }

    std::cout << "\n" << Color::YELLOW << "[3] ENEMY / NEUTRAL UNITS (" << enemyUnits.size() << ")" << Color::RESET << "\n";
    if (enemyUnits.empty()) {
        std::cout << "  " << Color::GRAY << "No enemies on the map." << Color::RESET << "\n";
    }
    else {
        for (const auto& u : enemyUnits) {
            printUnitRow(u, true);
        }
    }

    std::cout << "\n" << Color::YELLOW << "[4] BUILDINGS (" << (buildingManager_ ? buildingManager_->getAllBuildings().size() : 0) << ")" << Color::RESET << "\n";
    if (!buildingManager_ || buildingManager_->getAllBuildings().empty()) {
        std::cout << "  " << Color::GRAY << "No buildings constructed." << Color::RESET << "\n";
    }
    else {
        for (const auto& b : buildingManager_->getAllBuildings()) {
            int prog = b->getBuildProgress();
            std::string progColor = (prog >= 100) ? Color::LIGHT_GREEN : Color::YELLOW;
            std::string posStr = "(" + std::to_string(b->getX()) + "," + std::to_string(b->getY()) + ")";

            std::cout << "  " << Color::MAGENTA << "ID " << std::left << std::setw(3) << b->getId() << Color::RESET
                << std::left << std::setw(12) << b->getType()
                << " | HP: " << std::left << std::setw(5) << b->getHealth()
                << " | Build: " << progColor << std::left << std::setw(4) << (std::to_string(prog) + "%") << Color::RESET
                << " | Pos: " << posStr << "\n";
        }
    }

    std::cout << "\n" << Color::YELLOW << "[5] TECHNOLOGIES" << Color::RESET << "\n";
    for (const auto& [name, desc] : ResearchManager::getAvailableTechs()) {
        std::string status = "[AVAILABLE]";
        std::string col = Color::GRAY;

        if (researchManager_.hasTech(name)) {
            status = "[COMPLETED]";
            col = Color::LIGHT_GREEN;
        }
        else if (researchManager_.getCurrentResearch() == name) {
            status = "[" + std::to_string(researchManager_.getProgress()) + "%]";
            col = Color::YELLOW;
        }

        std::cout << "  " << col << std::left << std::setw(13) << status << Color::RESET
            << Color::LIGHT_YELLOW << std::left << std::setw(10) << name << Color::RESET
            << " - " << desc << "\n";
    }

    std::cout << Color::YELLOW << "====================================================================" << Color::RESET << "\n\n";
}