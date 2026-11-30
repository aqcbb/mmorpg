#include "save/GameSaver.h"
#include "facade/GameFacade.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <iomanip>

static uint32_t calculateChecksum(const std::string& data) {
    uint32_t crc = 0xFFFFFFFF;
    for (char c : data) {
        crc ^= static_cast<uint8_t>(c);
        for (int i = 0; i < 8; ++i) {
            if (crc & 1) crc = (crc >> 1) ^ 0xEDB88320;
            else crc >>= 1;
        }
    }
    return ~crc;
}

void GameSaver::save(GameFacade& facade, const std::string& filename) {
    GameMemento memento = facade.createMemento();

    std::ostringstream body;

    body << "UNITS: " << memento.getUnits().size() << "\n";
    for (const auto& u : memento.getUnits()) {
        body << u.id << " " << u.type << " " << u.health << " " << u.maxHealth
            << " " << u.attack << " " << u.armor << " " << u.x << " " << u.y
            << " " << u.state << " " << u.statusDuration << " " << u.poisonDamage << "\n";
    }

    body << "BASE: " << memento.getBase().health << " " << memento.getBase().maxUnits << " "
        << memento.getBase().wood << " " << memento.getBase().metal << " " << memento.getBase().energy << "\n";

    body << "BUILDINGS: " << memento.getBase().buildings.size() << "\n";
    for (const auto& b : memento.getBase().buildings) {
        body << b.id << " " << b.type << " " << b.x << " " << b.y << " " << b.buildProgress << "\n";
    }

    body << "OBJECTS: " << memento.getObjects().size() << "\n";
    for (const auto& o : memento.getObjects()) {
        body << o.type << " " << o.x << " " << o.y << " " << o.isUsed << " " << o.charges << "\n";
    }

    body << "PROGRESS: " << memento.getProgress().turnNumber << " "
        << memento.getProgress().dayNumber << " " << memento.getProgress().timeOfDay << "\n";

    const auto& map = memento.getMap();
    body << "MAP: " << map.width << " " << map.height << "\n";
    for (int y = 0; y < map.height; ++y) {
        for (int x = 0; x < map.width; ++x) {
            body << map.terrainTypes[y][x] << " ";
        }
        body << "\n";
    }

    std::string bodyStr = body.str();
    uint32_t crc = calculateChecksum(bodyStr);

    std::ofstream file(filename);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot open file for writing: " + filename);
    }

    file << "GAME_SAVE_V1\n";
    file << "VERSION: 1\n";
    file << bodyStr;
    file << "CHECKSUM: " << crc << "\n";

    file.close();
    std::cout << "[GameSaver] Game saved to " << filename << " (CRC: " << crc << ")\n";
}