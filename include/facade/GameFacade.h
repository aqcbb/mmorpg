#pragma once
#include <memory>
#include <string>
#include "units/UnitType.h"
#include "command/CommandHistory.h"
#include "handler/Handler.h"
#include "logging/LoggingProxy.h"
#include "save/GameMemento.h"

class GameMediator;
class Command;

class GameFacade : public std::enable_shared_from_this<GameFacade> {
private:
	std::shared_ptr<GameMediator> mediator_;
    std::shared_ptr<LoggingProxy> logger_;
    std::shared_ptr<Handler> handlerChain_;
    CommandHistory history_;

public:
	explicit GameFacade(std::shared_ptr<GameMediator> mediator, std::shared_ptr<LoggingProxy> logger);

    void init();

    void createUnit(UnitType type, int x, int y);
    void moveUnit(int unitId, int x, int y);
    void attack(int attackerId, int targetId);
    void collectResource(int unitId, int x, int y);
    void heal(int unitId, int targetId);
    void buildBuilding(const std::string& type, int x, int y);
    void research(const std::string& techId);
    void distributeResources(const std::string& from, const std::string& to, int amount);
    void produceUnit(int buildingId, UnitType type);
    void getStats() const;
    void showHelp();
    void spawnObject(const std::string& type, int x, int y);
    void endTurn();

    void executeCommand(std::shared_ptr<Command> cmd);
    void undoLastCommand() {
        history_.undo();
    }
	void processInput(const std::string& input);

    void renderMap() const;

    GameMemento createMemento() const;
    void restore(const GameMemento& memento);

    std::shared_ptr<LoggingProxy> getLogger() const { return logger_; }
    std::shared_ptr<GameMediator> getMediator() const { return mediator_; }

    void saveGame(const std::string& filename);
    void loadGame(const std::string& filename);

    void execute(std::shared_ptr<Command> cmd);
};