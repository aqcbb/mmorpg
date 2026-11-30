#include "save/GameSaver.h"
#include "facade/GameFacade.h"
#include <fstream>
#include <iostream>
#include <sstream>

void GameSaver::save(GameFacade& facade, const std::string& filename) {
    GameMemento memento = facade.createMemento();

    std::ofstream file(filename);
    if (!file.is_open()) {
        std::cerr << "[GameSaver] Failed to open file: " << filename << "\n";
        return;
    }

    file << "GAME_SAVE_V1\n";
    file << "VERSION: 1\n";

    file << "UNITS: " << memento.getUnits().size() << "\n";
    for (const auto& u : memento.getUnits()) {
        file << u.id << " " << u.type << " " << u.health << " " << u.maxHealth
            << " " << u.attack << " " << u.armor << " " << u.x << " " << u.y << "\n";
    }

    file << "BASE: " << memento.getBase().health << " " << memento.getBase().maxUnits << " "
        << memento.getBase().wood << " " << memento.getBase().metal << " " << memento.getBase().energy << "\n";

    file << "BUILDINGS: " << memento.getBase().buildings.size() << "\n";
    for (const auto& b : memento.getBase().buildings) {
        file << b.id << " " << b.type << " " << b.x << " " << b.y << " " << b.buildProgress << "\n";
    }

    file << "OBJECTS: " << memento.getObjects().size() << "\n";
    for (const auto& o : memento.getObjects()) {
        file << o.type << " " << o.x << " " << o.y << " " << o.isUsed << " " << o.charges << "\n";
    }

    file << "PROGRESS: " << memento.getProgress().turnNumber << " "
        << memento.getProgress().dayNumber << " " << memento.getProgress().timeOfDay << "\n";

    std::string content = "CHECKSUM_PLACEHOLDER";
    file << "CHECKSUM: " << content << "\n";

    file.close();
    std::cout << "[GameSaver] Game saved to " << filename << "\n";
}