#include "save/GameSaver.h"
#include "save/Serialization.h"
#include "save/FileValidator.h"
#include "facade/GameFacade.h"
#include <fstream>
#include <iostream>
#include <stdexcept>

void GameSaver::save(GameFacade& facade, const std::string& filename) {
    GameMemento memento = facade.createMemento();

    std::string jsonStr = buildSaveJson(
        memento.getUnits(),
        memento.getBase(),
        memento.getMap(),
        memento.getObjects(),
        memento.getProgress()
    );

    uint32_t crc = FileValidator::calculateChecksum(jsonStr);
    std::string crcHex = FileValidator::checksumToHex(crc);

    std::ofstream file(filename);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot open file for writing: " + filename);
    }

    file << "GAME_SAVE_V1\n";
    file << "VERSION: 1\n";
    file << "CRC: " << crcHex << "\n";
    file << jsonStr;

    std::cout << "[GameSaver] Game saved to " << filename << " (CRC: " << crcHex << ")\n";
}
