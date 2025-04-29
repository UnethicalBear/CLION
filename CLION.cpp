#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <exception>
#include <map>

#include "CLIONToken.h"
#include "CLIONMath.h"

#include "magic_enum/magic_enum.hpp"


std::map<std::string, TokenType> LexerLookupTable = {
	{"==", COMPARATOR},
	{"!=", COMPARATOR},
	{"<=", COMPARATOR},
	{">=", COMPARATOR},
	{"<", COMPARATOR},
	{">", COMPARATOR},


	{"(", L_BRACKET},
	{")", R_BRACKET},
	{"{", L_BRACE},
	{"}", R_BRACE},

	{",", COMMA},
	{";", SEMICOLON},
	{"=", EQUALS},

	{"entrypoint", KEYWORD},
	{"state", KEYWORD},
	{"accept", KEYWORD},
	{"reject", KEYWORD},
	{"transition", KEYWORD},
	{"when", KEYWORD},

	{"print", FUNCTION},
	{"read", FUNCTION},
	{"exit", FUNCTION}
};

static void CreateToken(std::string &contents, std::vector<Token> &output) {
	if (contents.empty())
		return;

	//std::cout << "TESTING FOR TOKEN: " << contents << "\n";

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

			else if (c == '(' || c == ')' || c == '{' || c == '}' || c == ';') {
				CreateToken(tmpBuffer, output);
				std::string tmp = std::string(1, c); 
				//std::cout << "TMP: " << tmp << std::endl;
				CreateToken(tmp, output);
			}

			else if (c != '\t' && c != ' ' && c != '\n'){
				//std::cout << "CURRENT: <" << c << ">\n";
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

int main(){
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

		prev =  current;
	}

	//std::cout << "Processed file contents: " << contents << std::endl;

	auto x = LexFile(contents);

	for (auto& y : x) {
		std::cout << "type: " << magic_enum::enum_name(y.type) << " with value: <" << y.value << "> on line: " << y.line << std::endl;
	}
}