#pragma once

#ifndef CLION_COMMON_H
#define CLION_COMMON_H

#include <algorithm>
#include <string>
#include <stdexcept>


void RaiseCLIONError(int code, std::string& message, int line=0) {
	if (line)
		std::cerr << "CLION error (code " << code << ") on line " << line << ": " << message << std::endl;
	else
		std::cerr << "CLION error (code: " << code << "): " << message << std::endl;
	exit(code);
}

void RaiseCLIONError(int code, const char* message, int line=0) {
	if (line)
		std::cerr << "CLION error (code " << code << ") on line " << line << ": " << message << std::endl;
	else
		std::cerr << "CLION error (code: " << code << "): " << message << std::endl;
	exit(code);
}

int CountCharOccurance(std::string& str, char target) {
	return static_cast<int>(
		std::count(str.begin(), str.end(), target)
		);
}

bool IsValidFloatingPoint(std::string& str) {
	if (CountCharOccurance(str, '.') != 1) {
		return false; // we are only counting abc.xyz as abc will be treated as an integer
	}

	try {
		std::stof(str);
		return true;
	}
	catch (std::invalid_argument) {
		return false;
	}
}

bool IsValidInteger(std::string& str) {
	try {
		std::stoi(str);
		return true;
	}
	catch (std::invalid_argument) {
		return false;
	}
}

template <typename Map, typename Key, typename Value>
Value MapSafeGet(const Map& m, const Key& key, const Value& def) {
	auto it = m.find(key);
	return it != m.end() ? it->second : def;
}

#endif 