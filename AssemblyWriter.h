#pragma once
#include <string>
#include <iostream>
#include <fstream>
#include <unordered_map>
#include <algorithm>
#include <set>


#include "CLIONGrammar.h"

#define replace_with(string,oldtext,newtext) string.replace(string.find(oldtext), sizeof(oldtext), newtext)


enum ScopeType {
	GLOBAL,
	STATE,
	ENTRYPOINT,
	ACCEPT_REJECT,
	SIGNAL
};

class AssemblyWriter {
private:
	std::string _bss;
	std::string _data;
	std::string _text;

	int printcallcounter = 0;
	int inputcallcounter = 0;
	int runtimeexprcounter = 0;

	bool foundentrypoint = false;
	std::string entrypointName;
	bool foundtransition = false;
	bool endedmain = false;
	int prevscope = 0;

	ScopeType currentscope = GLOBAL;

	std::vector<double> FloatConstsEncountered = {};
	std::vector<std::string> StringConstsEncountered = {};
	
	std::set<std::string> StateDependencies = {};
	std::set<std::string> StatesResolved = {};

	std::unordered_map<std::string, CLION_Function> BuiltinFunctions = {
		{"print",	 CLION_Function("print",	{ONE_ARG_OF(INT_LITERAL, STR_LITERAL, FLOAT_LITERAL)})}, // print(...);
		{"println",  CLION_Function("println",	{ONE_ARG_OF(INT_LITERAL, STR_LITERAL, FLOAT_LITERAL)})}, // println(...);
		{"readinto", CLION_Function("readinto", {ARG(RAW_TOKEN)										})}, // input(readinto, buffersize);
		{"exit",	 CLION_Function("exit",		{ARG(INT_LITERAL)									})}	 // exit(code);
	};

	std::unordered_map<std::string, CLION_Keyword> BuiltinKeywords = {
		{"global", CLION_Keyword("global", NO_SIGNATURE)}
	};

	std::unordered_map<std::string, Token> GlobalConstants = { // defined by the file executed, these are any instance of global const
		{"true", Token(INT_LITERAL, "1", 0)},
		{"false", Token(INT_LITERAL, "0", 0)},
		{"null", Token(INT_LITERAL, "0", 0)}
	};

	std::unordered_map<std::string, TokenType> GlobalVariables = {};

	// First: 0=error, 1=ctime, 2=rtime. Second: copy of vector with some/all raw tokens replaced
	std::pair<int, std::vector<Token>> ReplaceRawTokens(std::vector<Token>& input, bool AssertCompileTime = true, bool KeepVarRTs = false) const {
		std::vector<Token> out = {};
		bool UsedNonCT = false;

		for (auto& t : input) {
			if (t.type == RAW_TOKEN) {
				auto replacement = MapSafeGet(GlobalConstants, t.value, Token(RAW_TOKEN, "", 0));
				
				if (replacement.type == RAW_TOKEN) {
					if (AssertCompileTime) {
						// no constant has this key so cannot compile-time execute
						return { false, {} };
					}
					else {
						UsedNonCT = true;

						if (KeepVarRTs) {
							out.push_back(t);
							continue;
						}

						auto RTReplacement = MapSafeGet(GlobalVariables, t.value, RAW_TOKEN);
						if (RTReplacement != RAW_TOKEN) {
							Token x = Token(RTReplacement, t.value, t.line, t.scope);
							out.push_back(x);
						}
						else {
							std::cout << "COULDNT REPLACE: " << t << "\n";
							exit(1);
						}
						//auto replacement = MapSafeGet(GlobalVariables, t.value, Token(RAW_TOKEN, "", 0));
						// repeat for variables as this is not compile time
					}
				}
				else {
					out.push_back(replacement);
				}
			}
			else {
				out.push_back(t);
			}
		}
		// 0: failed
		// 1: compiletime ok
		// 2: runtime ok
		return { 1 + UsedNonCT, out };
	}

	std::pair<bool, double> CompileTimeEvaluate(std::vector<Token>& input) const {
		// so now we know we can compile time-evaulate, time to actually do so
		auto InputAsRPN = TokenInfixExprToRPN(input);

		return { true, EvaluateRPNTokenString(InputAsRPN) };
	}
	
	// If can compile time-evaulate, this function returns the reuslt.
	std::pair<bool, std::string> StrCompileTimeEvaluate(std::vector<Token>& input) const {
		auto InputAsRPN = TokenInfixExprToRPN(input);

		return { true, StrEvaluateRPNTokenString(InputAsRPN) };
	}

	void SafeDefineConstant(std::string& ConstName, Token value) {
		if (MapSafeGet(GlobalConstants, ConstName, Token(RAW_TOKEN, "", 0)).type != RAW_TOKEN) {
			// this means that the global constant already exists! error!
			std::string message = "Attempt to redefine constant: ";
			message += ConstName;
			RaiseCLIONError(200, message, value.line);
		}
		else {
			if (value.type == STR_LITERAL) {	//	message db "hello", 0
				_data += "\t__cl__const_" + ConstName + " db \"" + value.value + "\", 0\n";	
			}
			else if (value.type == INT_LITERAL) {
				_data += "\t__cl__const_" + ConstName + " dd " + value.value + ", 0\n";
			}
			else if (value.type == FLOAT_LITERAL) {
				_data += "\t__cl__const_" + ConstName + " dq " + value.value + "\n";
			}
			GlobalConstants.insert({ ConstName, value });
		}
	}

	void ConstPrintCall(std::string data, bool addNewline) {
		_data += "\t__cl__print_call_" + std::to_string(printcallcounter) + " db \"" + data + "\", 0\n";

		if (addNewline)
			_text += "\n\tpush __cl__print_call_" + std::to_string(printcallcounter) + "\n\tpush fmt_str_nl\n\tcall _printf\n\tadd esp,8\n";
		else
			_text += "\n\tpush __cl__print_call_" + std::to_string(printcallcounter) + "\n\tpush fmt_str\n\tcall _printf\n\tadd esp,8\n";
		printcallcounter++;
	}

	void InputCall(std::string target, TokenType type) {
		if (type == INT_LITERAL) {
			_text += "\n\tpush __cl__intvar__" + target + "\n\tpush fmt_int\n\tcall _scanf\n\tadd esp, 8\n";
		}
		else if (type == FLOAT_LITERAL) {
			_text += "\n\tpush __cl__floatvar__" + target + "\n\tpush fmt_float_in\n\tcall _scanf\n\tadd esp, 8\n";
		}
		else {
			//_bss += "\t__cl__read_call_" + std::to_string(inputcallcounter) + " resb 1024";
			_text += "\n\tpush __cl__input_buf\n\tpush fmt_str\n\tcall _scanf\n\tadd esp, 8\n\tpush __cl__input_buf\n\tpush __cl__strvar__" + target + "\n\tcall _str_realloc\n\tadd esp,8";
		}
	}

	std::string GetVariableASMName(Token var) const {
		TokenType t = MapSafeGet(GlobalVariables, var.value, RAW_TOKEN);

		if (t == INT_LITERAL) {
			return "__cl__intvar__" + var.value;
		}
		else if (t == FLOAT_LITERAL) {
			return "__cl__floatvar__" + var.value;
		}
		else if (t == STR_LITERAL) {
			return "__cl__strvar__" + var.value;
		}

		RaiseCLIONError(21343, "Invalid variable type, not int or float or str", var.line);
		return "";
	}

	void AddState(Token& t, bool isEntry=false) {
		if (isEntry) {
			if (foundentrypoint) {
				RaiseCLIONError(300, "Multiple entrypoints defined", t.line);
				return;
			}
			else {
				foundentrypoint = true;
			}
		}
		if (!endedmain) {
			_text += "\n\n\tjmp {CMAIN}\n";
			endedmain = true;
		}
		_text += "\n\n__cl__state_" + t.value + ":\n";

		if (isEntry) {
			entrypointName = "__cl__state_" + t.value;
		}
	}

	// the name of the location of the result is the string returned. Override location = $ will create a new variable. blank will use the default regiser (eax for ints, st0 for floats)
	std::string RuntimeEvaluateExpression(TokenType &exprReturnType, std::vector<Token> &expr, std::string ovverideLocation="") {
		
		auto RPN = TokenInfixExprToRPN(expr);

		/*std::cout << "====\n";
		for (auto& x : RPN) {
			std::cout << x << "\n";
		}
		std::cout << "====\n";*/


		if (exprReturnType == INT_LITERAL) {			// integer maths
			std::stack<Token> RPNStack;

			for (int i = 0; i < RPN.size(); i++) {
				Token top = RPN[i];

				if (top.type != M_OPERATOR) {
					std::string a = "";

					if (top.value[0] == '$') { a = top.value.substr(1); }		// e.g. $eax is the accumulator, so these 

					if (top.type == RAW_TOKEN) { a = ("dword [" + GetVariableASMName(top) + "]"); }
					else { a = top.value; }

					_text += "\n\tpush " + a;
					continue;
				}
				else {
					// ebx is lhs, eax is rhs (its a stack remember!)
					_text += "\n\tpop ebx\n\tpop eax\n\t";

					if (top.value == "+") {
						_text += "add eax, ebx\n\tpush eax";
					}
					else if (top.value == "-") {
						_text += "sub eax, ebx\n\tpush eax";
					}
					else if (top.value == "*") {
						_text += "imul eax, ebx\n\tpush eax";
					}
					else {
						_text += "cdq\n\tidiv ebx\n\tpush eax";
					}
				}
			}
			_text += "\n";
		}
		
		else if (exprReturnType == FLOAT_LITERAL) {
			// float: fld [value] (create value as constant)
			// int: fild [value] (create value as constant)

			// operator: fmul, fadd...

			_bss += "";

			for (Token& tok : RPN) {
				if (tok.type == FLOAT_LITERAL || tok.type == INT_LITERAL) {
					double f = std::stod(tok.value);
					if (f == 1.0f) {
						_text += "\n\tfld1";
						continue;
					}
					else if (f == 0) {
						_text += "\n\tfldz";
						continue;
					}


					std::string floatval = FloatToStringMinimal(f);	// create a copy as to not modify the actual token
					ReplaceAllOccurances(floatval, ".", "_");

					std::string tokval;
					
					// need to force nasm into using a float even if this is an integer
					if (tok.value.find('.') == std::string::npos) {
						tokval = tok.value + ".0";
					}
					else {
						tokval = tok.value;
					}

					if (std::find(FloatConstsEncountered.begin(), FloatConstsEncountered.end(), f) == FloatConstsEncountered.end()) {
						// haven't made a 
						// const for this yet.
						_data += "\n\t__cl__float__" + floatval + " dq " + tokval + "\n";

						FloatConstsEncountered.push_back(f);
					}
					_text += "\n\tfld qword [__cl__float__" + floatval + "]";
				}

				else if (tok.type == RAW_TOKEN) {
					_text += "\n\tfld qword [" + GetVariableASMName(tok) + "]";
				}

				else if (tok.type == M_OPERATOR) {
					if (tok.value == "/") {
						_text += "\n\tftst\n\tfstsw ax\n\tsahf\n\tjz __cl__ert_div0__\n\tfdiv";
					} else if (tok.value == "*") {
						_text += "\n\tfmul";
					}
					else if (tok.value == "+") {
						_text += "\n\tfadd";
					}
					else if (tok.value == "-") {
						_text += "\n\tfsub";
					}
				}
			}
		}
		
		else if (exprReturnType == STR_LITERAL) {
			// the only thing we really can do is concatanate strings
			std::stack<Token> RPNStack;

			for (int i = 0; i < RPN.size(); i++) {
				Token top = RPN[i];

				if (top.type != M_OPERATOR) {
					std::string a = "";
					
					if (top.type == RAW_TOKEN) { 
						_text += ("\n\tpush dword [" + GetVariableASMName(top) + "]"); 
						continue; 
					}

					// e.g. $eax is the accumulator, so these 
					if (top.value[0] == '$') {
						_text += "\n\tpush " + top.value.substr(1);
					}

					else {
						// need to create a string literal in .data as we can't push a string onto thr stack
						auto it = std::find(StringConstsEncountered.begin(), StringConstsEncountered.end(), top.value);
						if (it != StringConstsEncountered.end()) {
							int index = std::distance(StringConstsEncountered.begin(), it);

							_text += "\n\tpush __cl__string__" + std::to_string(index);
						}
						else {
							// this const doesnt exist so we need to create it
							_text += "\n\tpush __cl__string__" + std::to_string(StringConstsEncountered.size());
							_data += "\n\t__cl__string__" + std::to_string(StringConstsEncountered.size()) + " db \"" + top.value + "\", 0";
							StringConstsEncountered.push_back(top.value);

						}
					}
				}
				else {
					// ebx is lhs, eax is rhs (its a stack remember!)
					if (top.value == "+") {
						_text += "\n\tcall _clsf_concat\n\tadd esp,8\n\tpush eax";
					}
				}
			}
			_text += "\n\tpop eax\n\t";
		}

		if (exprReturnType == FLOAT_LITERAL){  // move result out of float registers and into eax.
			std::string var = "";
			if (ovverideLocation != "$" and ovverideLocation.size()) {
				var = ovverideLocation;
			} else  {
				var = "__cl__frtm__" + std::to_string(runtimeexprcounter);
				runtimeexprcounter++;
			}
			
			_bss += "\n\t" + var + " resq 1";
			_text += "\n\tfstp qword [" + var + "]\n";
			
			return var;
		}
		else if (ovverideLocation == "$") {
			std::string var = "__cl__rtm__" + std::to_string(runtimeexprcounter);
			_bss += "\n\t" + var  + " resb 4";
			_text += "\n\tmov [" + var + "], eax\n";
			runtimeexprcounter++;
			return var;
		}
		else if (ovverideLocation.size()) { // custom place needed
			_bss += "\n\t" + ovverideLocation + " resb 4";
			_text += "\n\tmov [" + ovverideLocation + "], eax\n";
			return ovverideLocation;
		}
		else {
			return "eax";
		}
	}

	std::ofstream fwriter;

public:
	void Begin(std::string outfile) {
		fwriter = std::ofstream(outfile);

		if (!fwriter.good()) {
			RaiseCLIONError(5, "Could not open output directory");
			return;
		}

		fwriter << R"(; This file was generated by The CLION Compiler. https://github.com/UnethicalBear/CLION

global _main

extern _printf
extern _scanf
extern _free
extern _malloc
extern _strcpy
extern _strlen
extern _exit

extern _clsf_concat
)";

		_data = R"(
section .data
    fmt_str 		db "%s", 0		; print a string 
    fmt_str_nl 		db "%s", 10, 0	; print a string with a newline
    fmt_int    		db "%d", 0		; print an integer
    fmt_int_nl 		db "%d", 10, 0	; print an integer with a newline
	fmt_float		db "%f", 0
	fmt_float_nl	db "%f", 10, 0
	fmt_float_in	db "%lf", 0

	__cl__error_div_0 db "CLION Runtime Error 904: Attempt to divide by zero.", 10, 0
	__cl__error_overrun db "CLION Runtime Error 905: State overran.", 10, 0
)";
		_text = R"(
section .text

_str_realloc:
    push ebp
    mov ebp, esp
    mov esi, [ebp + 8]
    mov edi, [ebp + 12]
    mov eax, [esi]
    test eax, eax
    jz .skip_free
    push eax
    call _free
    add esp, 4
.skip_free:
    push edi
    call _strlen
    add esp, 4
    mov ecx, eax
    inc ecx
    push ecx
    call _malloc
    add esp, 4
    mov [esi], eax
    mov edx, [esi]
    push edi
    push edx
    call _strcpy
    add esp, 8
    pop ebp
    ret

__cl__ert_div0__:
	push __cl__error_div_0
	push fmt_str_nl
	call _printf
	add esp, 8
	push 904
	call _exit

__cl__ert_overrun__:
	push __cl__error_overrun
	push fmt_str_nl
	call _printf
	add esp, 8
	push 905
	call _exit
_main:
)";

		_bss = R"(
section .bss
	__cl__input_buf resb 1024
)";

	}

	void Write() {
		if (!foundentrypoint) {
			RaiseCLIONError(301, "No entrypoint state declared, cannot compile.");
		}

		replace_with(_text, "{CMAIN}", entrypointName);

		fwriter << _data << "\n";
		fwriter << _bss << "\n";
		fwriter << _text << "\n";
		
		fwriter << R"(
__ret__:
	xor eax,eax
	ret

)";
		fwriter << "; Thank you for using CLION :)";

		fwriter.close();
	}

	void ParseStatement(std::vector<Token>& statement) {
		// pretty much everything is defined by its first token, e.g.

		// print(... or global ...

		Token t0 = statement[0];// cannot use & as we then erase the token
		statement.erase(statement.begin());

		if (t0 == Token(RAW_TOKEN, "@@exit@@", 0, 0)) {
			// this token marks the end of the file.
			
			// do nothing
		}

		else if (t0.type == FUNCTION) {
			CLION_Function statement_func = BuiltinFunctions[t0.value];

			if (statement_func.name == "NULL") {
				std::cout << "ERROR - function doesn't exist!";
				return;
			}

			// functions must be wrapped in (), so check the first and last token in the statement
			else if (statement[0] != Token(L_BRACKET, "(", 0) || statement.back() != Token(R_BRACKET, ")", 0)) {
				// no reason for them doing so other than convention.
				std::cout << "ERROR - function args require (...)!";
				std::cout << std::string(statement[0]) << " " << std::string(statement.back());
				return;
			}

			// get rid of the brackets now as they do nothing functional
			statement.erase(statement.begin());
			statement.pop_back();

			// Replace raw tokens with variables (for type checking), and also leave variables in for assembly purposes
			// Yes this looks strange, but it's important to have both types available.
			std::pair<int, std::vector<Token>> ReplacedArgs = ReplaceRawTokens(statement, false);
			std::pair<int, std::vector<Token>> RTReplacedArgs = ReplaceRawTokens(statement, false, true);

			// first argument is the success of the replacement process
			if (!ReplacedArgs.first) {	// cannot compile or runtime evaulate this args list => error
				RaiseCLIONError(212, "Unidentified token in function call ", statement[0].line);
				return;
			}

			// get the args supplied to this function and check them against the signature of the function
			std::vector<std::vector<Token>> args;
			
			// These are functions which need raw tokens to be read into
			if (t0.value == "readinto") {
				args = statement_func.Parse(RTReplacedArgs.second);
			}
			// These are functions which need raw tokens to be removed prior to parsing
			else {
				args = statement_func.Parse(ReplacedArgs.second);
			}
			
			// now evaluate the function call

			// PRINT AND PRINTLN
			if (t0.value == "print" || t0.value== "println") {
				std::vector<Token>& toPrint = args[0];

				TokenType printType = GetExpressionReturnType(toPrint);

				if (printType == STR_LITERAL) { // now need to get order of operations
					if (ReplacedArgs.first == 1) { // we can compile time evaulate this function
						ConstPrintCall(StrCompileTimeEvaluate(toPrint).second, (t0.value == "println"));
					}
					else {						
						std::string location = RuntimeEvaluateExpression(printType, RTReplacedArgs.second);

						_text += "\n\tpush eax\n\tpush fmt_str";	// no need to push eax because the result will be in eax
						if (t0.value == "println") _text += "_nl";	// add a newline if needed
						_text += "\n\tcall _printf\n\tadd esp, 8"; // call and align stack pointer
					}

				}
				else if (printType == INT_LITERAL) {
					if (ReplacedArgs.first == 1) {
						ConstPrintCall(std::to_string((int)CompileTimeEvaluate(toPrint).second), (t0.value == "println"));
					}
					else {
						ReplacedArgs.second.pop_back();
						std::string location = RuntimeEvaluateExpression(printType, RTReplacedArgs.second);

						_text += "\tpush fmt_int";	// no need to push eax because the result will be in eax
						if (t0.value == "println") _text += "_nl";	// add a newline if needed
						_text += "\n\tcall _printf\n\tadd esp, 8"; // call and align stack pointer
					}
				}
				else if (printType == FLOAT_LITERAL) {
					if (ReplacedArgs.first == 1) { // can compile-time evaulate this function
						ConstPrintCall(std::to_string(CompileTimeEvaluate(toPrint).second), (t0.value == "println"));
					}
					else {
						ReplacedArgs.second.pop_back();
						std::string location = RuntimeEvaluateExpression(printType, RTReplacedArgs.second);

						_text += "\n\tfld qword [" + location + "]";
						_text += "\n\tsub esp, 8\n\tfstp qword [esp]";
						_text += "\n\tpush fmt_float";	// no need to push eax because the result will be in eax
						if (t0.value == "println") _text += "_nl";	// add a newline if needed
						
						_text += "\n\tcall _printf\n\tadd esp, 12"; // call and align stack pointer
					}
				}
			}
		
			// READINTO
			else if (t0.value == "readinto") {
				if (args[0].size() > 1) {
					std::string errormsg = "Too many arguments supplied for readinto call, not expecting: ";
					errormsg += args[0][1];
					RaiseCLIONError(206, errormsg, args[0][1].line);
				}

				// now time to get the global variable's type
				TokenType assignmenttype = MapSafeGet(GlobalVariables, args[0][0].value, RAW_TOKEN);

				if (assignmenttype == RAW_TOKEN) {
					RaiseCLIONError(304, "Cannot readinto unitiliased variable", args[0][0].line);
					return;
				}

				InputCall(args[0][0].value, assignmenttype);

			}
			
			// EXIT
			else if (t0.value == "exit") {
				if (currentscope != ACCEPT_REJECT) {
					RaiseCLIONError(303, "Cannot call exit() outisde an accept or reject state.", args[0][0].line);
					// there's no reason we can't call exit() outside accept/reject, it's just a feature of the language. makes it feel
					// more natural to have a formally defined end to an FSM.
				}
				else {
					_text += "\n\tpush " + args[0][0].value + "\n\tcall _exit";
					foundtransition = true;		// this is a transition, just one to end the program!
				}
			}
		}
		else if (t0.type == KEYWORD) {

			// GLOBAL
			if (t0.value == "global") {		// we are creating either a global variable or a global constant

				if (statement[0] == Token(KEYWORD, "const", 0)) { // global const int x = 10;

					if (statement[1].type != TYPEID) {	// after the const, we need a type declaration
						RaiseCLIONError(212, "Invalid keyword argument, expected typeid in declaration.", statement[1].line);
						return;
					}

					TokenType assignmentType = TypeIDtoLiteral[statement[1].value]; // grab the supplied type as a tok type

					//std::cout << "creating const of type: " << statement[1].value << "\n";

														// we start with const int x = 10
					statement.erase(statement.begin()); // now only have int x = 10
					statement.erase(statement.begin()); // now only have x = 10 (bare LHS)

					auto& sig = BuiltinKeywords["global"]; // expected signature of the global keyword

					auto args = sig.ParseAssignmentStage1(statement, assignmentType, true);
					
					// its now time to replace raw tokens in the RHS
					auto compileTimeArgs = ReplaceRawTokens(args.second);

					if (!compileTimeArgs.first) {
						RaiseCLIONError(201, "Attempting to set const to a non-const", statement[0].line);
					}

					if (!sig.ParseAssignmentStage2(compileTimeArgs.second, assignmentType)) {
						RaiseCLIONError(201, "Attempting to set const to a non-const", statement[0].line);
					}

					std::string ConstName = args.first[0].value;

					if (assignmentType == STR_LITERAL) {
						auto CompileTimeValue = StrCompileTimeEvaluate(compileTimeArgs.second);
						
						if (!CompileTimeValue.first) {
							RaiseCLIONError(201, "Attempt to define a constant with a variable value", statement[0].line);
							return;
						}

						SafeDefineConstant(ConstName,
							Token(STR_LITERAL, CompileTimeValue.second, statement[0].line));
					}
					else {
						// now it is time to calculate our value

						auto CompileTimeValue = CompileTimeEvaluate(compileTimeArgs.second);

						if (!CompileTimeValue.first) {
							RaiseCLIONError(201, "Attempt to define a constant with a variable value", statement[0].line);
							return;
						}

						if (assignmentType == INT_LITERAL) {
							SafeDefineConstant(ConstName,
								Token(INT_LITERAL, std::to_string((int)CompileTimeValue.second), statement[0].line));
						}
						else if (assignmentType == FLOAT_LITERAL) {
							SafeDefineConstant(ConstName,
								Token(FLOAT_LITERAL, std::to_string(CompileTimeValue.second), statement[0].line));
						}
					}
				}
			
			
				else if (statement[0].type == TYPEID) {
					TokenType assignmentType = TypeIDtoLiteral[statement[0].value]; // grab the supplied type as a tok type

					//std::cout << "creating glboal variable of type: " << statement[0].value << "\n";

														// we start with int x = 10
					statement.erase(statement.begin()); // now only have x = 10 (bare LHS)

					auto& sig = BuiltinKeywords["global"]; // expected signature of the global keyword

					auto args = sig.ParseAssignmentStage1(statement, assignmentType, true);
					
					// empty variable definiton means just reserve for now.
					if (args.second.empty()) {
						if (assignmentType == INT_LITERAL)
							_bss += "\n\t__cl__intvar__" + args.first[0].value + ": times 1 dd ?\n";// " resb 4\n";

						else if (assignmentType == STR_LITERAL)
							_data += "\n\t__cl__strvar__" + args.first[0].value + " dq 0\n";		// strings are dynamic so we use pointes

						else if (assignmentType == FLOAT_LITERAL)
							_bss += "\n\t__cl__floatvar__" + args.first[0].value + " resq 1\n";
						
						GlobalVariables.insert({ args.first[0].value, assignmentType });
						return;
					}
					else {
						// we are creating a variable with a default value. First order of 
						// business is to see if we can do this at compile time 

						auto replacedArgs = ReplaceRawTokens(args.second, false, true); // remove the constants and anything else we can

						if (replacedArgs.first == 1) { // can compile time evaluate this default value
							if (assignmentType == INT_LITERAL)
								_data += "\n\t__cl__intvar__" + args.first[0].value + " dd " + std::to_string((int)CompileTimeEvaluate(replacedArgs.second).second) + "\n";
						
							else if (assignmentType == FLOAT_LITERAL)
								_data += "\n\t__cl__floatvar__" + args.first[0].value + " dq " + std::to_string(CompileTimeEvaluate(replacedArgs.second).second) + "\n";
						
						}
						else if (replacedArgs.first == 2) { // will have to do this at runtime

							if (assignmentType == INT_LITERAL){
								std::string _loc = "__cl__intvar__" + args.first[0].value;
								std::string location = RuntimeEvaluateExpression(assignmentType, replacedArgs.second, _loc);

								_bss += "\n\t " + _loc + ": times 1 dd ?\n";
								_text += "\n\tmov [" + _loc + "], " + location + "\n";
							}
							else if (assignmentType == FLOAT_LITERAL){
								std::string _loc = "__cl__floatvar__" + args.first[0].value;
								std::string location = RuntimeEvaluateExpression(assignmentType, replacedArgs.second, _loc);
							}

						}

						GlobalVariables.insert({ args.first[0].value, assignmentType });
					}
				}
			}
			
			// CONST
			else if (t0.value == "const"){
				RaiseCLIONError(1234132412, "scopes are not supported yet. Try defining as global const.");
			}
			
			// ENTRYPOINT, STATE, ACCEPT & REJECT
			else if (t0.value == "entrypoint"  || t0.value == "reject" || t0.value == "accept" || t0.value == "state") {
				if (t0.value == "accept" || t0.value == "reject")
					currentscope = ACCEPT_REJECT;
				else if (t0.value == "entrypoint")
					currentscope = ENTRYPOINT;
				else
					currentscope = STATE;

				if (statement.size() > 1) {
					std::string msg = "Unexpected token in scope declaration: ";
					msg += statement[1];
					RaiseCLIONError(212, msg, statement[0].line);
					return;
				}
				else if (statement[0].type != RAW_TOKEN) {
					std::string msg = "Unexpected token in scope declaration: ";
					msg += statement[1];
					RaiseCLIONError(212, msg, statement[0].line);
					return;
				}
				AddState(statement[0], (t0.value == "entrypoint"));
			}
		
			// TRANSITION
			else if (t0.value == "transition") {
				foundtransition = true;

				if (statement.empty()) {
					RaiseCLIONError(212, "transition requested with no state supplied", statement[0].line);
					return;
				}
				
				if (statement[0].type != RAW_TOKEN) {
					std::string msg = "Unexpected token in scope declaration: ";
					msg += statement[1];
					RaiseCLIONError(212, msg, statement[0].line);
					return;
				}
				
				std::string StateName = statement[0].value;
				StateDependencies.insert(StateName);	// we are now dependent on this state existing at some point in the file.

				if (statement.size()==1){
					// transition ___; <- no condition, always transition
					_text += "\n\tjmp __cl__state_" + StateName;
					return; // nothing else needs to be done.
				}
				else {
					// transition ___ when _____; 
					statement.erase(statement.begin());
					if (statement[0] != Token(KEYWORD, "when", 0)) {
						std::cout << "put error here." << statement[0] << "\n";
						return;
					}
					statement.erase(statement.begin());

					bool foundComparator = false;
					std::vector<Token> LHS = {};
					std::vector<Token> RHS = {};
					Token comparator;
					
					for (Token& tok : statement) {
						if (tok.type == COMPARATOR) {
							if (foundComparator) {
								std::cout << "ERROR! 2 comparators\n";
							}
							comparator = tok;
							foundComparator = true;
							continue;
						}

						if (foundComparator) {
							RHS.emplace_back(tok);
						}
						else {
							LHS.emplace_back(tok);
						}
					}

					if (!foundComparator) {
						std::cout << "ERROR! no comaparator!\n";
					}

					auto LHSRTReplaced = ReplaceRawTokens(LHS, false);
					auto RHSRTReplaced = ReplaceRawTokens(RHS, false);

					auto LHSReplaced = ReplaceRawTokens(LHS, false, true);
					auto RHSReplaced = ReplaceRawTokens(RHS, false, true);

					TokenType LHSType = GetExpressionReturnType(LHSRTReplaced.second);
					TokenType RHSType = GetExpressionReturnType(RHSRTReplaced.second);
				
					if (LHSType != RHSType) {
						std::cout << "ERROR! types of LHS and RHS are different!\n";
						return;
					}

					if (LHSRTReplaced.first == 1) { // can compile time evaulate the LHS
						if (LHSType == STR_LITERAL) {
							std::string LHSStr = StrCompileTimeEvaluate(LHS).second;
							//_text += "\n\tmov eax, dword [__cl__strvar__" + 
						}
						else {
							double LHSDouble = CompileTimeEvaluate(LHS).second;
							if (LHSType == INT_LITERAL) {
								_text += "\n\tmov eax, " + std::to_string((int)LHSDouble);
							}
							else {
								std::cout << "float comparison for compile time LHS goes here!";
							}
						}
					}
					else { // must runtime evaulate
						RuntimeEvaluateExpression(LHSType, LHS);
						_text += "\n\tpop eax";
					}

					if (RHSRTReplaced.first == 1) { // can compile time evaulate the RHS
						double RHSDouble = CompileTimeEvaluate(RHSReplaced.second).second;
						if (RHSType == INT_LITERAL) {
							_text += "\n\tmov ebx, " + std::to_string((int)RHSDouble);
						}

					}
					else { // must runtime evaulate
						RuntimeEvaluateExpression(RHSType, RHS);
						_text += "\n\tpop ebx";
					}

					_text += "\n\tcmp eax, ebx";

					if (LHSType == INT_LITERAL && RHSType == INT_LITERAL) {
						if (comparator.value == "<") {
							_text += "\n\tjl ";
						}
						else if (comparator.value == ">") {
							_text += "\n\tjg ";
						}
						else if (comparator.value == "<=") {
							_text += "\n\tjle ";
						}
						else if (comparator.value == ">=") {
							_text += "\n\tjge ";
						}
						else if (comparator.value == "==") {
							_text += "\n\tje ";
						}
						_text += "__cl__state_" + StateName + "\n";
					}
				}
			}
		}

		// if line is just __ret__ we skip to "return 0;"
		else if (statement.empty() && t0 == Token(RAW_TOKEN, "__ret__", 0)) {
			// return ok
			foundtransition = true;
			_text += "\n\tjmp __ret__\n";
		}

		// VARIABLE REASSIGNMENT
		else if (t0.type == RAW_TOKEN && MapSafeGet(GlobalVariables, t0.value, RAW_TOKEN) != RAW_TOKEN) {
			// we are reassigning a variable
			//std::cout << "Reassigning value of: " << t0.value << std::endl;

			// minimum is x-- or x++ so 2 tokens, but we got rid of the first so the statement vecotr cannot be empty.
			if (statement.empty()) {
				std::string msg = "Unexpected statement: ";
				msg += t0;
				RaiseCLIONError(2145483219, msg, t0.line);
				return;
			}

			AssignmentType type = ParseVariableReassignment(statement);
			TokenType toktype = MapSafeGet(GlobalVariables, t0.value, RAW_TOKEN);

			// there won't be a RHS for -- or ++ so we skip if we are using this.
			if (type != A_DEC && type != A_INC && toktype != GetExpressionReturnType(statement)) {
				std::cout << "ERROR!\n";
				std::string errormsg = "Cannot assign type: ";
				errormsg += magic_enum::enum_name(GetExpressionReturnType(statement));
				errormsg += " to variable " + t0.value + " (of type ";
				errormsg += magic_enum::enum_name(toktype);
				errormsg += ").";
				RaiseCLIONError(21421, errormsg, t0.line);

				return;
			}

			if (toktype == INT_LITERAL) {
				if (type == A_DEC) {
					_text += "\n\tmov eax, [__cl__intvar__" + t0.value + "]";
					_text += "\n\tdec eax";
					_text += "\n\tmov [__cl__intvar__" + t0.value + "], eax";
					return;
				} else if (type == A_INC) {
					_text += "\n\tmov eax, [__cl__intvar__" + t0.value + "]";
					_text += "\n\tinc eax";
					_text += "\n\tmov [__cl__intvar__" + t0.value + "], eax";
					return;
				}

				RuntimeEvaluateExpression(toktype, statement);	// value in eax

				if (type == A_EQUALS) {
					_text += "\n\tmov [__cl__intvar__" + t0.value + "], eax\n";
				}
			}
			else if (toktype == FLOAT_LITERAL) {

			}
		}

		else if (t0 == Token(RAW_TOKEN, "@@ENDSCOPE@@", 0)) {
			if (!foundtransition) {
				RaiseCLIONError(21432, "End of scope without transition.", t0.line);
			}
			else {
				foundtransition = false;
				/*
				at the end of a state, we add a line to jump to the runtime error "overran state".This stops
				us from running out the end of one state and into another one. for example:
					global int x=2;
					state s {
						transition main when x > 3;		// state contains a transition so no syntax error
					};									// but our state transition will never occur
					entrypoint main {
						println(x);
						transition s;
					}

				We would expect the following to occur here:
					2 written to console
					infinite loop in s as x is never > 3

				But what actually happens is:
					2 written to console forever.

				Why? Well looking at the assembly?

				__cl__state_s:
					push dword [__cl__intvar__x]
					pop eax
					mov ebx, 3
					cmp eax, ebx
					jg __cl__state_main

				__cl__state_main:
					push dword [__cl__intvar__x]
					push fmt_int_nl
					call _printf
					add esp, 8
					jmp __cl__state_s

				So what's actually happening is we're overruning __cl__stat_s into __cl__state_main. To prevent this, we
				raise a runtime error if we ever get to the very end of a state without transitioning.
				*/
				_text += "\n\tjmp __cl__ert_overrun__\n";
			}
		}

		else {
			std::string errormsg = "Unexpected start of statement";
			errormsg += t0;
			RaiseCLIONError(211, errormsg, t0.line);
		}
	}
};
