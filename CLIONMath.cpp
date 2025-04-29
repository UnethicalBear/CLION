#include "CLIONMath.h"

std::vector<std::string> MathStringToRPN(std::string input) {
	// Step 1: format the string as a list

	std::cout << "IN: " << input << "\n";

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
			if (c == '*' || c == '/' || c == '+' || c == '-' || c =='(' || c == ')') {
				TempNum = c;
				FormattedInput.emplace_back(TempNum);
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

	std::cout << "OUTPUT: \n";
	for (auto& token : RPNQueue) {

		std::cout << token << " ";
	}
	std::cout << "\n========\n";

	return RPNQueue;
}

float EvaluateRPNString(std::vector<std::string> TokenisedInput) {
	std::stack<float> RPNStack;

	//while (TokenisedInput.size()) {

	for (int i =0; i < TokenisedInput.size(); i++){
		std::string top = TokenisedInput[i];

		std::cout << "TOP: " << top << "\n";
		if (top != "+" && top != "-" && top != "/" && top != "*") {
			RPNStack.push(std::stof(top));
			continue;
		}

		float a = RPNStack.top(); RPNStack.pop();
		float b = RPNStack.top(); RPNStack.pop();

		if (TokenisedInput[i] == "+") {
			RPNStack.push(b + a);
		} else if (TokenisedInput[i] == "*") {
			RPNStack.push(b * a);
		} else if (TokenisedInput[i] == "-") {
			RPNStack.push(b - a);
		} else if (TokenisedInput[i] == "/") {
			RPNStack.push(b / a);
		}
	}

	return RPNStack.top();
}
