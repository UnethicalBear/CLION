#pragma once

#ifndef CLION_MATH_H
#define CLION_MATH_H

#include <stack>
#include <vector>
#include <iostream>
#include <string>
#include <algorithm>
#include <map>

#include "magic_enum/magic_enum.hpp"

#include "CLIONToken.h"
#include "CLIONCommon.h"

bool IsCompatibleCast(TokenType& current, TokenType& intended) {
	// any numerical data type can be converted but will lose precision
	// strings cannot be converted
	if (current == intended) {
		return true;
	}
}

TokenType CheckExprReturn(TokenType& lv, TokenType& rv, std::string& oper) {
	// int * int, int + int, int - int => int
	// int / int, anything with a float => float
	// str + anything not a string => error


	if (lv == FLOAT_LITERAL || rv == FLOAT_LITERAL) {
		return FLOAT_LITERAL;
	}

	else if ((lv == STR_LITERAL && rv != STR_LITERAL) || (rv == STR_LITERAL && lv != STR_LITERAL)) {
		RaiseCLIONError(3, "Could not operate on string literal");
	}
	else if (lv == STR_LITERAL && rv == STR_LITERAL) {
		if (oper != "+") {
			std::string errormsg = "Could not use " + oper + " on string literal.";
			RaiseCLIONError(3, errormsg);
		}
		else {
			return STR_LITERAL;
		}
	}

	else if (lv == INT_LITERAL && rv == INT_LITERAL) {
		if (oper == "/")
			return FLOAT_LITERAL;		// we have to assume that integer/integer = float (but note integer//integer=integer)
		else
			return INT_LITERAL;
	}

	RaiseCLIONError(31231431, "Could not perform operation");
	return RAW_TOKEN;
}

// This function converts a vector of tokens into a std::string using their types rather than their values.
static std::string ConvertTokensToMathString(std::vector<Token> &tv, bool forceSuccess=false) {
	std::string output = "";

	for (Token &t : tv) {
		if (t.type == M_OPERATOR || t.type == B_OPERATOR || t.type == L_BRACKET || t.type == R_BRACKET) {
			output += t.value;
			continue;
		}
		else if (t.type == FLOAT_LITERAL || t.type == INT_LITERAL || t.type == STR_LITERAL) {
			output += (t.type+48);	// need to add 48 to make ascii happy
		}
		else if (!forceSuccess) {
			std::cerr << "CLION ERROR: " << magic_enum::enum_name(t.type) << " <" << t.value << "> does not form a valid rvalue\n";
			exit(1);
		}
	}
	return output;
}

// Convert a vector of tokens from infix to postfix
std::vector<Token> TokenInfixExprToRPN(std::vector<Token>& expression) {
	// Step 1: format the string as a list
	std::vector<Token> FormattedInput = {};

	Token prev(RAW_TOKEN, "", 0, 0);
	
	for (Token& t : expression) {
		// only thing that needs to happen here is to convert -3 to 0-3
		if (t == Token(M_OPERATOR, "-", 0, 0)) {
			if (prev.type != FLOAT_LITERAL && prev.type != INT_LITERAL && prev.type != RAW_TOKEN) {
				FormattedInput.emplace_back(INT_LITERAL, "0", 0);
			}
		}
		FormattedInput.push_back(t);
	}

	// Step 2: Shunting yard time to convert to RPN!
	std::vector<Token> RPNQueue;
	std::stack<Token> RPNStack;

	std::map<std::string, int> Precedence = {
		{"+",1},
		{"-",1},
		{"*",2},
		{"/",2}
	};

	for (auto& token : FormattedInput) {
		if (token.type == M_OPERATOR) {
			//  While there's an operator on the top of the stack with greater precedence:
			//		Pop operators from the stack onto the output queue
			//	Then push the current operator onto the stack

			while (RPNStack.size()) {
				Token top = RPNStack.top();

				int topPrecendence = MapSafeGet(Precedence, top.value, -1);

				if (topPrecendence == -1) {
					// this isn't an operator
					break;
				}
				// this operator has a greater precendence 
				if (MapSafeGet(Precedence, token.value, -1) <= topPrecendence) {
					RPNQueue.emplace_back(
						top
					);
					RPNStack.pop();
				}
				else {
					RPNStack.pop();
					break;
				}
			}
			RPNStack.push(token);
		}
		else if (token.type == L_BRACKET) {
			RPNStack.push(token);
		}
		else if (token.type == R_BRACKET) {
			while (RPNStack.size()) {
				Token top = RPNStack.top();

				if (top.type != L_BRACKET) {
					RPNQueue.push_back(top);
					RPNStack.pop();
				}
				else {
					RPNStack.pop();
					break;
				}
			}
		}
		else {	// this is a number
			RPNQueue.push_back(token);
		}
	}
	while (RPNStack.size()) {
		Token top = RPNStack.top();
		if (top.type != L_BRACKET) {
			RPNQueue.push_back(top);
		}
		RPNStack.pop();
	}

	return RPNQueue;
}

// This expression converts an infix string into a postfix string
std::vector<std::string> MathStringToRPN(std::string input, bool allowLetters=false) {
	// Step 1: format the string as a list
	std::vector<std::string> FormattedInput = {};
	std::string TempNum = "";

	for (char c : input) {
		if (c <= 57 && c >= 48) {		// this character is a number (0-9)
			TempNum += c;
		}
		else {
			if (TempNum.size()) {
				FormattedInput.emplace_back(TempNum);
			}
			else {
				if (c == '-') {
					// nothing before this - means that this is for -3 for example not an operator
					// we convert this to 0-3
					FormattedInput.emplace_back("0");
				}
			}
			// Add the current character as this is an operator
			if (c == '*' || c == '/' || c == '+' || c == '-' || c == '(' || c == ')' || allowLetters) {
				TempNum = c;
				FormattedInput.emplace_back(TempNum);
			}
			else {
				return {};
			}

			// clear tempstring
			TempNum = "";
		}
	}
	if (TempNum.size()) {
		FormattedInput.emplace_back(TempNum);
	}

	// Step 2: Shunting yard time to convert to RPN!

	// reserve as many things are as in formatted input but we shouldn't need to use all of them
	std::vector<std::string> RPNQueue;
	std::stack<std::string> RPNStack;

	std::map<std::string, int> Precedence = {
		{"+",1},
		{"-",1},
		{"*",2},
		{"/",2}
	};

	for (auto& token : FormattedInput) {
		if (token == "+" || token == "-" || token == "/" || token == "*") {
			//  While there's an operator on the top of the stack with greater precedence:
			//		Pop operators from the stack onto the output queue
			//	Then push the current operator onto the stack

			while (RPNStack.size()) {
				std::string top = RPNStack.top();

				int topPrecendence = MapSafeGet(Precedence, top, -1);

				if (topPrecendence == -1) {
					// this isn't an operator
					break;
				}
				// this operator has a greater precendence 
				if (MapSafeGet(Precedence, token, -1) <= topPrecendence) {
					RPNQueue.emplace_back(
						top
					);
					RPNStack.pop();
				}
				else {
					RPNStack.pop();
					break;
				}
			}
			RPNStack.push(token);
		}
		else if (token == "(") {
			RPNStack.push(token);
		}
		else if (token == ")") {
			while (RPNStack.size()) {
				std::string top = RPNStack.top();

				if (top != "(") {
					RPNQueue.push_back(top);
					RPNStack.pop();
				}
				else {
					RPNStack.pop();
					break;
				}
			}
		}
		else {	// this is a number
			RPNQueue.push_back(token);
		}
	}
	while (RPNStack.size()) {
		std::string top = RPNStack.top();
		if (top != "(") {
			RPNQueue.push_back(top);
		}
		RPNStack.pop();
	}

	/*
1.  While there are tokens to be read:
2.        Read a token
3.        If it's a number add it to queue
4.        If it's an operator
5.               While there's an operator on the top of the stack with greater precedence:
6.                       Pop operators from the stack onto the output queue
7.               Push the current operator onto the stack
8.        If it's a left bracket push it onto the stack
9.        If it's a right bracket
10.            While there's not a left bracket at the top of the stack:
11.                     Pop operators from the stack onto the output queue.
12.             Pop the left bracket from the stack and discard it
13. While there are operators on the stack, pop them to the queue
	*/

	return RPNQueue;
}

// This function checks the type of an RPN maths expression
static TokenType EvaluateExprString(std::vector<std::string> TokenisedInput) {
	std::stack<TokenType> RPNStack;

	for (int i = 0; i < TokenisedInput.size(); i++) {
		std::string top = TokenisedInput[i];

		if (top != "+" && top != "-" && top != "/" && top != "*") {
			RPNStack.push((TokenType)std::stoi(top));
			continue;
		}

		TokenType rv = RPNStack.top(); RPNStack.pop();
		TokenType lv = RPNStack.top(); RPNStack.pop();

		RPNStack.push(
			CheckExprReturn(lv, rv, top)
		);
	}

	return RPNStack.top();
}

// This function gets the type of an infix expression
inline TokenType GetExpressionReturnType(std::vector<Token> &expression) {
	if (expression.size() == 1) { return expression[0].type; }
	else {
		return EvaluateExprString(MathStringToRPN(ConvertTokensToMathString(expression)));
	}
}

// This function evaulates a std::string vector RPN equation
double EvaluateRPNString(std::vector<std::string> &TokenisedInput) {
	std::stack<double> RPNStack;

	for (int i = 0; i < TokenisedInput.size(); i++) {
		std::string top = TokenisedInput[i];

		if (top != "+" && top != "-" && top != "/" && top != "*") {

			RPNStack.push(std::stod(top));
			continue;
		}

		double a = RPNStack.top(); RPNStack.pop();
		double b = RPNStack.top(); RPNStack.pop();

		if (TokenisedInput[i] == "+") {
			RPNStack.push(b + a);
		}
		else if (TokenisedInput[i] == "*") {
			RPNStack.push(b * a);
		}
		else if (TokenisedInput[i] == "-") {
			RPNStack.push(b - a);
		}
		else if (TokenisedInput[i] == "/") {
			RPNStack.push(b / a);
		}
	}

	return RPNStack.top();
}

// This function evaulates a Token vector RPN equation
double EvaluateRPNTokenString(std::vector<Token>& TokenisedInput) {
	std::stack<double> RPNStack;

	for (int i = 0; i < TokenisedInput.size(); i++) {
		Token top = TokenisedInput[i];

		if (top.type != M_OPERATOR) {
			RPNStack.push(std::stod(top.value));
			continue;
		}

		double a = RPNStack.top(); RPNStack.pop();
		double b = RPNStack.top(); RPNStack.pop();

		if (top.value == "+") {
			RPNStack.push(b + a);
		}
		else if (top.value == "*") {
			RPNStack.push(b * a);
		}
		else if (top.value == "-") {
			RPNStack.push(b - a);
		}
		else if (top.value == "/") {
			RPNStack.push(b / a);
		}
	}

	return RPNStack.top();
}

std::string StrEvaluateRPNTokenString(std::vector<Token>& TokenisedInput) {
	std::stack<std::string> RPNStack;

	for (int i = 0; i < TokenisedInput.size(); i++) {
		Token top = TokenisedInput[i];

		if (top.type != M_OPERATOR) {
			RPNStack.push(top.value);
			continue;
		}

		std::string a = RPNStack.top(); RPNStack.pop();
		std::string b = RPNStack.top(); RPNStack.pop();

		if (top.value == "+") {
			RPNStack.push(b + a);
		}
		else {
			RaiseCLIONError(994672, "Cannot perform operation on 2 strings", top.line);
		}
	}

	return RPNStack.top();
}

#endif // !CLION_MATH_H
