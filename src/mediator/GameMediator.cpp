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
#include <iostream>
#include <sstream>

GameMediator::GameMediator(std::shared_ptr<ILogger> logger) : logger_(logger), researchManager_(logger) {
    base_ = std::make_shared<Base>(1000, 50, 5, logger_);

    unitManager_ = std::make_shared<UnitManager>(logger_);
    buildingManager_ = std::make_shared<BuildingManager>(logger_);

    resourceSystem_ = std::make_shared<ResourceSystem>();
    combatSystem_ = std::make_shared<CombatSystem>(logger_);

    terrainMap_ = std::make_shared<TerrainMap>(40, 20, logger_);
    terrainMap_->generateRandomTerrain();
}

void GameMediator::createUnit(UnitType type, int x, int y) {
    if (!terrainMap_ || !terrainMap_->inBounds(x, y)) {
        if (logger_) logger_->log(LogEvent("ERROR", "BASE", "Cannot create unit: out of bounds"));
        return;
    }

    auto terrain = terrainMap_->getTerrainAt(x, y);
    if (!terrain->isPassable(type)) {
        if (logger_) logger_->log(LogEvent("ERROR", "BASE", "Cannot create unit: terrain is not passable for this unit type"));
        return;
    }

    if (auto obj = getObjectAt(x, y)) {
        if (logger_) logger_->log(LogEvent("ERROR", "BASE", "Cannot create unit: a neutral object is already on this cell!"));
        return;
    }

    auto unit = base_->createUnit(type, x, y);
    if (unit) {
        unitManager_->addUnit(unit);
        notifyUnitCreated(unit->getId());
    }
    else {
        if (logger_) logger_->log(LogEvent("ERROR", "BASE", "Failed to create unit (limit reached)"));
    }
}

void GameMediator::moveUnit(int unitId, int x, int y) {
    if (!terrainMap_ || !terrainMap_->inBounds(x, y)) {
        if (logger_) logger_->log(LogEvent("ERROR", "UNIT", "Cannot move unit: out of bounds"));
        return;
    }

    for (const auto& b : buildingManager_->getAllBuildings()) {
        if (b->getX() == x && b->getY() == y) {
            if (logger_) logger_->log(LogEvent("ERROR", "UNIT", "Cannot move unit: building '" + b->getType() + "' is on this cell!"));
            return;
        }
    }

    auto unit = unitManager_->getUnitById(unitId);
    if (!unit) {
        if (logger_) logger_->log(LogEvent("ERROR", "UNIT", "Unit not found"));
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
    if (!terrainMap_ || !terrainMap_->inBounds(x, y)) {
        if (logger_) logger_->log(LogEvent("ERROR", "ENV", "Cannot spawn object: out of bounds"));
        return;
    }

    for (const auto& b : buildingManager_->getAllBuildings()) {
        if (b->getX() == x && b->getY() == y) {
            if (logger_) logger_->log(LogEvent("ERROR", "ENV", "Cannot spawn object: building '" + b->getType() + "' is on this cell!"));
            return;
        }
    }

    if (getObjectAt(x, y)) {
        if (logger_) logger_->log(LogEvent("ERROR", "ENV", "Cannot spawn object: cell is already occupied"));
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

    if (objects_.size() <= y) objects_.resize(y + 1);
    if (objects_[y].size() <= x) objects_[y].resize(x + 1);

    objects_[y][x] = obj;
    if (logger_) logger_->log(LogEvent("INFO", "ENV", "Spawned " + type + " at (" + std::to_string(x) + "," + std::to_string(y) + ")"));
}

std::shared_ptr<NeutralObject> GameMediator::getObjectAt(int x, int y) const {
    if (!terrainMap_ || !terrainMap_->inBounds(x, y)) return nullptr;

    if (y >= objects_.size() || x >= objects_[y].size()) return nullptr;

    return objects_[y][x];
}

void GameMediator::attack(int attackerId, int targetId) {
    auto attacker = unitManager_->getUnitById(attackerId);
    auto target = unitManager_->getUnitById(targetId);

    if (attacker && target) {
        int dmg = combatSystem_->calculateDamage(*attacker, *target);
        combatSystem_->resolveCombat(*attacker, *target);
        notifyCombatResolved(attackerId, targetId, dmg);
        if (!target->isAlive()) {
            unitManager_->removeUnit(targetId);
            base_->removeUnit(targetId);
        }
    }
    else {
        if (logger_) logger_->log(LogEvent("ERROR", "COMBAT", "Attacker or target not found"));
    }
}

void GameMediator::collectResource(int unitId, int x, int y) {
    auto unit = unitManager_->getUnitById(unitId);
    if (!unit) {
        if (logger_) logger_->log(LogEvent("ERROR", "UNIT", "Unit not found"));
        return;
    }

    if (auto obj = getObjectAt(x, y)) {
        obj->interact(*unit);
        if (logger_) logger_->log(LogEvent("INFO", "UNIT", "Unit " + std::to_string(unitId) + " gathered from neutral object"));
        return;
    }

    auto terrain = terrainMap_->getTerrainAt(x, y);
    char sym = terrain->getSymbol();

    Resources loot;
    if (sym == '^') {
        loot = Resources(10, 0, 0);
    }
    else if (sym == 'M') {
        loot = Resources(0, 5, 0);
    }
    else {
        if (logger_) logger_->log(LogEvent("ERROR", "UNIT", "Cannot gather from this terrain"));
        return;
    }

    unit->addResources(loot);
    base_->addResources(loot);

    if (logger_) {
        logger_->log(LogEvent("INFO", "UNIT", "Unit " + std::to_string(unitId) + " gathered resources from terrain"));
    }
}

void GameMediator::heal(int unitId, int targetId) {
    auto unit = unitManager_->getUnitById(unitId);
    auto target = unitManager_->getUnitById(targetId);
    if (unit && target) {
        target->heal(30);
    }
    else {
        if (logger_) logger_->log(LogEvent("ERROR", "UNIT", "Healer or target not found"));
    }
}

void GameMediator::buildBuilding(const std::string& type, int x, int y) {
    if (!terrainMap_ || !terrainMap_->inBounds(x, y)) {
        if (logger_) logger_->log(LogEvent("ERROR", "BASE", "Cannot build: out of bounds"));
        return;
    }

    auto terrain = terrainMap_->getTerrainAt(x, y);
    if (terrain->getSymbol() == 'M') {
        if (logger_) logger_->log(LogEvent("ERROR", "BASE", "Cannot build: terrain is not suitable for building"));
        return;
    }

    if (getObjectAt(x, y)) {
        if (logger_) logger_->log(LogEvent("ERROR", "BASE", "Cannot build: object is on this cell!"));
        return;
    }

    auto b = buildingManager_->buildBuilding(type, x, y);
    if (b) {
        base_->addBuilding(b);
    }
}

void GameMediator::distributeResources(const std::string& from, const std::string& to, int amount) {
    if (!base_) return;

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
        if (logger_) logger_->log(LogEvent("INFO", "BASE", "Distributed " + std::to_string(amount) + " " + from + " to " + to));
        notifyResourceCollected(0, amount);
    }
}

std::vector<NeutralObjectData> GameMediator::getAllObjectsData() const {
    std::vector<NeutralObjectData> result;
    for (int y = 0; y < objects_.size(); ++y) {
        for (int x = 0; x < objects_[y].size(); ++x) {
            if (objects_[y][x]) {
                NeutralObjectData data;
                data.type = objects_[y][x]->getTypeName();
                data.x = x;
                data.y = y;
                data.isUsed = objects_[y][x]->isUsed();
                data.charges = objects_[y][x]->getCharges();
                result.push_back(data);
            }
        }
    }
    return result;
}

void GameMediator::produceUnit(int buildingId, UnitType type) {
    buildingManager_->produceUnit(buildingId, type);
}

void GameMediator::getStats() const {
    std::ostringstream oss;

    oss << "\t[GAME STATS]\n";

    oss << "1. UNITS\n";
    for (const auto& u : unitManager_->getAllUnits()) {
        oss << "ID: " << u->getId() << " | " << u->getType() << " | HP: " << u->getHealth() << " | Status: ";

        if (u->isStunned()) {
            oss << "[STUNNED]";
        }
        else if (u->isPoisoned()) { 
            oss << "[POISONED]";
        }
        else {
            oss << "[OK]";
        }
        
        oss << "\n";
    }

    oss << "2. BUILDINGS\n";
    for (const auto& b : buildingManager_->getAllBuildings()) {
        oss << "ID: " << b->getId() << " | " << b->getType() << " | Progress: ";
        if (b->getBuildProgress() < 100) oss << b->getBuildProgress() << "%\n";
        else oss << "COMPLETED\n";
    }

    oss << "3. RESOURCES\n";
    oss << "Wood: " << base_->getResources().getWood()
        << " | Metal: " << base_->getResources().getMetal()
        << " | Energy: " << base_->getResources().getEnergy() << "\n";

    oss << "4. RESEARCH\n";
    if (researchManager_.getCurrentResearch() != "None") { 
        oss << researchManager_.getCurrentResearch() << ": " << researchManager_.getProgress() << "%\n";
    }
    else {
        oss << "None\n";
    }

    oss << "Completed: ";
    for (const auto& t : researchManager_.getCompletedTechs()) {
        oss << t << ", ";
    }
    oss << "\n";

    oss << "5. NEUTRAL OBJECTS\n";
    bool anyObjects = false;
    for (int y = 0; y < objects_.size(); ++y) {
        for (int x = 0; x < objects_[y].size(); ++x) {
            if (objects_[y][x]) {
                auto obj = objects_[y][x];
                oss << obj->getSymbol() << " at (" << x << "," << y << ")";
                if (obj->isUsed()) {
                    oss << " [USED]\n";
                }
                else {
                    oss << " [Charges: " << obj->getCharges() << "]\n";
                }
                anyObjects = true;
            }
        }
    }
    if (!anyObjects) oss << "None\n";

    std::cout << oss.str();
}

void GameMediator::research(const std::string& techId) {
    researchManager_.startResearch(techId);
}


void GameMediator::endTurn() {
    timeManager_.nextTurn();
    buildingManager_->updateAll();
    researchManager_.update();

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

void GameMediator::clearObjects() {
    for (auto& row : objects_) {
        for (auto& obj : row) {
            obj.reset();
        }
    }
}

void GameMediator::notifyUnitCreated(int unitId) {
    if (logger_) {
        auto unit = unitManager_->getUnitById(unitId);
        if (unit) {
            logger_->log(LogEvent("INFO", "BASE", "Created unit " + unit->getType() + " (ID=" + std::to_string(unitId) + ") at (" + std::to_string(unit->getPosition().x) + "," + std::to_string(unit->getPosition().y) + ")"));
        }
        else {
            logger_->log(LogEvent("INFO", "BASE", "Created unit ID=" + std::to_string(unitId)));
        }
    }
}

void GameMediator::notifyResourceCollected(int unitId, int amount) {
    if (logger_) logger_->log(LogEvent("INFO", "UNIT", "Unit " + std::to_string(unitId) + " collected " + std::to_string(amount) + " resources"));
}

void GameMediator::notifyCombatResolved(int attackerId, int targetId, int damage) {
    if (logger_) logger_->log(LogEvent("INFO", "COMBAT", "Unit " + std::to_string(attackerId) + " attacked Unit " + std::to_string(targetId) + " for " + std::to_string(damage) + " damage"));
}

void GameMediator::notifyBuildingCompleted(int buildingId) {
    std::cout << "[Mediator] Building " << buildingId << " is completed.\n";
}

void GameMediator::notifyResearchCompleted(const std::string& tech) {
    std::cout << "[Mediator] Research " << tech << " completed.\n";
}

void GameMediator::saveGame(const std::string& filename) {
    if (auto f = facade_.lock()) {
        f->saveGame(filename);
    }
}

void GameMediator::loadGame(const std::string& filename) {
    if (auto f = facade_.lock()) {
        f->loadGame(filename);
    }
}