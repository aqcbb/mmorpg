#pragma once
#include <string>
#include <iostream>

class FileValidator {
public:
	static bool validate(const std::string& filename);
	static bool validateSignature(std::istream& is);
	static bool validateVersion(std::istream& is);
	static bool validateChecksum(std::istream& is, const std::string& content);
};