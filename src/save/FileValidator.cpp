#include "save/FileValidator.h"
#include <fstream>
#include <string>
#include <iostream>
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
    if (!file.is_open()) return false;

    std::string signature;
    std::getline(file, signature);
    if (signature != "GAME_SAVE_V1") {
        std::cerr << "[Validator] Invalid signature!\n";
        return false;
    }

    std::string versionLine;
    std::getline(file, versionLine);
    if (versionLine != "VERSION: 1") {
        std::cerr << "[Validator] Invalid version!\n";
        return false;
    }

    std::string data((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());

    size_t checksumPos = data.rfind("CHECKSUM: ");
    if (checksumPos == std::string::npos) {
        std::cerr << "[Validator] Checksum not found!\n";
        return false;
    }

    std::string body = data.substr(0, checksumPos);
    uint32_t savedCrc = std::stoul(data.substr(checksumPos + 10));
    uint32_t calculatedCrc = calculateChecksum(body);

    if (savedCrc != calculatedCrc) {
        std::cerr << "[Validator] Checksum mismatch! File is corrupted.\n";
        return false;
    }

    return true;
}