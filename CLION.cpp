#include <exception>
#include <fstream>
#include <iostream>
#include <map>
#include <string>
#include <vector>

#include "AssemblyWriter.h"
#include "CLIONStrings.h"
#include "Preprocessor.h"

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
					output.emplace_back(
						STR_LITERAL,
						tmpBuffer,
						i + 1,
						IsGlobalScope ? 0 : ScopeCounter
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
					c == '�' ||
					c == '`' ||
					c == '¦' ||
					//c == '�' ||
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
					std::string errormsg = "Invalid character: " + c;
					RaiseCLIONError(2, errormsg, i + 1);
					return {};
				}

				else if (c == ' ') {
					CreateToken(tmpBuffer, output, IsGlobalScope, ScopeCounter, i + 1);
				}

				else if (c == '{') {
					if (!IsGlobalScope) {
						RaiseCLIONError(214582, "CLION doesn't allow embedded scopes.", i + 1);
						return {};
					}
					CreateToken(tmpBuffer, output, IsGlobalScope, ScopeCounter, i + 1);
					std::string tmp = std::string(1, c);
					CreateToken(tmp, output, IsGlobalScope, ScopeCounter, i + 1);

					IsGlobalScope = false;
					ScopeCounter++;
				}

				else if (c == '}') {
					if (IsGlobalScope) {
						RaiseCLIONError(214582, "closed } was never opened", i + 1);
						return {};
					}
					CreateToken(tmpBuffer, output, IsGlobalScope, ScopeCounter, i + 1);
					std::string tmp = std::string(1, c);
					CreateToken(tmp, output, IsGlobalScope, ScopeCounter, i + 1);
					IsGlobalScope = true;
				}

				else if (c == '(' || c == ')' || c == ';' || c == '+' || c == '-' || c == '/' || c == '*' || c == ',') {
					CreateToken(tmpBuffer, output, IsGlobalScope, ScopeCounter, i + 1);
					std::string tmp = std::string(1, c);
					CreateToken(tmp, output, IsGlobalScope, ScopeCounter, i + 1);
				}

				// create a new token if:

				// we were numeric and now we are not alphanumeric or an _, e.g. t22312_213d is allowed as a rt
				//  but t323=23 isn't.
				// or, create a token if we were non-alphanumeric (but not an _) and now are

				else if (
					isalnum(prev) && (!isalnum(c) and c != '_') ||

					(!isalnum(prev) and prev != '_') && isalnum(c)
					
					) {
					// switch from a number to a non-number e.g. x==1
					CreateToken(tmpBuffer, output, IsGlobalScope, ScopeCounter, i + 1);
					tmpBuffer += c;
				}
				else if (c != '\t' && c != ' ' && c != '\n') {
					tmpBuffer += c;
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
		if (t.type == SEMICOLON || t.type == L_BRACE ){
			output.push_back(tmp);
			tmp = {};
		}
		else if (t.type == R_BRACE) {
			output.push_back(tmp);
			tmp = { Token(
				RAW_TOKEN,
				"@@ENDSCOPE@@",
				t.line,
				t.scope
			) };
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

static void AssembleAndRun(bool run, bool savetemps) {
	const char* cmd;

	if (run) {
		cmd = "nasm -f win32 -o out/out.obj out/out.asm && gcc -o out/out out/out.obj && cd out && out.exe";
		std::cout << "=================================Output=================================" << std::endl;
	}
	else
		cmd = "nasm -f win32 -o out/out.obj out/out.asm && gcc -o out/out out/out.obj";

	//system("cls");
	system(cmd);

	//FILE* pipe = _popen(cmd, "r");
	//if (!pipe) {
	//	std::cerr << "Failed to run command\n";
	//	return;
	//}

	//std::string output;
	//char buffer[128];
	//while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
	//	output += buffer;
	//}

	//_pclose(pipe);

	//if (!output.empty()) {
	//	std::cout << output;
	//	if (output.back() != '\n') {
	//		std::cout << "\n"; // for prettiness, ensure we only add \n if needed.
	//	}

	//	std::cout << "==================================Done==================================" << std::endl;
	//	system("cd ..");
	//}
	//else {
		//std::cout << "No output captured.\n";
	//}
	if (!savetemps) {
		std::remove("out/out.o");
		std::remove("out/out.asm");
	}
}

int main(int argc, char**argv){
	CompilerInfo cinfo;
	auto x = PreProcess(SplitLines("test2.cl"), cinfo);

	std::ofstream tempFileWriter("test.clstripped");

	for (auto& y : x) {
		tempFileWriter << y << "\n";
	}

	tempFileWriter.close();

	for (auto& ex : cinfo.ExternFunctions) {
		std::cout << "EXTERN: " << ex.first << " = " << ex.second << "\n";
	}

	return 0;



	if (argc < 2) {
		RaiseCLIONError(1, "Run clion --help for instructions.");
	}

	std::vector<std::string> args(argv + 1, argv + argc);
	std::string infname;
	std::string outfname;

	CommandLineArguments cmd;
	
	for (auto i = args.begin(); i != args.end(); ++i) {
		if (*i == "-h" || *i == "--help") {
			std::cout << CLIONHelpMessage << std::endl;
			return 0;
		}
		else if (*i == "-i" || *i == "--input") {
			cmd.inputfile = *++i;
		}
		else if (*i == "-o" || *i == "--output") {
			cmd.outputfile = *++i;
		}
		else if (*i == "-nr" || *i == "--norun") {
			cmd.runexe = 0;
		}
		else if (*i == "-ts" || *i == "--tempsave") {
			cmd.savetemps = 1;
		}
	}

	if (!cmd.inputfile.size() || !cmd.outputfile.size()) {
		RaiseCLIONError(1, "No file specified. run clion --help for instructions.");
	}

	std::cout << cmd << std::endl;

	/*
		--help / -h							output help / information

		OR

		--output / -o [output file]			set output file (excluding file extension)
		
		--input / -i [input file]			set input file (including file extension)

		--standard / -std [standard			set CLION standard

		--strict / -st						set strict compilation (warning treated as error)

		--norun / -nr						don't run file after compilation

		--tempsave / -ts					save temporary files

		--verbose / -vs						verbose output (more information)

		--shutup / -su						silence output (less information)

		The last command line argument should be the source file to compile, e.g.

		clion.exe -o app -s -ts -su app.cl
	*/

	AssemblyWriter AssemblyHandler;
	AssemblyHandler.Begin("out/out.asm");

	std::ifstream InputFile(cmd.inputfile);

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
	if (IsMultiLineComment) {
		RaiseCLIONError(107, "Opened /* was never closed");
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
	AssembleAndRun(cmd.runexe, cmd.savetemps);
}