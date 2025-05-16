#pragma once

#ifndef CLION_GRAMMAR_H
#define CLION_GRAMMAR_H

#include "CLIONMath.h"
#include "magic_enum/magic_enum.hpp"

#include <vector>

std::unordered_map<std::string, TokenType> TypeIDtoLiteral = {
	{"string", STR_LITERAL},
	{"int", INT_LITERAL},
	{"float", FLOAT_LITERAL},
};

#define ONE_ARG_OF(...) CLIONArgument({__VA_ARGS__})
#define ARG(argtype) CLIONArgument({argtype})
#define NO_SIGNATURE {}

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
	std::string name;

	std::vector<CLIONArgument> signature;

	std::vector<std::vector<Token>> formattedtokens;
	std::vector<Token> tmp;

	TokenType TmpReturnVal = RAW_TOKEN;

	CLION_Function(std::string name, std::vector<CLIONArgument> sig) : name(name), signature(sig) {}
	CLION_Function() : name("NULL"), signature({}) {}

	/* the job of parse is simply to check if the arguments are correct, and to return
	them neatly as a list of tokens for each argument */
	std::vector<std::vector<Token>> Parse(std::vector<Token>& args) {
		// this is a function, so the aim is to see:
		//	1. do the args supplied match the function signature
		//	2. if they do, return them nice and formatted so we can 

		args.emplace_back(
			COMMA, ",", args[0].line
		);

		int i = 0;
		for (Token& tok : args) {
			switch (tok.type) {

			case COMMA:
				if (i == signature.size()) {
					std::string s = "Too many arguments supplied to function call, expected: ";
					s += std::to_string(signature.size()) + ", got at least: " + std::to_string(i);

					RaiseCLIONError(101, s, tok.line);
				}

				formattedtokens.push_back(tmp);

				// now check if this is a valid representation of the argument

				TmpReturnVal = GetExpressionReturnType(tmp);

				if (!signature[i].IsValid(TmpReturnVal)) {
					std::string s = "Invalid argument, expected: " + signature[i].GetOptionStr();
					s += ", got ";
					s += magic_enum::enum_name(TmpReturnVal);
					RaiseCLIONError(101, s, tok.line);
				}

				i++;
				tmp = {};
				break;
			
			case INT_LITERAL:
			case FLOAT_LITERAL:
			case STR_LITERAL:
			case RAW_TOKEN:
			case M_OPERATOR:
			case L_BRACKET:
			case R_BRACKET:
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
};

struct CLION_Keyword {
	std::string name;

	std::vector<CLIONArgument> signature;

	std::vector<Token> formattedtokens;

	TokenType TmpReturnVal = RAW_TOKEN;

	CLION_Keyword(std::string name, std::vector<CLIONArgument> sig) : name(name), signature(sig) {}
	CLION_Keyword() : name("NULL"), signature({}) {}

	// ParseAssignmentStage1 checks for a valid LHS and RHS, but cannot check if the RHS is of the correct type.
	std::pair<std::vector<Token>, std::vector<Token>> ParseAssignmentStage1(std::vector<Token>& args, TokenType desired, bool bareLHS = false) {
		// _____ = ____, RHS evaulates to desired type

		// the lhs may only contain raw tokens and keywords
		// the rhs may only contain:
		//		literals
		//		raw tokens
		// if the lhs is "bare", it should only contain a single raw token, in case the required data on the LHS has already been processed and stripped.

		bool seenEquals = false;

		std::vector<Token> LHS = {};
		std::vector<Token> RHS = {};

		std::vector<Token> tmp = {};

		int i = 0;
		for (Token& tok : args) {
			switch (tok.type) {

			case EQUALS:
				if (seenEquals) {
					RaiseCLIONError(213123, "Cannot have assignment within assignment", tok.line);
				}
				seenEquals = true;
				LHS = tmp;
				tmp.clear();
				break;

			case RAW_TOKEN:
				tmp.push_back(tok);
				break;

			case INT_LITERAL:
			case FLOAT_LITERAL:
			case STR_LITERAL:
			case M_OPERATOR:
			case L_BRACKET:
			case R_BRACKET:
				// these are allowed on the RHS but not the LHS
				if (!seenEquals) {
					RaiseCLIONError(213323, "Literals are not constituents of a valid lvalue", tok.line);
				}
				else {
					tmp.push_back(tok);
				}
				break;

			case KEYWORD:
				if (bareLHS && !seenEquals) {
					RaiseCLIONError(213323, "Cannot use keyword to assign on LHS of expression", tok.line);
				}
				else {
					tmp.push_back(tok);
					break;
				}
			}
		}
		if (seenEquals)
			RHS = tmp;
		else
			LHS = tmp;

		//if (LHS.size() != 1 && bareLHS) {
		//	RaiseCLIONError(213323, "Cannot use keyword to assign on LHS of expression", 0);
		//}

		return { LHS, RHS };
	}
	
	// This function is called after the raw tokens have been stripped from the RHS, ready for type assertion
	bool ParseAssignmentStage2(std::vector<Token>&RHS, TokenType desired) {

		auto returntype = GetExpressionReturnType(RHS);

		if (returntype != desired) {
			std::string message = "RHS of assignment is of type ";
			message += magic_enum::enum_name(returntype);
			message += ", expected: ";
			message += magic_enum::enum_name(desired);

			RaiseCLIONError(253323, message, RHS[0].line);
			return false;
		}
		return true;
	}
};


enum AssignmentType {
	A_EQUALS,		//	x = ...
	A_INC,			//	x++
	A_DEC,			//	x-- 
	A_DIV,			//	x /= ...
	A_MUL,			//	x *= ...
	A_SUB,			//	x -= ...
	A_ADD			//	x += ...
};

AssignmentType ParseVariableReassignment(std::vector<Token>& statement) {
	// the first token can be:
	//		=, +, -, /, *

	// the second token can be:
	//		- (if prev was -), + (if prev was +), = (if prev was /, -, *, +) or the start of the expression
	
	// this function does trim the expression.

	// The statement must, at a minumum be 2 tokens long. We know that the statement is to get to this function call.

	if (statement[0].type == EQUALS) {
		if (
			statement[1].type == M_OPERATOR ||
			statement[1].type == B_OPERATOR ||
			statement[1].type == COMPARATOR
			) {

			std::string values = "Invalid reassingment operator: " + statement[0].value + statement[1].value;
			RaiseCLIONError(123421, values);
		}
		else {
			statement.erase(statement.begin());
			return A_EQUALS;
		}
	}
	else if (statement[0].type == M_OPERATOR) {
		if (statement[1].type == EQUALS) {
			statement.erase(statement.begin() + 1);	// remove first 2 tokens
			
			if (statement[0].value == "/") {
				return A_DIV;
			}
			if (statement[0].value == "*") {
				return A_MUL;
			}
			if (statement[0].value == "+") {
				return A_ADD;
			}
			else {
				return A_SUB;
			}
		}
		else if ((statement[0] == Token(M_OPERATOR, "+",0) && (statement[1] == Token(M_OPERATOR, "+", 0)))){
			return A_INC;
		}
		else if ((statement[0] == Token(M_OPERATOR, "-", 0) && (statement[1] == Token(M_OPERATOR, "-", 0)))) {
			return A_DEC;
		}
		else {
			RaiseCLIONError(24532, "Cannot perform mathematical operation in assignment.", statement[0].line);
		}
	}
}


#endif // CLION_GRAMMAR_H