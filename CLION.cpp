#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <exception>
#include <map>

#include "AssemblyWriter.h"

#include "magic_enum/magic_enum.hpp"

static void CreateToken(std::string &contents, std::vector<Token> &output) {
	if (contents.empty())
		return;

	// step 1: is this a valid int or float literal?
	if (IsValidFloatingPoint(contents)) {
		output.emplace_back(FLOAT_LITERAL, contents, 0);
	}
	else if (IsValidInteger(contents)) {
		output.emplace_back(INT_LITERAL, contents, 0);
	}
	else {
		// step 2: is this a valid lookup?

		TokenType tokType = MapSafeGet(LexerLookupTable, contents, RAW_TOKEN);

		if (tokType != RAW_TOKEN) // raw token means variable or something without a builtin definiton
			output.emplace_back(tokType, contents, 0);

		else 
		{
			// otherwise, raw token to be evaluated later.
			output.emplace_back(RAW_TOKEN, contents, 0);
		}
	}
	// reset contents for next buffer
	contents = "";
}

static std::vector<Token> LexFile(std::string &ProcessedContents) {
	std::vector<Token> output;
	std::string tmpBuffer;
	bool IsString =  false;
	int ScopeChecker = 0;		// { => +1, } => -1, if ever negative or positive at EOF, ERROR
	int lineCounter = 1;
	char prev = ' ';


	for (char c : ProcessedContents) {
		if (IsString) {
			if (c == '\"' && prev != '\\') { // ignore " if \" written
				// end this string

				output.emplace_back(
					STR_LITERAL,
					tmpBuffer,
					lineCounter
				);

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
				c == '¬' ||
				c == '`' ||
				c == '¦' ||
				c == '£' ||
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
				RaiseCLIONError(2, ("invalid character: " + c));
				return {};
			}

			else if (c == ' ') {
				CreateToken(tmpBuffer, output);
			}

			else if (c == '(' || c == ')' || c == '{' || c == '}' || c == ';' || c=='+' || c=='-' || c == '/' || c == '*') {
				CreateToken(tmpBuffer, output);
				std::string tmp = std::string(1, c); 
				CreateToken(tmp, output);
			}

			else if (c != '\t' && c != ' ' && c != '\n'){
				tmpBuffer += c; 
			}

		}

		if (c == '\n') {
			lineCounter++;

			if (!IsString && tmpBuffer.size()) {
				CreateToken(tmpBuffer, output);
				tmpBuffer = "";
			}
		}
		prev = c;
	}

	return output;
}

static std::vector<std::vector<Token>> SeperateStatments(std::vector<Token>& LexedContents) {
	std::vector<std::vector<Token>> output = {};

	std::vector<Token> tmp;

	for (Token& t : LexedContents) {
		if (t.type == SEMICOLON) {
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

int main(){
	AssemblyWriter AssemblyHandler;
	AssemblyHandler.Begin("out/out.asm");

	std::ifstream InputFile("test.cl");

	char prev = ' ';
	char current;

	bool IsComment = false;
	bool IsMultiLineComment = false;

	std::string contents = "";

	if (!InputFile) {
		RaiseCLIONError(1, "Could not open test.cl");
		return 1;
	}

	while (InputFile.get(current)) {
		if (current == '\n' && IsComment) {
			IsComment = false;		// end of single line comment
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

	std::vector<Token> FileTokens = LexFile(contents);

	// all statements are seperated by a semicolon, except for scopes which are started with a { and ended by a }.

	for (auto& y : FileTokens) {
		std::cout << std::string(y) << std::endl;
	}

	std::cout << "======================================================================" << std::endl;

	std::vector<std::vector<Token>> Statments = SeperateStatments(FileTokens);

	for (auto& statement : Statments) {
		AssemblyHandler.ParseStatement(statement);
	}

	AssemblyHandler.Write();
}