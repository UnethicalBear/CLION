#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <exception>
#include <map>

#include "AssemblyWriter.h"

#include "magic_enum/magic_enum.hpp"

static void CreateToken(std::string &contents, std::vector<Token> &output, bool &IsGlobalScope, int &ScopeCounter, int line=0) {
	if (contents.empty())
		return;

	int scope;
	if (IsGlobalScope)
		scope = 0;
	else
		scope = ScopeCounter;

	// step 1: is this a valid int or float literal?
	if (IsValidFloatingPoint(contents)) {
		output.emplace_back(FLOAT_LITERAL, contents, line, scope);
	}
	else if (IsValidInteger(contents)) {
		output.emplace_back(INT_LITERAL, contents, line, scope);
	}
	else {
		// step 2: is this a valid lookup?

		TokenType tokType = MapSafeGet(LexerLookupTable, contents, RAW_TOKEN);

		if (tokType != RAW_TOKEN) { // raw token means variable or something without a builtin definiton
			if (tokType == FUNCTION && IsGlobalScope) {
				RaiseCLIONError(214564324, "Function calls are not allowed outside a state or signal", line);
				return;
			}
			else {
				output.emplace_back(tokType, contents, line, scope);
			}
		}

		else 
		{
			// otherwise, raw token to be evaluated later.
			output.emplace_back(RAW_TOKEN, contents, line, scope);
			std::cout << "couldn't evaulate: " << output.back() << "";
		}
	}
	// reset contents for next buffer
	contents = "";
}

static std::vector<Token> LexFile(std::vector<std::string> &ProcessedContents) {
	std::vector<Token> output;
	std::string tmpBuffer;
	bool IsString =  false;
	int ScopeCounter = 0;		// { => +1, } => -1, if ever negative or positive at EOF, ERROR
	bool IsGlobalScope = true;
	char prev = ' ';

	for (int i = 0; i < ProcessedContents.size(); i++) {
		for (char c : ProcessedContents[i]) {
			if (IsString) {
				if (c == '\"' && prev != '\\') { // ignore " if \" written
					// end this string
					CreateToken(tmpBuffer, output, IsGlobalScope, ScopeCounter, i + 1);

					tmpBuffer = "";
					IsString = false;
				}
				else {
					tmpBuffer += c;
				}
			}
			else /* not current a string */ {
				if (c == '\"') {
					IsString = true;
				}

				else if (
					c == '�' ||
					c == '`' ||
					c == '¦' ||
					c == '�' ||
					c == '$' ||
					c == '^' ||
					c == ']' ||
					c == '[' ||
					c == '~' ||
					c == '#' ||
					c == '@' ||
					c == '\'' ||
					c == ':' ||
					c == '?'
					)
				{
					RaiseCLIONError(2, ("invalid character: " + c), i+1);
					return {};
				}

				else if (c == ' ') {
					CreateToken(tmpBuffer, output, IsGlobalScope, ScopeCounter, i+1);
				}

				else if (c == '{') {
					if (!IsGlobalScope) {
						RaiseCLIONError(214582, "CLION doesn't allow embedded scopes. ", i + 1);
						return {};
					}
					CreateToken(tmpBuffer, output, IsGlobalScope, ScopeCounter, i + 1);
					std::string tmp = std::string(1, c);
					CreateToken(tmp, output, IsGlobalScope, ScopeCounter, i + 1);

					IsGlobalScope = false;
					ScopeCounter++;

					std::cout << "scope " << ScopeCounter << " created " << "on line: " << i+1 << "\n";
				}

				else if (c == '}') {
					if (IsGlobalScope) {
						RaiseCLIONError(214582, "closed } was never opened", i + 1);
						return {};
					}
					IsGlobalScope = true;
					CreateToken(tmpBuffer, output, IsGlobalScope, ScopeCounter, i + 1);
					std::string tmp = std::string(1, c);
					CreateToken(tmp, output, IsGlobalScope, ScopeCounter, i + 1);

					std::cout << "scope " << ScopeCounter << " ended " << "on line: " << i + 1 << "\n";
				}

				else if (c == '(' || c == ')' || c == ';' || c == '+' || c == '-' || c == '/' || c == '*') {
					CreateToken(tmpBuffer, output, IsGlobalScope, ScopeCounter, i+1);
					std::string tmp = std::string(1, c);
					CreateToken(tmp, output, IsGlobalScope, ScopeCounter, i+1);
				}

				else if (c != '\t' && c != ' ' && c != '\n') {
					tmpBuffer += c;
				}

			}

			if (c == '\n') {
				if (!IsString && tmpBuffer.size()) {
					CreateToken(tmpBuffer, output, IsGlobalScope, ScopeCounter, i+1);
					tmpBuffer = "";
				}
			}
			prev = c;
		}
	}

	return output;
}

static std::vector<std::vector<Token>> SeperateStatments(std::vector<Token>& LexedContents) {
	std::vector<std::vector<Token>> output = {};

	std::vector<Token> tmp;

	for (Token& t : LexedContents) {
		if (t.type == SEMICOLON || t.type == L_BRACE || t.type == R_BRACE) {
			output.push_back(tmp);
			tmp = {};
		}
		else {
			tmp.push_back(t);
		}
	}
	if (tmp.size()) {
		output.push_back(tmp);
	}

	return output;
}

static void AssembleAndRun() {
	const char* cmd = "nasm -f win32 -o out/out.o out/out.asm && gcc -o out/out out/out.o && cd out && out.exe";

	std::cout << "=================================Output=================================" << std::endl;
	FILE* pipe = _popen(cmd, "r");
	if (!pipe) {
		std::cerr << "Failed to run command\n";
		return;
	}

	std::string output;
	char buffer[128];
	while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
		output += buffer;
	}

	_pclose(pipe);

	if (!output.empty()) {
		std::cout << output;
		if (output.back() != '\n') {
			std::cout << "\n"; // for prettiness, ensure we only add \n if needed.
		}

		std::cout << "==================================Done==================================" << std::endl;
	}
	else {
		std::cout << "No output captured.\n";
	}
}

int main(int argc, char**argv){
	AssemblyWriter AssemblyHandler;
	AssemblyHandler.Begin("out/out.asm");

	std::ifstream InputFile(argv[1]);

	char prev = ' ';
	char current;

	bool IsComment = false;
	bool IsMultiLineComment = false;

	std::string contents = "";
	std::vector<std::string> lines;

	if (!InputFile) {
		RaiseCLIONError(1, "Could not open test.cl");
		return 1;
	}
	std::cout << "================================Lexing================================" << std::endl;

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

	std::vector<Token> FileTokens = LexFile(lines);

	// all statements are seperated by a semicolon, except for scopes which are started with a { and ended by a }.

	for (auto& y : FileTokens) {
		std::cout << y << std::endl;
	}

	std::cout << "================================Parsing=================================" << std::endl;

	std::vector<std::vector<Token>> Statements = SeperateStatments(FileTokens);
	
	Statements.push_back({Token(RAW_TOKEN, "@@exit@@", 0, 0)}); // this is a magic token that lets the parser know its time to finish.

	for (auto& statement : Statements) {
		if (statement.size()) {
			AssemblyHandler.ParseStatement(statement);
		}
	}

	AssemblyHandler.Write();
	AssembleAndRun();
	
	//std::remove("out.o");
	//std::remove("out.asm");
}