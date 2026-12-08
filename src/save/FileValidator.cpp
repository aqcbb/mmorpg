#include "save/FileValidator.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <iomanip>
#include <stack>

uint32_t FileValidator::calculateChecksum(const std::string& data) {
    uint32_t crc = 0xFFFFFFFF;
    for (unsigned char c : data) {
        crc ^= static_cast<uint32_t>(c);
        for (int i = 0; i < 8; ++i) {
            if (crc & 1) crc = (crc >> 1) ^ 0xEDB88320;
            else crc >>= 1;
        }
    }
    return ~crc;
}

std::string FileValidator::checksumToHex(uint32_t crc) {
    std::ostringstream oss;
    oss << std::uppercase << std::hex << std::setfill('0') << std::setw(8) << crc;
    return oss.str();
}

bool FileValidator::validateChecksum(const std::string& content, uint32_t expectedCrc) {
    return calculateChecksum(content) == expectedCrc;
}

bool FileValidator::validateJsonStructure(const std::string& json) {
    std::stack<char> brackets;
    bool inString = false;
    bool escape = false;

    for (char c : json) {
        if (inString) {
            if (escape) escape = false;
            else if (c == '\\') escape = true;
            else if (c == '"') inString = false;
            continue;
        }
        if (c == '"') inString = true;
        else if (c == '{' || c == '[') brackets.push(c);
        else if (c == '}' || c == ']') {
            if (brackets.empty()) return false;
            char top = brackets.top();
            if ((c == '}' && top != '{') || (c == ']' && top != '[')) return false;
            brackets.pop();
        }
    }
    return !inString && brackets.empty() && !json.empty();
}

bool FileValidator::validateAndExtractBody(const std::string& filename, std::string& outJsonBody, std::string& outChecksumHex) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "[Validator] Cannot open file: " << filename << "\n";
        return false;
    }

    std::string line1, line2, line3;
    if (!std::getline(file, line1) || line1 != "GAME_SAVE_V1") {
        std::cerr << "[Validator] Invalid file signature!\n";
        return false;
    }
    if (!std::getline(file, line2) || line2 != "VERSION: 1") {
        std::cerr << "[Validator] Invalid format version!\n";
        return false;
    }
    if (!std::getline(file, line3) || line3.rfind("CRC: ", 0) != 0) {
        std::cerr << "[Validator] Missing CRC header!\n";
        return false;
    }

    uint32_t savedCrc = 0;
    try {
        std::string crcStr = line3.substr(5);
        if (crcStr.empty()) return false;
        savedCrc = static_cast<uint32_t>(std::stoul(crcStr, nullptr, 16));
    }
    catch (const std::exception&) {
        std::cerr << "[Validator] Corrupted CRC value in header!\n";
        return false;
    }

    std::string body((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());

    if (!validateChecksum(body, savedCrc)) {
        std::cerr << "[Validator] Checksum mismatch!\n";
        return false;
    }
    if (!validateJsonStructure(body)) {
        std::cerr << "[Validator] Invalid JSON structure!\n";
        return false;
    }

    outJsonBody = std::move(body);
    outChecksumHex = checksumToHex(savedCrc);
    return true;
}

bool FileValidator::validate(const std::string& filename) {
    std::string dummyBody, dummyCrc;
    return validateAndExtractBody(filename, dummyBody, dummyCrc);
}
