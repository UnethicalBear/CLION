#pragma once
#include "CLIONCommon.h"
#include "CLIONToken.h"

#include <vector>

static enum ConstructType {
	DIRECT,
	ONE_OF,
	OPTIONAL
};

struct CLIONConstructBase {
	ConstructType type;

	virtual bool IsValid(Token& t) = 0;
};

struct direct : CLIONConstructBase {
	ConstructType type = DIRECT;

	TokenType option;

	bool IsValid(Token& t) {
		return option == t.type;
	}

	direct(TokenType option) : option(option){}
};

struct one_of : CLIONConstructBase {
	ConstructType type = ONE_OF;

	std::vector<TokenType> type_options;

	bool IsValid(Token& t) {
		for (auto& option : type_options) {
			if (t.type == option)
				return true;
		}
		return false;
	}

	one_of(std::vector<TokenType> options) : type_options(options) {}

};

struct CLION_BaseBuiltin {
	bool IsFunction;
	
	std::string name;

	std::vector<CLIONConstructBase> signature;

	virtual std::vector<Token> Parse(std::vector<Token> args) = 0;
};

struct CLION_Function : CLION_BaseBuiltin {
	bool IsFunction = true;
	std::string name;

	std::vector<CLIONConstructBase> signature;

	std::vector<Token> Parse(std::vector<Token> args) {

	}

	CLION_Function(std::string name, std::vector<CLIONConstructBase> sig) : name(name), signature(sig) {}
};

struct CLION_Keyword : CLION_BaseBuiltin {
	bool IsFunction = false;
	std::string name;

	std::vector<CLIONConstructBase> signature;

	std::vector<Token> Parse(std::vector<Token> args) {

	}

	CLION_Keyword(std::string name, std::vector<CLIONConstructBase> sig): name(name), signature(sig){}
};


std::vector<CLION_BaseBuiltin> CLION_BUILTINS = {
	CLION_Function("print",
		{
			one_of({INT_LITERAL, STR_LITERAL, FLOAT_LITERAL})	// print(...)
		}
	),
	CLION_Function("println",
		{
			one_of({INT_LITERAL, STR_LITERAL, FLOAT_LITERAL})	// println(...) is like print but ends with \n
		}
	)
};

