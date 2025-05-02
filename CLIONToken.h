#pragma once
#include "magic_enum/magic_enum.hpp"

enum TokenType {
	RAW_TOKEN,
	INT_LITERAL,
	FLOAT_LITERAL,
	STR_LITERAL,

	L_BRACKET,
	R_BRACKET,
	L_BRACE,
	R_BRACE,
	
	COMMA,
	SEMICOLON,
	COMPARATOR,
	EQUALS,

	KEYWORD,
	FUNCTION,

	B_OPERATOR,
	M_OPERATOR,	// maths operators (/*+-)

	TYPEID
};

struct Token {
	TokenType type;
	std::string value;
	int line;
	Token(TokenType type, std::string contents, int lineNumber)
		: type(type), value(contents), line(lineNumber) {
	}

	bool operator==(const Token& other) const {
		return type == other.type && value == other.value;
	}

	bool operator!=(const Token& other) const {
		return !(*this == other);
	}

	operator std::string () const {
		std::string str = "";
		str += magic_enum::enum_name(type);
		str += ": " + value + " on line: " + std::to_string(line);

		return str;
	}
};


std::unordered_map<std::string, TokenType> LexerLookupTable = {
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

	{"const", KEYWORD},
	{"global", KEYWORD},
	{"static", KEYWORD},

	{"print", FUNCTION},
	{"read", FUNCTION},
	{"exit", FUNCTION},

	{"int", TYPEID},
	{"string", TYPEID},
	{"float", TYPEID},

	{"+", M_OPERATOR},
	{"/", M_OPERATOR},
	{"-", M_OPERATOR},
	{"*", M_OPERATOR},
};