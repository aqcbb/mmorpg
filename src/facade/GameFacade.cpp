#include "core/Colors.h"

#include "facade/GameFacade.h"
#include "mediator/GameMediator.h"
#include "command/Command.h"

#include "terrain/TerrainMap.h"
#include "terrain/types/Plains.h"
#include "terrain/types/Forest.h"
#include "terrain/types/Mountains.h"
#include "terrain/types/Swamp.h"

#include "units/Unit.h"
#include "base/Base.h"
#include "building/Building.h"
#include "manager/UnitManager.h"
#include "manager/BuildingManager.h"

#include "command/commands/CreateUnitCommand.h"
#include "command/commands/MoveUnitCommand.h"
#include "command/commands/AttackCommand.h"
#include "command/commands/CollectResourceCommand.h"
#include "command/commands/HealCommand.h"
#include "command/commands/BuildBuildingCommand.h"
#include "command/commands/ResearchCommand.h"
#include "command/commands/DistributeResourcesCommand.h"
#include "command/commands/ProduceUnitCommand.h"
#include "command/commands/StatsCommand.h"
#include "command/commands/SpawnObjectCommand.h"
#include "command/commands/EndTurnCommand.h"
#include "command/commands/HelpCommand.h"

#include "handler/handlers/CreateHandler.h"
#include "handler/handlers/MoveHandler.h"
#include "handler/handlers/AttackHandler.h"
#include "handler/handlers/CollectHandler.h"
#include "handler/handlers/HealHandler.h"
#include "handler/handlers/BuildHandler.h"
#include "handler/handlers/ResearchHandler.h"
#include "handler/handlers/ProduceHandler.h"
#include "handler/handlers/StatsHandler.h"
#include "handler/handlers/MapHandler.h"
#include "handler/handlers/DistributeHandler.h"
#include "handler/handlers/LoggerHandler.h"
#include "handler/handlers/SpawnObjectHandler.h"
#include "handler/handlers/EndTurnHandler.h"
#include "handler/handlers/UndoHandler.h"
#include "handler/handlers/HelpHandler.h"
#include "handler/handlers/SaveHandler.h"
#include "handler/handlers/LoadHandler.h"

#include "save/GameSaver.h"
#include "save/GameLoader.h"
#include "save/Serialization.h"
#include "save/FileValidator.h"

#include <iostream>
#include <algorithm>

GameFacade::GameFacade(std::shared_ptr<GameMediator> mediator, std::shared_ptr<LoggingProxy> logger)
    : mediator_(mediator), logger_(logger) {}

void GameFacade::init() {
    auto create = std::make_shared<CreateHandler>(shared_from_this());
    auto move = std::make_shared<MoveHandler>(shared_from_this());
    auto attack = std::make_shared<AttackHandler>(shared_from_this());
    auto collect = std::make_shared<CollectHandler>(shared_from_this());
    auto distribute = std::make_shared<DistributeHandler>(shared_from_this());
    auto heal = std::make_shared<HealHandler>(shared_from_this());
    auto build = std::make_shared<BuildHandler>(shared_from_this());
    auto research = std::make_shared<ResearchHandler>(shared_from_this());
    auto produce = std::make_shared<ProduceHandler>(shared_from_this());
    auto stats = std::make_shared<StatsHandler>(shared_from_this());
    auto mapHandler = std::make_shared<MapHandler>(shared_from_this());
    auto loggerHandler = std::make_shared<LoggerHandler>(shared_from_this());
    auto spawnObjectHandler = std::make_shared<SpawnObjectHandler>(shared_from_this());
    auto endTurnHandler = std::make_shared<EndTurnHandler>(shared_from_this());
    auto undoHandler = std::make_shared<UndoHandler>(shared_from_this());
    auto helpHandler = std::make_shared<HelpHandler>(shared_from_this());
    auto saveHandler = std::make_shared<SaveHandler>(shared_from_this());
    auto loadHandler = std::make_shared<LoadHandler>(shared_from_this());

    create->setNext(move);
    move->setNext(attack);
    attack->setNext(collect);
    collect->setNext(distribute);
    distribute->setNext(heal);
    heal->setNext(build);
    build->setNext(spawnObjectHandler);
    spawnObjectHandler->setNext(research);
    research->setNext(produce);
    produce->setNext(stats);
    stats->setNext(mapHandler);
    mapHandler->setNext(endTurnHandler);
    endTurnHandler->setNext(undoHandler);
    undoHandler->setNext(loggerHandler);
    loggerHandler->setNext(helpHandler);
    helpHandler->setNext(saveHandler);
    saveHandler->setNext(loadHandler);
    loadHandler->setNext(nullptr);

    handlerChain_ = create;

    mediator_->setFacade(shared_from_this());
}

void GameFacade::executeCommand(std::shared_ptr<Command> cmd) {
    if (cmd) {
        cmd->execute();
        history_.push(cmd);
    }
}

void GameFacade::processInput(const std::string& input) {
    if (!input.empty()) {
        if (!handlerChain_ || !handlerChain_->handle(input)) {
            std::cout << "[Facade] Unknown command. Type 'help' for available commands.\n";
        }
    }

    if (mediator_) {
        if (const auto* rules = mediator_->getRules()) {
            rules->onActionExecuted(*mediator_, 0);
        }
    }

    if (input != "help" && input != "stats") {
        #ifdef _WIN32
        system("cls");
        #else
        system("clear");
        #endif

        renderMap();
        if (logger_ && logger_->isConsole()) {
            std::cout << Color::YELLOW << "\n(!) RECENT LOGS\n" << Color::RESET;
            for (const auto& log : logger_->getRecentLogs()) {
                std::cout << log << "\n";
            }
        }

        std::cout << Color::YELLOW << "\n[COMMANDS]\n"
            << Color::LIGHT_YELLOW << "help  (show all available commands)\n"
            << "stats (show game statistics)\n"
            << "save <filename> \n"
            << "load <filename>\n"
            << "exit  (quit game)\n\n" << Color::RESET;
    }

    std::cout << "> ";
}

void GameFacade::createUnit(UnitType type, int x, int y) {
    if (mediator_) {
        executeCommand(std::make_shared<CreateUnitCommand>(mediator_, type, x, y));
    }
}

void GameFacade::moveUnit(int unitId, int x, int y) {
    if (mediator_) {
        executeCommand(std::make_shared<MoveUnitCommand>(mediator_, unitId, x, y));
    }
}

void GameFacade::attack(int attackerId, int targetId) {
    if (mediator_) {
        executeCommand(std::make_shared<AttackCommand>(mediator_, attackerId, targetId));
    }
}

void GameFacade::collectResource(int unitId, int x, int y) {
    if (mediator_) {
        executeCommand(std::make_shared<CollectResourceCommand>(mediator_, unitId, x, y));
    }
}

void GameFacade::heal(int unitId, int targetId) {
    if (mediator_) {
        executeCommand(std::make_shared<HealCommand>(mediator_, unitId, targetId));
    }
}

void GameFacade::buildBuilding(const std::string& type, int x, int y) {
    if (mediator_) {
        executeCommand(std::make_shared<BuildBuildingCommand>(mediator_, type, x, y));
    }
}

void GameFacade::research(const std::string& techId) {
    if (mediator_) {
        executeCommand(std::make_shared<ResearchCommand>(mediator_, techId));
    }
}

void GameFacade::distributeResources(const std::string& from, const std::string& to, int amount) {
    if (mediator_) {
        executeCommand(std::make_shared<DistributeResourcesCommand>(mediator_, from, to, amount));
    }
}

void GameFacade::produceUnit(int buildingId, UnitType type) {
    if (mediator_) {
        executeCommand(std::make_shared<ProduceUnitCommand>(mediator_, buildingId, type));
    }
}

void GameFacade::getStats() const {
    if (mediator_) {
        mediator_->getStats();
    }
}

void GameFacade::showHelp() {
    if (mediator_) {
        executeCommand(std::make_shared<HelpCommand>(mediator_));
    }
}

void GameFacade::spawnObject(const std::string& type, int x, int y) {
    if (mediator_) {
        executeCommand(std::make_shared<SpawnObjectCommand>(mediator_, type, x, y));
    }
}

void GameFacade::endTurn() {
    if (mediator_) {
        executeCommand(std::make_shared<EndTurnCommand>(mediator_));
        history_.clear();
    }
}

void GameFacade::undoLastCommand() {
    while (!history_.empty()) {
        auto cmd = history_.pop();
        if (cmd && cmd->undo()) {
            return;
        }
    }
    if (logger_) {
        logger_->log(LogEvent("WARNING", "COMMAND", "Nothing to undo"));
    }
}

void GameFacade::renderMap() const {
    if (!mediator_) return;

    auto unitMgr = mediator_->getUnitManager();
    auto bldMgr = mediator_->getBuildingManager();
    auto base = mediator_->getBase();
    auto terrainMgr = mediator_->getTerrainMap();
    auto& timeMgr = mediator_->getTimeManager();

    int width = terrainMgr->getWidth();
    int height = terrainMgr->getHeight();

    struct RGB { int r, g, b; };

    TimeOfDay tod = timeMgr.getTime();

    auto applyLighting = [tod](RGB c) -> RGB {
        if (tod == TimeOfDay::Morning) {
            return { static_cast<int>(c.r * 0.90), static_cast<int>(c.g * 0.95), (std::min)(255, static_cast<int>(c.b * 1.05)) };
        }
        else if (tod == TimeOfDay::Day) {
            return { (std::min)(255, static_cast<int>(c.r * 1.10)), (std::min)(255, static_cast<int>(c.g * 1.08)), static_cast<int>(c.b * 0.95) };
        }
        else if (tod == TimeOfDay::Evening) {
            return { (std::min)(255, static_cast<int>(c.r * 1.15 + 25)), static_cast<int>(c.g * 0.78), static_cast<int>(c.b * 0.65) };
        }
        else {
            return { static_cast<int>(c.r * 0.30), static_cast<int>(c.g * 0.35), (std::min)(255, static_cast<int>(c.b * 0.55 + 25)) };
        }
    };

    std::cout << Color::YELLOW << "Day " << timeMgr.getDay() << Color::LIGHT_YELLOW
        << " (" << timeMgr.getTimeString() << ")" << Color::RESET;

    if (base) {
        int hp = base->getHealth();
        std::string baseColor = Color::GREEN;
        if (hp <= 250) baseColor = Color::RED;
        else if (hp <= 500) baseColor = Color::YELLOW;

        std::cout << Color::YELLOW << "    Base " << Color::LIGHT_YELLOW << "(HP: " << hp
            << " | Wood: " << base->getResources().getWood()
            << " | Metal: " << base->getResources().getMetal()
            << " | Energy: " << base->getResources().getEnergy() << ")" << Color::RESET;
    }

    std::cout << Color::YELLOW << "    Turn " << Color::LIGHT_YELLOW << "(" << timeMgr.getTurn() << ")" << Color::RESET << "\n";

    std::string resName = mediator_->getResearchManager().getCurrentResearch();
    if (resName != "None") {
        std::cout << Color::YELLOW << "(!) Research in progress: " << Color::LIGHT_YELLOW << resName << " "
            << mediator_->getResearchManager().getProgress() << "%" << Color::RESET << '\n';
    }
    std::cout << '\n';

    if (const auto* rules = mediator_->getRules()) {
        const auto& points = rules->getControlPoints();
        if (!points.empty()) {
            std::cout << Color::YELLOW << "Control Points: " << Color::RESET;
            for (size_t i = 0; i < points.size(); ++i) {
                const Point& pos = points[i].getPosition();
                bool cap = points[i].isCaptured();
                int guardId = cap ? -1 : rules->getGuardAtPoint(pos, *mediator_);

                if (cap) {
                    std::cout << Color::LIGHT_GREEN << "#" << (i + 1)
                        << "(" << pos.x << "," << pos.y << ")[CAPTURED]" << Color::RESET;
                }
                else if (guardId != -1) {
                    std::cout << Color::RED << "#" << (i + 1)
                        << "(" << pos.x << "," << pos.y << ")[GUARD ID:" << guardId << "]" << Color::RESET;
                }
                else {
                    std::cout << Color::LIGHT_YELLOW << "#" << (i + 1)
                        << "(" << pos.x << "," << pos.y << ")[OPEN]" << Color::RESET;
                }

                if (i + 1 < points.size()) {
                    std::cout << "  ";
                }
            }
            std::cout << '\n';
        }
    }
    if (const auto* rules = mediator_->getRules()) {
        std::string hudStatus = rules->getHudStatus(*mediator_);
        if (!hudStatus.empty()) {
            std::cout << Color::LIGHT_RED << hudStatus << Color::RESET << '\n';
        }
    }
    if (unitMgr) {
        const auto* activeRules = mediator_->getRules();
        std::vector<std::shared_ptr<Unit>> myUnits;
        for (const auto& u : unitMgr->getAllUnits()) {
            if (u && u->isAlive() && (!activeRules || !activeRules->isEnemyUnit(u->getId()))) {
                myUnits.push_back(u);
            }
        }

        std::cout << Color::CYAN << "Your Units: " << Color::RESET;
        if (myUnits.empty()) {
            std::cout << Color::GRAY << "None" << Color::RESET;
        }
        else {
            for (size_t i = 0; i < myUnits.size(); ++i) {
                const auto& u = myUnits[i];
                bool done = u->hasMoved() && u->hasActed();
                std::string ownerTag = ((u->getId() - 1) % 2 == 0) ? "[P1]" : "[P2]";
                std::cout << (done ? Color::GRAY : Color::LIGHT_GREEN)
                    << ownerTag << " ID:" << u->getId() << " " << u->getType()
                    << "(" << u->getPosition().x << "," << u->getPosition().y << ")"
                    << (done ? "[Done]" : "[Ready]") << Color::RESET;
                if (i + 1 < myUnits.size()) {
                    std::cout << "  ";
                }
            }
        }
        std::cout << '\n';
    }

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {

            if (x == 0 || x == width - 1) {
                if ((y % 5 == 0 && (x == 0 || x == width - 1))) {
                    std::cout << Color::YELLOW << '+' << Color::RESET;
                }
                else {
                    std::cout << Color::YELLOW << '|' << Color::RESET;
                }
                continue;
            }

            if (y == 0 || y == height - 1) {
                if ((x % 5 == 0 && (y == 0 || y == height - 1))) {
                    std::cout << Color::YELLOW << '+' << Color::RESET;
                }
                else {
                    std::cout << Color::YELLOW << '-' << Color::RESET;
                }
                continue;
            }

            auto t = terrainMgr->getTerrainAt(x, y);
            char sym = t->getSymbol();
            
            RGB rawBg = { 34, 95, 42 };
            RGB rawFg = { 75, 165, 85 };

            if (sym == '^') {
                rawBg = { 26, 78, 34 };
                rawFg = { 55, 190, 75 };
            }
            else if (sym == '~') {
                rawBg = { 28, 88, 145 };
                rawFg = { 90, 195, 245 };
            }
            else if (sym == 'M') {
                rawBg = { 75, 80, 88 };
                rawFg = { 185, 190, 200 };
            }

            RGB cellBg = applyLighting(rawBg);
            RGB cellFg = applyLighting(rawFg);
            std::string bgCode = Color::bg(cellBg.r, cellBg.g, cellBg.b);

            if (base && base->contains(x, y)) {
                int bx = base->getX();
                int by = base->getY();
                int r = base->getRadius();
                int hp = base->getHealth();

                RGB flagCol = (hp > 500) ? RGB{ 255, 65, 65 }
                    : (hp > 250) ? RGB{ 255, 200, 50 }
                : RGB{ 160, 50, 50 };

                if (x == bx - r && y == by - r) {
                    std::cout << Color::bg(55, 62, 74)
                        << Color::fg(flagCol.r, flagCol.g, flagCol.b) << "\xE2\x9A\x91"
                        << Color::RESET;
                }
                else if (std::abs(x - bx) == r && std::abs(y - by) == r) {
                    std::cout << Color::bg(55, 62, 74)
                        << Color::fg(115, 125, 145) << "\xE2\x96\x92"
                        << Color::RESET;
                }
                else if (x == bx && y == by - r) {
                    std::cout << Color::bg(45, 50, 60)
                        << Color::fg(110, 120, 138) << "\xE2\x96\x80"
                        << Color::RESET;
                }
                else if (x == bx && y == by) {
                    std::cout << Color::bg(28, 52, 105)
                        << Color::fg(240, 245, 255) << "B"
                        << Color::RESET;
                }
                else if (x == bx && y == by + r) {
                    std::cout << Color::bg(85, 94, 110)
                        << Color::fg(45, 30, 18) << "\xE2\x96\x84"
                        << Color::RESET;
                }
                else {
                    std::cout << Color::bg(78, 86, 102)
                        << Color::fg(135, 145, 165) << "\xE2\x96\x91"
                        << Color::RESET;
                }
                continue;
            }

            if (const auto* rules = mediator_->getRules()) {
                const ControlPoint* cpHere = nullptr;
                for (const auto& cp : rules->getControlPoints()) {
                    if (cp.getPosition().x == x && cp.getPosition().y == y) {
                        cpHere = &cp;
                        break;
                    }
                }

                if (cpHere) {
                    std::cout << bgCode;
                    if (cpHere->isCaptured()) {
                        std::cout << Color::fg(80, 255, 120) << "C" << Color::RESET;
                    }
                    else {
                        std::cout << Color::fg(255, 215, 0) << "P" << Color::RESET;
                    }
                    continue;
                }
            }

            std::shared_ptr<Unit> unitHere = nullptr;
            for (const auto& u : mediator_->getUnitManager()->getAllUnits()) {
                if (u->getPosition().x == x && u->getPosition().y == y) {
                    unitHere = u;
                    break;
                }
            }

            if (unitHere) {
                std::cout << bgCode;
                std::string uCol = Color::fg(245, 245, 250);

                const auto* activeRules = mediator_->getRules();
                if (activeRules && activeRules->isEnemyUnit(unitHere->getId())) {
                    uCol = Color::fg(255, 65, 65);
                }
                else if (unitHere->isStunned() || unitHere->getStatusEffect() == StatusEffect::Poisoned) {
                    uCol = Color::fg(255, 50, 50);
                }
                else if (unitHere->hasMoved() && unitHere->hasActed()) {
                    uCol = Color::fg(135, 140, 150);
                }
                else {
                    std::string type = unitHere->getType();
                    if (type == "Infantry")        uCol = Color::fg(105, 185, 255);
                    else if (type == "Archer")     uCol = Color::fg(145, 245, 130);
                    else if (type == "Mage")       uCol = Color::fg(215, 125, 255);
                    else if (type == "FlyingUnit") uCol = Color::fg(130, 245, 255);
                    else if (type == "Scout")      uCol = Color::fg(95, 225, 185);
                    else if (type == "Tank")       uCol = Color::fg(255, 110, 95);
                    else if (type == "Worker")     uCol = Color::fg(235, 185, 115);
                    else if (type == "Medic")      uCol = Color::fg(255, 255, 255);
                }

                std::cout << uCol << unitHere->getGlyph() << Color::RESET;
                continue;
            }

            std::shared_ptr<Building> bldHere = nullptr;
            for (const auto& b : mediator_->getBuildingManager()->getAllBuildings()) {
                if (b->getX() == x && b->getY() == y) {
                    bldHere = b;
                    break;
                }
            }

            if (bldHere) {
                std::cout << bgCode;
                std::string bCol = (bldHere->getBuildProgress() < 100)
                    ? Color::fg(245, 200, 75)
                    : Color::fg(230, 145, 255); 
                std::cout << bCol << bldHere->getGlyph() << Color::RESET;
                continue;
            }

            if (auto obj = mediator_->getObjectAt(x, y)) {
                std::cout << bgCode;
                std::string oType = obj->getTypeName();
                std::string oCol = Color::fg(255, 220, 80);

                if (oType == "chest")
                    oCol = Color::fg(255, 215, 65);
                else if (oType == "altar")
                    oCol = Color::fg(255, 120, 110);
                else if (oType == "source")
                    oCol = Color::fg(90, 235, 255);
                else
                    oCol = Color::fg(255, 75, 75);

                std::cout << oCol << obj->getGlyph() << Color::RESET;
                continue;
            }
            
            std::cout << bgCode << Color::fg(cellFg.r, cellFg.g, cellFg.b) << sym << Color::RESET;
        }
        std::cout << '\n';
    }
}

GameMemento GameFacade::createMemento() const {
    if (!mediator_) throw std::runtime_error("Mediator is null");

    std::vector<UnitData> unitsData;
    for (const auto& u : mediator_->getUnitManager()->getAllUnits()) {
        UnitData ud;
        ud.id = u->getId();
        ud.type = static_cast<int>(u->getInfo()->type);
        ud.health = u->getHealth();
        ud.maxHealth = u->getMaxHealth();
        ud.attack = u->getDamageValue();
        ud.armor = u->getArmorValue();
        ud.x = u->getPosition().x;
        ud.y = u->getPosition().y;
        ud.currentOrder = u->getOrder().empty() ? "Idle" : u->getOrder();
        ud.actionPoints = u->hasMoved() ? 0 : 1;
        ud.state = static_cast<int>(u->getStatusEffect());
        ud.statusDuration = u->getStatusDuration();
        ud.poisonDamage = u->getPoisonDamage();
        unitsData.push_back(ud);
    }

    BaseData baseData;
    auto base = mediator_->getBase();
    baseData.health = base->getHealth();
    baseData.maxUnits = base->getMaxUnits();
    baseData.defenseLevel = base->getDefenseLevel();
    baseData.currentUnits = base->getUnitCount();
    baseData.wood = base->getResources().getWood();
    baseData.metal = base->getResources().getMetal();
    baseData.energy = base->getResources().getEnergy();

    for (const auto& b : mediator_->getBuildingManager()->getAllBuildings()) {
        BuildingData bd;
        bd.id = b->getId();
        bd.type = b->getType();
        bd.health = b->getHealth();
        bd.x = b->getX();
        bd.y = b->getY();
        bd.buildProgress = b->getBuildProgress();
        bd.level = 1;
        baseData.buildings.push_back(bd);
    }

    MapData mapData;
    auto terrain = mediator_->getTerrainMap();
    mapData.width = terrain->getWidth();
    mapData.height = terrain->getHeight();

    for (int y = 0; y < mapData.height; ++y) {
        std::vector<int> row;
        for (int x = 0; x < mapData.width; ++x) {
            auto t = terrain->getTerrainAt(x, y);
            char sym = t->getSymbol();
            if (sym == '.') row.push_back(0);
            else if (sym == '^') row.push_back(1);
            else if (sym == '~') row.push_back(2);
            else if (sym == 'M') row.push_back(3);
            else row.push_back(0);
        }
        mapData.terrainTypes.push_back(row);
    }

    GameProgressData progress;
    progress.currentResearch = mediator_->getResearchManager().getCurrentResearch();
    progress.researchProgress = mediator_->getResearchManager().getProgress();
    progress.completedTechs = mediator_->getResearchManager().getCompletedTechs();
    progress.turnNumber = mediator_->getTimeManager().getTurn();
    progress.dayNumber = mediator_->getTimeManager().getDay();
    progress.timeOfDay = static_cast<int>(mediator_->getTimeManager().getTime());

    std::vector<NeutralObjectData> objData = mediator_->getAllObjectsData();

    std::string jsonBody = buildSaveJson(unitsData, baseData, mapData, objData, progress);
    std::string realChecksum = FileValidator::checksumToHex(FileValidator::calculateChecksum(jsonBody));

    return GameMemento(unitsData, baseData, mapData, objData, progress, 1, realChecksum);
}

void GameFacade::restore(const GameMemento& memento) {
    if (!mediator_) return;

    logger_->setSilent(true);

    mediator_->getUnitManager()->clear();
    mediator_->getBase()->clearUnits();
    mediator_->getBuildingManager()->clear();
    mediator_->clearObjects();
    history_.clear();

    const BaseData& baseData = memento.getBase();
    auto base = mediator_->getBase();
    base->setHealth(baseData.health);
    base->setMaxUnits(baseData.maxUnits);
    base->setDefenseLevel(baseData.defenseLevel);
    base->setResources(Resources(baseData.wood, baseData.metal, baseData.energy));

    int maxBldId = 0;
    for (const auto& bd : baseData.buildings) {
        auto b = mediator_->getBuildingManager()->buildBuilding(bd.type, bd.x, bd.y);
        if (b) {
            b->setId(bd.id);
            maxBldId = (std::max)(maxBldId, bd.id);
            if (bd.health > 0) b->setHealth(bd.health);
            b->setBuildProgress(bd.buildProgress);
            base->addBuilding(b);
        }
    }

    for (const auto& od : memento.getObjects()) {
        mediator_->spawnObject(od.type, od.x, od.y);
        if (auto obj = mediator_->getObjectAt(od.x, od.y)) {
            obj->setUsed(od.isUsed);
            obj->setCharges(od.charges);
        }
    }

    auto terrain = mediator_->getTerrainMap();
    const auto& mapData = memento.getMap();
    if (!mapData.terrainTypes.empty() && !mapData.terrainTypes[0].empty()) {
        for (int y = 0; y < mapData.height; ++y) {
            for (int x = 0; x < mapData.width; ++x) {
                int type = mapData.terrainTypes[y][x];
                if (type == 0) terrain->setTerrainAt(x, y, std::make_shared<Plains>());
                else if (type == 1) terrain->setTerrainAt(x, y, std::make_shared<Forest>());
                else if (type == 2) terrain->setTerrainAt(x, y, std::make_shared<Swamp>());
                else if (type == 3) terrain->setTerrainAt(x, y, std::make_shared<Mountains>());
            }
        }
    }

    int maxUnitId = 0;
    for (const auto& ud : memento.getUnits()) {
        auto unit = base->createUnitWithId(ud.id, static_cast<UnitType>(ud.type), ud.x, ud.y);
        if (unit) {
            maxUnitId = (std::max)(maxUnitId, ud.id);
            unit->setHealth(ud.health, ud.maxHealth);
            unit->setAttack(ud.attack);
            unit->setArmor(ud.armor);
            unit->setMoved(ud.actionPoints <= 0);
            unit->applyStatus(static_cast<StatusEffect>(ud.state), ud.statusDuration, ud.poisonDamage);
            unit->setOrder(ud.currentOrder);
            mediator_->getUnitManager()->addUnit(unit);
        }
    }
    base->syncNextIds(maxUnitId, maxBldId);

    const GameProgressData& progress = memento.getProgress();
    mediator_->getResearchManager().restoreState(
        progress.currentResearch,
        progress.researchProgress,
        progress.completedTechs
    );
    mediator_->getTimeManager().setTimeState(progress.turnNumber, progress.dayNumber, progress.timeOfDay);

    renderMap();

    logger_->setSilent(false);

    if (logger_) {
        logger_->log(LogEvent("INFO", "SAVE", "Game state restored successfully (Checksum: " + memento.getChecksum() + ")."));
    }
}

void GameFacade::saveGame(const std::string& filename) {
    try {
        GameSaver::save(*this, filename);
        if (logger_) logger_->log(LogEvent("INFO", "SAVE", "Game saved to " + filename));
    }
    catch (const std::exception& e) {
        if (logger_) logger_->log(LogEvent("ERROR", "SAVE", "Failed to save: " + std::string(e.what())));
    }
}

void GameFacade::loadGame(const std::string& filename) {
    try {
        GameMemento memento = GameLoader::load(filename);
        restore(memento);
        if (logger_) logger_->log(LogEvent("INFO", "LOAD", "Game loaded from " + filename));
    }
    catch (const std::exception& e) {
        if (logger_) logger_->log(LogEvent("ERROR", "LOAD", "Failed to load: " + std::string(e.what())));
    }
}

void GameFacade::execute(std::shared_ptr<Command> cmd) {
    executeCommand(cmd);
}