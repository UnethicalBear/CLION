#include <clstrf>

#ifdef CLSTRF
#pragma message "THIS IS A TEST"
#endif

#define str test
#define CONSTANT const

const string str="str!";

entrypoint main {
	println(str);
	
	CONSTANT int t2 = 2;

	transition abc when x==10;
	__ret__;
}
