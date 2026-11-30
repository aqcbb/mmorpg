#include "save/GameSaver.h"
#include "facade/GameFacade.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>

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

    std::ostringstream json;
    json << "{\n";

    json << "  \"units\": [\n";
    const auto& units = memento.getUnits();
    for (size_t i = 0; i < units.size(); ++i) {
        const auto& u = units[i];
        json << "    { \"id\": " << u.id << ", \"type\": " << u.type
            << ", \"health\": " << u.health << ", \"maxHealth\": " << u.maxHealth
            << ", \"attack\": " << u.attack << ", \"armor\": " << u.armor
            << ", \"x\": " << u.x << ", \"y\": " << u.y << " }";
        if (i < units.size() - 1) json << ",";
        json << "\n";
    }
    json << "  ],\n";

    const auto& base = memento.getBase();
    json << "  \"base\": {\n";
    json << "    \"health\": " << base.health << ", \"maxUnits\": " << base.maxUnits
        << ", \"wood\": " << base.wood << ", \"metal\": " << base.metal << ", \"energy\": " << base.energy << ",\n";
    json << "    \"buildings\": [\n";
    for (size_t i = 0; i < base.buildings.size(); ++i) {
        const auto& b = base.buildings[i];
        json << "      { \"id\": " << b.id << ", \"type\": \"" << b.type << "\", \"x\": " << b.x
            << ", \"y\": " << b.y << ", \"buildProgress\": " << b.buildProgress << " }";
        if (i < base.buildings.size() - 1) json << ",";
        json << "\n";
    }
    json << "    ]\n";
    json << "  },\n";

    json << "  \"objects\": [\n";
    const auto& objects = memento.getObjects();
    for (size_t i = 0; i < objects.size(); ++i) {
        const auto& o = objects[i];
        json << "    { \"type\": \"" << o.type << "\", \"x\": " << o.x << ", \"y\": " << o.y
            << ", \"isUsed\": " << (o.isUsed ? "true" : "false") << ", \"charges\": " << o.charges << " }";
        if (i < objects.size() - 1) json << ",";
        json << "\n";
    }
    json << "  ],\n";

    const auto& map = memento.getMap();
    json << "  \"map\": {\n";
    json << "    \"width\": " << map.width << ", \"height\": " << map.height << ",\n";
    json << "    \"terrainTypes\": [\n";
    for (int y = 0; y < map.height; ++y) {
        json << "      [";
        for (int x = 0; x < map.width; ++x) {
            json << map.terrainTypes[y][x];
            if (x < map.width - 1) json << ", ";
        }
        json << "]";
        if (y < map.height - 1) json << ",";
        json << "\n";
    }
    json << "    ]\n";
    json << "  },\n";

    const auto& progress = memento.getProgress();
    json << "  \"progress\": { \"turnNumber\": " << progress.turnNumber
        << ", \"dayNumber\": " << progress.dayNumber
        << ", \"timeOfDay\": " << progress.timeOfDay << " }\n";

    json << "}\n";

    std::string jsonStr = json.str();
    uint32_t crc = calculateChecksum(jsonStr);

    std::ofstream file(filename);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot open file for writing: " + filename);
    }

    file << "GAME_SAVE_V1\n";
    file << "VERSION: 1\n";
    file << "CRC: " << crc << "\n";
    file << jsonStr;
    file.close();
}