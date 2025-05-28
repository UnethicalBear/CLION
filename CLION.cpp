#include <exception>
#include <fstream>
#include <iostream>
#include <map>
#include <string>
#include <vector>

#include "AssemblyWriter.h"
#include "CLIONStrings.h"
#include "Preprocessor.h"
#include "WinUtil.h"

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
				RaiseCLIONError(305, "Function calls are not allowed outside a state or signal", line);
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
					c == '`' ||
					c == '¦' ||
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
					std::string errormsg = "Invalid character CALLED FROM LEXER: " + c;
					RaiseCLIONError(2, errormsg, i + 1);
					return {};
				}

				else if (c == ' ') {
					CreateToken(tmpBuffer, output, IsGlobalScope, ScopeCounter, i + 1);
				}

				else if (c == '{') {
					if (!IsGlobalScope) {
						RaiseCLIONError(306, "CLION doesn't allow embedded scopes.", i + 1);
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
						RaiseCLIONError(105, "closed } was never opened", i + 1);
						return {};
					}
					CreateToken(tmpBuffer, output, IsGlobalScope, ScopeCounter, i + 1);
					std::string tmp = std::string(1, c);
					CreateToken(tmp, output, IsGlobalScope, ScopeCounter, i + 1);
					IsGlobalScope = true;
				}

				else {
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

static void AssembleAndRun(CommandLineArguments &c) {
	std::string asmFile = c.outDirectory + "/out.asm";
	std::string objFile = c.outDirectory + "/" + c.outputfile + ".obj";
	std::string exeFile = c.outDirectory + "/" + c.outputfile + ".exe";

	std::string objLink = GetExecutablePath() + "/lib/";

	if (c.target == win32) {
		std::string asmcmd = "nasm -f win32 -o " + objFile + " " + asmFile;
		system(asmcmd.c_str());

		std::string linkcmd = "gcc -o" + exeFile + " " + objFile + " -L" + objLink + " -lCLIONclsf";
		system(linkcmd.c_str());

		std::string runcmd = "cd " + c.outDirectory + " && " + exeFile;

		std::cout << "=================================Output=================================" << std::endl;

		system(runcmd.c_str());
	}

	/*
	system("cls");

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
		system("cd ..");
	}
	else {
		std::cout << "No output captured.\n";
	}
	*/
	
	if (!c.savetemps) {
		std::remove(asmFile.c_str());
	}
}

int main(int argc, char**argv){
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
		else if (*i == "__sts") {
			cmd.__superts = 1;
		}
		else if (*i == "-f" || *i == "--format") {
			std::string target = *++i;

			std::map<std::string, CompilerTarget> lookup = {
				{"win32", win32},
				{"win64", win64},
				{"elf32", elf32},
				{"elf64", elf64}
			};

			auto value = MapSafeGet(lookup, target, -1);
			if (value == -1){
				std::string err = "Invalid compiler target: " + target;
				RaiseCLIONError(8, err);
			}
			cmd.target = (CompilerTarget)value;
		}
	}

	if (!cmd.inputfile.size() || !cmd.outputfile.size()) {
		RaiseCLIONError(1, "No file specified. run clion --help for instructions.");
	}
	if (cmd.target < 0 || cmd.target > 3) {
		// no target assigned so default to strange magic value
		RaiseCLIONError(8, "No executable format specified. run clion --help for instructions.");

	}
	//std::cout << cmd << std::endl;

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

		___sts								super temp save (hidden option)

		The last command line argument should be the source file to compile, e.g.

		clion.exe -o app -s -ts -su app.cl
	*/

	std::ifstream InputFile(cmd.inputfile);
	if (!InputFile) {
		RaiseCLIONError(1, "Could not open input file");
	}

	CompilerInfo cinfo;

	cinfo.CompilerIncludeFolder = GetExecutablePath() + "/include/";
	cinfo.SourceFolder = GetDirectory(cmd.inputfile) + "/";

	cmd.outDirectory = GetExecutablePath() + "/out";

	if (cmd.target == win32) {
		cinfo.Macros.insert({ "_WIN32", "" });
		cinfo.Macros.insert({ "_WIN", "" });
		cinfo.Macros.insert({ "_x32", "" });
	} 
	else if (cmd.target == win64) {
		cinfo.Macros.insert({ "_WIN64", "" });
		cinfo.Macros.insert({ "_WIN", "" });
		cinfo.Macros.insert({ "_x64", "" });
	}
	else if (cmd.target == elf32) {
		cinfo.Macros.insert({ "_ELF32", "" });
		cinfo.Macros.insert({ "_ELF", "" });
		cinfo.Macros.insert({ "_x32", "" });
	}
	else if (cmd.target == elf64) {
		cinfo.Macros.insert({ "_ELF64", "" });
		cinfo.Macros.insert({ "_ELF", "" });
		cinfo.Macros.insert({ "_x64", "" });
	}

	auto lines = PreProcess(SplitLines(cmd.inputfile), cinfo);

	if (cmd.__superts) {
		std::ofstream tempFileWriter(GetExecutablePath() + "/out/out.cltmp");

		for (auto& line : lines) {
			tempFileWriter << line << "\n";
		}
		tempFileWriter.close();
	}

	std::cout << "\n\nDeclared Extern Functions:\n";
	for (auto& ex : cinfo.ExternFunctions) {
			std::cout << "\textern: " << ex.first << " " << ex.second << "\n";
	}
	std::cout << "\nLinking to Static Libraries:\n";
	for (auto& ex : cinfo.CompilerLibLink) {
		std::cout << "\tlib: " << ex << "\n";
	}
	std::cout << "\n";

	AssemblyWriter AssemblyHandler;
	AssemblyHandler.Begin(GetExecutablePath() + "/out/out.asm");

	std::vector<Token> FileTokens = LexFile(lines);

	for (auto& y : FileTokens) {
		std::cout << y << std::endl;
	}

	std::cout << "================================Parsing=================================" << std::endl;
	
	// all statements are seperated by a semicolon, except for scopes which are started with a { and ended by a }.
	std::vector<std::vector<Token>> Statements = SeperateStatments(FileTokens);
	
	Statements.push_back({Token(RAW_TOKEN, "@@exit@@", 0, 0)}); // this is a magic token that lets the parser know its time to finish.

	for (auto& statement : Statements) {
		if (statement.size()) {
			AssemblyHandler.ParseStatement(statement);
		}
	}

	AssemblyHandler.Write();
	AssembleAndRun(cmd);
}