#include "save/FileValidator.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <cstdint>

uint32_t calculateChecksum(const std::string& data) {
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

bool FileValidator::validate(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "[Validator] Cannot open file.\n";
        return false;
    }

    std::string line;
    std::getline(file, line);
    if (line != "GAME_SAVE_V1") {
        std::cerr << "[Validator] Invalid signature!\n";
        return false;
    }

    std::getline(file, line);
    if (line != "VERSION: 1") {
        std::cerr << "[Validator] Invalid version!\n";
        return false;
    }

    std::getline(file, line);
    if (line.substr(0, 5) != "CRC: ") {
        std::cerr << "[Validator] CRC line not found!\n";
        return false;
    }
    uint32_t savedCrc = std::stoul(line.substr(5));

    std::string body((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());

    uint32_t calculatedCrc = calculateChecksum(body);

    if (savedCrc != calculatedCrc) {
        std::cerr << "[Validator] Checksum mismatch! Saved: " << savedCrc << ", Calc: " << calculatedCrc << "\n";
        return false;
    }

    return true;
}