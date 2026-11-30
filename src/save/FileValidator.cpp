#include "save/FileValidator.h"
#include <fstream>
#include <string>

bool FileValidator::validate(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) return false;

    std::string signature;
    std::getline(file, signature);

    if (signature != "GAME_SAVE_V1") {
        std::cerr << "[Validator] Invalid signature!\n";
        return false;
    }

    return true;
}

bool FileValidator::validateSignature(std::istream& is) { return true; }
bool FileValidator::validateVersion(std::istream& is) { return true; }
bool FileValidator::validateChecksum(std::istream& is, const std::string& content) { return true; }