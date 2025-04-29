#pragma once
#include "CLIONCommon.h"
#include "CLIONToken.h"
#include "magic_enum/magic_enum.hpp"

#include <vector>

#define ONE_ARG_OF(...) CLIONArgument({__VA_ARGS__})
#define ARG(argtype) CLIONArgument({argtype})

struct CLIONArgument {

	std::vector<TokenType> options;

	CLIONArgument(std::vector<TokenType> opts) : options(opts) {}

	bool IsValid(Token& t) {
		for (auto& option : options) {
			if (t.type == option)
				return true;
		}
		return false;
	}

	bool IsValid(TokenType t) {
		for (auto& option : options) {
			if (t == option)
				return true;
		}
		return false;
	}

	std::string GetOptionStr() {
		std::string s;

		for (auto& option : options) {
			s += magic_enum::enum_name(option);
			s += "|";
		}
		
		if (s.size())
			s.pop_back();

		return s;
	}
};

struct CLION_Function  {
	bool IsFunction = true;
	std::string name;

	std::vector<CLIONArgument> signature;

	std::vector<std::vector<Token>> formattedtokens;
	std::vector<Token> tmp;

	TokenType TmpReturnVal;

	/* the job of parse is simply to check if the arguments are correct, and to return
	them neatly as a list of tokens for each argument */
	std::vector<std::vector<Token>> Parse(std::vector<Token> args) {
		// this is a function, so the aim is to see:
		//	1. do the args supplied match the function signature
		//	2. if they do, return them nice and formatted so we can 

		args.emplace_back(
			COMMA, ",", -1
		);

		int i = 0;
		for (Token& tok : args) {
			switch (tok.type) {

			case COMMA:
				if (i == signature.size()) {
					std::string s = "Too many arguments supplied to function call, expected: ";
					s += std::to_string(signature.size()) + ", got at least: " + std::to_string(i);

					RaiseCLIONError(101, s);
				}

				formattedtokens.push_back(tmp);

				// now check if this is a valid representation of the argument

				TmpReturnVal = GetExpressionReturnType(tmp);

				if (!signature[i].IsValid(TmpReturnVal)) {
					std::string s = "Invalid argument, expected: " + signature[i].GetOptionStr();
					s += ", got ";
					s += magic_enum::enum_name(TmpReturnVal);
					RaiseCLIONError(101, s);
				}

				i++;
				tmp = {};
				break;
			
			case INT_LITERAL:
			case FLOAT_LITERAL:
			case STR_LITERAL:
			case RAW_TOKEN:
				tmp.push_back(tok);
				break;
			
			default:
				std::string errorMsg = "";
				errorMsg += magic_enum::enum_name(tok.type);
				errorMsg += " is not a valid rvalue constituent\n";
				RaiseCLIONError(100, errorMsg, tok.line);
			}

		}

		return formattedtokens;
	}

	CLION_Function(std::string name, std::vector<CLIONArgument> sig) : name(name), signature(sig) {}
};

struct CLION_Keyword {
	bool IsFunction = false;
	std::string name;

	std::vector<CLIONArgument> signature;

	std::vector<std::vector<Token>> Parse(std::vector<Token> args) {
		return {};
	}

	CLION_Keyword(std::string name, std::vector<CLIONArgument> sig): name(name), signature(sig){}
};

std::vector<CLION_Function> CLION_BUILTIN_FUNCS = {
	CLION_Function("print",
		{
			ONE_ARG_OF(INT_LITERAL, STR_LITERAL, FLOAT_LITERAL)	// print(...)
		}
	),
	CLION_Function("println",
		{
			ONE_ARG_OF(INT_LITERAL, STR_LITERAL, FLOAT_LITERAL)	// println(...) is like print but ends with \n
		}
	),

	CLION_Function("input",{})									// input() takes no arguments
};

