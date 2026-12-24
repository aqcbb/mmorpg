#pragma once
#include <memory>
#include <string>
#include "units/UnitType.h"
#include "manager/TimeManager.h"
#include "manager/ResearchManager.h"
#include "terrain/TerrainMap.h"
#include "logging/ILogger.h"
#include "neutral/NeutralObject.h"
#include "save/MementoData.h"
#include "facade/GameFacade.h"
#include "game/IGameRules.h"

class Base;
class UnitManager;
class BuildingManager;
class ResourceSystem;
class CombatSystem;

class GameMediator {
private:
    std::shared_ptr<ILogger> logger_;

    std::shared_ptr<Base> base_;
    std::shared_ptr<UnitManager> unitManager_;
    std::shared_ptr<BuildingManager> buildingManager_;
    std::shared_ptr<ResourceSystem> resourceSystem_;
    std::shared_ptr<CombatSystem> combatSystem_;

    std::vector<std::vector<std::shared_ptr<NeutralObject>>> objects_;

    std::shared_ptr<TerrainMap> terrainMap_;

    TimeManager timeManager_;
    ResearchManager researchManager_;

    std::weak_ptr<GameFacade> facade_;

    const IGameRules* rules_ = nullptr;
    int playerCount_ = 1;
    int currentPlayer_ = 0;

public:
    GameMediator(std::shared_ptr<ILogger> logger);

    void createUnit(UnitType type, int x, int y);
    void moveUnit(int unitId, int x, int y);
    void attack(int attackerId, int targetId);
    void collectResource(int unitId, int x, int y);
    void heal(int unitId, int targetId);
    void buildBuilding(const std::string& type, int x, int y);
    void distributeResources(const std::string& from, const std::string& to, int amount);
    void produceUnit(int buildingId, UnitType type);
    void getStats() const;
    void spawnObject(const std::string& type, int x, int y);
    std::shared_ptr<Base> getBase() const { return base_; }
    std::vector<NeutralObjectData> getAllObjectsData() const;

    void notifyUnitCreated(int unitId);
    void notifyResourceCollected(int unitId, int amount);
    void notifyCombatResolved(int attackerId, int targetId, int damage);
    void notifyBuildingCompleted(int buildingId);
    void notifyResearchCompleted(const std::string& tech);

    std::shared_ptr<UnitManager> getUnitManager() const { return unitManager_; }
    std::shared_ptr<BuildingManager> getBuildingManager() const { return buildingManager_; }

    std::shared_ptr<NeutralObject> getObjectAt(int x, int y) const;

    std::shared_ptr<TerrainMap> getTerrainMap() const { return terrainMap_; }

    TimeManager& getTimeManager() { return timeManager_; }
    const TimeManager& getTimeManager() const {
        return timeManager_;
    }
    void endTurn();

    ResearchManager& getResearchManager() { return researchManager_; }
    void research(const std::string& techId);

    std::shared_ptr<ILogger> getLogger() const { return logger_; }

    void setFacade(std::weak_ptr<GameFacade> facade) { facade_ = facade; }
    void clearObjects();
    void saveGame(const std::string& filename);
    void loadGame(const std::string& filename);

    void setRules(const IGameRules* rules) { rules_ = rules; }
    const IGameRules* getRules() const { return rules_; }

    void setPlayerContext(int playerCount, int currentPlayer) {
        playerCount_ = playerCount;
        currentPlayer_ = currentPlayer;
    }
    int getPlayerCount() const { return playerCount_; }
    int getCurrentPlayer() const { return currentPlayer_; }

};