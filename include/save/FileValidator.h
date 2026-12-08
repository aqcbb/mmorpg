#pragma once
#include <string>
#include <cstdint>

class FileValidator {
public:
    static uint32_t calculateChecksum(const std::string& data);
    static std::string checksumToHex(uint32_t crc);
    static bool validateChecksum(const std::string& content, uint32_t expectedCrc);
    static bool validateJsonStructure(const std::string& json);
    static bool validateAndExtractBody(const std::string& filename, std::string& outJsonBody, std::string& outChecksumHex);
    static bool validate(const std::string& filename);
};
