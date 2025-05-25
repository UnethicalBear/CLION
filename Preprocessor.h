#pragma once

#ifndef CLION_PREPROCESSOR
#define CLION_PREPROCESSOR
#include <string>
#include <fstream>
#include <iostream>
#include <vector>
#include <map>
#include "WinUtil.h"

static bool FileExists(std::string path) {
	std::ifstream f(path);
	return f.good();
}

static std::vector<std::string> SplitLineBySpace(std::string &s) {
	std::stringstream ss(s);
	std::string _s;

	std::vector<std::string> out;

	while (std::getline(ss, s, ' ')) {
		out.emplace_back(s);
	}
	return out;


}

static std::vector<std::string> SplitLine(std::string& s) {
	std::vector<std::string> out;
	std::string tmp;
	bool isString = false;

	std::string input = s /*+" "*/; 
	const std::string delimiters = "=()+-*/{};,";

	for (size_t i = 0; i < input.size(); ++i) {
		char current = input[i];

		// Handle string literals
		if (current == '\"') {
			if (!isString) {
				if (!tmp.empty()) {
					out.push_back(tmp);
					tmp.clear();
				}
				isString = true;
				tmp += current;
			}
			else if (input[i - 1] != '\\') {
				tmp += current;
				out.push_back(tmp);
				tmp.clear();
				isString = false;
			}
			else {
				tmp += current;
			}
		}

		else if (isString) {
			tmp += current;
		}

		// Handle whitespace
		else if (current == ' ' || current == '\t') {
			if (!tmp.empty()) {
				out.push_back(tmp);
				tmp.clear();
			}
		}

		// Handle delimiters
		else if (delimiters.find(current) != std::string::npos) {
			if (!tmp.empty()) {
				out.push_back(tmp);
				tmp.clear();
			}

			if (i > 0) {
				char prev = input[i - 1];

				// this manages the *= style "reassignment operators", the == style comparators and the -- or ++ operators
				if (current == '=' && (prev == '>' || prev == '<' || prev == '=' || prev == '!' || prev == '*' || prev == '+' || prev == '-' || prev == '/')
				|| ((current == '+' && prev == '+') || (current == '-' && prev == '-'))) {

					// so get rid of the previous one as this isn't actually needed
					if (out.size()) {
						out.pop_back();
					}
					// and add our 2 long comparator
					out.push_back(std::string(1, prev) + std::string(1, current));
					continue;
				}
			}

			out.push_back(std::string(1, current));
		}

		// Handle identifiers and numbers
		else {
			tmp += current;
		}
	}

	if (tmp.size()) {
		out.push_back(tmp);
	}

	return out;
}

inline std::vector<std::string> SplitLines(std::string FilePath) {
	std::ifstream InputFile(FilePath);
	char prev = ' ';
	char current;

	bool IsComment = false;
	bool IsMultiLineComment = false;

	std::string contents = "";
	std::vector<std::string> lines;

	if (!InputFile) {
		RaiseCLIONError(1, "Could not open test.cl");
		return {};
	}

	while (InputFile.get(current)) {
		if (current == '\n') {
			lines.emplace_back(contents);
			contents = "";

			if (IsComment) {
				IsComment = false;
			}
		}
		else if (prev == '*' && current == '/') { // end of multiline comment {
			IsMultiLineComment = false;
		}
		else if (IsComment || IsMultiLineComment) {
			// if these are at the top, comments can never be closed.
			// stop anything happening as this is a comment
		}
		else if (prev == '/' && current == '/') {	// start of // comment
			IsComment = true;
			contents.pop_back(); // get rid of the previous character as it was actually a comment!
		}
		else if (prev == '/' && current == '*') {	// start of /* comment
			IsMultiLineComment = true;
			contents.pop_back(); // get rid of the previous character as it was actually a comment!
		}
		else {
			contents += current;
		}
		prev = current;
	}
	if (IsMultiLineComment) {
		RaiseCLIONError(107, "Opened /* was never closed");
	}

	if (contents.size()) {
		lines.push_back(contents);
	}

	return lines;
}

// This function manages all the # directives and also pads every token to a space apart to make lexing easier. Warning! This function is NOT efficient.
inline std::vector<std::string> PreProcess(std::vector<std::string> filecontents, CompilerInfo &cinfo) {
	std::vector<std::string> outlines;

	bool ifdef_skip = false;
	bool ifdef_started = false;

	int lineNo = 0;
	
	for (auto& line : filecontents) {
		lineNo++;
		auto contents = SplitLine(line);

		if (contents.empty()) {
			outlines.push_back("");
			continue;
		}

		// now time to check and evulate macros
		if (contents[0] == "#endif") {
			if (ifdef_started) {
				ifdef_skip = false;
				ifdef_started = false;
			}
			else {
				RaiseCLIONError(401, "#endif without #ifdef or #ifndef", lineNo);
				return {};
			}
			continue;
		}
		else if (ifdef_skip) {
			continue;
		}

		if (contents[0] == "#include") {
			if (contents.size() != 2) {
				std::cout << "include statement should be 2 tokens long.\n";
				exit(0);
				return {};
			}
			else {
				if ((contents[1].find("<") == 0) && (contents[1].find(">") + 1 == contents[1].size())) {
					contents[1].pop_back(); // get rid of >
					contents[1] = contents[1].substr(1) + ".clh"; // get rid of < and add .clh
				}

				// step 1: check the clion isntall location include folder
				std::string includePath = cinfo.CompilerIncludeFolder + contents[1];

				std::cout << "checking: " << includePath << "\n";

				if (FileExists(includePath)) {
					auto NewFileLines = PreProcess(SplitLines(includePath), cinfo);
					outlines.insert(outlines.end(), NewFileLines.begin(), NewFileLines.end());
				}
				else {
					std::string includePath = cinfo.SourceFolder + contents[1];

					if (FileExists(includePath)) {
						auto NewFileLines = PreProcess(SplitLines(includePath), cinfo);
						outlines.insert(outlines.end(), NewFileLines.begin(), NewFileLines.end());
					}
					else {
						std::string errmsg = "Include path: \"";
						errmsg += contents[1] + "\" is not present in system include folder or source folder.";
						RaiseCLIONError(21321, errmsg, lineNo);
					}
				}
			}
		}
		else if (contents[0] == "#define") {
			if (contents.size() < 2) {
				RaiseCLIONError(403, "Invalid directive syntax: No macro name supplied to #define");
			}

			// #define<SPACE>target<SPACE>...
			// the target is between space 1 and space 2
			// so we take eveyrthing past the SECOND space as the thing to replace with

			std::string target = contents[1];

			size_t firstSpace = line.find(" ");
			size_t secondSpace = line.find(" ", firstSpace + 1);

			std::string test = line.substr(
				firstSpace + 1,
				secondSpace - firstSpace - 1
			);
			std::string replacement;

			if (CountCharOccurance(line, ' ') == 1) {
				// this is an empty macro
				replacement = "";
			}
			else {
				replacement = line.substr(secondSpace + 1);
			}

			cinfo.Macros.insert({ test, replacement });

		}
		else if (contents[0] == "#undef") {
			std::string target = contents[1];

			auto it = cinfo.Macros.find(target);

			if (it != cinfo.Macros.end()) {
				cinfo.Macros.erase(target);
			}
		}
		else if (contents[0] == "#ifdef") {
			std::string check = contents[1];
			
			auto it = cinfo.Macros.find(check);

			if (it == cinfo.Macros.end()) {
				ifdef_skip = true; // this macro isn't defined so skip until #endif
			}

			ifdef_started = true;
		}
		else if (contents[0] == "#ifndef") {
			std::string check = contents[1];

			auto it = cinfo.Macros.find(check);

			if (it != cinfo.Macros.end()) {
				ifdef_skip = true; // this macro is defined so skip until #endif
			}

			ifdef_started = true;
		}
		else if (contents[0] == "#link") {
			cinfo.CompilerLibLink.emplace_back(contents[1]);
		}
		else if (contents[0] == "#extern") {
			if (contents.size() < 2) {
				std::cout << "ERROR!!!! " << line << std::endl;
				return {};
			}

			// #extern abc
			else if (contents.size() == 2) {
				cinfo.ExternFunctions.insert({ contents[1], CLION_Extern()});
			}

			// #extern abc <bufferinto?> ___ ___ ___...
			else {
				CLION_Extern CLextern;
				std::string name = contents[1];

				if (contents[2] == "bufferinto") {
					CLextern.bufferinto = true;
					contents.erase(contents.begin(), contents.begin() + 3);

				}
				else {
					contents.erase(contents.begin(), contents.begin() + 2);
				}


				std::map<std::string, TokenType> TokTypeLookup = {
						{"int", INT_LITERAL},
						{"float", FLOAT_LITERAL},
						{"string", STR_LITERAL},
						{"bool", INT_LITERAL}
				};
				while (contents.size()) {
					TokenType tt = MapSafeGet(TokTypeLookup, contents[0], RAW_TOKEN);

					if (tt == RAW_TOKEN) {
						std::cout << contents[0] << "\n";
						RaiseCLIONError(408, "Unsupported extern type declaration: ", lineNo);
					}

					CLextern.signature.push_back(
						tt
					);

					contents.erase(contents.begin());
				}

				cinfo.ExternFunctions.insert({ name, CLextern });
			}
		}
		else if (contents[0] == "#pragma"){
			if (contents[1] == "warning") {
				contents.erase(contents.begin(), contents.begin() + 2);

				std::cout << "CLION: WARNING: ";

				while (contents.size()) {
					std::cout << contents[0] << " ";
					contents.erase(contents.begin());
				}
				std::cout << std::endl;

				if (cinfo.strict) {
					RaiseCLIONError(108, "STRICT COMPILATION ENABLED: WARNING TREATED AS ERROR", lineNo);
					return {};
				}
			}
			else if (contents[1] == "message") {
				contents.erase(contents.begin(), contents.begin() + 2);
				
				while (contents.size()) {
					std::cout << contents[0] << " ";
					contents.erase(contents.begin());
				}
				std::cout << "\n";
			}
		}
		else {
			if (line.find('#') != std::string::npos) {
				RaiseCLIONError(409, "Cannot have a '#' outside of a preprocessor declaration");
				return {};
			}
			
			// quickly check for macros
			int i = 0;
			std::string _line;
			for (auto& word : contents) {
				auto it = cinfo.Macros.find(word);

				if (it != cinfo.Macros.end()) {
					_line += cinfo.Macros[word];
				}
				else {
					_line += word;
				}
				_line += " ";
				i++;
			}
			outlines.push_back(_line);
		}
	}

	/*if (ifdef_started) {
		RaiseCLIONError(431231, "#ifdef or #ifndef was started but never closed");
	}*/

	return outlines;
}

#endif // !CLION_PREPROCESSOR