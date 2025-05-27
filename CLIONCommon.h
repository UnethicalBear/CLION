#pragma once

#ifndef CLION_COMMON_H
#define CLION_COMMON_H

#include <string>
#include <sstream>
#include <set>
#include <iterator>

enum CompilerTarget {
	win32,
	win64,
	elf32,
	elf64
};

struct CommandLineArguments {
	CompilerTarget target;

	std::string inputfile;
	std::string outputfile;

	std::string outDirectory;

	bool runexe = true;
	bool savetemps = false;
	bool __superts = false;

	friend std::ostream& operator<<(std::ostream& os, const CommandLineArguments& c) {
		os << std::string(c);
		return os;
	}

	operator std::string() const {
		std::string str = "";
		str += "In: " + inputfile + " Out: " + outputfile + " TS? ";
		str += savetemps ? "Y" : "N";
		str += " RUN? ";
		str += (runexe ? "Y" : "N");
		return str;
	}
};

struct CLION_Extern {
	std::vector<TokenType> signature;
	bool bufferinto;

	CLION_Extern() {
		signature = {};
		bufferinto = false;
	}
	CLION_Extern(std::vector<TokenType> signature, bool bufferinto) : signature(signature), bufferinto(bufferinto){}

	friend std::ostream& operator<<(std::ostream& os, const CLION_Extern& c) {
		os << std::string(c);
		return os;
	}

	operator std::string() const {
		std::string str = "(";

		int start = 0;
		bufferinto ? start = 1 : start = 0;

		for (int i = start; i < signature.size(); i++) {
			str += magic_enum::enum_name(signature[i]);
			str += ",";
		}
		if (str.size())
			str.pop_back();
		
		str += ") => ";
		str += bufferinto ? magic_enum::enum_name(signature[0]) : "VOID";
		
		return str;
	}
};


struct CompilerInfo {
	std::map<std::string, std::string> Macros;
	std::map<std::string, std::string> CompilerPragmas;
	std::vector<std::string> CompilerLibLink;
	std::map <std::string, CLION_Extern> ExternFunctions;
	bool strict = false;

	std::string CompilerIncludeFolder;
	std::string SourceFolder;

};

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
	if (str.empty()) return false;
	if (CountCharOccurance(str, '.') != 1) {
		return false; // we are only counting abc.xyz as abc will be treated as an integer
	}
	if (!isdigit(str[0])) return false;
	
	bool founddec = false;

	for (char& c : str) {
		if (!isdigit(c)) {
			if (!founddec && c == '.') {
				founddec = true;
				continue;
			}
			return false;
		}
	}
	return true;
}

bool IsValidInteger(std::string& str) {
	for (char& c : str) {
		if (!isdigit(c)) {
			return false;
		}
	}
	return true;
}

std::string FloatToStringMinimal(double &value) {
	std::ostringstream oss;
	oss << std::fixed << value;		// doing this way stops 1.000000000000 happening
	std::string result = oss.str();

	if (result.find('.') != std::string::npos) { 	// Trim trailing zeros after the decimal point
		result.erase(result.find_last_not_of('0') + 1); // Erase trailing zeros 
		if (result.back() == '.') { // Erase trailing dot if no digits after it
			result.pop_back();
		}
	}
	return result;
}


void ReplaceAllOccurances(std::string& str, const std::string& from, const std::string& to) {
	if (from.empty()) return;  // Avoid infinite loop
	size_t start_pos = 0;
	while ((start_pos = str.find(from, start_pos)) != std::string::npos) {
		str.replace(start_pos, from.length(), to);
		start_pos += to.length();  // Move past the replacement
	}
}

template <typename Map, typename Key, typename Value>
Value MapSafeGet(const Map& m, const Key& key, const Value& def) {
	auto it = m.find(key);
	return it != m.end() ? it->second : def;
}


// Returns all the items in s1 but not in s2
template <typename T>
std::set<T> SetDiff(std::set<T>& s1, std::set<T>& s2) {
	std::set<T> diff;

	std::set_difference(
		s1.begin(), s1.end(),
		s2.begin(), s2.end(),
		std::inserter(diff, diff.begin()
		)
	);
	return diff;
}

#endif 