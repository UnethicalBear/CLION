#pragma once

#ifndef CLION_PREPROCESSOR
#define CLION_PREPROCESSOR
#include <string>
#include <fstream>
#include <iostream>
#include <sstream>
#include <vector>
#include <map>

#pragma region STATIC FUNCTIONS
static bool FileExists(std::string path) {
	std::ifstream f(path);
	return f.good();
}

static std::vector<std::string> SplitLineBySpace(std::string s) {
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

	std::string input = s + " "; // Safe copy with trailing space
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
			out.push_back(std::string(1, current));
		}

		// Handle identifiers and numbers
		else {
			tmp += current;
		}
	}

	return out;
}

#pragma endregion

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


	return lines;
}

// This function manages the #include and #define directive
inline std::vector<std::string> ResolveIncludes(std::vector<std::string> filecontents) {
	std::vector<std::string> outlines;
	std::map<std::string, std::string> Macros;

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
				RaiseCLIONError(3473289, "#endif without #ifdef or #ifndef", lineNo);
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
				std::cout << "checking for: ./include/" + contents[1] << "\n";
				std::string includePath = "./include/" + contents[1];

				if (FileExists("./include/" + contents[1])) {
					std::cout << "present in cl include folder!\n";

					std::ifstream filereader(includePath);

					std::string content((std::istreambuf_iterator<char>(filereader)), (std::istreambuf_iterator<char>()));

					auto NewFileLines = ResolveIncludes(SplitLines(includePath));

					outlines.insert(outlines.end(), NewFileLines.begin(), NewFileLines.end());
				}
				else {
					std::cout << "now time to look in source folder.\n";
				}
			}
		}
		else if (contents[0] == "#define") {
			if (contents.size() < 2) {
				RaiseCLIONError(5348291, "Nothing to #define!");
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

			Macros.insert({ test, replacement });

		}
		else if (contents[0] == "#undef") {
			std::string target = contents[1];

			auto it = Macros.find(target);

			if (it != Macros.end()) {
				Macros.erase(target);
			}
		}
		else if (contents[0] == "#ifdef") {
			std::string check = contents[1];
			
			auto it = Macros.find(check);

			if (it == Macros.end()) {
				ifdef_skip = true; // this macro isn't defined so skip until #endif
			}

			ifdef_started = true;
		}
		else if (contents[0] == "#ifndef") {
			std::string check = contents[1];

			auto it = Macros.find(check);

			if (it != Macros.end()) {
				ifdef_skip = true; // this macro is defined so skip until #endif
			}

			ifdef_started = true;
		}
		else {
			// quickly check for macros
			int i = 0;
			std::string _line;
			for (auto& word : contents) {
				auto it = Macros.find(word);

				if (it != Macros.end()) {
					_line += Macros[word];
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
	return outlines;
}


inline std::vector<std::string> ResolveMacros(std::vector<std::string> filecontents) {
	return {};
}

#endif // !CLION_PREPROCESSOR