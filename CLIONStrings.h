#pragma once

constexpr auto CLIONHelpMessage = R"(
CLION Compiler v0.1
-------------------------------------
Required command line arguments:
	-o | --output [output file]: file to be written to, <excluding> extension
	-i | --input  [input file]: source file to read from, <including> extension
	-f | --format [format]: executable format to be defined. One of win32, win64, elf32, elf64

Optional command line arguments:
	-st   | --strict				Treat warnings as errors
	-nr   | --norun					Don't run output file after compilation
	-ts	  | --tempsave				Don't remove intermediate files
	-vs   | --verbose				Additional command line output and debug information
	-su	  | --shutup				Minimal command line output and less debug information
	-std  | --standard	[standard]	Set the CLION language standard to compile against. Only allowed: C_25_1
)";